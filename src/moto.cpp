#include "moto.hpp"
#include "assets.hpp"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <utility>

namespace fs = std::filesystem;

void MotoData::SpoctiKonstanty() {
    // Obvod zadního kola v metrech = pi * (průměr ráfku v m + 2 * výška bočnice pneu v m).
    double obvod = PI * ((vel_kola * 2.54 / 100.0) + (2.0 * (sirka_pneu / 1000.0) * (proc_vyska / 100.0)));
    konst.assign(poc_p + 1, 0.0f);
    for (int n = 1; n <= poc_p; ++n) {
        // Faktor 0.06 převádí [ot/min * m] na [km/h]: (ot/min / 60) * 3.6 = ot/min * 0.06.
        konst[n] = static_cast<float>(obvod * 0.06 * (1.0 / (prim_p * sek_p * prevod[n - 1])));
    }
}

std::string GetMotoRootDir() {
    return "data/motocykly";
}

std::string FindMotoFileInDir(const std::string& dir, const std::string& preferredStem, const std::string& extLower) {
    std::error_code ec;
    if (!fs::exists(dir, ec) || !fs::is_directory(dir, ec)) return "";
    std::string prefLower = ToLower(preferredStem);
    std::string firstMatch;
    for (const auto& entry : fs::directory_iterator(dir, ec)) {
        if (!entry.is_regular_file(ec)) continue;
        if (ToLower(entry.path().extension().string()) != extLower) continue;
        if (ToLower(entry.path().stem().string()) == prefLower) {
            return entry.path().string();
        }
        if (firstMatch.empty()) firstMatch = entry.path().string();
    }
    return firstMatch;
}

std::vector<std::string> DiscoverModels(const std::string& brandFolder) {
    std::vector<std::string> models;
    std::error_code ec;
    std::string brandDir = GetMotoRootDir() + "/" + brandFolder;
    if (!fs::exists(brandDir, ec) || !fs::is_directory(brandDir, ec)) return models;

    for (const auto& entry : fs::directory_iterator(brandDir, ec)) {
        if (!entry.is_directory(ec)) continue;
        std::string modelName = entry.path().filename().string();
        if (!FindMotoFileInDir(entry.path().string(), modelName, ".dat").empty()) {
            models.push_back(modelName);
        }
    }
    std::sort(models.begin(), models.end(), [](const std::string& a, const std::string& b) {
        return ToLower(a) < ToLower(b);
    });
    return models;
}

std::vector<std::string> DiscoverBrands() {
    std::vector<std::string> brands;
    std::error_code ec;
    std::string root = GetMotoRootDir();
    if (!fs::exists(root, ec) || !fs::is_directory(root, ec)) return brands;

    for (const auto& entry : fs::directory_iterator(root, ec)) {
        if (!entry.is_directory(ec)) continue;
        std::string brandName = entry.path().filename().string();
        if (!DiscoverModels(brandName).empty()) {
            brands.push_back(brandName);
        }
    }
    std::sort(brands.begin(), brands.end(), [](const std::string& a, const std::string& b) {
        return ToLower(a) < ToLower(b);
    });
    return brands;
}

bool LoadMotoData(const std::string& datFile, MotoData& out) {
    std::ifstream f(ResolveAssetPath(datFile));
    if (!f.is_open()) return false;

    out.fileStem = fs::path(datFile).stem().string();
    std::getline(f, out.znacka);
    out.znacka = EnsureUtf8FromCp1250(Trim(out.znacka));
    std::getline(f, out.model);
    out.model = EnsureUtf8FromCp1250(Trim(out.model));

    if (!(f >> out.prim_p >> out.sek_p >> out.poc_p)) return false;
    out.prevod.resize(out.poc_p);
    for (int i = 0; i < out.poc_p; ++i) f >> out.prevod[i];
    f >> out.c_ot >> out.max_ot >> out.typ_m >> out.sirka_pneu >> out.proc_vyska >> out.vel_kola;
    out.SpoctiKonstanty();
    return true;
}

bool LoadMotoDataFromFolder(const std::string& brandFolder, const std::string& modelFolder, MotoData& out) {
    std::string dir = GetMotoRootDir() + "/" + brandFolder + "/" + modelFolder;
    std::string datPath = FindMotoFileInDir(dir, modelFolder, ".dat");
    if (datPath.empty()) return false;
    if (!LoadMotoData(datPath, out)) return false;
    out.brandFolder = brandFolder;
    out.modelFolder = modelFolder;
    out.modelDir = dir;
    return true;
}

namespace {

// Sdílená pomocná funkce pro plynulou (smoothstep) interpolaci parametru úseku podle ujeté vzdálenosti.
template <typename Getter>
float EvaluateTrackField(const TrackInfo& track, float distanceKm, Getter getter) {
    float totalLen = track.TotalLengthKm();
    if (totalLen <= 0.0f || track.segments.empty()) return 0.0f;

    float posInLap = std::fmod(distanceKm, totalLen);
    if (posInLap < 0.0f) posInLap += totalLen;

    float acc = 0.0f;
    for (const auto& seg : track.segments) {
        if (posInLap <= acc + seg.lengthKm && seg.lengthKm > 0.0f) {
            float t = (posInLap - acc) / seg.lengthKm;
            float smooth = t * t * (3.0f - 2.0f * t);
            auto [vStart, vEnd] = getter(seg);
            return vStart + (vEnd - vStart) * smooth;
        }
        acc += seg.lengthKm;
    }
    return getter(track.segments.back()).second;
}

} // namespace

float TrackInfo::TotalLengthKm() const {
    float total = 0.0f;
    for (const auto& s : segments) total += s.lengthKm;
    return total;
}

float TrackInfo::EvaluateCurvatureAt(float distanceKm) const {
    return EvaluateTrackField(*this, distanceKm, [](const TrackSegment& s) {
        return std::pair<float, float>{s.startCurvature, s.endCurvature};
    });
}

float TrackInfo::EvaluateSlopeAt(float distanceKm) const {
    return EvaluateTrackField(*this, distanceKm, [](const TrackSegment& s) {
        return std::pair<float, float>{s.startSlope, s.endSlope};
    });
}

TrackFeature TrackInfo::EvaluateFeatureAt(float distanceKm) const {
    float totalLen = TotalLengthKm();
    if (totalLen <= 0.0f || segments.empty()) return TrackFeature::NONE;

    float posInLap = std::fmod(distanceKm, totalLen);
    if (posInLap < 0.0f) posInLap += totalLen;

    float acc = 0.0f;
    for (const auto& seg : segments) {
        if (posInLap <= acc + seg.lengthKm && seg.lengthKm > 0.0f) {
            return seg.feature;
        }
        acc += seg.lengthKm;
    }
    return segments.back().feature;
}

std::vector<TrackInfo> DiscoverTracks() {
    std::vector<TrackInfo> list;
    const char* defaultNames[3] = {"Rovinka (Top speed)", "Okreska (zatáčky)", "Horské serpentiny"};
    for (int i = 0; i < 32; ++i) {
        std::string bmp = std::to_string(i) + ".bmp";
        std::string resolved = ResolveAssetPath(bmp);
        bool exists = fs::exists(resolved);
        if (!exists && i >= 3) break;

        TrackInfo t;
        t.id = i;
        t.bmpFile = bmp;
        t.name = (i < 3) ? defaultNames[i] : ("Trať #" + std::to_string(i));
        if (i % 3 == 0) {
            // Rovinka pro zkoušku maximální rychlosti — zpestřená tunely, železničními přejezdy a jemným horizontem.
            t.segments = {
                {0.65f, 0.0f, 0.0f,  0.00f,  0.00f, TrackFeature::NONE},
                {0.35f, 0.0f, 0.0f,  0.00f,  0.00f, TrackFeature::TUNNEL},
                {0.55f, 0.0f, 0.0f,  0.00f,  0.00f, TrackFeature::NONE},
                {0.10f, 0.0f, 0.0f,  0.00f,  0.00f, TrackFeature::CROSSING},
                {0.45f, 0.0f, 0.0f,  0.00f,  0.28f, TrackFeature::NONE},
                {0.35f, 0.0f, 0.0f,  0.28f, -0.28f, TrackFeature::NONE},
                {0.30f, 0.0f, 0.0f, -0.28f,  0.00f, TrackFeature::NONE},
                {0.38f, 0.0f, 0.0f,  0.00f,  0.00f, TrackFeature::TUNNEL},
                {0.45f, 0.0f, 0.0f,  0.00f,  0.00f, TrackFeature::NONE},
                {0.10f, 0.0f, 0.0f,  0.00f,  0.00f, TrackFeature::CROSSING},
                {0.32f, 0.0f, 0.0f,  0.00f,  0.00f, TrackFeature::NONE}
            };
        } else if (i % 3 == 1) {
            // Okreska: zatáčky s mírným zvlněným profilem (lehké stoupání a klesání).
            t.segments = {
                {0.60f,  0.00f,  0.00f,  0.00f,  0.35f}, // Rovinka přechází do mírného stoupání
                {0.25f,  0.00f,  0.45f,  0.35f,  0.45f}, // Plynulý nájezd do pravé do kopce
                {0.35f,  0.45f,  0.60f,  0.45f,  0.10f}, // Mírné utažení přes horizont
                {0.25f,  0.60f,  0.00f,  0.10f, -0.35f}, // Výjezd a klesání
                {0.45f,  0.00f,  0.00f, -0.35f, -0.40f}, // Rovinka z kopce
                {0.25f,  0.00f, -0.68f, -0.40f, -0.20f}, // Nájezd do levé
                {0.40f, -0.68f, -0.25f, -0.20f,  0.00f}, // Otevření na rovinu
                {0.25f, -0.25f,  0.00f,  0.00f,  0.00f},
                {0.45f,  0.00f,  0.00f,  0.00f,  0.25f},
                {0.25f,  0.00f,  0.35f,  0.25f,  0.25f}, // Táhlý rychlý oblouk doprava
                {0.35f,  0.35f,  0.35f,  0.25f,  0.00f},
                {0.25f,  0.35f,  0.00f,  0.00f,  0.00f},
                {0.35f,  0.00f}
            };
        } else {
            // Horské serpentiny: výrazné stoupání do sedla, pak sjezd z kopce dolů.
            t.segments = {
                {0.45f,  0.00f,  0.00f,  0.00f,  0.65f}, // Rozjezd do horského stoupání
                {0.25f,  0.00f,  0.85f,  0.65f,  0.90f}, // Ostrá pravá vracečka v prudkém stoupání
                {0.30f,  0.85f,  0.85f,  0.90f,  0.80f},
                {0.25f,  0.85f,  0.00f,  0.80f,  0.40f},
                {0.30f,  0.00f,  0.00f,  0.40f,  0.00f}, // Vrcholová rovinka
                {0.25f,  0.00f, -0.45f,  0.00f, -0.55f}, // Klesání do levé utahující se zatáčky
                {0.35f, -0.45f, -0.85f, -0.55f, -0.85f},
                {0.25f, -0.85f,  0.00f, -0.85f, -0.50f},
                {0.30f,  0.00f,  0.00f, -0.50f, -0.25f}, // Rovinka z kopce
                {0.25f,  0.00f,  0.50f, -0.25f,  0.00f}, // Rychlejší pravá zpět do údolí
                {0.30f,  0.50f,  0.50f,  0.00f,  0.00f},
                {0.25f,  0.50f,  0.00f,  0.00f,  0.00f},
                {0.30f,  0.00f}
            };
        }
        list.push_back(t);
    }
    return list;
}

void CategorySprites::Load(int typ_m) {
    if (typ_m == 1) {
        // Chopper
        const char* fn[7] = {"h3levo.tex","h2levo.tex","h1levo.tex","hrovne.tex","h1pravo.tex","h2pravo.tex","h3pravo.tex"};
        const char* wh[3] = {"hwheel.tex","hwheer.tex","hwheep.tex"};
        leanOffX = 275; leanOffY = 200; wheelOffX = 275; wheelOffY = 190; stopOffX = 272; stopOffY = 205;
        for (int i = 0; i < 7; ++i) lean[i] = LoadTexSprite(fn[i], 98, 121, 2);
        for (int i = 0; i < 3; ++i) wheelie[i] = LoadTexSprite(wh[i], 98, 121, 2);
        stopTex = LoadTexSprite("hstop.tex", 98, 121, 2);
    } else if (typ_m == 3) {
        // Cross / Enduro
        const char* fn[7] = {"c3levo.tex","c2levo.tex","c1levo.tex","crovne.tex","c1pravo.tex","c2pravo.tex","c3pravo.tex"};
        const char* wh[3] = {"cwheel.tex","cwheer.tex","cwheep.tex"};
        leanOffX = 275; leanOffY = 200; wheelOffX = 282; wheelOffY = 165; stopOffX = 286; stopOffY = 192;
        for (int i = 0; i < 7; ++i) lean[i] = LoadTexSprite(fn[i], 90, 127, 2);
        for (int i = 0; i < 3; ++i) wheelie[i] = LoadTexSprite(wh[i], 68, 157, 2);
        stopTex = LoadTexSprite("cstop.tex", 72, 136, 2);
    } else {
        // Silniční / Sportovní (výchozí)
        const char* fn[7] = {"3levo.tex","2levo.tex","1levo.tex","rovne.tex","1pravo.tex","2pravo.tex","3pravo.tex"};
        const char* wh[3] = {"wheel.tex","wheer.tex","wheep.tex"};
        leanOffX = 275; leanOffY = 200; wheelOffX = 282; wheelOffY = 165; stopOffX = 295; stopOffY = 180;
        for (int i = 0; i < 7; ++i) lean[i] = LoadTexSprite(fn[i], 90, 120, 9);
        for (int i = 0; i < 3; ++i) wheelie[i] = LoadTexSprite(wh[i], 68, 146, 9);
        stopTex = LoadTexSprite("stop.tex", 56, 145, 9);
    }
}

void CategorySprites::Unload() {
    for (auto& t : lean) SafeUnloadTexture(t);
    for (auto& t : wheelie) SafeUnloadTexture(t);
    SafeUnloadTexture(stopTex);
}

namespace {

bool ContainsUnsafePathChars(const std::string& s) {
    return s.find('/') != std::string::npos ||
           s.find('\\') != std::string::npos ||
           s.find("..") != std::string::npos;
}

} // namespace

bool SaveMotoToCatalog(const MotoData& moto, const std::string& infText, std::string& outError) {
    std::string znacka = Trim(moto.znacka);
    std::string model = Trim(moto.model);
    std::string stem = Trim(moto.fileStem);

    if (znacka.empty() || model.empty() || stem.empty()) {
        outError = "Vyplňte značku, model i název složky/souboru.";
        return false;
    }
    if (ContainsUnsafePathChars(znacka) || ContainsUnsafePathChars(stem)) {
        outError = "Název značky ani složky nesmí obsahovat '/', '\\' nebo '..'.";
        return false;
    }
    if (moto.prim_p <= 0.0f || moto.sek_p <= 0.0f) {
        outError = "Primární i sekundární převod musí být větší než 0.";
        return false;
    }
    if (moto.poc_p < 1 || moto.poc_p > 12 || static_cast<int>(moto.prevod.size()) < moto.poc_p) {
        outError = "Počet převodových stupňů musí být mezi 1 a 12.";
        return false;
    }
    for (int i = 0; i < moto.poc_p; ++i) {
        if (moto.prevod[i] <= 0.0f) {
            outError = "Všechny převodové poměry musí být větší než 0.";
            return false;
        }
    }
    if (moto.c_ot <= 0 || moto.max_ot < moto.c_ot) {
        outError = "Maximální otáčky musí být >= červeným otáčkám (> 0).";
        return false;
    }
    if (moto.typ_m < 1 || moto.typ_m > 3) {
        outError = "Neplatná kategorie motocyklu.";
        return false;
    }
    if (moto.sirka_pneu <= 0 || moto.proc_vyska <= 0 || moto.vel_kola <= 0) {
        outError = "Rozměry pneumatiky a ráfku musí být kladné.";
        return false;
    }

    // Pokud už složka značky existuje (bez ohledu na velikost písmen), použijeme její přesný název.
    std::string brandFolder = znacka;
    std::error_code ec;
    if (fs::exists(GetMotoRootDir(), ec)) {
        for (const auto& entry : fs::directory_iterator(GetMotoRootDir(), ec)) {
            if (entry.is_directory(ec) && ToLower(entry.path().filename().string()) == ToLower(znacka)) {
                brandFolder = entry.path().filename().string();
                break;
            }
        }
    }

    fs::path targetDir = fs::path(GetMotoRootDir()) / brandFolder / stem;
    fs::create_directories(targetDir, ec);
    if (ec) {
        outError = "Nepodařilo se vytvořit složku: " + targetDir.string();
        return false;
    }

    std::ofstream fw(targetDir / (stem + ".dat"));
    if (!fw.is_open()) {
        outError = "Nepodařilo se zapsat soubor .dat.";
        return false;
    }
    fw << znacka << "\n" << model << "\n" << moto.prim_p << "\n" << moto.sek_p << "\n" << moto.poc_p << "\n";
    for (int i = 0; i < moto.poc_p; ++i) fw << moto.prevod[i] << "\n";
    fw << moto.c_ot << "\n" << moto.max_ot << "\n" << moto.typ_m << "\n"
       << moto.sirka_pneu << "\n" << moto.proc_vyska << "\n" << moto.vel_kola << "\n";
    fw.close();

    if (!Trim(infText).empty()) {
        std::ofstream fi(targetDir / (stem + ".inf"));
        if (fi.is_open()) {
            fi << infText;
            if (infText.back() != '\n') fi << "\n";
        }
    }
    return true;
}

bool DeleteMotoFromCatalog(const std::string& brandFolder, const std::string& modelFolder, std::string& outError) {
    if (brandFolder.empty() || modelFolder.empty() ||
        ContainsUnsafePathChars(brandFolder) || ContainsUnsafePathChars(modelFolder)) {
        outError = "Neplatný název značky nebo modelu.";
        return false;
    }
    std::error_code ec;
    fs::path modelDir = fs::path(GetMotoRootDir()) / brandFolder / modelFolder;
    fs::remove_all(modelDir, ec);
    if (ec) {
        outError = "Nepodařilo se smazat složku modelu.";
        return false;
    }
    fs::path brandDir = fs::path(GetMotoRootDir()) / brandFolder;
    if (fs::exists(brandDir, ec) && fs::is_empty(brandDir, ec)) {
        fs::remove(brandDir, ec);
    }
    return true;
}
