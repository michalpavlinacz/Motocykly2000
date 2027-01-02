#pragma once
#include <string>
#include <unordered_map>
#include <vector>
#include "audio.hpp"
#include "moto.hpp"
#include "raylib.h"

// Částice kouře a jisker při přehřátí nebo zničení motoru.
struct SmokeParticle {
    float x, y, vx, vy, radius, life, maxLife;
    Color col;
};

// Vzorek pozice pro vykreslení ducha (Ghost) nejlepšího kola.
struct GhostSample {
    float time = 0.0f;    // Čas od začátku kola [s]
    float posKm = 0.0f;   // Pozice v rámci kola [km]
    float pm = 0.0f;      // Příčná odchylka od středu silnice
    int poloha = 3;       // Index spritu náklonu [0..6]
    bool wheelie = false; // Jízda po zadním kole
};

// Kompletní stav probíhající jízdy na trati.
struct RaceState {
    CategorySprites sprites;
    float rychlost     = 0.0f;  // Aktuální rychlost [km/h]
    float otacky       = 0.0f;  // Aktuální otáčky motoru [ot/min]
    int stupen         = 0;     // Zařazený stupeň (0 = neutrál N)
    int bstupen        = 0;     // Stupeň z minulého snímku (pro detekci přeřazení)
    bool wheelie       = false; // Jízda po zadním kole
    bool launchSlip    = false; // Prokluz spojky při ostrém startu z neutrálu
    float pm           = 0.0f;  // Příčná odchylka motorky od středu silnice (v původních px)
    float km           = 0.0f;  // Ujetá vzdálenost [km]
    float roadScroll   = 0.0f;  // Fáze animace pruhů vozovky [0..1)
    float currentCurve = 0.0f;  // Aktuální zakřivení zatáčky pod motorkou
    float currentSlope = 0.0f;  // Aktuální sklon vozovky (> 0 do kopce, < 0 z kopce)
    float horizonPan   = 0.0f;  // Horizontální posun slunce a kopců na pozadí
    double raceStartTime = 0.0;
    int currentLap       = 1;
    double lapStartTime  = 0.0;
    double lastLapTime   = 0.0;
    double bestLapTime   = 0.0;
    float maxSpeedKmh    = 0.0f;
    float currentLapMaxSpeedKmh = 0.0f;
    float lapBannerTimer = 0.0f;
    bool lapBannerIsBest = false;
    float speedNeutral = 0.0f;  // Setrvačná rychlost při jízdě na neutrál

    std::vector<SmokeParticle> smokeParticles;
    float neutralMaxRpmTimer = 0.0f; // Čítač přetáčení motoru na neutrál (po 10 s se motor zničí)
    float smokeSpawnTimer    = 0.0f;
    float launchSmokeTimer   = 0.0f; // Čítač kouře od zadního kola při ostrém startu
    float dirtSpawnTimer     = 0.0f; // Čítač drnů a prachu při jízdě po trávě
    float brakeSmokeTimer    = 0.0f; // Čítač kouře při tvrdém brzdění
    float overRevTimer       = 0.0f; // Prokluz zadního kola při podřazení do přetočení
    bool engineDestroyed     = false;
    bool onCrossing          = false; // Detekce nájezdu na železniční přejezd (pro zvuk drncání)
    float trainHitCooldown   = 0.0f;  // Ochrana proti opakované srážce s vlakem v jednom snímku
    bool isJumping           = false; // Skok přes koleje a jedoucí vlak
    float jumpHeight         = 0.0f;  // Výška skoku nad vozovkou [px]
    float jumpVel            = 0.0f;  // Svislá rychlost skoku [px/s]
    bool jumpedOverTrain     = false; // Zda hráč v tomto skoku úspěšně přeskočil vlak
    float jumpBannerTimer    = 0.0f;  // Časovač oslavného banneru "SKOK PŘES VLAK!"

    // Režim Časovka na 3 kola, trvalé rekordy a Ghost nejlepšího kola modelu i tratě
    bool timeAttackMode      = false;
    int targetLaps           = 3;
    bool raceFinished        = false;
    double totalFinishTime   = 0.0;
    double savedBestLap      = 0.0;
    float savedBestLapMaxSpeedKmh = 0.0f;
    double savedBestTotal    = 0.0;
    bool newTotalRecord      = false;
    std::vector<GhostSample> currentLapGhost;
    std::vector<GhostSample> bestLapGhost;
    std::vector<GhostSample> globalBestLapGhost;
    std::unordered_map<std::string, std::vector<GhostSample>> ghostByKey;
    std::string activeRecordKey;
    std::string globalBestGhostKey;
    std::string globalBestGhostModel;
    int globalBestGhostType = 0;
    CategorySprites globalBestGhostSprites;
    float ghostSampleTimer   = 0.0f;

    bool paused      = false; // Herní pauza (klávesa P)
    bool autoShift   = true;  // Režim automatického řazení (výchozí zapnuto, klávesa A)
    float autoShiftCooldown = 0.0f; // Hystereze proti rychlému přepínání stupňů
    bool useKeySteer = false; // Aktivní řízení klávesnicí (šipky vlevo/vpravo)
    float keySteer   = 0.0f;  // Plynulé natočení řídítek z klávesnice [-1..1]
    float lastMouseX = -1.0f; // Poslední pozice myši pro automatické přepnutí ovládání
    float cameraRoll = 0.0f;  // Jemné naklopení kamery v ostrých zatáčkách [stupně]
};

// Přehled rekordů pro vybranou trať a aktuální motocykl (pro zobrazení v SUBMENU).
struct TrackRecordSummary {
    double modelBestLap = 0.0;
    double trackBestLap = 0.0;
    std::string trackBestModel;
};

struct TrackLapRecord {
    std::string model;
    double bestLap = 0.0;
    float maxSpeedKmh = 0.0f;
};

TrackRecordSummary GetTrackRecordSummary(const TrackInfo* track, const MotoData& moto);
std::vector<TrackLapRecord> GetTrackLapRecords(const TrackInfo* track);

// Inicializuje stav jízdy, načte sprity a uložené Ghosty/rekordy a nastaví režim Časovky.
void InitRace(RaceState& race, const MotoData& moto, EngineAudio& audio,
              const TrackInfo* track = nullptr, bool timeAttack = false);

// Aktualizuje fyziku, řízení, wheelie, přehřátí motoru, pozici na trati a zvuk.
// Vrací true, pokud hráč stiskl ESC a chce se vrátit do detailu motocyklu.
bool UpdateRace(RaceState& race, const MotoData& moto, const TrackInfo* track,
                Vector2 mouseHD, float dt, bool soundMuted, EngineAudio& audio);

// Vykreslí oblohu, pseudo-3D vozovku, patníky, motocykl, kouř a spodní přístrojovou desku.
void DrawRace(const RaceState& race, const MotoData& moto, const TrackInfo* track,
              Vector2 mouseHD, bool soundMuted);
