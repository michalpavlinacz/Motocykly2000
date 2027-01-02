#include "race.hpp"
#include "assets.hpp"
#include "rlgl.h"
#include "ui.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <exception>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <utility>

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#endif

namespace {

// Vrátí doporučenou maximální rychlost [km/h] pro bezpečný průjezd zatáčkou daného zakřivení.
// Zohledňuje i kategorii motorky: silniční má nejlepší přilnavost na asfaltu, chopper nejnižší.
float CalcMaxTurnSpeedKmh(float curvature, int typ_m) {
    float c = std::abs(curvature);
    if (c <= 0.15f) return 999.0f;
    float catMult = 1.08f; // Silniční (typ_m == 2)
    if (typ_m == 1) catMult = 0.85f;      // Chopper (nižší náklon)
    else if (typ_m == 3) catMult = 0.94f; // Cross
    return (78.0f * catMult) / std::sqrt(c);
}

const char* MotoCategoryLabel(int typ_m) {
    if (typ_m == 1) return "CHOPPER";
    if (typ_m == 3) return "CROSS / ENDURO";
    return "SILNIČNÍ";
}

int RoundSpeedTo5(float kmh) {
    return std::max(30, static_cast<int>(std::round(kmh / 5.0f)) * 5);
}

const char* FormatLapTime(double sec) {
    if (sec <= 0.0) return "--:--.-";
    int totalTenths = static_cast<int>(std::round(sec * 10.0));
    int mins = totalTenths / 600;
    int secs = (totalTenths / 10) % 60;
    int tenths = totalTenths % 10;
    return TextFormat("%02d:%02d.%d", mins, secs, tenths);
}

std::string MakeRecordKey(const TrackInfo* track, const MotoData& moto) {
    std::string tName = track ? track->name : "default";
    std::string mName = moto.fileStem.empty() ? moto.model : moto.fileStem;
    for (char& c : tName) if (c == '|' || c == '\n' || c == '\r') c = '_';
    for (char& c : mName) if (c == '|' || c == '\n' || c == '\r') c = '_';
    return tName + "|" + mName;
}

std::string MakeTrackKey(const TrackInfo* track) {
    std::string key = track ? track->name : "default";
    for (char& c : key) if (c == '|' || c == '\n' || c == '\r') c = '_';
    return key;
}

std::string SerializeGhost(const std::vector<GhostSample>& ghost) {
    std::ostringstream out;
    out << std::setprecision(7);
    for (size_t i = 0; i < ghost.size(); ++i) {
        if (i > 0) out << ';';
        const GhostSample& sample = ghost[i];
        out << sample.time << ',' << sample.posKm << ',' << sample.pm << ','
            << sample.poloha << ',' << (sample.wheelie ? 1 : 0);
    }
    return out.str();
}

bool ParseGhost(const std::string& data, std::vector<GhostSample>& ghost) {
    std::vector<GhostSample> parsed;
    std::istringstream samples(data);
    std::string entry;
    while (std::getline(samples, entry, ';')) {
        std::istringstream fields(entry);
        GhostSample sample{};
        int wheelie = 0;
        char sep1 = 0, sep2 = 0, sep3 = 0, sep4 = 0;
        if (!(fields >> sample.time >> sep1 >> sample.posKm >> sep2 >> sample.pm
                     >> sep3 >> sample.poloha >> sep4 >> wheelie) ||
            sep1 != ',' || sep2 != ',' || sep3 != ',' || sep4 != ',' ||
            !std::isfinite(sample.time) || sample.time < 0.0f ||
            !std::isfinite(sample.posKm) || sample.posKm < 0.0f ||
            !std::isfinite(sample.pm) ||
            (!parsed.empty() &&
             (sample.time <= parsed.back().time || sample.posKm < parsed.back().posKm))) {
            return false;
        }
        sample.poloha = std::clamp(sample.poloha, 0, 6);
        sample.wheelie = wheelie != 0;
        parsed.push_back(sample);
    }
    if (parsed.size() < 2) return false;
    ghost = std::move(parsed);
    return true;
}

#ifdef __EMSCRIPTEN__
std::string LoadLocalStorageValue(const std::string& key) {
    int len = EM_ASM_INT({
        try {
            var value = localStorage.getItem(UTF8ToString($0));
            return value ? lengthBytesUTF8(value) : 0;
        } catch (err) {
            console.error("Could not read motorcycle ghost record:", err);
            return -1;
        }
    }, key.c_str());
    if (len <= 0) return {};

    std::string value(static_cast<size_t>(len) + 1, '\0');
    int copied = EM_ASM_INT({
        try {
            var raw = localStorage.getItem(UTF8ToString($0));
            if (!raw) return 0;
            var out = stringToUTF8Array(raw, HEAPU8, $1, $2);
            HEAPU8[$1 + out] = 0;
            return out;
        } catch (err) {
            console.error("Could not read motorcycle ghost record:", err);
            return -1;
        }
    }, key.c_str(), value.data(), static_cast<int>(value.size()));
    if (copied <= 0) return {};
    value.resize(static_cast<size_t>(copied));
    return value;
}
#endif

void LoadTrackBestGhost(const TrackInfo* track, const std::string& modelKey,
                        std::string& outRecordKey, int& outType,
                        std::vector<GhostSample>& outGhost) {
    std::string safeModelKey = modelKey;
    for (char& c : safeModelKey) if (c == '|' || c == '\n' || c == '\r') c = '_';
    const std::string recordKey = MakeTrackKey(track) + "|" + safeModelKey;
    outRecordKey.clear();
    outType = 0;
    outGhost.clear();
    std::string record;
#ifdef __EMSCRIPTEN__
    record = LoadLocalStorageValue("motocykly2000_ghost_" + recordKey);
#else
    std::ifstream f("ghosts.txt");
    std::string line;
    const std::string prefix = recordKey + "|";
    while (std::getline(f, line)) {
        if (line.rfind(prefix, 0) == 0) {
            record = line.substr(prefix.size());
            break;
        }
    }
#endif
    if (record.empty()) return;

    size_t typeEnd = record.find('|');
    size_t timeEnd = (typeEnd == std::string::npos) ? typeEnd : record.find('|', typeEnd + 1);
    if (typeEnd == std::string::npos || timeEnd == std::string::npos) return;

    double bestLap = 0.0;
    std::istringstream timeField(record.substr(typeEnd + 1, timeEnd - typeEnd - 1));
    if (!(timeField >> bestLap) || !std::isfinite(bestLap) || bestLap <= 0.0) return;

    try {
        outType = std::stoi(record.substr(0, typeEnd));
    } catch (const std::exception&) {
        return;
    }
    if (outType < 1 || outType > 3) {
        outType = 0;
        return;
    }
    outRecordKey = recordKey;
    if (!ParseGhost(record.substr(timeEnd + 1), outGhost) ||
        std::abs(outGhost.back().time - bestLap) > 0.1) {
        outGhost.clear();
        outRecordKey.clear();
        outType = 0;
    }
}

void SaveTrackBestGhost(const TrackInfo* track, const std::string& modelKey, int type,
                        double lapTime, const std::vector<GhostSample>& ghost) {
    std::string safeModelKey = modelKey;
    for (char& c : safeModelKey) if (c == '|' || c == '\n' || c == '\r') c = '_';
    const std::string recordKey = MakeTrackKey(track) + "|" + safeModelKey;
    const std::string value = std::to_string(type) + "|" + std::to_string(lapTime) +
                              "|" + SerializeGhost(ghost);
#ifdef __EMSCRIPTEN__
    const std::string storageKey = "motocykly2000_ghost_" + recordKey;
    int stored = EM_ASM_INT({
        try {
            localStorage.setItem(UTF8ToString($0), UTF8ToString($1));
            return 1;
        } catch (err) {
            console.error("Could not save motorcycle ghost record:", err);
            return 0;
        }
    }, storageKey.c_str(), value.c_str());
    if (!stored) TraceLog(LOG_WARNING, "Could not save motorcycle ghost record to localStorage.");
#else
    std::vector<std::string> lines;
    const std::string prefix = recordKey + "|";
    {
        std::ifstream f("ghosts.txt");
        std::string line;
        while (std::getline(f, line)) {
            if (line.rfind(prefix, 0) == 0) continue;
            if (!line.empty()) lines.push_back(line);
        }
    }
    lines.push_back(prefix + value);
    std::ofstream out("ghosts.txt", std::ios::trunc);
    if (!out.is_open()) {
        TraceLog(LOG_WARNING, "Could not open ghosts.txt to save motorcycle ghost record.");
        return;
    }
    for (const auto& line : lines) out << line << '\n';
    if (!out) TraceLog(LOG_WARNING, "Could not finish writing motorcycle ghost record to ghosts.txt.");
#endif
}

void LoadRaceRecord(const TrackInfo* track, const MotoData& moto,
                    double& outBestLap, double& outBestTotal, float& outBestLapMaxSpeed) {
    outBestLap = 0.0;
    outBestTotal = 0.0;
    outBestLapMaxSpeed = 0.0f;
    std::string key = MakeRecordKey(track, moto);
#ifdef __EMSCRIPTEN__
    char buf[128] = {};
    int len = EM_ASM_INT({
        var k = UTF8ToString($0);
        var raw = localStorage.getItem('motocykly2000_rec_' + k);
        if (!raw) return 0;
        var out = stringToUTF8Array(raw, HEAPU8, $1, $2 - 1);
        HEAPU8[$1 + out] = 0;
        return out;
    }, key.c_str(), buf, static_cast<int>(sizeof(buf)));
    if (len > 0) {
        std::istringstream iss(buf);
        char sep1 = 0, sep2 = 0;
        if (iss >> outBestLap >> sep1 >> outBestTotal && sep1 == ',') {
            double maxSpeed = 0.0;
            if (iss >> sep2 >> maxSpeed && sep2 == ',' && std::isfinite(maxSpeed) && maxSpeed > 0.0) {
                outBestLapMaxSpeed = static_cast<float>(maxSpeed);
            }
        }
    }
#else
    std::ifstream f("records.txt");
    if (!f.is_open()) return;
    std::string line;
    std::string prefix = key + "|";
    while (std::getline(f, line)) {
        if (line.rfind(prefix, 0) == 0) {
            std::istringstream iss(line.substr(prefix.size()));
            char sep1 = 0, sep2 = 0;
            if (iss >> outBestLap >> sep1 >> outBestTotal && sep1 == ',') {
                double maxSpeed = 0.0;
                if (iss >> sep2 >> maxSpeed && sep2 == ',' && std::isfinite(maxSpeed) && maxSpeed > 0.0) {
                    outBestLapMaxSpeed = static_cast<float>(maxSpeed);
                }
            }
            break;
        }
    }
#endif
}

void SaveRaceRecord(const TrackInfo* track, const MotoData& moto,
                    double bestLap, double bestTotal, float bestLapMaxSpeed) {
    std::string key = MakeRecordKey(track, moto);
#ifdef __EMSCRIPTEN__
    std::string val = std::to_string(bestLap) + "," + std::to_string(bestTotal) +
                      "," + std::to_string(bestLapMaxSpeed);
    EM_ASM({
        var k = UTF8ToString($0);
        var v = UTF8ToString($1);
        localStorage.setItem('motocykly2000_rec_' + k, v);
    }, key.c_str(), val.c_str());
#else
    std::vector<std::string> lines;
    std::string prefix = key + "|";
    bool updated = false;
    {
        std::ifstream f("records.txt");
        std::string line;
        while (std::getline(f, line)) {
            if (line.rfind(prefix, 0) == 0) {
                lines.push_back(prefix + std::to_string(bestLap) + "," + std::to_string(bestTotal) +
                                "," + std::to_string(bestLapMaxSpeed));
                updated = true;
            } else if (!line.empty()) {
                lines.push_back(line);
            }
        }
    }
    if (!updated) {
        lines.push_back(prefix + std::to_string(bestLap) + "," + std::to_string(bestTotal) +
                        "," + std::to_string(bestLapMaxSpeed));
    }
    std::ofstream out("records.txt", std::ios::trunc);
    for (const auto& l : lines) out << l << '\n';
#endif
}

bool EvalGhostAt(const std::vector<GhostSample>& ghost, float lapSec, GhostSample& out) {
    if (ghost.size() < 2) return false;
    if (lapSec <= ghost.front().time) {
        out = ghost.front();
        return true;
    }
    if (lapSec >= ghost.back().time) return false;
    auto it = std::lower_bound(ghost.begin(), ghost.end(), lapSec,
                               [](const GhostSample& s, float t) { return s.time < t; });
    if (it == ghost.begin() || it == ghost.end()) return false;
    const GhostSample& a = *(it - 1);
    const GhostSample& b = *it;
    float span = std::max(0.001f, b.time - a.time);
    float f = std::clamp((lapSec - a.time) / span, 0.0f, 1.0f);
    out.time = lapSec;
    out.posKm = a.posKm + (b.posKm - a.posKm) * f;
    out.pm = a.pm + (b.pm - a.pm) * f;
    out.poloha = (f < 0.5f) ? a.poloha : b.poloha;
    out.wheelie = (f < 0.5f) ? a.wheelie : b.wheelie;
    return true;
}

bool EvalGhostTimeAtPos(const std::vector<GhostSample>& ghost, float posKm, float& outTime) {
    if (ghost.size() < 2) return false;
    if (posKm < ghost.front().posKm || posKm > ghost.back().posKm) return false;
    for (size_t i = 1; i < ghost.size(); ++i) {
        if (ghost[i].posKm >= posKm) {
            float span = std::max(0.0001f, ghost[i].posKm - ghost[i - 1].posKm);
            float f = std::clamp((posKm - ghost[i - 1].posKm) / span, 0.0f, 1.0f);
            outTime = ghost[i - 1].time + (ghost[i].time - ghost[i - 1].time) * f;
            return true;
        }
    }
    return false;
}

struct CrossingState {
    float gateClose = 0.0f;     // 0 = závory nahoře, 1 = závory dole
    bool warning = false;       // Červená výstražná světla a cinkání
    bool trainActive = false;   // Vlak právě projíždí přes přejezd
    float trainProgress = 0.0f; // 0..1 průjezd zleva doprava
};

CrossingState EvalCrossingState(double nowSec) {
    CrossingState st{};
    double cycle = std::fmod(std::max(0.0, nowSec), 20.0);
    if (cycle >= 9.0 && cycle < 12.0) {
        st.gateClose = static_cast<float>((cycle - 9.0) / 3.0);
        st.warning = true;
    } else if (cycle >= 12.0 && cycle < 17.0) {
        st.gateClose = 1.0f;
        st.warning = true;
        st.trainActive = true;
        st.trainProgress = static_cast<float>((cycle - 12.0) / 5.0);
    } else if (cycle >= 17.0) {
        st.gateClose = 1.0f - static_cast<float>((cycle - 17.0) / 3.0);
    }
    return st;
}

void SpawnSmoke(RaceState& race, float ox, float oy, Color c, float baseRad,
                float lifeMax, float vxSpread, float vyMin, float vyMax) {
    if (race.smokeParticles.size() >= 110) return;
    SmokeParticle sp{};
    sp.x = ox + static_cast<float>(GetRandomValue(-14, 14));
    sp.y = oy + static_cast<float>(GetRandomValue(-8, 8));
    sp.vx = static_cast<float>(GetRandomValue(static_cast<int>(-vxSpread), static_cast<int>(vxSpread))) - race.currentCurve * 25.0f;
    sp.vy = -static_cast<float>(GetRandomValue(static_cast<int>(vyMin), static_cast<int>(vyMax)));
    sp.radius = baseRad + static_cast<float>(GetRandomValue(0, 6));
    sp.life = 0.0f;
    sp.maxLife = lifeMax;
    sp.col = c;
    race.smokeParticles.push_back(sp);
}

void UpdateEngineOverheat(RaceState& race, const MotoData& moto, float dt,
                          bool lmb, float maxNeutralRpm, EngineAudio& audio) {
    float engX = 640.0f + race.pm * 2.0f;
    float engY = 538.0f;

    // Držení plného plynu na neutrál v omezovači přehřeje motor a po 10 s jej zničí.
    // Při jízdě na kvalt v červeném poli (hlavně pomalu do kopce) se motor také mírně zahřívá,
    // ale náporové chlazení vzduchem při vyšší rychlosti jej rychle ochlazuje.
    bool neutralLimiter = (race.stupen == 0 && lmb && race.otacky >= maxNeutralRpm * 0.99f);
    bool redlineLoad = (race.stupen > 0 && lmb && moto.c_ot > 0 && race.otacky >= moto.c_ot * 0.96f);
    float airflowCooling = 0.9f + std::min(2.2f, race.rychlost / 75.0f);

    if (!race.engineDestroyed && neutralLimiter) {
        race.neutralMaxRpmTimer += dt;
    } else if (!race.engineDestroyed && redlineLoad) {
        float slopeHeat = (race.currentSlope > 0.0f) ? (race.currentSlope * 1.15f) : 0.0f;
        float heatRate = (0.48f + slopeHeat) - (race.rychlost / 180.0f) * 0.75f;
        if (heatRate > 0.0f) {
            race.neutralMaxRpmTimer += dt * heatRate;
        } else {
            race.neutralMaxRpmTimer = std::max(0.0f, race.neutralMaxRpmTimer + dt * heatRate);
        }
    } else if (!race.engineDestroyed) {
        race.neutralMaxRpmTimer = std::max(0.0f, race.neutralMaxRpmTimer - dt * airflowCooling);
    }

    if (!race.engineDestroyed && race.neutralMaxRpmTimer >= 10.0f) {
        race.engineDestroyed = true;
        race.wheelie = false;
        audio.TriggerBreakdown();
        for (int i = 0; i < 22; ++i) {
            Color puff = (i < 6) ? Color{251, 146, 60, 220} : Color{75, 85, 99, 210};
            SpawnSmoke(race, engX, engY, puff, 12.0f, 1.4f + (i % 5) * 0.25f, 85.0f, 65.0f, 165.0f);
        }
    }

    if (race.engineDestroyed) {
        race.smokeSpawnTimer += dt;
        if (race.smokeSpawnTimer >= 0.055f) {
            race.smokeSpawnTimer = 0.0f;
            Color soot = (GetRandomValue(0, 2) == 0) ? Color{55, 65, 81, 195} : Color{100, 116, 139, 185};
            SpawnSmoke(race, engX, engY, soot, 10.0f, 1.8f, 35.0f, 55.0f, 105.0f);
        }
    } else if (race.neutralMaxRpmTimer >= 4.0f) {
        race.smokeSpawnTimer += dt;
        if (race.smokeSpawnTimer >= 0.14f) {
            race.smokeSpawnTimer = 0.0f;
            SpawnSmoke(race, engX, engY, {203, 213, 225, 130}, 7.0f, 1.0f, 22.0f, 45.0f, 80.0f);
        }
    }

    for (size_t i = 0; i < race.smokeParticles.size();) {
        race.smokeParticles[i].x += race.smokeParticles[i].vx * dt;
        race.smokeParticles[i].y += race.smokeParticles[i].vy * dt;
        race.smokeParticles[i].radius += 16.0f * dt;
        race.smokeParticles[i].life += dt;
        if (race.smokeParticles[i].life >= race.smokeParticles[i].maxLife) {
            race.smokeParticles[i] = race.smokeParticles.back();
            race.smokeParticles.pop_back();
        } else {
            ++i;
        }
    }
}

// Průběh točivého momentu motoru podle kategorie (1 = Chopper, 2 = Silniční, 3 = Cross/Enduro).
float CalcEngineTorqueFactor(int typ_m, float rpmRatio) {
    float r = std::clamp(rpmRatio, 0.0f, 1.0f);
    if (typ_m == 1) {
        // Chopper: silný zátah od nízkých otáček, v horním pásmu výkon rychle vadne.
        if (r <= 0.25f) return 2.4f;
        if (r <= 0.50f) return 2.2f;
        if (r <  0.75f) return 1.6f;
        if (r <  0.875f) return 0.95f;
        return 0.40f;
    }
    if (typ_m == 2) {
        // Silniční: vlažnější spodek, výrazná výkonová špička ve vyšších otáčkách.
        if (r <= 0.25f) return 1.3f;
        if (r <= 0.50f) return 1.6f;
        if (r <  0.75f) return 2.3f;
        if (r <  0.875f) return 2.0f;
        return 0.95f;
    }
    // Cross / Enduro: vyrovnaný, pružný průběh se silným středním pásmem.
    if (r <= 0.25f) return 2.0f;
    if (r <= 0.50f) return 2.2f;
    if (r <  0.75f) return 1.9f;
    if (r <  0.875f) return 1.2f;
    return 0.50f;
}

// Kvadratický aerodynamický odpor vzduchu (F_aero ~ v^2) podle čelní plochy kategorie.
float CalcAeroDragKmh(int typ_m, float speedKmh, float dt60) {
    float aeroCoeff = (typ_m == 2) ? 0.0000042f : ((typ_m == 1) ? 0.0000085f : 0.0000105f);
    return aeroCoeff * speedKmh * speedKmh * dt60;
}

// Relativní hmotnost / setrvačnost motocyklu podle kategorie (1 = Chopper, 2 = Silniční, 3 = Cross).
float CalcCategoryInertia(int typ_m) {
    if (typ_m == 1) return 1.22f; // Těžší chopper: pomalejší akcelerace i delší doběh
    if (typ_m == 3) return 0.84f; // Lehčí crosska: rychlé reakce na plyn i brzdu
    return 1.00f;                 // Silniční: výchozí hodnota
}

// Účinek brzd podle povrchu (asfalt vs. tráva), náklonu a kategorie motocyklu.
float CalcBrakeDecelKmh(int typ_m, bool onGrass, float leanNorm, float baseDecel) {
    float surfMult = 1.0f;
    if (onGrass) {
        surfMult = (typ_m == 3) ? 0.80f : ((typ_m == 1) ? 0.60f : 0.50f);
    }
    float leanPenalty = 1.0f - 0.30f * std::clamp(leanNorm * leanNorm, 0.0f, 1.0f);
    return (baseDecel * surfMult * leanPenalty) / CalcCategoryInertia(typ_m);
}

void DrawRaceHud(const RaceState& race, const MotoData& moto, const TrackInfo* track,
                 Vector2 mouseHD, bool soundMuted) {
    int currentLap = 1;
    float lapProgress = 0.0f;
    if (track) {
        float totalLen = track->TotalLengthKm();
        if (totalLen > 0.0f) {
            currentLap = static_cast<int>(race.km / totalLen) + 1;
            lapProgress = std::fmod(race.km, totalLen) / totalLen;
        }
    }

    // Levý horní panel s časem kola, rekordem, Ghostem, maximální rychlostí, postupem tratí a sklonem vozovky.
    bool hasGhost = !race.bestLapGhost.empty();
    bool hasGlobalGhost = !race.globalBestLapGhost.empty() &&
                          race.globalBestGhostKey != race.activeRecordKey;
    float yShift = (hasGhost ? 24.0f : 0.0f) + (hasGlobalGhost ? 24.0f : 0.0f);
    float hudH = 166.0f + yShift;
    DrawRectangleRounded({24, 20, 365, hudH}, 0.16f, 8, {15, 18, 24, 195});
    double currentLapSec = race.raceFinished
        ? race.lastLapTime
        : std::max(0.0, GetTime() - race.lapStartTime);
    const char* lapTitle = race.timeAttackMode
        ? TextFormat("KOLO %d/%d: %s", std::min(currentLap, race.targetLaps), race.targetLaps, FormatLapTime(currentLapSec))
        : TextFormat("KOLO %d: %s", currentLap, FormatLapTime(currentLapSec));
    DrawUiText(lapTitle, 44, 30, 21, UI_TEXT_MAIN, true);
    double dispBest = race.bestLapTime;
    if (race.savedBestLap > 0.0 && (dispBest <= 0.0 || race.savedBestLap < dispBest)) dispBest = race.savedBestLap;
    DrawUiText(TextFormat("NEJ: %s  |  MAX: %d km/h",
                          FormatLapTime(dispBest), static_cast<int>(std::round(race.maxSpeedKmh))),
               44, 58, 17, (dispBest > 0.0) ? Color{74, 222, 128, 255} : UI_TEXT_MUTED, true);
    if (hasGhost) {
        double ghostLapSec = race.bestLapGhost.back().time;
        float posInLap = 0.0f;
        if (track && track->TotalLengthKm() > 0.0f) {
            posInLap = std::fmod(race.km, track->TotalLengthKm());
            if (posInLap < 0.0f) posInLap += track->TotalLengthKm();
        }
        float ghostTimeAtMe = 0.0f;
        if (!race.raceFinished && EvalGhostTimeAtPos(race.bestLapGhost, posInLap, ghostTimeAtMe)) {
            float delta = static_cast<float>(currentLapSec) - ghostTimeAtMe;
            Color dCol = (delta <= 0.0f) ? Color{74, 222, 128, 255} : Color{248, 113, 113, 255};
            DrawUiText(TextFormat("GHOST: %s  (%+.1f s)", FormatLapTime(ghostLapSec), delta),
                       44, 82, 17, dCol, true);
        } else {
            DrawUiText(TextFormat("GHOST: %s", FormatLapTime(ghostLapSec)),
                       44, 82, 17, Color{125, 211, 252, 255}, true);
        }
    }
    if (hasGlobalGhost) {
        float ghostTimeAtMe = 0.0f;
        float posInLap = 0.0f;
        if (track && track->TotalLengthKm() > 0.0f) {
            posInLap = std::fmod(race.km, track->TotalLengthKm());
            if (posInLap < 0.0f) posInLap += track->TotalLengthKm();
        }
        const float y = 82.0f + (hasGhost ? 24.0f : 0.0f);
        if (!race.raceFinished &&
            EvalGhostTimeAtPos(race.globalBestLapGhost, posInLap, ghostTimeAtMe)) {
            float delta = static_cast<float>(currentLapSec) - ghostTimeAtMe;
            DrawUiText(TextFormat("REKORD: %s (%s)  %+.1f s",
                                  race.globalBestGhostModel.c_str(),
                                  MotoCategoryLabel(race.globalBestGhostType), delta),
                       44, y, 15, Color{251, 191, 36, 255}, true);
        } else {
            DrawUiText(TextFormat("REKORD: %s (%s)",
                                  race.globalBestGhostModel.c_str(),
                                  MotoCategoryLabel(race.globalBestGhostType)),
                       44, y, 15, Color{251, 191, 36, 255}, true);
        }
    }
    DrawUiText(TextFormat("TRASA: %.2f km (%.0f%%)", race.km, lapProgress * 100.0f), 44, 84 + yShift, 19, UI_ACCENT_2);
    int slopePct = static_cast<int>(std::round(race.currentSlope * 10.0f));
    const char* slopeLabel = (slopePct > 1)
        ? TextFormat("SKLON: +%d%% (DO KOPCE)", slopePct)
        : (slopePct < -1 ? TextFormat("SKLON: %d%% (Z KOPCE)", slopePct) : "SKLON: 0% (ROVINA)");
    Color slopeCol = (slopePct > 1) ? Color{245, 158, 11, 255} : (slopePct < -1 ? UI_ACCENT_2 : UI_TEXT_MUTED);
    DrawUiText(slopeLabel, 44, 112 + yShift, 18, slopeCol);
    DrawRectangleRounded({44, 144 + yShift, 320, 12}, 0.5f, 4, UI_CARD_BG);
    DrawRectangleRounded({44, 144 + yShift, std::max(8.0f, 320.0f * lapProgress), 12}, 0.5f, 4, UI_ACCENT);

    // Horní stavové bannery (zničení motoru, přehřátí, ostrá zatáčka, wheelie).
    if (race.engineDestroyed) {
        DrawRectangleRounded({440, 20, 400, 48}, 0.3f, 8, {230, 57, 70, 240});
        DrawUiTextCentered("MOTOR ZNIČEN! (R = Restart)", {440, 20, 400, 48}, 24, WHITE, true);
    } else if (race.neutralMaxRpmTimer >= 3.0f) {
        DrawRectangleRounded({450, 20, 380, 46}, 0.3f, 8, {245, 158, 11, 235});
        DrawUiTextCentered(TextFormat("PŘEHŘÁTÍ MOTORU! %.1f / 10 s", race.neutralMaxRpmTimer),
                           {450, 20, 380, 46}, 21, UI_BG_DARK, true);
    } else {
        float warnCurve = race.currentCurve;
        int warnDistM = 0;
        if (track) {
            // Prohlédneme trasu až 220 m dopředu: najdeme nejostřejší zatáčku i vzdálenost jejího začátku.
            bool inTurnNow = (std::abs(race.currentCurve) > 0.25f);
            for (float d = 0.01f; d <= 0.22f; d += 0.01f) {
                float ahead = track->EvaluateCurvatureAt(race.km + d);
                if (!inTurnNow && warnDistM == 0 && std::abs(ahead) > 0.25f) {
                    warnDistM = static_cast<int>(std::round(d * 100.0f)) * 10;
                }
                if (std::abs(ahead) > std::abs(warnCurve)) warnCurve = ahead;
            }
        }
        if (std::abs(warnCurve) > 0.25f) {
            int maxKmh = RoundSpeedTo5(CalcMaxTurnSpeedKmh(warnCurve, moto.typ_m));
            bool tooFast = (race.rychlost > static_cast<float>(maxKmh) + 3.0f);
            bool nearLimit = (race.rychlost > static_cast<float>(maxKmh) * 0.88f);
            bool isSharp = std::abs(warnCurve) > 0.70f;

            Color bannerCol = tooFast ? Color{230, 57, 70, 238}
                            : (nearLimit ? Color{245, 158, 11, 228} : Color{56, 189, 248, 225});
            Color txtCol = tooFast ? WHITE : UI_BG_DARK;

            DrawRectangleRounded({390, 20, 500, 52}, 0.3f, 8, bannerCol);
            const char* dirTxt = (warnCurve < 0)
                ? (isSharp ? "<<< OSTRÁ LEVÁ" : "<<< ZATÁČKA VLEVO")
                : (isSharp ? "OSTRÁ PRAVÁ >>>" : "ZATÁČKA VPRAVO >>>");
            const char* fullTxt = (warnDistM > 0)
                ? TextFormat("%s za %d m  |  MAX %d km/h", dirTxt, warnDistM, maxKmh)
                : TextFormat("%s!  |  MAX %d km/h", dirTxt, maxKmh);
            DrawUiTextCentered(fullTxt, {390, 20, 500, 52}, 20, txtCol, true);
        } else {
            TrackFeature nearFeat = track ? track->EvaluateFeatureAt(race.km) : TrackFeature::NONE;
            int featDistM = 0;
            if (track && nearFeat == TrackFeature::NONE) {
                for (float d = 0.01f; d <= 0.18f; d += 0.01f) {
                    TrackFeature f = track->EvaluateFeatureAt(race.km + d);
                    if (f != TrackFeature::NONE) {
                        nearFeat = f;
                        featDistM = static_cast<int>(std::round(d * 100.0f)) * 10;
                        break;
                    }
                }
            }
            if (nearFeat == TrackFeature::CROSSING) {
                CrossingState cs = EvalCrossingState(GetTime());
                if (cs.trainActive) {
                    float idealJumpM = std::max(10.0f, race.rychlost * (0.50f / 3.6f));
                    bool inJumpWindow = (race.rychlost >= 45.0f && featDistM > 0 &&
                                         featDistM <= static_cast<int>(idealJumpM * 1.7f + 12.0f));
                    if (race.isJumping) {
                        DrawRectangleRounded({430, 20, 420, 50}, 0.3f, 8, {56, 189, 248, 235});
                        DrawUiTextCentered("V LETU PŘES PŘEJEZD!", {430, 20, 420, 50}, 22, UI_BG_DARK, true);
                    } else if (inJumpWindow) {
                        DrawRectangleRounded({360, 20, 560, 52}, 0.3f, 8, {34, 197, 94, 245});
                        DrawUiTextCentered(">>> TEĎ SKOČ!  [SPACE] <<<", {360, 20, 560, 52}, 25, UI_BG_DARK, true);
                    } else if (featDistM > 0 && race.rychlost >= 45.0f) {
                        int waitM = std::max(0, featDistM - static_cast<int>(idealJumpM));
                        DrawRectangleRounded({340, 20, 600, 50}, 0.3f, 8, {230, 57, 70, 240});
                        DrawUiTextCentered(TextFormat("VLAK!  SKOČ ZA %d m  (SPACE)", waitM),
                                           {340, 20, 600, 50}, 22, WHITE, true);
                    } else {
                        DrawRectangleRounded({360, 20, 560, 50}, 0.3f, 8, {230, 57, 70, 240});
                        DrawUiTextCentered("STŮJ! PROJÍŽDÍ VLAK!  (SPACE = SKOK)", {360, 20, 560, 50}, 21, WHITE, true);
                    }
                } else if (cs.warning) {
                    DrawRectangleRounded({390, 20, 500, 50}, 0.3f, 8, {230, 57, 70, 232});
                    const char* msg = (featDistM > 0)
                        ? TextFormat("ZÁVORY SE SPOUŠTÍ za %d m – BRZDI!", featDistM)
                        : "ZÁVORY SE SPOUŠTÍ – STŮJ!";
                    DrawUiTextCentered(msg, {390, 20, 500, 50}, 21, WHITE, true);
                } else {
                    DrawRectangleRounded({430, 20, 420, 46}, 0.3f, 8, {245, 158, 11, 228});
                    const char* msg = (featDistM > 0)
                        ? TextFormat("ŽELEZNIČNÍ PŘEJEZD za %d m", featDistM)
                        : "POZOR: ŽELEZNIČNÍ PŘEJEZD!";
                    DrawUiTextCentered(msg, {430, 20, 420, 46}, 21, UI_BG_DARK, true);
                }
            } else if (race.jumpBannerTimer > 0.0f) {
                DrawRectangleRounded({470, 20, 340, 46}, 0.3f, 8, {34, 197, 94, 235});
                DrawUiTextCentered("SKOK PŘES VLAK!", {470, 20, 340, 46}, 22, UI_BG_DARK, true);
            } else if (nearFeat == TrackFeature::TUNNEL) {
                DrawRectangleRounded({470, 20, 340, 46}, 0.3f, 8, {56, 189, 248, 220});
                const char* msg = (featDistM > 0)
                    ? TextFormat("TUNEL za %d m", featDistM)
                    : "PRŮJEZD TUNELEM";
                DrawUiTextCentered(msg, {470, 20, 340, 46}, 21, UI_BG_DARK, true);
            } else if (race.lapBannerTimer > 0.0f) {
                Color lapCol = race.lapBannerIsBest ? Color{34, 197, 94, 235} : Color{56, 189, 248, 225};
                const char* lapMsg = race.lapBannerIsBest
                    ? TextFormat("NOVÝ REKORD KOLA: %s", FormatLapTime(race.lastLapTime))
                    : TextFormat("KOLO %d DOKONČENO: %s", race.currentLap - 1, FormatLapTime(race.lastLapTime));
                DrawRectangleRounded({420, 20, 440, 48}, 0.3f, 8, lapCol);
                DrawUiTextCentered(lapMsg, {420, 20, 440, 48}, 21, UI_BG_DARK, true);
            } else if (race.wheelie) {
                DrawRectangleRounded({540, 20, 200, 44}, 0.3f, 8, UI_ACCENT);
                DrawUiTextCentered("WHEELIE!", {540, 20, 200, 44}, 24, WHITE, true);
            }
        }
    }

    // Indikátor polohy řízení nad spodním panelem (myš nebo klávesnice A/D, ←/→).
    DrawRectangleRounded({560, 684, 160, 16}, 0.5f, 6, {15, 18, 24, 180});
    float steerNorm = race.useKeySteer
        ? ((race.keySteer + 1.0f) * 0.5f)
        : (mouseHD.x / static_cast<float>(VIRT_W));
    float steerPos = 568.0f + std::clamp(steerNorm, 0.0f, 1.0f) * 144.0f;
    DrawCircle(static_cast<int>(steerPos), 692, 8, UI_ACCENT);

    // Spodní přístrojová deska (otáčkoměr, rychloměr, zařazený stupeň, nápověda).
    DrawRectangle(0, 720, VIRT_W, 240, {16, 19, 26, 255});
    DrawLineEx({0, 720}, {VIRT_W, 720}, 2.0f, {51, 65, 85, 255});

    DrawModernTachometer(190, 840, 96.0f, race.otacky, static_cast<float>(moto.c_ot), static_cast<float>(moto.max_ot));

    DrawRectangleRounded({350, 748, 440, 184}, 0.12f, 8, UI_CARD_BG);
    DrawUiText(TextFormat("%3d", static_cast<int>(race.rychlost)), 384, 770, 88, UI_TEXT_MAIN, true);
    DrawUiText("km/h", 556, 824, 28, UI_TEXT_MUTED);
    DrawUiText(TextFormat("%5d RPM", static_cast<int>(race.otacky)), 388, 880, 28, UI_ACCENT_2, true);

    Color gearBg = (race.stupen == 0) ? Color{34, 197, 94, 255} : UI_ACCENT;
    DrawRectangleRounded({670, 772, 92, 132}, 0.2f, 8, gearBg);
    const char* gearStr = (race.stupen == 0) ? "N" : TextFormat("%d", race.stupen);
    DrawUiTextCentered(gearStr, {670, 762, 92, 114}, 64, WHITE, true);
    DrawUiTextCentered(race.autoShift ? "AUTO (A)" : "MAN (A)", {670, 874, 92, 24}, 14, {248, 250, 252, 235}, true);

    DrawRectangleRounded({820, 748, 432, 184}, 0.12f, 8, UI_CARD_BG);
    DrawUiText(TextFormat("%s %s", moto.znacka.c_str(), moto.model.c_str()), 844, 764, 26, UI_TEXT_MAIN, true);
    DrawUiText(MotoCategoryLabel(moto.typ_m), 844, 794, 16, UI_ACCENT_2, true);
    if (race.engineDestroyed) {
        DrawUiText("Stav: MOTOR ZNIČEN", 844, 822, 22, UI_ACCENT, true);
        DrawUiText("R: Restart | ESC: Zpět do menu", 844, 852, 22, UI_TEXT_MUTED);
    } else {
        DrawUiText("Plyn/Brzda: LMB/RMB nebo Šipky nah./dolů", 844, 822, 17, UI_TEXT_MUTED);
        DrawUiText("Šipky vlevo/vpravo: Náklon | W/S: Řazení", 844, 850, 17, UI_TEXT_MUTED);
    }
    DrawUiText(soundMuted ? "Zvuk: VYP (M)" : "Zvuk: ZAP (M)", 844, 888, 19,
               soundMuted ? UI_ACCENT : Color{74, 222, 128, 255}, true);
    DrawUiText(race.autoShift ? "Řazení: AUTO (A)" : "Řazení: MAN (A)", 1044, 888, 19,
               race.autoShift ? UI_ACCENT_2 : UI_TEXT_MUTED, true);
}

float WrapX(float x, float period, float minX) {
    float r = std::fmod(x - minX, period);
    if (r < 0.0f) r += period;
    return minX + r;
}

void DrawHorizonBackdrop(const RaceState& race, float horizonY) {
    int horI = static_cast<int>(horizonY);

    // Obloha s jemným teplým oparem u horizontu.
    DrawRectangleGradientV(0, 0, VIRT_W, horI, {22, 52, 112, 255}, {148, 200, 238, 255});
    int hazeH = std::min(72, horI);
    DrawRectangleGradientV(0, horI - hazeH, VIRT_W, hazeH, {255, 220, 175, 0}, {255, 228, 190, 75});

    // Slunce se září (nejpomalejší paralaxa).
    float sunX = WrapX(1020.0f + race.horizonPan * 0.45f, static_cast<float>(VIRT_W + 240), -120.0f);
    float sunY = std::max(56.0f, horizonY - 210.0f);
#if RAYLIB_VERSION_MAJOR >= 6
    DrawCircleGradient({sunX, sunY}, 105.0f, {255, 248, 205, 220}, {255, 210, 110, 0});
#else
    DrawCircleGradient(static_cast<int>(sunX), static_cast<int>(sunY), 105.0f,
                       {255, 248, 205, 220}, {255, 210, 110, 0});
#endif
    DrawCircleV({sunX, sunY}, 28.0f, {255, 252, 230, 245});

    // Mraky na obloze (pomalý pohyb větrem + lehká paralaxa).
    float cloudDrift = static_cast<float>(GetTime()) * 5.0f + race.horizonPan * 0.35f;
    struct CloudDef { float baseX, yOff, w, h; };
    constexpr CloudDef kClouds[] = {
        {140.0f,  155.0f, 150.0f, 34.0f},
        {470.0f,  195.0f, 190.0f, 40.0f},
        {830.0f,  135.0f, 130.0f, 30.0f},
        {1180.0f, 175.0f, 175.0f, 36.0f}
    };
    for (const auto& c : kClouds) {
        float cx = WrapX(c.baseX + cloudDrift, 1680.0f, -200.0f);
        float cy = std::max(34.0f, horizonY - c.yOff);
        Color cloudCol = {248, 251, 255, 165};
        DrawEllipse(static_cast<int>(cx), static_cast<int>(cy), c.w * 0.5f, c.h * 0.5f, cloudCol);
        DrawEllipse(static_cast<int>(cx - c.w * 0.24f), static_cast<int>(cy + 4.0f), c.w * 0.32f, c.h * 0.38f, cloudCol);
        DrawEllipse(static_cast<int>(cx + c.w * 0.26f), static_cast<int>(cy + 5.0f), c.w * 0.30f, c.h * 0.36f, cloudCol);
    }

    // 1. vrstva: Vzdálené modrošedé horské štíty se sněhovými čepičkami.
    constexpr float kFarPeriod = 1920.0f;
    struct PeakDef { float x, halfW, h; bool snow; };
    constexpr PeakDef kFarPeaks[] = {
        {120.0f,  230.0f, 145.0f, true},
        {420.0f,  210.0f, 110.0f, false},
        {730.0f,  260.0f, 165.0f, true},
        {1080.0f, 220.0f, 120.0f, false},
        {1420.0f, 250.0f, 155.0f, true},
        {1740.0f, 210.0f, 105.0f, false}
    };
    for (const auto& p : kFarPeaks) {
        float px = WrapX(p.x + race.horizonPan * 0.65f, kFarPeriod, -320.0f);
        DrawTriangle({px - p.halfW, horizonY}, {px + p.halfW, horizonY},
                     {px, horizonY - p.h}, {58, 82, 116, 255});
        if (p.snow) {
            float sh = p.h * 0.32f;
            float sw = p.halfW * 0.32f;
            DrawTriangle({px - sw, horizonY - p.h + sh}, {px + sw, horizonY - p.h + sh},
                         {px, horizonY - p.h}, {226, 236, 248, 220});
        }
    }

    // 2. vrstva: Střední zelenomodré kopce.
    constexpr float kMidPeriod = 1800.0f;
    struct HillDef { float x, halfW, h; };
    constexpr HillDef kMidHills[] = {
        {90.0f,   240.0f, 76.0f},
        {410.0f,  260.0f, 92.0f},
        {760.0f,  230.0f, 64.0f},
        {1090.0f, 270.0f, 88.0f},
        {1450.0f, 250.0f, 70.0f}
    };
    for (const auto& h : kMidHills) {
        float hx = WrapX(h.x + race.horizonPan * 1.0f, kMidPeriod, -300.0f);
        DrawTriangle({hx - h.halfW, horizonY}, {hx + h.halfW, horizonY},
                     {hx, horizonY - h.h}, {35, 84, 68, 255});
    }

    // 3. vrstva: Blízké siluety jehličnatých lesíků u horizontu.
    constexpr float kTreePeriod = 1600.0f;
    for (int i = 0; i < 16; ++i) {
        float tx = WrapX(i * 100.0f + race.horizonPan * 1.4f, kTreePeriod, -160.0f);
        float treeH = 26.0f + static_cast<float>((i * 13) % 22);
        float treeW = 14.0f + static_cast<float>((i * 7) % 10);
        Color treeCol = (i % 2 == 0) ? Color{22, 62, 38, 255} : Color{28, 76, 44, 255};
        DrawTriangle({tx - treeW, horizonY}, {tx + treeW, horizonY},
                     {tx, horizonY - treeH}, treeCol);
    }
}

} // namespace

TrackRecordSummary GetTrackRecordSummary(const TrackInfo* track, const MotoData& moto) {
    TrackRecordSummary sum{};
    if (!track) return sum;

    std::string tName = track->name;
    std::string mName = moto.fileStem.empty() ? moto.model : moto.fileStem;
    for (char& c : tName) if (c == '|' || c == '\n' || c == '\r') c = '_';
    for (char& c : mName) if (c == '|' || c == '\n' || c == '\r') c = '_';
    std::string prefix = tName + "|";

    auto consider = [&](const std::string& modelKey, double bestLap) {
        if (bestLap <= 0.0) return;
        if (modelKey == mName && (sum.modelBestLap <= 0.0 || bestLap < sum.modelBestLap)) {
            sum.modelBestLap = bestLap;
        }
        if (sum.trackBestLap <= 0.0 || bestLap < sum.trackBestLap) {
            sum.trackBestLap = bestLap;
            sum.trackBestModel = modelKey;
        }
    };

#ifdef __EMSCRIPTEN__
    char buf[4096] = {};
    int len = EM_ASM_INT({
        var pref = 'motocykly2000_rec_' + UTF8ToString($0);
        var parts = [];
        for (var i = 0; i < localStorage.length; ++i) {
            var k = localStorage.key(i);
            if (k && k.indexOf(pref) === 0) {
                var model = k.substring(pref.length);
                var val = localStorage.getItem(k) || "";
                parts.push(model + '=' + val);
            }
        }
        var joined = parts.join('\n');
        var out = stringToUTF8Array(joined, HEAPU8, $1, $2 - 1);
        HEAPU8[$1 + out] = 0;
        return out;
    }, prefix.c_str(), buf, static_cast<int>(sizeof(buf)));
    if (len > 0) {
        std::istringstream iss(buf);
        std::string line;
        while (std::getline(iss, line)) {
            size_t eq = line.find('=');
            if (eq == std::string::npos) continue;
            std::string modelKey = line.substr(0, eq);
            std::istringstream viss(line.substr(eq + 1));
            double lap = 0.0, tot = 0.0;
            char sep = 0;
            viss >> lap >> sep >> tot;
            consider(modelKey, lap);
        }
    }
#else
    std::ifstream f("records.txt");
    if (f.is_open()) {
        std::string line;
        while (std::getline(f, line)) {
            if (line.rfind(prefix, 0) != 0) continue;
            size_t bar = line.find('|', prefix.size());
            if (bar == std::string::npos) continue;
            std::string modelKey = line.substr(prefix.size(), bar - prefix.size());
            std::istringstream viss(line.substr(bar + 1));
            double lap = 0.0, tot = 0.0;
            char sep = 0;
            viss >> lap >> sep >> tot;
            consider(modelKey, lap);
        }
    }
#endif
    return sum;
}

std::vector<TrackLapRecord> GetTrackLapRecords(const TrackInfo* track) {
    std::vector<TrackLapRecord> records;
    if (!track) return records;

    std::unordered_map<std::string, TrackLapRecord> bestByModel;
    const std::string trackName = MakeTrackKey(track);
    auto consider = [&](const std::string& model, double lap, float maxSpeed) {
        if (model.empty() || !std::isfinite(lap) || lap <= 0.0) return;
        if (!std::isfinite(maxSpeed) || maxSpeed <= 0.0f) maxSpeed = 0.0f;
        auto it = bestByModel.find(model);
        if (it == bestByModel.end() || lap < it->second.bestLap) {
            bestByModel[model] = {model, lap, maxSpeed};
        }
    };

#ifdef __EMSCRIPTEN__
    const std::string prefix = "motocykly2000_rec_" + trackName + "|";
    int len = EM_ASM_INT({
        try {
            var prefix = UTF8ToString($0);
            var entries = [];
            for (var i = 0; i < localStorage.length; ++i) {
                var key = localStorage.key(i);
                if (key && key.indexOf(prefix) === 0) {
                    entries.push(key.substring(prefix.length) + '\t' + (localStorage.getItem(key) || ""));
                }
            }
            return lengthBytesUTF8(entries.join('\n'));
        } catch (err) {
            console.error("Could not read motorcycle records:", err);
            return -1;
        }
    }, prefix.c_str());
    if (len < 0) {
        TraceLog(LOG_WARNING, "Could not read motorcycle records from localStorage.");
        return records;
    }
    std::string data(static_cast<size_t>(len) + 1, '\0');
    int copied = EM_ASM_INT({
        try {
            var prefix = UTF8ToString($0);
            var entries = [];
            for (var i = 0; i < localStorage.length; ++i) {
                var key = localStorage.key(i);
                if (key && key.indexOf(prefix) === 0) {
                    entries.push(key.substring(prefix.length) + '\t' + (localStorage.getItem(key) || ""));
                }
            }
            var joined = entries.join('\n');
            var out = stringToUTF8Array(joined, HEAPU8, $1, $2);
            HEAPU8[$1 + out] = 0;
            return out;
        } catch (err) {
            console.error("Could not read motorcycle records:", err);
            return -1;
        }
    }, prefix.c_str(), data.data(), static_cast<int>(data.size()));
    if (copied < 0) {
        TraceLog(LOG_WARNING, "Could not read motorcycle records from localStorage.");
        return records;
    }
    data.resize(static_cast<size_t>(copied));
    std::istringstream input(data);
    std::string line;
    while (std::getline(input, line)) {
        size_t tab = line.find('\t');
        if (tab == std::string::npos) continue;
        std::istringstream value(line.substr(tab + 1));
        double lap = 0.0, total = 0.0;
        double maxSpeed = 0.0;
        char sep1 = 0, sep2 = 0;
        if (value >> lap >> sep1 >> total && sep1 == ',') {
            if (value >> sep2 >> maxSpeed && sep2 != ',') continue;
            consider(line.substr(0, tab), lap, static_cast<float>(maxSpeed));
        }
    }
#else
    std::ifstream input("records.txt");
    if (input.is_open()) {
        const std::string prefix = trackName + "|";
        std::string line;
        while (std::getline(input, line)) {
            if (line.rfind(prefix, 0) != 0) continue;
            size_t separator = line.find('|', prefix.size());
            if (separator == std::string::npos) continue;
            std::istringstream value(line.substr(separator + 1));
            double lap = 0.0, total = 0.0;
            double maxSpeed = 0.0;
            char sep1 = 0, sep2 = 0;
            if (value >> lap >> sep1 >> total && sep1 == ',') {
                if (value >> sep2 >> maxSpeed && sep2 != ',') continue;
                consider(line.substr(prefix.size(), separator - prefix.size()),
                         lap, static_cast<float>(maxSpeed));
            }
        }
    }
#endif

    records.reserve(bestByModel.size());
    for (const auto& entry : bestByModel) records.push_back(entry.second);
    std::sort(records.begin(), records.end(), [](const TrackLapRecord& a, const TrackLapRecord& b) {
        if (a.bestLap != b.bestLap) return a.bestLap < b.bestLap;
        return a.model < b.model;
    });
    return records;
}

void InitRace(RaceState& race, const MotoData& moto, EngineAudio& audio,
              const TrackInfo* track, bool timeAttack) {
    LoadVgaPalette("barvy.pal");
    race.sprites.Unload();
    race.sprites.Load(moto.typ_m);

    race.rychlost = 0.0f;
    race.otacky   = 0.0f;
    race.stupen   = 0;
    race.bstupen  = 0;
    race.wheelie  = false;
    race.launchSlip = false;
    race.pm       = 0.0f;
    race.km       = 0.0f;
    race.roadScroll = 0.0f;
    race.currentCurve = 0.0f;
    race.currentSlope = 0.0f;
    race.horizonPan   = 0.0f;
    race.speedNeutral = 0.0f;
    race.neutralMaxRpmTimer = 0.0f;
    race.smokeSpawnTimer    = 0.0f;
    race.launchSmokeTimer   = 0.0f;
    race.dirtSpawnTimer     = 0.0f;
    race.brakeSmokeTimer    = 0.0f;
    race.overRevTimer       = 0.0f;
    race.engineDestroyed    = false;
    race.onCrossing         = false;
    race.trainHitCooldown   = 0.0f;
    race.isJumping          = false;
    race.jumpHeight         = 0.0f;
    race.jumpVel            = 0.0f;
    race.jumpedOverTrain    = false;
    race.jumpBannerTimer    = 0.0f;
    race.paused             = false;
    race.autoShiftCooldown  = 0.0f;
    race.useKeySteer        = false;
    race.keySteer           = 0.0f;
    race.lastMouseX         = -1.0f;
    race.cameraRoll         = 0.0f;
    race.smokeParticles.clear();
    audio.ResetBreakdown();
    race.raceStartTime  = GetTime();
    race.currentLap     = 1;
    race.lapStartTime   = race.raceStartTime;
    race.lastLapTime    = 0.0;
    race.bestLapTime    = 0.0;
    race.maxSpeedKmh    = 0.0f;
    race.currentLapMaxSpeedKmh = 0.0f;
    race.lapBannerTimer = 0.0f;
    race.lapBannerIsBest = false;
    race.timeAttackMode = timeAttack;
    race.targetLaps     = 3;
    race.raceFinished   = false;
    race.totalFinishTime = 0.0;
    race.newTotalRecord = false;
    race.currentLapGhost.clear();
    race.ghostSampleTimer = 0.0f;
    race.activeRecordKey = MakeRecordKey(track, moto);
    race.globalBestGhostSprites.Unload();
    TrackRecordSummary trackRecords = GetTrackRecordSummary(track, moto);
    if (trackRecords.trackBestLap > 0.0 && !trackRecords.trackBestModel.empty()) {
        LoadTrackBestGhost(track, trackRecords.trackBestModel, race.globalBestGhostKey,
                           race.globalBestGhostType, race.globalBestLapGhost);
    } else {
        race.globalBestGhostKey.clear();
        race.globalBestGhostType = 0;
        race.globalBestLapGhost.clear();
    }
    race.globalBestGhostModel.clear();
    if (!race.globalBestGhostKey.empty()) {
        size_t modelStart = race.globalBestGhostKey.find('|');
        race.globalBestGhostModel = (modelStart == std::string::npos)
            ? race.globalBestGhostKey : race.globalBestGhostKey.substr(modelStart + 1);
        race.globalBestGhostSprites.Load(race.globalBestGhostType);
    }
    auto ghostIt = race.ghostByKey.find(race.activeRecordKey);
    if (ghostIt != race.ghostByKey.end()) {
        race.bestLapGhost = ghostIt->second;
    } else {
        race.bestLapGhost.clear();
    }
    if (race.bestLapGhost.empty()) {
        std::string savedModelGhostKey;
        int savedModelGhostType = 0;
        std::vector<GhostSample> savedModelGhost;
        std::string modelKey = moto.fileStem.empty() ? moto.model : moto.fileStem;
        LoadTrackBestGhost(track, modelKey, savedModelGhostKey, savedModelGhostType,
                           savedModelGhost);
        if (savedModelGhostKey == race.activeRecordKey) {
            race.bestLapGhost = std::move(savedModelGhost);
            race.ghostByKey[race.activeRecordKey] = race.bestLapGhost;
        }
    }
    if (race.globalBestGhostKey == race.activeRecordKey && race.bestLapGhost.empty()) {
        race.bestLapGhost = race.globalBestLapGhost;
        race.ghostByKey[race.activeRecordKey] = race.bestLapGhost;
    }
    LoadRaceRecord(track, moto, race.savedBestLap, race.savedBestTotal,
                   race.savedBestLapMaxSpeedKmh);
    if (race.savedBestLap > 0.0) {
        race.bestLapTime = race.savedBestLap;
    }
}

bool UpdateRace(RaceState& race, const MotoData& moto, const TrackInfo* track,
                Vector2 mouseHD, float dt, bool soundMuted, EngineAudio& audio) {
    if (IsKeyPressed(KEY_ESCAPE)) {
        audio.ResetBreakdown();
        audio.Update(0.0f, false, false);
        race.sprites.Unload();
        race.globalBestGhostSprites.Unload();
        return true;
    }

    if (IsKeyPressed(KEY_A)) {
        race.autoShift = !race.autoShift;
        race.autoShiftCooldown = 0.25f;
        audio.Beep(race.autoShift ? 880.0f : 520.0f, 0.06f);
    }

    if (IsKeyPressed(KEY_P)) {
        race.paused = !race.paused;
        if (race.paused) audio.Update(0.0f, false, false);
    }

    if (race.raceFinished) {
        if (IsKeyPressed(KEY_R)) {
            InitRace(race, moto, audio, track, race.timeAttackMode);
            return false;
        }
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
            race.raceFinished = false;
            race.timeAttackMode = false;
            race.lapStartTime = GetTime();
            return false;
        }
        audio.Update(0.0f, false, false);
        return false;
    }

    if (race.paused) {
        if (IsKeyPressed(KEY_R)) {
            InitRace(race, moto, audio, track, race.timeAttackMode);
            return false;
        }
        // Pozastavíme i běh časomíry kola.
        race.raceStartTime += dt;
        race.lapStartTime  += dt;
        audio.Update(0.0f, false, false);
        return false;
    }

    if (race.engineDestroyed && IsKeyPressed(KEY_R)) {
        InitRace(race, moto, audio, track, race.timeAttackMode);
        return false;
    }

    // Řízení klávesnicí (šipky vlevo/vpravo) s plynulým návratem do středu;
    // výraznější pohyb myši automaticky přepne zpět na řízení myší.
    if (race.lastMouseX >= 0.0f && std::abs(mouseHD.x - race.lastMouseX) > 2.5f) {
        race.useKeySteer = false;
        race.keySteer = 0.0f;
    }
    race.lastMouseX = mouseHD.x;

    bool steerLeft  = IsKeyDown(KEY_LEFT);
    bool steerRight = IsKeyDown(KEY_RIGHT);
    if (steerLeft && !steerRight) {
        race.useKeySteer = true;
        race.keySteer = std::max(-1.0f, race.keySteer - 2.8f * dt);
    } else if (steerRight && !steerLeft) {
        race.useKeySteer = true;
        race.keySteer = std::min(1.0f, race.keySteer + 2.8f * dt);
    } else if (race.useKeySteer) {
        if (race.keySteer > 0.0f) race.keySteer = std::max(0.0f, race.keySteer - 3.2f * dt);
        else if (race.keySteer < 0.0f) race.keySteer = std::min(0.0f, race.keySteer + 3.2f * dt);
    }

    // Fyzika byla původně laděna pro 60 FPS; dt60 normalizuje přírůstky na libovolnou obnovovací frekvenci.
    float dt60 = dt * 60.0f;
    float mx = race.useKeySteer ? (320.0f + race.keySteer * 280.0f) : (mouseHD.x * 0.5f);

    bool lmb = IsMouseButtonDown(MOUSE_LEFT_BUTTON) || IsKeyDown(KEY_UP);
    bool rmb = IsMouseButtonDown(MOUSE_RIGHT_BUTTON) || IsKeyDown(KEY_DOWN);
    bool lmbPressed = IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
    bool rmbPressed = IsMouseButtonPressed(MOUSE_RIGHT_BUTTON);

    float plus_ot = (moto.c_ot / 70.0f) * 0.45f * dt60;

    bool shiftUp   = (IsMouseButtonDown(MOUSE_LEFT_BUTTON) && rmbPressed) || IsKeyPressed(KEY_W);
    bool shiftDown = (IsMouseButtonDown(MOUSE_RIGHT_BUTTON) && lmbPressed) || IsKeyPressed(KEY_S);
    if (shiftUp || shiftDown) {
        race.autoShiftCooldown = 0.35f;
    }

    bool gasOn = !race.engineDestroyed && lmb && (!rmb || race.wheelie);
    race.autoShiftCooldown = std::max(0.0f, race.autoShiftCooldown - dt);

    // Automatické řazení podle kategorie motoru (ruční zásah W/S zůstává kdykoliv dostupný).
    if (race.autoShift && !race.engineDestroyed && !shiftUp && !shiftDown && race.autoShiftCooldown <= 0.0f) {
        if (race.stupen == 0) {
            if (gasOn && !race.wheelie) {
                shiftUp = true;
                race.autoShiftCooldown = 0.35f;
            }
        } else if (!race.wheelie && !race.launchSlip && moto.c_ot > 0) {
            float upRatio = (moto.typ_m == 1) ? 0.78f : ((moto.typ_m == 3) ? 0.86f : 0.93f);
            float downRatio = (moto.typ_m == 1) ? 0.36f : 0.42f;
            float rpmRatio = race.otacky / static_cast<float>(moto.c_ot);

            if (gasOn && race.stupen < moto.poc_p && rpmRatio >= upRatio) {
                shiftUp = true;
                race.autoShiftCooldown = 0.35f;
            } else if (race.stupen == 1 && !gasOn && race.rychlost < 1.5f) {
                shiftDown = true;
                race.autoShiftCooldown = 0.35f;
            } else if (race.stupen > 1 && rpmRatio <= downRatio && moto.konst[race.stupen - 1] > 0.0f) {
                float predictedRpm = race.rychlost / moto.konst[race.stupen - 1];
                if (predictedRpm < moto.c_ot * 0.90f) {
                    shiftDown = true;
                    race.autoShiftCooldown = 0.35f;
                }
            }
        }
    }

    // Klasický start na zadní kolo: z neutrálu nad 65 % c_ot zařadit 1. stupeň (spustí prokluz spojky).
    if (!race.engineDestroyed && race.stupen == 0 && shiftUp && race.otacky > moto.c_ot * 0.65f) {
        race.wheelie = true;
        race.launchSlip = true;
        race.otacky = std::min(race.otacky, moto.c_ot * 0.72f);
    }

    if (shiftUp) race.stupen++;
    if (shiftDown) race.stupen--;
    race.stupen = std::clamp(race.stupen, 0, moto.poc_p);
    if (race.stupen != race.bstupen && !race.engineDestroyed) {
        audio.TriggerShiftClunk();
    }

    // Aktuální zakřivení a sklon přímo pod motorkou (plynulost zajišťují samotné úseky tratě).
    race.currentCurve = track ? track->EvaluateCurvatureAt(race.km) : 0.0f;
    race.currentSlope = track ? track->EvaluateSlopeAt(race.km) : 0.0f;
    float catInertia = CalcCategoryInertia(moto.typ_m);
    bool onGrassNow = (std::abs(race.pm) > 160.0f);
    float leanNorm = std::clamp(std::abs(mx - 320.0f) / 280.0f, 0.0f, 1.0f);
    if (gasOn) {
        if (race.stupen == 0) {
            race.otacky += 2.0f * plus_ot;
        } else {
            float rpmRatio = (moto.c_ot > 0) ? (race.otacky / static_cast<float>(moto.c_ot)) : 0.0f;
            race.otacky += plus_ot * CalcEngineTorqueFactor(moto.typ_m, rpmRatio) / ((race.stupen + 1) * catInertia);
        }
    } else if (race.engineDestroyed) {
        race.otacky -= std::max(250.0f, static_cast<float>(moto.max_ot) * 1.8f) * dt;
    } else if (race.stupen > 0) {
        // Brzdění motorem bez plynu: silnější na nižší stupně; z kopce motor stále lehce brzdí.
        float engineBrake = (plus_ot * 0.55f / (race.stupen + 1)) / catInertia;
        float slopeEffect = (race.currentSlope * 0.42f * plus_ot) / catInertia;
        float decel = (race.currentSlope < 0.0f)
            ? std::max(engineBrake * 0.35f, engineBrake + slopeEffect)
            : (engineBrake + slopeEffect);
        race.otacky -= decel;
    } else {
        race.otacky -= 6.0f * 0.45f * dt60;
    }

    // Vliv sklonu vozovky pod plynem: do kopce motor ztrácí tah, z kopce pomáhá zrychlovat.
    if (gasOn && race.stupen > 0 && race.rychlost > 1.0f) {
        race.otacky -= (race.currentSlope * 0.42f * plus_ot) / catInertia;
    }

    if (rmb && !lmb && race.stupen != 0) {
        float brakeDecel = CalcBrakeDecelKmh(moto.typ_m, onGrassNow, leanNorm, 1.5f);
        race.rychlost = std::max(0.0f, race.rychlost - brakeDecel * dt60);
        if (moto.konst[race.stupen] > 0.0f) race.otacky = race.rychlost / moto.konst[race.stupen];
    }

    // Při vyřazení na neutrál z libovolného stupně si motocykl zachová aktuální setrvačnou rychlost.
    if (race.bstupen > 0 && race.stupen == 0) {
        race.speedNeutral = race.rychlost;
    }

    // Při přeřazení přepočítáme otáčky z aktuální rychlosti a nové převodové konstanty.
    if (race.bstupen != race.stupen && race.stupen > 0 && moto.konst[race.stupen] > 0.0f) {
        if (!(race.bstupen == 0 && race.stupen == 1 && race.wheelie)) {
            float newRpm = race.rychlost / moto.konst[race.stupen];
            if (race.stupen < race.bstupen && newRpm > moto.c_ot * 1.03f && !race.engineDestroyed) {
                // Podřazení do přetočení (over-rev): krátký prokluz zadního kola, písknutí a zahřátí motoru.
                race.overRevTimer = 0.35f;
                race.neutralMaxRpmTimer = std::min(9.5f, race.neutralMaxRpmTimer + 0.75f);
                audio.TriggerOverRevSkid(0.32f);
                constexpr float kBikeT = (644.0f - 352.0f) / (720.0f - 352.0f);
                float wheelX = 640.0f + race.pm * (1.0f - 0.65f * kBikeT) * 2.0f;
                for (int i = 0; i < 5; ++i) {
                    SpawnSmoke(race, wheelX, 640.0f, {226, 232, 240, 175}, 8.0f, 0.75f, 45.0f, 20.0f, 55.0f);
                }
            }
            race.otacky = newRpm;
        }
    }

    float maxNeutralRpm = static_cast<float>(std::max(moto.max_ot, moto.c_ot));

    if (race.stupen == 0) {
        if (race.engineDestroyed) {
            race.otacky = std::max(0.0f, race.otacky);
            if (rmb) race.speedNeutral -= 2.5f * dt60;
            race.speedNeutral = std::max(0.0f, race.speedNeutral - 0.6f * dt60);
            race.rychlost = race.speedNeutral;
        } else {
            float idleRpm = moto.c_ot / 11.1f;
            if (race.otacky <= idleRpm) race.otacky = idleRpm;
            else if (!lmb) race.otacky -= 2.0f * plus_ot;
            race.otacky = std::clamp(race.otacky, idleRpm, maxNeutralRpm);

            if (rmb) {
                float brakeDecel = CalcBrakeDecelKmh(moto.typ_m, onGrassNow, leanNorm, 2.5f);
                race.speedNeutral -= brakeDecel * dt60;
            }
            race.speedNeutral -= (race.currentSlope * 0.45f * dt60) / catInertia;
            race.speedNeutral -= CalcAeroDragKmh(moto.typ_m, race.speedNeutral, dt60) / catInertia;
            race.speedNeutral = std::max(0.0f, race.speedNeutral - (0.15f / catInertia) * dt60);
            race.rychlost = race.speedNeutral;
        }
    } else {
        if (race.engineDestroyed) {
            race.launchSlip = false;
            race.rychlost = std::max(0.0f, race.rychlost - (rmb ? 2.0f : 0.45f) * dt60);
            race.otacky = (moto.konst[race.stupen] > 0.0f) ? (race.rychlost / moto.konst[race.stupen]) : 0.0f;
        } else if (race.launchSlip) {
            if (race.stupen != 1 || !gasOn || moto.konst[1] <= 0.0f) {
                race.launchSlip = false;
                race.otacky = std::clamp(race.otacky, 0.0f, static_cast<float>(moto.c_ot));
                if (moto.konst[race.stupen] > 0.0f) race.otacky = race.rychlost / moto.konst[race.stupen];
            } else {
                // Záběr spojky při ostrém startu: otáčky drží pod zátěží a rychlost plynule dohání převod 1. stupně.
                race.otacky = std::clamp(race.otacky - 0.85f * plus_ot, moto.c_ot * 0.30f, static_cast<float>(moto.c_ot));
                float targetSpeed = race.otacky * moto.konst[1];
                float launchAccel = std::max(0.85f * dt60, plus_ot * moto.konst[1] * 1.45f);
                race.rychlost = std::max(0.0f, race.rychlost + launchAccel - CalcAeroDragKmh(moto.typ_m, race.rychlost, dt60));

                // Bílý kouř od zadního kola při ostrém startu.
                race.launchSmokeTimer += dt;
                if (race.launchSmokeTimer >= 0.045f) {
                    race.launchSmokeTimer = 0.0f;
                    constexpr float kBikeT = (644.0f - 352.0f) / (720.0f - 352.0f);
                    float wheelX = 640.0f + race.pm * (1.0f - 0.65f * kBikeT) * 2.0f;
                    SpawnSmoke(race, wheelX, 642.0f, {241, 245, 249, 190}, 9.0f, 0.85f, 48.0f, 18.0f, 52.0f);
                }

                if (race.rychlost >= targetSpeed) {
                    race.rychlost = targetSpeed;
                    race.launchSlip = false;
                }
            }
        } else {
            if (race.overRevTimer > 0.0f) {
                race.overRevTimer = std::max(0.0f, race.overRevTimer - dt);
                float maxGearSpeed = moto.c_ot * moto.konst[race.stupen];
                if (race.rychlost > maxGearSpeed) {
                    // Postupné zbrzdění zadním kolem místo okamžitého skoku rychlosti.
                    race.rychlost = std::max(maxGearSpeed, race.rychlost - (2.8f * dt60));
                }
            }
            race.otacky = std::clamp(race.otacky, 0.0f, static_cast<float>(moto.c_ot));
            float gearSpeed = race.otacky * moto.konst[race.stupen];
            if (race.overRevTimer <= 0.0f || gearSpeed > race.rychlost) {
                race.rychlost = gearSpeed;
            }
            if (race.bstupen == 0 && race.stupen == 1 && race.rychlost < 10.0f) {
                race.rychlost = 10.0f;
                race.otacky = race.rychlost / moto.konst[1];
            } else if (race.rychlost > 0.5f && moto.konst[race.stupen] > 0.0f) {
                race.rychlost = std::max(0.0f, race.rychlost - CalcAeroDragKmh(moto.typ_m, race.rychlost, dt60));
                if (race.overRevTimer <= 0.0f) {
                    race.otacky = race.rychlost / moto.konst[race.stupen];
                }
            }
        }
    }

    UpdateEngineOverheat(race, moto, dt, lmb, maxNeutralRpm, audio);

    // Zjistíme blízkost přejezdu v předstihu (velké okno 220 m), aby SPACE před vlakem vždy bezpečně skočil.
    bool nearCrossingForJump = false;
    if (track) {
        for (float d = 0.0f; d <= 0.22f; d += 0.02f) {
            if (track->EvaluateFeatureAt(race.km + d) == TrackFeature::CROSSING) {
                nearCrossingForJump = true;
                break;
            }
        }
    }

    // Skok přes koleje a projíždějící vlak (velké a benevolentní okno).
    bool wantJump = (!race.engineDestroyed && !race.isJumping && race.rychlost >= 30.0f &&
                     ((IsKeyPressed(KEY_SPACE) && nearCrossingForJump) || IsKeyPressed(KEY_J)));
    if (wantJump) {
        race.isJumping = true;
        race.jumpVel = 680.0f;
        race.jumpHeight = 12.0f;
        race.jumpedOverTrain = false;
        race.wheelie = false;
        if (!soundMuted) audio.Beep(660.0f, 0.07f);
    }

    if (race.isJumping) {
        CrossingState airCs = EvalCrossingState(GetTime());
        bool overActiveCrossing = (track && track->EvaluateFeatureAt(race.km) == TrackFeature::CROSSING &&
                                   airCs.trainActive);
        race.jumpHeight += race.jumpVel * dt;
        race.jumpVel -= 780.0f * dt;
        // Dokud jsi nad projíždějícím vlakem, nenechá tě to dopadnout na něj — bezpečně jej přeletíš až za koleje.
        if (overActiveCrossing && race.jumpHeight < 95.0f) {
            race.jumpHeight = 95.0f;
            race.jumpVel = std::max(0.0f, race.jumpVel);
        }
        if (race.jumpHeight <= 0.0f) {
            race.jumpHeight = 0.0f;
            race.jumpVel = 0.0f;
            race.isJumping = false;
            race.jumpedOverTrain = false;
            constexpr float kBikeT = (644.0f - 352.0f) / (720.0f - 352.0f);
            float wheelX = 640.0f + race.pm * (1.0f - 0.65f * kBikeT) * 2.0f;
            for (int i = 0; i < 6; ++i) {
                SpawnSmoke(race, wheelX, 646.0f, {203, 213, 225, 165}, 7.0f, 0.55f, 58.0f, 18.0f, 52.0f);
            }
            if (!soundMuted) audio.TriggerShiftClunk();
        }
    }
    race.jumpBannerTimer = std::max(0.0f, race.jumpBannerTimer - dt);

    if (!race.engineDestroyed && !race.isJumping && !nearCrossingForJump &&
        IsKeyPressed(KEY_SPACE) && (race.stupen == 1 || race.stupen == 2) &&
        lmb && race.otacky > moto.c_ot * 0.30f && race.otacky < moto.c_ot * 0.98f) {
        race.wheelie = true;
    }

    if (race.wheelie) {
        if ((rmb && !lmb) || !lmb || race.otacky < moto.c_ot * 0.25f ||
            race.otacky >= moto.c_ot * 0.99f || race.stupen == 0 ||
            (!race.launchSlip && race.rychlost <= 0.5f)) {
            race.wheelie = false;
        }
    }

    // Aktuální zakřivení je už načteno výše pro výpočet vlivu sklonu.

    if (race.rychlost > 0.5f) {
        float steerInput = ((mx - 320.0f) / 36.0f) / (race.wheelie ? 2.2f : 1.0f);
        float centrifugal = race.currentCurve * (race.rychlost / 42.0f);

        // Plynulá ztráta přilnavosti nad limitem zatáčky: místo skokového vyhození roste nedotáčivost
        // a motorka pozvolna klouže k vnější krajnici, dokud jezdec neubere plyn nebo nepřibrzdí.
        float maxTurnSpeed = CalcMaxTurnSpeedKmh(race.currentCurve, moto.typ_m);
        if (maxTurnSpeed < 500.0f && race.rychlost > maxTurnSpeed) {
            float overRatio = std::clamp((race.rychlost - maxTurnSpeed) / maxTurnSpeed, 0.0f, 0.8f);
            float gripFactor = 1.0f / (1.0f + overRatio * 2.2f);
            steerInput *= gripFactor;

            float sign = (race.currentCurve >= 0.0f) ? 1.0f : -1.0f;
            centrifugal += sign * (overRatio * overRatio * 18.0f + overRatio * 4.5f);
            if (overRatio > 0.08f) race.wheelie = false;
        }

        race.pm += (steerInput - centrifugal) * dt60;
        race.horizonPan -= race.currentCurve * (race.rychlost / 95.0f) * dt60;

        // Vyjetí na trávu (|pm| > 160): valivý odpor úměrný rychlosti – motorka se vždy rozjede na nižší stupně,
        // crosska projede terénem svižně, silniční a chopper výrazně zpomalí na nízkou rychlost.
        if (std::abs(race.pm) > 160.0f) {
            float grassCoeff = (moto.typ_m == 3) ? 0.0022f : ((moto.typ_m == 1) ? 0.0085f : 0.0110f);
            float grassDrag = grassCoeff * race.rychlost * dt60;
            race.rychlost = std::max(0.0f, race.rychlost - grassDrag);
            if (race.stupen != 0 && moto.konst[race.stupen] > 0.0f) {
                race.otacky = race.rychlost / moto.konst[race.stupen];
            }
            if (moto.typ_m != 3) race.wheelie = false;
        }
        race.pm = std::clamp(race.pm, -320.0f, 320.0f);
    }

    race.roadScroll += race.rychlost * dt * 0.03f;
    if (race.roadScroll >= 1.0f) race.roadScroll -= 1.0f;
    race.km += race.rychlost * (dt / 3600.0f);
    race.maxSpeedKmh = std::max(race.maxSpeedKmh, race.rychlost);
    race.currentLapMaxSpeedKmh = std::max(race.currentLapMaxSpeedKmh, race.rychlost);
    race.lapBannerTimer = std::max(0.0f, race.lapBannerTimer - dt);

    if (track) {
        float totalLen = track->TotalLengthKm();
        if (totalLen > 0.0f) {
            float posInLap = std::fmod(race.km, totalLen);
            if (posInLap < 0.0f) posInLap += totalLen;

            int newLap = static_cast<int>(race.km / totalLen) + 1;

            // Záznam ducha (Ghost) každých 0.1 s (10 Hz).
            race.ghostSampleTimer += dt;
            if (newLap == race.currentLap && race.ghostSampleTimer >= 0.10f &&
                race.currentLapGhost.size() < 3600) {
                race.ghostSampleTimer = 0.0f;
                int polohaNow = std::clamp(static_cast<int>(mx / 92.0f), 0, 6);
                if (race.rychlost <= 0.5f) polohaNow = 3;
                if (race.wheelie) polohaNow = std::clamp(polohaNow, 2, 4);
                GhostSample gs{};
                gs.time = static_cast<float>(std::max(0.0, GetTime() - race.lapStartTime));
                gs.posKm = posInLap;
                gs.pm = race.pm;
                gs.poloha = polohaNow;
                gs.wheelie = race.wheelie;
                race.currentLapGhost.push_back(gs);
            }

            if (newLap > race.currentLap) {
                double now = GetTime();
                double lapTime = now - race.lapStartTime;
                float lapMaxSpeed = race.currentLapMaxSpeedKmh;
                if (!race.currentLapGhost.empty()) {
                    GhostSample finish = race.currentLapGhost.back();
                    finish.time = static_cast<float>(lapTime);
                    finish.posKm = totalLen;
                    finish.pm = race.pm;
                    finish.poloha = std::clamp(static_cast<int>(mx / 92.0f), 0, 6);
                    if (race.rychlost <= 0.5f) finish.poloha = 3;
                    if (race.wheelie) finish.poloha = std::clamp(finish.poloha, 2, 4);
                    finish.wheelie = race.wheelie;
                    race.currentLapGhost.push_back(finish);
                }
                race.lastLapTime = lapTime;
                bool isBestLap = (race.bestLapTime <= 0.0 || lapTime < race.bestLapTime);
                TrackRecordSummary trackRecords = GetTrackRecordSummary(track, moto);
                bool isTrackRecord = (trackRecords.trackBestLap <= 0.0 ||
                                      lapTime < trackRecords.trackBestLap);
                race.lapBannerIsBest = isBestLap;
                if (isBestLap) {
                    race.bestLapTime = lapTime;
                    race.savedBestLap = lapTime;
                    race.savedBestLapMaxSpeedKmh = lapMaxSpeed;
                    race.bestLapGhost = race.currentLapGhost;
                    race.ghostByKey[race.activeRecordKey] = race.currentLapGhost;
                    SaveRaceRecord(track, moto, race.savedBestLap, race.savedBestTotal,
                                   race.savedBestLapMaxSpeedKmh);
                }
                if ((isBestLap || isTrackRecord) && race.currentLapGhost.size() >= 2) {
                    SaveTrackBestGhost(track,
                                       race.activeRecordKey.substr(race.activeRecordKey.find('|') + 1),
                                       moto.typ_m, lapTime, race.currentLapGhost);
                }
                if (isTrackRecord && race.currentLapGhost.size() >= 2) {
                    int previousGlobalType = race.globalBestGhostType;
                    race.globalBestGhostKey = race.activeRecordKey;
                    race.globalBestGhostModel = moto.fileStem.empty() ? moto.model : moto.fileStem;
                    race.globalBestGhostType = moto.typ_m;
                    race.globalBestLapGhost = race.currentLapGhost;
                    if (race.globalBestGhostSprites.lean[3].id == 0 ||
                        previousGlobalType != moto.typ_m) {
                        race.globalBestGhostSprites.Unload();
                        race.globalBestGhostSprites.Load(moto.typ_m);
                    }
                    if (race.globalBestGhostKey == race.activeRecordKey) {
                        race.bestLapGhost = race.globalBestLapGhost;
                        race.ghostByKey[race.activeRecordKey] = race.bestLapGhost;
                    }
                }
                race.currentLapGhost.clear();
                race.ghostSampleTimer = 0.0f;
                race.lapStartTime = now;
                race.currentLapMaxSpeedKmh = 0.0f;
                race.currentLap = newLap;
                race.lapBannerTimer = 3.5f;

                if (race.timeAttackMode && race.currentLap > race.targetLaps) {
                    race.raceFinished = true;
                    race.totalFinishTime = now - race.raceStartTime;
                    race.newTotalRecord = (race.savedBestTotal <= 0.0 || race.totalFinishTime < race.savedBestTotal);
                    if (race.newTotalRecord) {
                        race.savedBestTotal = race.totalFinishTime;
                        SaveRaceRecord(track, moto, race.savedBestLap, race.savedBestTotal,
                                       race.savedBestLapMaxSpeedKmh);
                    }
                    audio.Beep(race.newTotalRecord ? 1318.0f : 988.0f, 0.22f);
                } else {
                    audio.Beep(isBestLap ? 1046.0f : 784.0f, 0.12f);
                }
            }
        }
    }

    // Kouř od zadního kola při tvrdém brzdění.
    if (!race.engineDestroyed && rmb && !lmb && race.rychlost > 25.0f) {
        race.brakeSmokeTimer += dt;
        if (race.brakeSmokeTimer >= 0.055f) {
            race.brakeSmokeTimer = 0.0f;
            constexpr float kBikeT = (644.0f - 352.0f) / (720.0f - 352.0f);
            float wheelX = 640.0f + race.pm * (1.0f - 0.65f * kBikeT) * 2.0f;
            SpawnSmoke(race, wheelX, 642.0f, {226, 232, 240, 155}, 7.0f, 0.65f, 38.0f, 12.0f, 40.0f);
        }
    }

    // Odletující drny a prach při jízdě po trávě.
    bool onGrass = (std::abs(race.pm) > 160.0f);
    if (onGrass && race.rychlost > 8.0f) {
        race.dirtSpawnTimer += dt;
        float interval = std::clamp(0.085f - race.rychlost * 0.0004f, 0.028f, 0.085f);
        if (race.dirtSpawnTimer >= interval) {
            race.dirtSpawnTimer = 0.0f;
            constexpr float kBikeT = (644.0f - 352.0f) / (720.0f - 352.0f);
            float wheelX = 640.0f + race.pm * (1.0f - 0.65f * kBikeT) * 2.0f;
            Color clump = (GetRandomValue(0, 2) == 0)
                ? Color{62, 118, 52, 220}
                : Color{108, 82, 54, 215};
            SpawnSmoke(race, wheelX, 646.0f, clump, 4.5f, 0.42f, 65.0f, 25.0f, 75.0f);
        }
    }

    // Jemné naklopení kamery v ostrých zatáčkách (max ±3.8°).
    float targetRoll = std::clamp(-race.currentCurve * (race.rychlost / 115.0f), -3.8f, 3.8f);
    race.cameraRoll += (targetRoll - race.cameraRoll) * std::min(1.0f, dt * 5.5f);

    race.trainHitCooldown = std::max(0.0f, race.trainHitCooldown - dt);
    bool inTunnel = false;
    bool nearCrossing = false;
    bool crossingNow = false;
    bool trainNearNow = false;
    if (track) {
        TrackFeature curFeat = track->EvaluateFeatureAt(race.km);
        inTunnel = (curFeat == TrackFeature::TUNNEL);
        crossingNow = (curFeat == TrackFeature::CROSSING);
        nearCrossing = crossingNow;
        if (!nearCrossing) {
            for (float d = 0.02f; d <= 0.16f; d += 0.02f) {
                if (track->EvaluateFeatureAt(race.km + d) == TrackFeature::CROSSING) {
                    nearCrossing = true;
                    break;
                }
            }
        }
        if (nearCrossing) {
            CrossingState cs = EvalCrossingState(GetTime());
            trainNearNow = cs.trainActive;
            // Srážka s projíždějícím vlakem na přejezdu (jakýkoli aktivní skok vlak bezpečně přeskočí).
            if (crossingNow && cs.trainActive && race.rychlost > 8.0f && race.trainHitCooldown <= 0.0f) {
                if (race.isJumping) {
                    if (!race.jumpedOverTrain) {
                        race.jumpedOverTrain = true;
                        race.jumpBannerTimer = 2.2f;
                        if (!soundMuted) audio.Beep(1046.0f, 0.14f);
                    }
                } else {
                    race.rychlost = 0.0f;
                    race.speedNeutral = 0.0f;
                    race.stupen = 0;
                    race.wheelie = false;
                    race.launchSlip = false;
                    race.trainHitCooldown = 1.2f;
                    audio.TriggerOverRevSkid(0.45f);
                    audio.TriggerCrossingBump();
                    float hitX = 640.0f + race.pm * 1.4f;
                    for (int i = 0; i < 16; ++i) {
                        Color spCol = (i % 2 == 0) ? Color{251, 191, 36, 235} : Color{226, 232, 240, 210};
                        SpawnSmoke(race, hitX, 600.0f, spCol, 9.0f, 0.9f, 95.0f, 45.0f, 120.0f);
                    }
                }
            }
        }
    }
    if (crossingNow && !race.onCrossing && !race.isJumping && race.rychlost > 8.0f && !soundMuted) {
        audio.TriggerCrossingBump();
    }
    race.onCrossing = crossingNow;

    race.bstupen = race.stupen;

    audio.Update(race.otacky, gasOn, !soundMuted, moto.typ_m, onGrass, race.rychlost,
                 inTunnel, nearCrossing, trainNearNow);
    return false;
}

void DrawRace(const RaceState& race, const MotoData& moto, const TrackInfo* track,
              Vector2 mouseHD, bool soundMuted) {
    float mx = race.useKeySteer ? (320.0f + race.keySteer * 280.0f) : (mouseHD.x * 0.5f);
    int poloha = std::clamp(static_cast<int>(mx / 92.0f), 0, 6);
    if (race.rychlost <= 0.5f) poloha = 3;
    if (race.wheelie) poloha = std::clamp(poloha, 2, 4);

    // Jemné naklopení světa v ostrých zatáčkách (HUD zůstává vodorovný).
    rlPushMatrix();
    if (std::abs(race.cameraRoll) > 0.05f) {
        rlTranslatef(VIRT_W * 0.5f, 540.0f, 0.0f);
        rlRotatef(race.cameraRoll, 0.0f, 0.0f, 1.0f);
        rlScalef(1.07f, 1.07f, 1.0f);
        rlTranslatef(-VIRT_W * 0.5f, -540.0f, 0.0f);
    }

    // Pseudo-3D vykreslení silnice po vodorovných pruzích s výhledem dopředu (0.32 km před motorku)
    // včetně stoupání a klesání (2.5D výškový profil).
    constexpr int SLICES = 46;
    constexpr float roadTopY = 352.0f;
    constexpr float roadBotY = 720.0f;
    constexpr float kDrawDistKm = 0.32f;
    constexpr float kRoadMarkingsPerKm = 6.0f / kDrawDistKm;
    constexpr float kRoadScrollPerKm = 0.03f * 3600.0f;
    constexpr float kFeatureDrawDistKm = kDrawDistKm * kRoadMarkingsPerKm / kRoadScrollPerKm;

    // Výhled dopředu začíná od zadního kola; perspektiva stlačuje vzdálené úseky k horizontu.
    constexpr float tBike = (644.0f - roadTopY) / (roadBotY - roadTopY);
    std::array<float, SLICES + 1> centerX{};
    std::array<float, SLICES + 1> sliceY{};
    centerX[SLICES] = 640.0f - race.pm * 1.30f;
    sliceY[SLICES]  = roadBotY;

    float curveX = 0.0f;
    float ddx = 0.0f;
    float ddy = 0.0f;
    float hillY = 0.0f;
    constexpr float kStepScale  = 1360.0f / (SLICES * SLICES);
    constexpr float kSlopeScale = 190.0f / (SLICES * SLICES);

    for (int s = SLICES - 1; s >= 0; --s) {
        float t = static_cast<float>(s) / SLICES;
        float depth = std::max(0.0f, (tBike - t) / tBike);
        float aheadFrac = depth * depth;
        float lookaheadKm = aheadFrac * kDrawDistKm;
        float effCurv  = track ? track->EvaluateCurvatureAt(race.km + lookaheadKm) : race.currentCurve;
        float effSlope = track ? track->EvaluateSlopeAt(race.km + lookaheadKm)     : race.currentSlope;

        ddx += effCurv * kStepScale;
        curveX += ddx;
        // Boční posun perspektivy vozovky proti poloze motorky (u horizontu t = 0 je posun nulový).
        centerX[s] = 640.0f + curveX - race.pm * 1.30f * t;

        // Kladný sklon (do kopce) zvedá silnici na obrazovce vzhůru (záporný posun Y).
        ddy += effSlope * kSlopeScale;
        hillY -= ddy;
        float baseY = roadTopY + t * (roadBotY - roadTopY);
        sliceY[s] = std::min(sliceY[s + 1] - 1.5f, baseY + hillY);
    }

    float horizonY = std::clamp(sliceY[0], 140.0f, 520.0f);

    DrawHorizonBackdrop(race, horizonY);

    DrawRectangleGradientV(0, static_cast<int>(horizonY), VIRT_W,
                           static_cast<int>(roadBotY - horizonY), {34, 110, 52, 255}, {22, 78, 36, 255});

    // První průchod: pruhy trávy (kreslí se zvlášť před silnicí, aby další pruh trávy
    // nepřekresloval spodní hranu předchozího pruhu silnice tenkou vodorovnou linkou).
    for (int s = 0; s < SLICES; ++s) {
        float tBot = static_cast<float>(s + 1) / SLICES;
        float dBot = (1.0f - tBot) * (1.0f - tBot);
        float stripePhase = std::fmod(dBot * 6.0f + race.roadScroll, 1.0f);
        bool altStripe = (stripePhase < 0.5f);

        Color grassCol = altStripe ? Color{30, 102, 48, 255} : Color{25, 88, 40, 255};
        float yTop = sliceY[s];
        float yBot = sliceY[s + 1] + 1.0f;
        DrawRectangleRec({0.0f, yTop, static_cast<float>(VIRT_W), yBot - yTop}, grassCol);
    }

    // Předpočítáme speciální prvky (tunel, přejezd) pro každý pruh silnice.
    std::array<TrackFeature, SLICES> sliceFeat{};
    for (int s = 0; s < SLICES; ++s) {
        float tBot = static_cast<float>(s + 1) / SLICES;
        float depth = std::max(0.0f, (tBike - tBot) / tBike);
        float sliceLookahead = depth * depth * kFeatureDrawDistKm;
        sliceFeat[s] = track ? track->EvaluateFeatureAt(race.km + sliceLookahead) : TrackFeature::NONE;
    }

    // Druhý průchod: samotná vozovka, krajnice, středová čára, koleje přejezdu.
    for (int s = 0; s < SLICES; ++s) {
        float tTop = static_cast<float>(s) / SLICES;
        float tBot = static_cast<float>(s + 1) / SLICES;
        float dBot = (1.0f - tBot) * (1.0f - tBot);

        float cxTop = centerX[s];
        float cxBot = centerX[s + 1];
        // Užší silnice na horizontu (26 px) dává větší pocit hloubky a dohledu do dálky.
        float halfWTop = 26.0f + tTop * 434.0f;
        float halfWBot = 26.0f + tBot * 434.0f;
        float yTop = sliceY[s];
        float yBot = sliceY[s + 1] + 0.75f; // Mírný přesah zabrání subpixelovým mezerám mezi trojúhelníky

        float stripePhase = std::fmod(dBot * 6.0f + race.roadScroll, 1.0f);
        bool altStripe = (stripePhase < 0.5f);
        bool inTunnel = (sliceFeat[s] == TrackFeature::TUNNEL);

        Vector2 pTL = {cxTop - halfWTop, yTop};
        Vector2 pTR = {cxTop + halfWTop, yTop};
        Vector2 pBR = {cxBot + halfWBot, yBot};
        Vector2 pBL = {cxBot - halfWBot, yBot};

        Color roadCol = inTunnel
            ? (altStripe ? Color{34, 38, 46, 255} : Color{28, 32, 40, 255})
            : (altStripe ? Color{54, 58, 68, 255} : Color{48, 52, 62, 255});
        DrawTriangle(pTL, pBL, pBR, roadCol);
        DrawTriangle(pTL, pBR, pTR, roadCol);

        float depth = std::max(0.0f, (tBike - tBot) / tBike);
        float sliceLookahead = depth * depth * kDrawDistKm;
        float sliceCurv = track ? track->EvaluateCurvatureAt(race.km + sliceLookahead) : race.currentCurve;
        Color edgeCol = (std::abs(sliceCurv) > 0.25f && altStripe) ? UI_ACCENT : Color{226, 232, 240, 255};
        DrawLineEx(pTL, pBL, 2.5f + tBot * 4.5f, edgeCol);
        DrawLineEx(pTR, pBR, 2.5f + tBot * 4.5f, edgeCol);

        if (altStripe) {
            Color centerCol = inTunnel ? Color{251, 191, 36, 220} : Color{248, 250, 252, 210};
            DrawLineEx({cxTop, yTop}, {cxBot, yBot}, 1.5f + tBot * 5.5f, centerCol);
        }
    }

    // Startovní / cílová brána se šachovnicí na km = 0 (opakuje se každé kolo).
    if (track) {
        float totalLen = track->TotalLengthKm();
        if (totalLen > 0.0f) {
            float posInLap = std::fmod(race.km, totalLen);
            if (posInLap < 0.0f) posInLap += totalLen;
            float deltaKm = -posInLap;
            if (deltaKm < -totalLen * 0.5f) deltaKm += totalLen;

            if (deltaKm >= -0.005f && deltaKm <= kFeatureDrawDistKm) {
                float t = deltaKm >= 0.0f
                    ? tBike * (1.0f - std::sqrt(deltaKm / kFeatureDrawDistKm))
                    : tBike * (1.0f - deltaKm / kFeatureDrawDistKm);
                t = std::clamp(t, 0.02f, 0.995f);
                float fIdx = t * SLICES;
                int idx0 = std::clamp(static_cast<int>(fIdx), 0, SLICES - 1);
                float frac = fIdx - idx0;
                float cx = centerX[idx0] + (centerX[idx0 + 1] - centerX[idx0]) * frac;
                float halfW = 26.0f + t * 434.0f;
                float y = sliceY[idx0] + (sliceY[idx0 + 1] - sliceY[idx0]) * frac;

                // Šachovnicová startovní / cílová čára na asfaltu.
                int cols = 12;
                float tileW = (halfW * 2.0f) / cols;
                float lineH = 6.0f + t * 18.0f;
                for (int c = 0; c < cols; ++c) {
                    float tx = (cx - halfW) + c * tileW;
                    Color topCol = (c % 2 == 0) ? WHITE : Color{20, 24, 32, 255};
                    Color botCol = (c % 2 == 1) ? WHITE : Color{20, 24, 32, 255};
                    DrawRectangleRec({tx, y - lineH * 0.5f, tileW + 0.5f, lineH * 0.5f}, topCol);
                    DrawRectangleRec({tx, y, tileW + 0.5f, lineH * 0.5f}, botCol);
                }

                // Ocelová konstrukce brány a horní šachovnicový banner.
                float postH = 54.0f + t * 240.0f;
                float postW = 4.0f + t * 10.0f;
                float lx = cx - halfW - 14.0f - postW;
                float rx = cx + halfW + 14.0f;
                DrawRectangleRec({lx, y - postH, postW, postH}, {71, 85, 105, 255});
                DrawRectangleRec({rx, y - postH, postW, postH}, {71, 85, 105, 255});

                float bannerH = 12.0f + t * 44.0f;
                float bannerY = y - postH;
                float bannerW = (rx + postW) - lx;
                DrawRectangleRec({lx, bannerY, bannerW, bannerH}, {15, 23, 42, 245});
                int bCols = 16;
                float bTileW = bannerW / bCols;
                for (int c = 0; c < bCols; ++c) {
                    Color cTop = (c % 2 == 0) ? WHITE : Color{15, 23, 42, 255};
                    Color cBot = (c % 2 == 1) ? WHITE : Color{15, 23, 42, 255};
                    DrawRectangleRec({lx + c * bTileW, bannerY, bTileW + 0.5f, bannerH * 0.5f}, cTop);
                    DrawRectangleRec({lx + c * bTileW, bannerY + bannerH * 0.5f, bTileW + 0.5f, bannerH * 0.5f}, cBot);
                }
            }
        }
    }

    // Železniční přejezdy vykreslujeme podle jejich přesné pozice na trati.
    bool crossingBumpNow = false;
    if (track) {
        float totalLen = track->TotalLengthKm();
        if (totalLen > 0.0f) {
            float posInLap = std::fmod(race.km, totalLen);
            if (posInLap < 0.0f) posInLap += totalLen;

            float acc = 0.0f;
            for (const auto& seg : track->segments) {
                if (seg.feature == TrackFeature::CROSSING) {
                    float crossKm = acc + seg.lengthKm * 0.5f;
                    float deltaKm = crossKm - posInLap;
                    if (deltaKm < -totalLen * 0.5f) deltaKm += totalLen;
                    if (deltaKm >  totalLen * 0.5f) deltaKm -= totalLen;

                    if (std::abs(deltaKm) < 0.012f) crossingBumpNow = true;

                    if (deltaKm >= -0.025f && deltaKm <= kFeatureDrawDistKm) {
                        float t = deltaKm >= 0.0f
                            ? tBike * (1.0f - std::sqrt(deltaKm / kFeatureDrawDistKm))
                            : tBike * (1.0f - deltaKm / kFeatureDrawDistKm);
                        t = std::clamp(t, 0.02f, 0.995f);
                        float fIdx = t * SLICES;
                        int idx0 = std::clamp(static_cast<int>(fIdx), 0, SLICES - 1);
                        float frac = fIdx - idx0;
                        float cx = centerX[idx0] + (centerX[idx0 + 1] - centerX[idx0]) * frac;
                        float halfW = 26.0f + t * 434.0f;
                        float y = sliceY[idx0] + (sliceY[idx0 + 1] - sliceY[idx0]) * frac;

                        float bedH = 8.0f + t * 24.0f;
                        float railGap = bedH * 0.28f;
                        float railThick = 1.5f + t * 3.5f;

                        // Lože, pražce i kolejnice vedou přes celou šířku obrazovky (silnici i trávu).
                        float trackLeft = -120.0f;
                        float trackRight = static_cast<float>(VIRT_W) + 120.0f;
                        DrawRectangleRec({trackLeft, y - bedH * 0.5f, trackRight - trackLeft, bedH},
                                         {68, 62, 58, 240});
                        float tieStep = 4.0f + t * 26.0f;
                        float tieW = 1.5f + t * 6.0f;
                        for (float tx = trackLeft; tx < trackRight; tx += tieStep) {
                            DrawRectangleRec({tx, y - bedH * 0.42f, tieW, bedH * 0.84f}, {92, 64, 42, 245});
                        }

                        DrawLineEx({trackLeft, y - railGap}, {trackRight, y - railGap},
                                   railThick, {205, 214, 226, 255});
                        DrawLineEx({trackLeft, y + railGap}, {trackRight, y + railGap},
                                   railThick, {205, 214, 226, 255});

                        // Odrazová zóna (pulzující zelený/žlutý pás) na silnici před přejezdem, když jede vlak.
                        CrossingState cs = EvalCrossingState(GetTime());
                        if (cs.trainActive && race.rychlost >= 45.0f) {
                            float jumpDeltaKm = deltaKm - std::max(0.010f, race.rychlost * (0.50f / 3600.0f));
                            if (jumpDeltaKm >= -0.005f && jumpDeltaKm <= kFeatureDrawDistKm) {
                                float jt = jumpDeltaKm >= 0.0f
                                    ? tBike * (1.0f - std::sqrt(jumpDeltaKm / kFeatureDrawDistKm))
                                    : tBike * (1.0f - jumpDeltaKm / kFeatureDrawDistKm);
                                jt = std::clamp(jt, 0.02f, 0.995f);
                                float jfIdx = jt * SLICES;
                                int jIdx0 = std::clamp(static_cast<int>(jfIdx), 0, SLICES - 1);
                                float jFrac = jfIdx - jIdx0;
                                float jCx = centerX[jIdx0] + (centerX[jIdx0 + 1] - centerX[jIdx0]) * jFrac;
                                float jHalfW = 26.0f + jt * 434.0f;
                                float jY = sliceY[jIdx0] + (sliceY[jIdx0 + 1] - sliceY[jIdx0]) * jFrac;
                                float stripH = 10.0f + jt * 32.0f;
                                bool pulse = (static_cast<int>(GetTime() * 8.0) % 2 == 0);
                                Color stripCol = pulse ? Color{34, 197, 94, 215} : Color{250, 204, 21, 200};
                                DrawRectangleRec({jCx - jHalfW * 0.95f, jY - stripH * 0.5f,
                                                  jHalfW * 1.90f, stripH}, stripCol);
                                if (jt > 0.25f) {
                                    DrawUiTextCentered("SKOK [SPACE]",
                                                       {jCx - jHalfW * 0.8f, jY - stripH * 0.5f, jHalfW * 1.6f, stripH},
                                                       std::clamp(10.0f + jt * 14.0f, 10.0f, 22.0f), UI_BG_DARK, true);
                                }
                            }
                        }

                        // Výstražný kříž a pohyblivé červenobílé závory po obou stranách silnice.
                        float postH = 26.0f + t * 110.0f;
                        float postW = 3.0f + t * 6.0f;
                        float lx = cx - halfW - 14.0f - postW;
                        float rx = cx + halfW + 14.0f;
                        DrawRectangleRec({lx, y - postH, postW, postH}, {226, 232, 240, 255});
                        DrawRectangleRec({rx, y - postH, postW, postH}, {226, 232, 240, 255});

                        // Úhel ramene závory: 0 = sklopená vodorovně přes silnici, ~72° = zvednutá nahoru.
                        float armLen = halfW * 0.98f;
                        float armAngle = (1.0f - cs.gateClose) * 1.24f;
                        float pivotY = y - postH * 0.45f;
                        float dxArm = std::cos(armAngle) * armLen;
                        float dyArm = std::sin(armAngle) * armLen;
                        float armThick = 3.0f + t * 5.0f;
                        DrawLineEx({lx + postW * 0.5f, pivotY},
                                   {lx + postW * 0.5f + dxArm, pivotY - dyArm}, armThick, UI_ACCENT);
                        DrawLineEx({lx + postW * 0.5f + dxArm * 0.35f, pivotY - dyArm * 0.35f},
                                   {lx + postW * 0.5f + dxArm * 0.65f, pivotY - dyArm * 0.65f}, armThick, WHITE);
                        DrawLineEx({rx + postW * 0.5f, pivotY},
                                   {rx + postW * 0.5f - dxArm, pivotY - dyArm}, armThick, UI_ACCENT);
                        DrawLineEx({rx + postW * 0.5f - dxArm * 0.35f, pivotY - dyArm * 0.35f},
                                   {rx + postW * 0.5f - dxArm * 0.65f, pivotY - dyArm * 0.65f}, armThick, WHITE);

                        // Projíždějící vlak (lokomotiva + 3 osvětlené vagony) zleva doprava.
                        if (cs.trainActive) {
                            float carH = 26.0f + t * 140.0f;
                            float carW = 48.0f + t * 230.0f;
                            float gapW = 4.0f + t * 14.0f;
                            float totalTrainW = 4.0f * carW + 3.0f * gapW;
                            float spanLeft = -totalTrainW - 120.0f;
                            float spanRight = static_cast<float>(VIRT_W) + 120.0f;
                            float leadX = spanLeft + cs.trainProgress * (spanRight - spanLeft);
                            float wheelR = 3.0f + t * 11.0f;
                            float baseY = y - 2.0f * t;

                            for (int c = 0; c < 4; ++c) {
                                // c = 0 je čelní lokomotiva (vpravo), c = 1..3 jsou vagony za ní.
                                float vx = leadX + (3 - c) * (carW + gapW);
                                if (vx + carW < -40.0f || vx > VIRT_W + 40.0f) continue;
                                float vy = baseY - carH;

                                bool isLoco = (c == 0);
                                Color bodyCol = isLoco ? Color{185, 28, 28, 255} : Color{30, 64, 175, 255};
                                Color stripeCol = isLoco ? Color{250, 204, 21, 255} : Color{226, 232, 240, 240};
                                DrawRectangleRec({vx, vy, carW, carH}, bodyCol);
                                DrawRectangleRec({vx, vy + carH * 0.62f, carW, carH * 0.12f}, stripeCol);
                                DrawRectangleRec({vx, vy - carH * 0.08f, carW, carH * 0.10f}, {51, 65, 85, 255});

                                // Okna / čelní sklo a světlomet lokomotivy.
                                if (isLoco) {
                                    DrawRectangleRec({vx + carW * 0.68f, vy + carH * 0.18f, carW * 0.26f, carH * 0.30f},
                                                     {186, 230, 253, 240});
                                    DrawCircleV({vx + carW * 0.98f, vy + carH * 0.72f}, 4.0f + t * 10.0f,
                                                {254, 249, 195, 255});
                                } else {
                                    int winCount = 4;
                                    float winPad = carW * 0.06f;
                                    float winW = (carW - winPad * (winCount + 1)) / winCount;
                                    for (int w = 0; w < winCount; ++w) {
                                        float wx = vx + winPad + w * (winW + winPad);
                                        DrawRectangleRec({wx, vy + carH * 0.20f, winW, carH * 0.32f},
                                                         {254, 240, 138, 235});
                                    }
                                }

                                // Kola podvozku.
                                DrawCircleV({vx + carW * 0.20f, baseY}, wheelR, {30, 41, 59, 255});
                                DrawCircleV({vx + carW * 0.80f, baseY}, wheelR, {30, 41, 59, 255});
                                // Spojnice mezi vagony.
                                if (c > 0) {
                                    DrawRectangleRec({vx + carW, baseY - carH * 0.25f, gapW + 1.0f, carH * 0.14f},
                                                     {51, 65, 85, 255});
                                }
                            }
                        }

                        float csCross = 6.0f + t * 18.0f;
                        double blinkRate = cs.warning ? 6.5 : 2.5;
                        bool blink = (static_cast<int>(GetTime() * blinkRate) % 2 == 0);
                        for (float sx : {lx + postW * 0.5f, rx + postW * 0.5f}) {
                            float sy = y - postH * 0.85f;
                            DrawLineEx({sx - csCross, sy - csCross * 0.6f}, {sx + csCross, sy + csCross * 0.6f},
                                       2.0f + t * 3.0f, UI_ACCENT);
                            DrawLineEx({sx - csCross, sy + csCross * 0.6f}, {sx + csCross, sy - csCross * 0.6f},
                                       2.0f + t * 3.0f, UI_ACCENT);
                            Color lightCol = cs.warning
                                ? (blink ? Color{239, 68, 68, 255} : Color{127, 29, 29, 180})
                                : (blink ? WHITE : Color{180, 190, 200, 140});
                            DrawCircleV({sx, sy - csCross * 0.9f}, 2.5f + t * 4.5f, lightCol);
                        }
                    }
                }
                acc += seg.lengthKm;
            }
        }
    }

    // Třetí průchod (od horizontu k motorce): tunely přes celou šířku a výšku obrazovky.
    for (int s = 0; s < SLICES; ++s) {
        if (sliceFeat[s] != TrackFeature::TUNNEL) continue;

        float tBot = static_cast<float>(s + 1) / SLICES;
        float dBot = (1.0f - tBot) * (1.0f - tBot);
        float stripePhase = std::fmod(dBot * 6.0f + race.roadScroll, 1.0f);
        bool altStripe = (stripePhase < 0.5f);

        float cx = centerX[s + 1];
        float halfW = 26.0f + tBot * 434.0f;
        float yB = sliceY[s + 1];

        // Tunel se s přiblížením zvětšuje tak, aby při průjezdu sahal až nad horní okraj obrazovky (y = 0).
        float archH = 90.0f + tBot * 760.0f;
        float ceilingTop = yB - archH;
        float rockTop = std::max(0.0f, ceilingTop - (55.0f + tBot * 260.0f));

        Color wallCol = altStripe ? Color{34, 39, 49, 250} : Color{23, 27, 35, 250};
        Color ceilCol = altStripe ? Color{20, 24, 32, 245} : Color{14, 17, 24, 245};

        float leftWallW = std::max(0.0f, cx - halfW);
        float rightWallX = cx + halfW;
        float rightWallW = std::max(0.0f, static_cast<float>(VIRT_W) - rightWallX);

        if (leftWallW > 0.0f) {
            DrawRectangleRec({0.0f, rockTop, leftWallW + 2.0f, yB - rockTop + 2.0f}, wallCol);
        }
        if (rightWallW > 0.0f) {
            DrawRectangleRec({rightWallX - 2.0f, rockTop, rightWallW + 2.0f, yB - rockTop + 2.0f}, wallCol);
        }
        if (ceilingTop > rockTop) {
            DrawRectangleRec({0.0f, rockTop, static_cast<float>(VIRT_W), ceilingTop - rockTop + 2.0f}, ceilCol);
        }

        // Oranžové stropní světlo uprostřed klenby (viditelné, dokud je strop na obrazovce).
        if (altStripe && ceilingTop > 6.0f) {
            float lampW = 12.0f + tBot * 44.0f;
            float lampH = 3.0f + tBot * 8.0f;
            DrawRectangleRec({cx - lampW * 0.5f, ceilingTop + 4.0f, lampW, lampH}, {255, 200, 95, 235});
        }
    }

    // Patníky sdílí perspektivní fázi silničního značení, takže se pohybují stejnou rychlostí.
    constexpr float kBollardSpacingDepth = 1.0f / 8.0f;
    constexpr float kBollardNearDepth = (1.0f - tBike) * (1.0f - tBike);
    float bollardPhase = std::fmod(-race.roadScroll / 6.0f, kBollardSpacingDepth);
    if (bollardPhase < 0.0f) bollardPhase += kBollardSpacingDepth;
    for (int b = 0; b <= 8; ++b) {
        float depth = bollardPhase + b * kBollardSpacingDepth;
        if (depth < kBollardNearDepth || depth > 1.0f) continue;
        float t = 1.0f - std::sqrt(depth);
        float fIdx = t * SLICES;
        int idx0 = std::clamp(static_cast<int>(fIdx), 0, SLICES - 1);
        if (track && track->EvaluateFeatureAt(race.km + depth * kDrawDistKm) == TrackFeature::TUNNEL) continue;
        float frac = fIdx - idx0;
        float cx = centerX[idx0] + (centerX[idx0 + 1] - centerX[idx0]) * frac;
        float halfW = 26.0f + t * 434.0f;
        float yB = sliceY[idx0] + (sliceY[idx0 + 1] - sliceY[idx0]) * frac;
        int postW = static_cast<int>(3.0f + t * 9.0f);
        int postH = static_cast<int>(7.0f + t * 35.0f);
        int lx = static_cast<int>(cx - halfW - 12.0f - postW);
        int rx = static_cast<int>(cx + halfW + 12.0f);
        int py = static_cast<int>(yB) - postH;
        DrawRectangle(lx, py, postW, postH, WHITE);
        DrawRectangle(rx, py, postW, postH, WHITE);
        if (postH > 12) {
            int bandH = std::max(2, postH / 5);
            DrawRectangle(lx, py + bandH, postW, bandH, {30, 30, 35, 255});
            DrawRectangle(rx, py + bandH, postW, bandH, {30, 30, 35, 255});
            DrawRectangle(lx, py + bandH + 1, postW, std::max(1, bandH - 2), WHITE);
            DrawRectangle(rx, py + bandH + 1, postW, std::max(1, bandH - 2), {255, 140, 0, 255});
        }
    }

    TrackFeature bikeFeat = track ? track->EvaluateFeatureAt(race.km) : TrackFeature::NONE;
    if (bikeFeat == TrackFeature::TUNNEL) {
        DrawRectangle(0, 0, VIRT_W, static_cast<int>(roadBotY), {6, 8, 14, 75});
    }

    float maxTurnNow = CalcMaxTurnSpeedKmh(race.currentCurve, moto.typ_m);
    int vibAmp = 2;
    if (std::abs(race.pm) > 160.0f) {
        vibAmp = (moto.typ_m == 3) ? 4 : 8;
    } else if (race.overRevTimer > 0.0f) {
        vibAmp = 6; // Prokluz zadního kola při podřazení do přetočení
    } else if (crossingBumpNow) {
        vibAmp = 5; // Drncání přes koleje na přejezdu
    } else if (maxTurnNow < 500.0f && race.rychlost > maxTurnNow * 0.90f) {
        vibAmp = 4; // Lehké chvění na hraně přilnavosti
    }
    int vibX = (race.rychlost > 0.5f) ? GetRandomValue(0, vibAmp) : 0;
    int vibY = (race.rychlost > 0.5f) ? GetRandomValue(0, vibAmp) : 0;

    // Protože se vozovka v místě motorky posouvá o -race.pm * 1.30f * tBike, zmenšíme posun spritu tak,
    // aby relativní poloha motorky vůči středu silnice zůstala přesně race.pm * 2.0f.
    float bikeDrawPm = race.pm * (1.0f - 0.65f * tBike);

    // Světelný kužel předního světlometu při jízdě v tunelu.
    if (bikeFeat == TrackFeature::TUNNEL) {
        float beamBaseX = 640.0f + bikeDrawPm * 2.0f;
        float beamTopY = std::max(horizonY + 12.0f, 385.0f);
        float beamBotY = 610.0f;
        DrawTriangle({beamBaseX - 24.0f, beamBotY}, {beamBaseX + 24.0f, beamBotY},
                     {beamBaseX - 185.0f, beamTopY}, {255, 244, 184, 34});
        DrawTriangle({beamBaseX + 24.0f, beamBotY}, {beamBaseX + 185.0f, beamTopY},
                     {beamBaseX - 185.0f, beamTopY}, {255, 244, 184, 34});
        DrawTriangle({beamBaseX - 12.0f, beamBotY}, {beamBaseX + 12.0f, beamBotY},
                     {beamBaseX - 78.0f, beamTopY + 35.0f}, {255, 250, 210, 42});
        DrawTriangle({beamBaseX + 12.0f, beamBotY}, {beamBaseX + 78.0f, beamTopY + 35.0f},
                     {beamBaseX - 78.0f, beamTopY + 35.0f}, {255, 250, 210, 42});
    }

    // Duch traťového rekordu používá vlastní kategorii spritů a výraznější zvýraznění.
    auto drawGhost = [&](const std::vector<GhostSample>& ghost, const CategorySprites& ghostSprites,
                         Color tint, Color labelColor, const char* label, bool highlighted) {
        float totalLen = track->TotalLengthKm();
        if (totalLen <= 0.0f) return;
        float lapSec = static_cast<float>(std::max(0.0, GetTime() - race.lapStartTime));
        GhostSample gs{};
        if (!EvalGhostAt(ghost, lapSec, gs)) return;
        float posInLap = std::fmod(race.km, totalLen);
        if (posInLap < 0.0f) posInLap += totalLen;
        float deltaKm = gs.posKm - posInLap;
        if (deltaKm < -totalLen * 0.5f) deltaKm += totalLen;
        if (deltaKm >  totalLen * 0.5f) deltaKm -= totalLen;
        if (deltaKm < 0.002f || deltaKm > kFeatureDrawDistKm) return;

        float t = tBike * (1.0f - std::sqrt(deltaKm / kFeatureDrawDistKm));
        t = std::clamp(t, 0.05f, 0.99f);
        float fIdx = t * SLICES;
        int idx0 = std::clamp(static_cast<int>(fIdx), 0, SLICES - 1);
        float frac = fIdx - idx0;
        float cx = centerX[idx0] + (centerX[idx0 + 1] - centerX[idx0]) * frac;
        float y = sliceY[idx0] + (sliceY[idx0 + 1] - sliceY[idx0]) * frac;
        float scale = (0.35f + t * 1.65f) * (highlighted ? 1.16f : 1.0f);
        Texture2D gTex = gs.wheelie
            ? ghostSprites.wheelie[std::clamp(gs.poloha - 2, 0, 2)]
            : ghostSprites.lean[std::clamp(gs.poloha, 0, 6)];
        if (gTex.id) {
            float gw = gTex.width * scale;
            float gh = gTex.height * scale;
            float gx = cx + gs.pm * (0.4f + 1.6f * t) - gw * 0.5f;
            float gy = y - gh * 0.92f;
            Rectangle src = {0, 0, static_cast<float>(gTex.width), static_cast<float>(gTex.height)};
            auto drawFlames = [&]() {
                if (!highlighted) return;
                const float flicker = static_cast<float>(GetTime());
                for (int i = 0; i < 5; ++i) {
                    float phase = flicker * 9.0f + i * 1.8f;
                    float flameH = gh * (0.20f + 0.10f * std::sin(phase));
                    float flameW = gw * 0.14f;
                    float sideY = gy + gh * (0.22f + i * 0.14f);
                    for (int side : {-1, 1}) {
                        float edgeX = gx + (side < 0 ? gw * 0.13f : gw * 0.87f);
                        float outward = side * (gw * (0.10f + 0.035f * std::sin(phase + 0.8f)));
                        Vector2 baseA{edgeX, sideY + flameH * 0.48f};
                        Vector2 baseB{edgeX + side * flameW, sideY + flameH * 0.48f};
                        Vector2 tip{edgeX + outward, sideY - flameH * 0.52f};
                        DrawTriangle(baseA, baseB, tip, {239, 68, 0, 225});
                        DrawTriangle({edgeX + side * flameW * 0.18f, sideY + flameH * 0.30f},
                                     {edgeX + side * flameW * 0.74f, sideY + flameH * 0.30f},
                                     {edgeX + outward * 0.68f, sideY - flameH * 0.22f},
                                     {255, 190, 11, 235});
                    }
                }
                for (int i = 0; i < 3; ++i) {
                    float x = gx + gw * (0.24f + i * 0.26f);
                    float phase = flicker * 8.0f + i * 2.1f;
                    float flameH = gh * (0.18f + 0.08f * std::sin(phase));
                    DrawTriangle({x - gw * 0.09f, gy + gh * 0.30f},
                                 {x + gw * 0.09f, gy + gh * 0.30f},
                                 {x + gw * 0.035f * std::sin(phase), gy + gh * 0.30f - flameH},
                                 {255, 112, 0, 205});
                    DrawTriangle({x - gw * 0.045f, gy + gh * 0.27f},
                                 {x + gw * 0.045f, gy + gh * 0.27f},
                                 {x + gw * 0.02f * std::sin(phase), gy + gh * 0.27f - flameH * 0.62f},
                                 {255, 210, 35, 235});
                }
            };
            if (highlighted) {
                DrawEllipse(static_cast<int>(gx + gw * 0.5f),
                            static_cast<int>(gy + gh * 0.58f),
                            gw * 0.72f, gh * 0.58f, {255, 72, 0, 34});
                DrawEllipse(static_cast<int>(gx + gw * 0.5f),
                            static_cast<int>(gy + gh * 0.68f),
                            gw * 0.48f, gh * 0.4f, {255, 154, 0, 42});
            }
            DrawTexturePro(gTex, src, {gx, gy, gw, gh}, {0, 0}, 0.0f, tint);
            drawFlames();
            DrawUiText(label, gx + gw * 0.5f - 30.0f, gy - 18.0f,
                       highlighted ? 16 : 14, labelColor, true);
        }
    };
    if (track && !race.raceFinished) {
        if (!race.bestLapGhost.empty()) {
            drawGhost(race.bestLapGhost, race.sprites, {125, 211, 252, 130},
                      {125, 211, 252, 195}, "GHOST", false);
        }
        if (!race.globalBestLapGhost.empty() &&
            race.globalBestGhostKey != race.activeRecordKey) {
            drawGhost(race.globalBestLapGhost, race.globalBestGhostSprites,
                      {251, 191, 36, 235}, {251, 191, 36, 255}, "REKORD", true);
        }
    }

    // Stín zůstává na zemi a při skoku se zmenšuje a bledne.
    float drawJumpY = std::min(race.jumpHeight, 210.0f);
    float jumpNorm = std::clamp(drawJumpY / 190.0f, 0.0f, 1.0f);
    float shadowScale = 1.0f - jumpNorm * 0.45f;
    unsigned char shadowAlpha = static_cast<unsigned char>(95.0f * (1.0f - jumpNorm * 0.55f));
    DrawEllipse(640 + static_cast<int>(bikeDrawPm * 2.0f), 644,
                static_cast<float>((race.wheelie || race.isJumping) ? 44 : 68) * shadowScale,
                16.0f * shadowScale, {0, 0, 0, shadowAlpha});

    auto drawMotoScaled = [&](Texture2D tex, int offX, int offY, int vx, int vy) {
        if (!tex.id) return;
        Rectangle src = {0, 0, static_cast<float>(tex.width), static_cast<float>(tex.height)};
        Rectangle dst = {(offX + bikeDrawPm) * 2.0f + vx, offY * 2.0f + vy - drawJumpY,
                         tex.width * 2.0f, tex.height * 2.0f};
        DrawTexturePro(tex, src, dst, {0, 0}, 0.0f, WHITE);
    };

    if (race.rychlost <= 0.5f) {
        drawMotoScaled(race.sprites.stopTex, race.sprites.stopOffX, race.sprites.stopOffY, 0, 0);
    } else if (race.isJumping) {
        drawMotoScaled(race.sprites.wheelie[std::clamp(poloha - 2, 0, 2)],
                       race.sprites.wheelOffX, race.sprites.wheelOffY + 10, 0, 0);
    } else if (race.wheelie) {
        drawMotoScaled(race.sprites.wheelie[poloha - 2], race.sprites.wheelOffX, race.sprites.wheelOffY + 14, vibX, vibY);
    } else {
        drawMotoScaled(race.sprites.lean[poloha], race.sprites.leanOffX, race.sprites.leanOffY, vibX, vibY);
    }

    for (const auto& sp : race.smokeParticles) {
        float t = std::clamp(1.0f - (sp.life / sp.maxLife), 0.0f, 1.0f);
        Color c = sp.col;
        c.a = static_cast<unsigned char>(sp.col.a * t);
        DrawCircleV({sp.x, sp.y}, sp.radius, c);
    }

    rlPopMatrix();

    DrawRaceHud(race, moto, track, mouseHD, soundMuted);

    // Výsledková obrazovka po dokončení Časovky na 3 kola.
    if (race.raceFinished) {
        DrawRectangle(0, 0, VIRT_W, VIRT_H, {10, 14, 22, 190});
        Rectangle card = {350, 190, 580, 440};
        DrawRectangleRounded(card, 0.08f, 10, {22, 28, 38, 250});
        DrawRectangleRoundedLinesEx(card, 0.08f, 10, 2.5f, race.newTotalRecord ? Color{34, 197, 94, 255} : UI_ACCENT_2);
        DrawUiTextCentered("ČASOVKA DOKONČENA!", {card.x, card.y + 28, card.width, 46}, 38, UI_TEXT_MAIN, true);
        if (race.newTotalRecord) {
            DrawRectangleRounded({card.x + 140, card.y + 84, 300, 34}, 0.4f, 6, {34, 197, 94, 235});
            DrawUiTextCentered("NOVÝ REKORD 3 KOL!", {card.x + 140, card.y + 84, 300, 34}, 19, UI_BG_DARK, true);
        }
        DrawUiTextCentered(TextFormat("Celkový čas (%d kola):  %s", race.targetLaps, FormatLapTime(race.totalFinishTime)),
                           {card.x, card.y + 140, card.width, 36}, 26, UI_ACCENT_2, true);
        DrawUiTextCentered(TextFormat("Rekord časovky:  %s", FormatLapTime(race.savedBestTotal)),
                           {card.x, card.y + 182, card.width, 30}, 20, UI_TEXT_MUTED);
        DrawUiTextCentered(TextFormat("Nejlepší kolo:  %s", FormatLapTime(race.bestLapTime)),
                           {card.x, card.y + 220, card.width, 32}, 22, Color{74, 222, 128, 255}, true);
        int avgKmh = 0;
        if (track && track->TotalLengthKm() > 0.0f && race.totalFinishTime > 0.0) {
            avgKmh = static_cast<int>(std::round((track->TotalLengthKm() * race.targetLaps) / (race.totalFinishTime / 3600.0)));
        }
        DrawUiTextCentered(TextFormat("Max: %d km/h  |  Průměr: %d km/h",
                                      static_cast<int>(std::round(race.maxSpeedKmh)), avgKmh),
                           {card.x, card.y + 258, card.width, 30}, 21, UI_TEXT_MAIN);
        DrawLineEx({card.x + 48, card.y + 306}, {card.x + card.width - 48, card.y + 306}, 1.5f, {51, 65, 85, 255});
        DrawUiTextCentered("R  –  Jet časovku znovu (s Ghostem)", {card.x, card.y + 324, card.width, 30}, 21, UI_TEXT_MAIN, true);
        DrawUiTextCentered("ENTER / SPACE  –  Pokračovat volnou jízdou", {card.x, card.y + 358, card.width, 30}, 20, UI_ACCENT_2);
        DrawUiTextCentered("ESC  –  Zpět do detailu motocyklu", {card.x, card.y + 392, card.width, 30}, 20, UI_TEXT_MUTED);
        return;
    }

    // Překryvné okno pauzy (klávesa P).
    if (race.paused) {
        DrawRectangle(0, 0, VIRT_W, VIRT_H, {10, 14, 22, 175});
        Rectangle card = {390, 236, 500, 356};
        DrawRectangleRounded(card, 0.08f, 10, {22, 28, 38, 248});
        DrawRectangleRoundedLinesEx(card, 0.08f, 10, 2.0f, UI_ACCENT);
        DrawUiTextCentered("PAUZA", {card.x, card.y + 26, card.width, 48}, 42, UI_TEXT_MAIN, true);
        DrawUiTextCentered("P  –  Pokračovat v jízdě", {card.x, card.y + 98, card.width, 32}, 22, Color{74, 222, 128, 255}, true);
        DrawUiTextCentered(race.autoShift ? "A  –  Řazení: Automatické" : "A  –  Řazení: Manuální",
                           {card.x, card.y + 136, card.width, 32}, 21, UI_ACCENT_2, true);
        DrawUiTextCentered("R  –  Restartovat jízdu", {card.x, card.y + 174, card.width, 32}, 22, UI_TEXT_MAIN);
        DrawUiTextCentered("ESC  –  Zpět do menu", {card.x, card.y + 212, card.width, 32}, 22, UI_TEXT_MUTED);
        DrawLineEx({card.x + 48, card.y + 260}, {card.x + card.width - 48, card.y + 260}, 1.5f, {51, 65, 85, 255});
        DrawUiTextCentered("Myš: pohyb = náklon, LMB/RMB = plyn/brzda", {card.x, card.y + 278, card.width, 24}, 17, UI_ACCENT_2);
        DrawUiTextCentered("Šipky: vlevo/vpravo náklon, nahoru/dolů plyn/brzda", {card.x, card.y + 306, card.width, 22}, 15, UI_TEXT_MUTED);
        DrawUiTextCentered("W/S: řazení | SPACE: wheelie | A: auto/man | P: pauza", {card.x, card.y + 328, card.width, 22}, 14, UI_TEXT_MUTED);
    }
}
