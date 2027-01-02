#pragma once
#include <array>
#include <string>
#include <vector>
#include "audio.hpp"
#include "moto.hpp"
#include "race.hpp"
#include "raylib.h"

// Hlavní obrazovky (stavy) aplikace.
enum class AppState { DEMO, MENU, SUBMENU, RACE, SCREENSAVER, MANAGE_MOTO };

// Stav grafické obrazovky pro správu katalogu (přidání / smazání motocyklu).
struct ManageMotoState {
    int tab = 0; // 0 = Přidat, 1 = Smazat
    int activeField = -1;

    std::string znacka;
    bool customBrand = false;
    std::string model;
    std::string fileStem;
    bool stemEditedManually = false;

    int typ_m = 2; // 1 = Chopper, 2 = Silniční, 3 = Cross
    int poc_p = 6;
    std::string primStr = "2.00";
    std::string sekStr  = "2.00";
    std::array<std::string, 12> prevodStr = {
        "2.90", "2.05", "1.65", "1.37", "1.20", "1.08",
        "0.98", "0.90", "0.85", "0.80", "0.75", "0.70"
    };
    std::string cOtStr   = "10000";
    std::string maxOtStr = "11500";
    int sirka_pneu = 180;
    int proc_vyska = 55;
    int vel_kola   = 17;
    std::string infText;

    std::string statusMsg;
    bool statusIsError = false;

    struct Entry { std::string brand; std::string model; };
    std::vector<Entry> deleteEntries;
    int deleteSelectedIdx = -1;
    int deleteScroll = 0;
    bool confirmDelete = false;
};

// Centrální kontext aplikace sdílený napříč obrazovkami a hlavní smyčkou.
struct AppContext {
    EngineAudio audio;
    Camera2D cam{};
    AppState state = AppState::DEMO;
    bool shouldExit = false;

    // Úvodní prezentace (DEMO)
    int demoSlide = 1;
    double demoTimer = 0.0;
    double demoStartTime = -1.0;
    Texture2D demoTex{};

    // Hlavní menu (katalog)
    std::vector<std::string> znacky;
    int selectedBrandIdx = -1;
    std::vector<std::string> modelyZnacky;
    Texture2D menuLogoTex{};
    double idleTimer = 0.0;
    Vector2 lastMouse{};

    // Výběr tratě a detail motocyklu (SUBMENU)
    std::vector<TrackInfo> tracks;
    int selectedTrackIdx = 0;
    MotoData currentMoto;
    std::vector<std::string> currentInfLines;
    Texture2D subMotoTex{};
    std::vector<TrackLapRecord> trackLapRecords;
    int trackRecordsScroll = 0;

    // Spořič obrazovky (SCREENSAVER)
    struct LinePoint { float x, y, angle; };
    std::array<LinePoint, 6> spPoints{};
    std::array<Color, 3> spColors{};

    // Jízda (RACE)
    RaceState race;
    bool timeAttackMode = false;
    bool soundMuted = false;
    bool showHelpModal = false;
    bool showParamsModal = false;
    bool showTrackRecordsModal = false;

    // Správa motocyklů (MANAGE_MOTO)
    ManageMotoState manage;

    void Init();
    void Shutdown();
    void UpdateAndDraw();

    void EnterMenu();
    void EnterSubmenu(const std::string& brandFolder, const std::string& modelFolder);
    void EnterRace();
    void EnterScreensaver();
    void EnterManageMoto();
};
