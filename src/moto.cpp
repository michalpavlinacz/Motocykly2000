#include "moto.hpp"
#include "assets.hpp"
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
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

#ifndef __EMSCRIPTEN__
void SpravaMotocykluKonzole() {
    std::cout << "\n=== SPRAVA MOTOCYKLU ===\n1) Pridat motocykl\n2) Smazat motocykl\n3) Zpet\nVolba: ";
    int volba = 0;
    std::cin >> volba;
    std::cin.ignore(10000, '\n');

    if (volba == 1) {
        MotoData m;
        std::string typs;
        std::cout << "Znacka: "; std::getline(std::cin, m.znacka);
        std::cout << "Model: "; std::getline(std::cin, m.model);
        std::cout << "Nazev souboru bez pripony (napr. CBR600F): "; std::getline(std::cin, typs);
        std::cout << "Primarni prevod: "; std::cin >> m.prim_p;
        std::cout << "Sekundarni prevod: "; std::cin >> m.sek_p;
        std::cout << "Pocet prevodu: "; std::cin >> m.poc_p;
        m.prevod.resize(m.poc_p);
        for (int i = 0; i < m.poc_p; ++i) {
            std::cout << "Prevod " << i + 1 << ": ";
            std::cin >> m.prevod[i];
        }
        std::cout << "Cervene otacky: "; std::cin >> m.c_ot;
        std::cout << "Maximalni otacky: "; std::cin >> m.max_ot;
        std::cout << "Typ (1=Chopper, 2=Silnice, 3=Cross): "; std::cin >> m.typ_m;
        std::cout << "Sirka pneu (mm): "; std::cin >> m.sirka_pneu;
        std::cout << "Vyska pneu (%): "; std::cin >> m.proc_vyska;
        std::cout << "Rafek (palce): "; std::cin >> m.vel_kola;

        std::ofstream fw(typs + ".dat");
        fw << m.znacka << "\n" << m.model << "\n" << m.prim_p << "\n" << m.sek_p << "\n" << m.poc_p << "\n";
        for (float p : m.prevod) fw << p << "\n";
        fw << m.c_ot << "\n" << m.max_ot << "\n" << m.typ_m << "\n"
           << m.sirka_pneu << "\n" << m.proc_vyska << "\n" << m.vel_kola << "\n";
        fw.close();

        auto znacky = ReadLines("znacky.ini");
        bool found = false;
        for (const auto& z : znacky) if (ToUpper(z) == ToUpper(m.znacka)) found = true;
        if (!found) {
            std::ofstream fz(ResolveAssetPath("znacky.ini"), std::ios::app);
            fz << "\n" << m.znacka;
        }
        std::string zFile = m.znacka + ".txt";
        auto modely = ReadLines(zFile);
        found = false;
        for (const auto& mod : modely) if (ToUpper(mod) == ToUpper(typs)) found = true;
        if (!found) {
            std::ofstream fm(ResolveAssetPath(zFile), std::ios::app);
            if (!modely.empty()) fm << "\n";
            fm << typs;
        }
        std::cout << "Ulozeno.\n";
    } else if (volba == 2) {
        std::vector<fs::path> dats;
        for (const auto& e : fs::directory_iterator(".")) {
            if (ToUpper(e.path().extension().string()) == ".DAT") dats.push_back(e.path());
        }
        for (size_t i = 0; i < dats.size(); ++i) std::cout << i + 1 << ") " << dats[i].stem().string() << "  ";
        std::cout << "\nCislo ke smazani (0 = zpet): ";
        int idx = 0;
        std::cin >> idx;
        if (idx >= 1 && idx <= static_cast<int>(dats.size())) {
            fs::path p = dats[idx - 1];
            fs::remove(p);
            fs::remove(p.replace_extension(".bmp"));
            fs::remove(p.replace_extension(".inf"));
            std::cout << "Smazano.\n";
        }
    }
}
#endif
