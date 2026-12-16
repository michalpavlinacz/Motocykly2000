#pragma once
#include <array>
#include <string>
#include <vector>
#include "audio.hpp"
#include "moto.hpp"
#include "race.hpp"
#include "raylib.h"

// Hlavní obrazovky (stavy) aplikace.
enum class AppState { DEMO, MENU, SUBMENU, RACE, SCREENSAVER };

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

    // Spořič obrazovky (SCREENSAVER)
    struct LinePoint { float x, y, angle; };
    std::array<LinePoint, 6> spPoints{};
    std::array<Color, 3> spColors{};

    // Jízda (RACE)
    RaceState race;
    bool soundMuted = false;
    bool showHelpModal = false;
    bool showParamsModal = false;

    void Init();
    void Shutdown();
    void UpdateAndDraw();

    void EnterMenu();
    void EnterSubmenu(const std::string& brandFolder, const std::string& modelFolder);
    void EnterRace();
    void EnterScreensaver();
};
