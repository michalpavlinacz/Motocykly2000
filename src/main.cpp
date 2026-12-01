#include "engine.hpp"

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#endif

enum class AppState { DEMO, MENU, SUBMENU, RACE, SCREENSAVER };

struct AppContext {
    EngineAudio audio;
    Camera2D cam{};
    AppState state = AppState::DEMO;
    bool shouldExit = false;

    int demoSlide = 1;
    double demoTimer = 0.0;
    double demoStartTime = -1.0;
    Texture2D demoTex{};

    std::vector<std::string> znacky;
    int selectedBrandIdx = -1;
    std::vector<std::string> modelyZnacky;
    Texture2D menuLogoTex{};
    double idleTimer = 0.0;
    Vector2 lastMouse{};

    std::vector<TrackInfo> tracks;
    int selectedTrackIdx = 0;

    MotoData currentMoto;
    std::vector<std::string> currentInfLines;
    Texture2D subMotoTex{};

    struct LinePoint { float x, y, angle; };
    std::array<LinePoint, 6> spPoints{};
    std::array<Color, 3> spColors{};

    CategorySprites raceSprites;
    float rychlost = 0.0f;
    float otacky   = 0.0f;
    int stupen     = 0;
    int bstupen    = 0;
    bool wheelie   = false;
    float pm       = 0.0f;
    float km       = 0.0f;
    float roadScroll = 0.0f;
    float currentCurve = 0.0f;
    float horizonPan   = 0.0f;
    double raceStartTime = 0.0;
    float speedNeutral   = 0.0f;
    bool soundMuted      = false;
    bool showHelpModal   = false;

    struct SmokeParticle {
        float x, y, vx, vy, radius, life, maxLife;
        Color col;
    };
    std::vector<SmokeParticle> smokeParticles;
    float neutralMaxRpmTimer = 0.0f;
    float smokeSpawnTimer    = 0.0f;
    bool engineDestroyed     = false;

    void EnterMenu() {
        znacky = ReadLines("znacky.ini");
        selectedBrandIdx = -1;
        modelyZnacky.clear();
        SafeUnloadTexture(menuLogoTex);
        const char* logos[3] = {"yam.bmp", "hanzlik.bmp", "stojka.bmp"};
        menuLogoTex = LoadBmp16(logos[GetRandomValue(0, 2)]);
        idleTimer = GetTime();
        state = AppState::MENU;
    }

    void EnterSubmenu(const std::string& datFile) {
        if (!LoadMotoData(datFile, currentMoto)) return;
        currentInfLines = ReadLines(currentMoto.fileStem + ".inf");
        SafeUnloadTexture(subMotoTex);
        subMotoTex = LoadBmp16(currentMoto.fileStem + ".bmp");
        if (!subMotoTex.id) subMotoTex = LoadBmp16("default.bmp");
        state = AppState::SUBMENU;
    }

    void EnterRace() {
        LoadVgaPalette("barvy.pal");
        raceSprites.Unload();
        raceSprites.Load(currentMoto.typ_m);

        rychlost = 0.0f;
        otacky   = 0.0f;
        stupen   = 0;
        bstupen  = 0;
        wheelie  = false;
        pm       = 0.0f;
        km       = 0.0f;
        roadScroll = 0.0f;
        currentCurve = 0.0f;
        horizonPan   = 0.0f;
        speedNeutral = 0.0f;
        neutralMaxRpmTimer = 0.0f;
        smokeSpawnTimer    = 0.0f;
        engineDestroyed    = false;
        smokeParticles.clear();
        audio.breakdownTimeLeft = 0.0f;
        raceStartTime = GetTime();
        state = AppState::RACE;
    }

    void EnterScreensaver() {
        for (int i = 0; i < 6; ++i) {
            spPoints[i] = {
                static_cast<float>(GetRandomValue(20, VIRT_W - 20)),
                static_cast<float>(GetRandomValue(20, VIRT_H - 20)),
                GetRandomValue(0, 6283) / 1000.0f
            };
        }
        spColors = {UI_ACCENT, UI_ACCENT_2, {74, 222, 128, 255}};
        state = AppState::SCREENSAVER;
    }

    void Init() {
        SetConfigFlags(FLAG_WINDOW_RESIZABLE);
#ifdef __EMSCRIPTEN__
        int initW = EM_ASM_INT({ return window.innerWidth; });
        int initH = EM_ASM_INT({ return window.innerHeight; });
        InitWindow(initW > 0 ? initW : WIN_W, initH > 0 ? initH : WIN_H, "Motocykly 2000 - HD Edition");
#else
        InitWindow(WIN_W, WIN_H, "Motocykly 2000 - HD Edition");
        SetTargetFPS(60);
#endif
        SetExitKey(KEY_NULL);

        InitUiFonts();
        audio.Init();
        cam.zoom = 1.0f;

        demoTex = LoadBmp16("1dem.bmp");
        znacky = ReadLines("znacky.ini");
        idleTimer = GetTime();
        lastMouse = GetMousePosition();
        tracks = DiscoverTracks();
    }

    void UpdateAndDraw() {
        float dt = std::clamp(GetFrameTime(), 0.0f, 0.05f);
        float dt60 = dt * 60.0f;

        float scale = std::min(static_cast<float>(GetScreenWidth()) / VIRT_W,
                               static_cast<float>(GetScreenHeight()) / VIRT_H);
        float offsetX = (GetScreenWidth() - VIRT_W * scale) * 0.5f;
        float offsetY = (GetScreenHeight() - VIRT_H * scale) * 0.5f;

        Vector2 rawMouse = GetMousePosition();
        int mxHD = std::clamp(static_cast<int>((rawMouse.x - offsetX) / scale), 0, VIRT_W - 1);
        int myHD = std::clamp(static_cast<int>((rawMouse.y - offsetY) / scale), 0, VIRT_H - 1);
        int mx   = mxHD / 2;
        int my   = myHD / 2;

        if (IsKeyPressed(KEY_M)) soundMuted = !soundMuted;

        if (state == AppState::DEMO) {
            if (demoStartTime < 0.0) {
                demoStartTime = GetTime();
                demoTimer = demoStartTime;
            }
            audio.UpdateIntro(static_cast<float>(GetTime() - demoStartTime), !soundMuted);

            if (GetKeyPressed() != 0 || IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                SafeUnloadTexture(demoTex);
                if (!soundMuted) audio.Beep(880.0f, 0.04f);
                EnterMenu();
            } else if (GetTime() - demoTimer > 1.2) {
                demoTimer = GetTime();
                demoSlide++;
                if (demoSlide > 4) {
                    SafeUnloadTexture(demoTex);
                    EnterMenu();
                } else {
                    SafeUnloadTexture(demoTex);
                    demoTex = LoadBmp16(std::to_string(demoSlide) + "dem.bmp");
                }
            }
        }
        else if (state == AppState::MENU) {
            audio.Update(0.0f, false, !soundMuted);

            if (IsKeyPressed(KEY_F1) || IsKeyPressed(KEY_H)) {
                showHelpModal = !showHelpModal;
                if (!soundMuted) audio.Beep(880.0f, 0.04f);
            }

            if (showHelpModal) {
                if (IsKeyPressed(KEY_ESCAPE) || IsMouseButtonPressed(MOUSE_LEFT_BUTTON) || IsMouseButtonPressed(MOUSE_RIGHT_BUTTON)) {
                    showHelpModal = false;
                    if (!soundMuted) audio.Beep(440.0f, 0.04f);
                }
            } else {
#ifndef __EMSCRIPTEN__
                if (IsKeyPressed(KEY_ESCAPE)) shouldExit = true;
#endif

                if (rawMouse.x != lastMouse.x || rawMouse.y != lastMouse.y || IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    idleTimer = GetTime();
                    lastMouse = rawMouse;
                } else if (GetTime() - idleTimer > 30.0) {
                    EnterScreensaver();
                }

                if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    if (mx >= 475 && mx <= 545 && my >= 8 && my <= 30) {
                        showHelpModal = true;
                        if (!soundMuted) audio.Beep(880.0f, 0.04f);
                    }
#ifndef __EMSCRIPTEN__
                    if (mx >= 605 && mx <= 630 && my >= 8 && my <= 30) shouldExit = true;
                    if (mx >= 435 && mx <= 625 && my >= 425 && my <= 460) {
                        if (!soundMuted) audio.Beep(880.0f, 0.045f);
                        SpravaMotocykluKonzole();
                        EnterMenu();
                    }
#endif
                    if (mx >= 20 && mx <= 194 && my >= 48) {
                        int k = (my - 48) / 24;
                        if (k >= 0 && k < static_cast<int>(znacky.size())) {
                            selectedBrandIdx = k;
                            if (!soundMuted) audio.Beep(880.0f, 0.04f);
                            modelyZnacky = ReadLines(znacky[k] + ".txt");
                        }
                    }
                    if (selectedBrandIdx >= 0 && mx >= 216 && mx <= 418 && my >= 48) {
                        int l = (my - 48) / 24;
                        if (l >= 0 && l < static_cast<int>(modelyZnacky.size())) {
                            if (!soundMuted) audio.Beep(1046.0f, 0.05f);
                            EnterSubmenu(modelyZnacky[l] + ".dat");
                        }
                    }
                }
            }
        }
        else if (state == AppState::SUBMENU) {
            audio.Update(0.0f, false, !soundMuted);
            if (IsKeyPressed(KEY_ESCAPE) || IsMouseButtonPressed(MOUSE_RIGHT_BUTTON)) {
                if (!soundMuted) audio.Beep(440.0f, 0.045f);
                EnterMenu();
            }
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                if (mx >= 442 && mx <= 626 && my >= 425 && my <= 465) {
                    if (!soundMuted) audio.Beep(1175.0f, 0.07f);
                    EnterRace();
                }
                bool prevModel = (mx >= 452 && mx <= 528 && my >= 158 && my <= 176);
                bool nextModel = (mx >= 540 && mx <= 616 && my >= 158 && my <= 176);
                if ((prevModel || nextModel) && modelyZnacky.size() > 1) {
                    int idx = 0;
                    for (size_t i = 0; i < modelyZnacky.size(); ++i) {
                        if (ToUpper(modelyZnacky[i]) == ToUpper(currentMoto.fileStem)) {
                            idx = static_cast<int>(i);
                            break;
                        }
                    }
                    idx += prevModel ? -1 : 1;
                    if (idx < 0) idx = static_cast<int>(modelyZnacky.size()) - 1;
                    if (idx >= static_cast<int>(modelyZnacky.size())) idx = 0;
                    if (!soundMuted) audio.Beep(740.0f, 0.035f);
                    EnterSubmenu(modelyZnacky[idx] + ".dat");
                }

                bool prevTrack = (mx >= 452 && mx <= 528 && my >= 292 && my <= 310);
                bool nextTrack = (mx >= 540 && mx <= 616 && my >= 292 && my <= 310);
                if ((prevTrack || nextTrack) && tracks.size() > 1) {
                    selectedTrackIdx += prevTrack ? -1 : 1;
                    if (selectedTrackIdx < 0) selectedTrackIdx = static_cast<int>(tracks.size()) - 1;
                    if (selectedTrackIdx >= static_cast<int>(tracks.size())) selectedTrackIdx = 0;
                    if (!soundMuted) audio.Beep(740.0f, 0.035f);
                }
            }
        }
        else if (state == AppState::SCREENSAVER) {
            audio.Update(0.0f, false, false);
            if (GetKeyPressed() != 0 || IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                EnterMenu();
            }
            for (int p = 0; p < 6; ++p) {
                spPoints[p].x += std::cos(spPoints[p].angle) * 5.0f * dt60;
                spPoints[p].y -= std::sin(spPoints[p].angle) * 5.0f * dt60;
                if (spPoints[p].x <= 0 || spPoints[p].x >= VIRT_W) {
                    spPoints[p].angle = PI - spPoints[p].angle;
                    spPoints[p].x = std::clamp(spPoints[p].x, 1.0f, static_cast<float>(VIRT_W - 1));
                }
                if (spPoints[p].y <= 0 || spPoints[p].y >= VIRT_H) {
                    spPoints[p].angle = -spPoints[p].angle;
                    spPoints[p].y = std::clamp(spPoints[p].y, 1.0f, static_cast<float>(VIRT_H - 1));
                }
            }
        }
        else if (state == AppState::RACE) {
            if (IsKeyPressed(KEY_ESCAPE)) {
                audio.breakdownTimeLeft = 0.0f;
                audio.Update(0.0f, false, false);
                raceSprites.Unload();
                EnterSubmenu(currentMoto.fileStem + ".dat");
            }
            if (engineDestroyed && IsKeyPressed(KEY_R)) {
                EnterRace();
            }

            bool lmb = IsMouseButtonDown(MOUSE_LEFT_BUTTON);
            bool rmb = IsMouseButtonDown(MOUSE_RIGHT_BUTTON);
            bool lmbPressed = IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
            bool rmbPressed = IsMouseButtonPressed(MOUSE_RIGHT_BUTTON);

            float plus_ot = (currentMoto.c_ot / 70.0f) * 0.45f * dt60;

            bool shiftUp   = (lmb && rmbPressed) || IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W);
            bool shiftDown = (rmb && lmbPressed) || IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S);

            if (!engineDestroyed && stupen == 0 && shiftUp && otacky > currentMoto.c_ot * 0.65f) {
                wheelie = true;
                otacky = currentMoto.c_ot * 0.80f;
            }

            if (shiftUp) stupen++;
            if (shiftDown) stupen--;
            stupen = std::clamp(stupen, 0, currentMoto.poc_p);

            bool gasOn = !engineDestroyed && lmb && (!rmb || wheelie);
            if (gasOn) {
                if (stupen == 0) {
                    otacky += 2.0f * plus_ot;
                } else {
                    if (otacky <= currentMoto.c_ot * 0.25f) otacky += plus_ot * 2.1f / (stupen + 1);
                    else if (otacky <= currentMoto.c_ot * 0.50f) otacky += plus_ot * 1.8f / (stupen + 1);
                    else if (otacky < currentMoto.c_ot * 0.75f) otacky += plus_ot * 2.1f / (stupen + 1);
                    else if (otacky < currentMoto.c_ot * 0.875f) otacky += plus_ot * 1.4f / (stupen + 1);
                    else otacky += plus_ot * 0.6f / (stupen + 1);
                }
            } else if (engineDestroyed) {
                otacky -= std::max(250.0f, static_cast<float>(currentMoto.max_ot) * 1.8f) * dt;
            } else {
                otacky -= 6.0f * 0.45f * dt60;
            }

            if (rmb && !lmb && stupen != 0) {
                rychlost = std::max(0.0f, rychlost - 1.5f * dt60);
                if (currentMoto.konst[stupen] > 0.0f) otacky = rychlost / currentMoto.konst[stupen];
            }

            if (stupen == 1 && rmb && !lmb) speedNeutral = otacky * currentMoto.konst[1];

            if (bstupen != stupen && stupen > 0 && currentMoto.konst[stupen] > 0.0f) {
                if (!(bstupen == 0 && stupen == 1 && wheelie)) {
                    otacky = rychlost / currentMoto.konst[stupen];
                }
            }

            float maxNeutralRpm = static_cast<float>(std::max(currentMoto.max_ot, currentMoto.c_ot));

            if (stupen == 0) {
                if (engineDestroyed) {
                    otacky = std::max(0.0f, otacky);
                    if (rmb) speedNeutral -= 2.5f * dt60;
                    speedNeutral = std::max(0.0f, speedNeutral - 0.6f * dt60);
                    rychlost = speedNeutral;
                } else {
                    float idleRpm = currentMoto.c_ot / 11.1f;
                    if (otacky <= idleRpm) otacky = idleRpm;
                    else if (!lmb) otacky -= 2.0f * plus_ot;
                    otacky = std::clamp(otacky, idleRpm, maxNeutralRpm);

                    if (rmb) speedNeutral -= 2.5f * dt60;
                    speedNeutral = std::max(0.0f, speedNeutral - 0.5f * dt60);
                    rychlost = speedNeutral;
                }
            } else {
                if (engineDestroyed) {
                    rychlost = std::max(0.0f, rychlost - (rmb ? 2.0f : 0.45f) * dt60);
                    otacky = (currentMoto.konst[stupen] > 0.0f) ? (rychlost / currentMoto.konst[stupen]) : 0.0f;
                } else {
                    otacky = std::clamp(otacky, 0.0f, static_cast<float>(currentMoto.c_ot));
                    rychlost = otacky * currentMoto.konst[stupen];
                    if (bstupen == 0 && stupen == 1 && rychlost < 10.0f) {
                        rychlost = 10.0f;
                        otacky = rychlost / currentMoto.konst[1];
                    }
                }
            }

            auto spawnSmoke = [&](float ox, float oy, Color c, float baseRad, float lifeMax, float vxSpread, float vyMin, float vyMax) {
                if (smokeParticles.size() >= 110) return;
                SmokeParticle sp{};
                sp.x = ox + static_cast<float>(GetRandomValue(-14, 14));
                sp.y = oy + static_cast<float>(GetRandomValue(-8, 8));
                sp.vx = static_cast<float>(GetRandomValue(static_cast<int>(-vxSpread), static_cast<int>(vxSpread))) - currentCurve * 25.0f;
                sp.vy = -static_cast<float>(GetRandomValue(static_cast<int>(vyMin), static_cast<int>(vyMax)));
                sp.radius = baseRad + static_cast<float>(GetRandomValue(0, 6));
                sp.life = 0.0f;
                sp.maxLife = lifeMax;
                sp.col = c;
                smokeParticles.push_back(sp);
            };

            float engX = 640.0f + pm * 2.0f;
            float engY = 538.0f;

            if (!engineDestroyed && stupen == 0 && lmb && otacky >= maxNeutralRpm * 0.99f) {
                neutralMaxRpmTimer += dt;
                if (neutralMaxRpmTimer >= 10.0f) {
                    engineDestroyed = true;
                    wheelie = false;
                    audio.TriggerBreakdown();
                    for (int i = 0; i < 22; ++i) {
                        Color puff = (i < 6) ? Color{251, 146, 60, 220} : Color{75, 85, 99, 210};
                        spawnSmoke(engX, engY, puff, 12.0f, 1.4f + (i % 5) * 0.25f, 85.0f, 65.0f, 165.0f);
                    }
                }
            } else if (!engineDestroyed) {
                neutralMaxRpmTimer = std::max(0.0f, neutralMaxRpmTimer - dt * 1.5f);
            }

            if (engineDestroyed) {
                smokeSpawnTimer += dt;
                if (smokeSpawnTimer >= 0.055f) {
                    smokeSpawnTimer = 0.0f;
                    Color soot = (GetRandomValue(0, 2) == 0) ? Color{55, 65, 81, 195} : Color{100, 116, 139, 185};
                    spawnSmoke(engX, engY, soot, 10.0f, 1.8f, 35.0f, 55.0f, 105.0f);
                }
            } else if (neutralMaxRpmTimer >= 4.0f) {
                smokeSpawnTimer += dt;
                if (smokeSpawnTimer >= 0.14f) {
                    smokeSpawnTimer = 0.0f;
                    spawnSmoke(engX, engY, {203, 213, 225, 130}, 7.0f, 1.0f, 22.0f, 45.0f, 80.0f);
                }
            }

            for (size_t i = 0; i < smokeParticles.size();) {
                smokeParticles[i].x += smokeParticles[i].vx * dt;
                smokeParticles[i].y += smokeParticles[i].vy * dt;
                smokeParticles[i].radius += 16.0f * dt;
                smokeParticles[i].life += dt;
                if (smokeParticles[i].life >= smokeParticles[i].maxLife) {
                    smokeParticles[i] = smokeParticles.back();
                    smokeParticles.pop_back();
                } else {
                    ++i;
                }
            }

            if (!engineDestroyed && IsKeyPressed(KEY_SPACE) && (stupen == 1 || stupen == 2) && lmb && otacky > currentMoto.c_ot * 0.30f) {
                wheelie = true;
            }

            if (wheelie) {
                if ((rmb && !lmb) || !lmb || otacky < currentMoto.c_ot * 0.25f || stupen == 0 || rychlost <= 0.5f) {
                    wheelie = false;
                }
            }

            float targetCurve = 0.0f;
            if (!tracks.empty()) {
                const auto& segs = tracks[selectedTrackIdx].segments;
                float totalLen = 0.0f;
                for (const auto& s : segs) totalLen += s.lengthKm;
                if (totalLen > 0.0f) {
                    float posInLap = std::fmod(km, totalLen);
                    float acc = 0.0f;
                    for (size_t si = 0; si < segs.size(); ++si) {
                        acc += segs[si].lengthKm;
                        if (posInLap <= acc) {
                            targetCurve = segs[si].curvature;
                            break;
                        }
                    }
                }
            }
            currentCurve += (targetCurve - currentCurve) * std::min(1.0f, dt * 3.0f);

            if (rychlost > 0.5f) {
                float steerInput = ((mx - 320.0f) / 36.0f) / (wheelie ? 2.2f : 1.0f);
                float centrifugal = currentCurve * (rychlost / 42.0f);
                pm += (steerInput - centrifugal) * dt60;
                horizonPan -= currentCurve * (rychlost / 95.0f) * dt60;

                if (std::abs(pm) > 160.0f) {
                    rychlost = std::max(0.0f, rychlost - 1.3f * dt60);
                    if (stupen != 0 && currentMoto.konst[stupen] > 0.0f) otacky = rychlost / currentMoto.konst[stupen];
                    wheelie = false;
                }
                pm = std::clamp(pm, -320.0f, 320.0f);
            }

            roadScroll += rychlost * dt * 0.03f;
            if (roadScroll >= 1.0f) roadScroll -= 1.0f;
            km += rychlost * (dt / 3600.0f);
            bstupen = stupen;

            audio.Update(otacky, gasOn, !soundMuted);
        }

        cam.offset = {offsetX, offsetY};
        cam.target = {0.0f, 0.0f};
        cam.rotation = 0.0f;
        cam.zoom = scale;

        BeginDrawing();
        ClearBackground(BLACK);
        BeginMode2D(cam);
        DrawRectangle(0, 0, VIRT_W, VIRT_H, UI_BG_DARK);

        if (state == AppState::DEMO) {
            DrawRectangleGradientV(0, 0, VIRT_W, VIRT_H, {15, 23, 42, 255}, {30, 41, 59, 255});
            DrawRectangleRounded({310, 120, 660, 430}, 0.08f, 12, UI_CARD_BG);
            if (demoTex.id) {
                DrawTexturePro(demoTex, {0, 0, (float)demoTex.width, (float)demoTex.height},
                               {330, 140, 620, 390}, {0, 0}, 0.0f, WHITE);
            }
            DrawUiTextCentered("Chcete slintat, nebo jezdit?..", {0, 40, VIRT_W, 50}, 42, UI_ACCENT_2, true);
            DrawUiTextCentered("MOTOCYKLY 2000", {0, 600, VIRT_W, 84}, 76, UI_TEXT_MAIN, true);
            DrawUiTextCentered("Klikněte nebo stiskněte klávesu", {0, 712, VIRT_W, 38}, 28, UI_TEXT_MUTED);
        }
        else if (state == AppState::MENU) {
            DrawRectangle(0, 0, VIRT_W, 72, {15, 18, 24, 255});
            DrawUiText("MOTOCYKLY 2000 // KATALOG", 32, 21, 30, UI_TEXT_MAIN, true);

            bool hoverHelp = (mx >= 475 && mx <= 545 && my >= 8 && my <= 30);
            DrawRectangleRounded({950, 16, 140, 44}, 0.25f, 6, (hoverHelp || showHelpModal) ? UI_ACCENT_2 : UI_CARD_BG);
            DrawUiTextCentered("Nápověda", {950, 16, 140, 44}, 22, (hoverHelp || showHelpModal) ? UI_BG_DARK : UI_TEXT_MAIN, true);
#ifdef __EMSCRIPTEN__
            DrawUiText(GetTimeString().c_str(), 1150, 22, 28, UI_TEXT_MUTED);
#else
            DrawUiText(GetTimeString().c_str(), 1110, 22, 28, UI_TEXT_MUTED);

            bool hoverClose = (mx >= 605 && mx <= 630 && my >= 8 && my <= 30);
            DrawRectangleRounded({1210, 16, 50, 44}, 0.25f, 6, hoverClose ? UI_ACCENT : UI_CARD_BG);
            DrawUiTextCentered("X", {1210, 16, 50, 44}, 24, UI_TEXT_MAIN, true);
#endif

            DrawRectangleRounded({28, 84, 372, 848}, 0.05f, 8, UI_CARD_BG);
            int y = 96;
            for (size_t i = 0; i < znacky.size(); ++i) {
                bool isSel = (static_cast<int>(i) == selectedBrandIdx);
                bool isHov = (mx >= 20 && mx <= 194 && my >= (y / 2) && my < (y / 2) + 23);
                if (isSel) DrawRectangleRounded({40, (float)y, 348, 44}, 0.2f, 6, UI_ACCENT);
                else if (isHov) DrawRectangleRounded({40, (float)y, 348, 44}, 0.2f, 6, UI_CARD_HOVER);

                DrawUiText(znacky[i].c_str(), 60, static_cast<float>(y + 8), 26, isSel ? WHITE : UI_TEXT_MAIN, isSel);
                y += 48;
            }

            DrawRectangleRounded({420, 84, 430, 848}, 0.05f, 8, UI_CARD_BG);
            if (selectedBrandIdx >= 0) {
                y = 96;
                for (const auto& mod : modelyZnacky) {
                    bool isHov = (mx >= 216 && mx <= 418 && my >= (y / 2) && my < (y / 2) + 23);
                    if (isHov) DrawRectangleRounded({432, (float)y, 404, 44}, 0.2f, 6, UI_ACCENT_2);
                    DrawUiText(mod.c_str(), 452, static_cast<float>(y + 8), 26, isHov ? UI_BG_DARK : UI_TEXT_MAIN, isHov);
                    y += 48;
                }
            } else {
                DrawUiTextCentered("Vyberte značku", {420, 84, 430, 848}, 28, UI_TEXT_MUTED);
            }

            DrawRectangleRounded({870, 84, 380, 440}, 0.05f, 8, UI_CARD_BG);
            if (menuLogoTex.id) {
                DrawTexturePro(menuLogoTex, {0, 0, (float)menuLogoTex.width, (float)menuLogoTex.height},
                               {890, 104, 340, 340}, {0, 0}, 0.0f, WHITE);
            }

            DrawRectangleRounded({870, 536, 380, 300}, 0.05f, 8, UI_CARD_BG);
            DrawUiText("JAK HRA FUNGUJE", 890, 550, 22, UI_ACCENT_2, true);
            DrawUiText("1. Vyber značku, model a trať", 890, 584, 20, UI_TEXT_MAIN);
            DrawUiText("2. LMB = plyn | RMB = brzda", 890, 612, 20, UI_TEXT_MUTED);
            DrawUiText("3. Řazení: W/S, šipky nebo", 890, 640, 20, UI_TEXT_MUTED);
            DrawUiText("   LMB+RMB nahoru / RMB+LMB dolů", 890, 666, 19, UI_TEXT_MUTED);
            DrawUiText("4. Myš vlevo/vpravo: náklon", 890, 694, 20, UI_TEXT_MUTED);
            DrawUiText("5. Wheelie: SPACE nebo z N >65%", 890, 722, 20, UI_ACCENT);
            DrawUiText("F1: Podrobný návod | M: Zvuk", 890, 796, 20, UI_ACCENT_2);

#ifdef __EMSCRIPTEN__
            DrawRectangleRounded({870, 850, 380, 70}, 0.2f, 8, UI_CARD_BG);
            DrawUiTextCentered("WEB EDICE // JEN PRO ČTENÍ", {870, 850, 380, 70}, 22, UI_TEXT_MUTED, true);
#else
            bool hoverAdd = (mx >= 435 && mx <= 625 && my >= 425 && my <= 460);
            DrawRectangleRounded({870, 850, 380, 70}, 0.2f, 8, hoverAdd ? UI_ACCENT_2 : UI_CARD_BG);
            DrawUiTextCentered("Správa motocyklů", {870, 850, 380, 70}, 26, hoverAdd ? UI_BG_DARK : UI_TEXT_MAIN, true);
#endif

            if (showHelpModal) {
                DrawRectangle(0, 0, VIRT_W, VIRT_H, {10, 12, 18, 225});
                DrawRectangleRounded({180, 90, 920, 780}, 0.04f, 10, UI_CARD_BG);
                DrawRectangleLinesEx({180, 90, 920, 780}, 2.0f, UI_ACCENT_2);
                DrawUiText("NÁVOD KE HŘE // MOTOCYKLY 2000 HD", 220, 120, 32, UI_ACCENT_2, true);
                DrawUiText("KATALOG A VÝBĚR TRATĚ", 220, 180, 22, UI_ACCENT, true);
                DrawUiText("- V levém sloupci zvolte značku, v prostředním konkrétní model.", 220, 212, 20, UI_TEXT_MAIN);
                DrawUiText("- V detailu motocyklu si můžete přepínat modely i profil tratě (< Trať >).", 220, 240, 20, UI_TEXT_MAIN);
                DrawUiText("- Každý motocykl používá reálné převodové poměry a otáčky z .dat souboru.", 220, 268, 20, UI_TEXT_MUTED);
                DrawUiText("OVLÁDÁNÍ MOTOCYKLU NA TRATI", 220, 322, 22, UI_ACCENT, true);
                DrawUiText("- Levé tlačítko myši (LMB): Plyn  |  Pravé tlačítko myši (RMB): Brzda", 220, 354, 20, UI_TEXT_MAIN);
                DrawUiText("- Řazení nahoru: W, šipka nahoru nebo držet LMB a kliknout RMB", 220, 382, 20, UI_TEXT_MAIN);
                DrawUiText("- Podřazování: S, šipka dolů nebo držet RMB a kliknout LMB", 220, 410, 20, UI_TEXT_MAIN);
                DrawUiText("- Pohyb myši vlevo / vpravo: Naklápění motocyklu do zatáček", 220, 438, 20, UI_TEXT_MAIN);
                DrawUiText("JÍZDA PO ZADNÍM KOLE (WHEELIE)", 220, 492, 22, UI_ACCENT, true);
                DrawUiText("- Klasický trik: Na neutrál (N) vytočit motor nad 65 % a zařadit 1. stupeň.", 220, 524, 20, UI_TEXT_MAIN);
                DrawUiText("- Za jízdy: Na 1. nebo 2. stupeň pod plynem stisknout MEZERNÍK (SPACE).", 220, 552, 20, UI_TEXT_MAIN);
                DrawUiText("ZATÁČKY A OSTATNÍ KLÁVESY", 220, 606, 22, UI_ACCENT, true);
                DrawUiText("- V zatáčkách působí odstředivá síla - musíte klopit proti směru zatáčky.", 220, 638, 20, UI_TEXT_MAIN);
                DrawUiText("- Vyjetí mimo vozovku na trávu způsobí ztrátu rychlosti a vibrace.", 220, 666, 20, UI_TEXT_MAIN);
                DrawUiText("- Klávesa M: Ztlumit / zapnout retro zvuk  |  ESC: Návrat do katalogu", 220, 694, 20, UI_TEXT_MUTED);
                DrawRectangleRounded({490, 770, 300, 56}, 0.25f, 8, UI_ACCENT);
                DrawUiTextCentered("ROZUMÍM (ZAVŘÍT)", {490, 770, 300, 56}, 22, WHITE, true);
            }
        }
        else if (state == AppState::SUBMENU) {
            DrawRectangle(0, 0, VIRT_W, 84, {15, 18, 24, 255});
            DrawUiText(TextFormat("%s  %s", currentMoto.znacka.c_str(), currentMoto.model.c_str()), 36, 20, 44, UI_TEXT_MAIN, true);
            DrawUiText("ESC / Pravé tlačítko: Zpět", 970, 31, 22, UI_TEXT_MUTED);

            DrawRectangleRounded({28, 104, 836, 828}, 0.04f, 8, UI_CARD_BG);
            int y = 126;
            for (const auto& line : currentInfLines) {
                bool isHeader = (line == ToUpper(line) && line.length() > 3 && line.find(':') == std::string::npos);
                int linesUsed = DrawUiTextWrapped(line, 52.0f, static_cast<float>(y), 788.0f, 22.0f, 25.0f,
                                                  isHeader ? UI_ACCENT_2 : UI_TEXT_MAIN, isHeader);
                y += linesUsed * 26;
                if (y > 900) break;
            }

            DrawRectangleRounded({884, 104, 368, 256}, 0.06f, 8, UI_CARD_BG);
            if (subMotoTex.id) {
                DrawTexturePro(subMotoTex, {0, 0, (float)subMotoTex.width, (float)subMotoTex.height},
                               {904, 116, 328, 190}, {0, 0}, 0.0f, WHITE);
            }
            DrawRectangleRounded({904, 316, 152, 36}, 0.25f, 6, UI_CARD_HOVER);
            DrawUiTextCentered("< Model", {904, 316, 152, 36}, 20, UI_TEXT_MAIN, true);
            DrawRectangleRounded({1080, 316, 152, 36}, 0.25f, 6, UI_CARD_HOVER);
            DrawUiTextCentered("Model >", {1080, 316, 152, 36}, 20, UI_TEXT_MAIN, true);

            DrawRectangleRounded({884, 372, 368, 256}, 0.06f, 8, UI_CARD_BG);
            if (!tracks.empty()) {
                DrawTrackVectorPreview(tracks[selectedTrackIdx], {904, 382, 328, 160});
                DrawUiText(tracks[selectedTrackIdx].name.c_str(), 908, 550, 20, UI_ACCENT_2, true);
            }
            DrawRectangleRounded({904, 584, 152, 36}, 0.25f, 6, UI_CARD_HOVER);
            DrawUiTextCentered("< Trať", {904, 584, 152, 36}, 20, UI_TEXT_MAIN, true);
            DrawRectangleRounded({1080, 584, 152, 36}, 0.25f, 6, UI_CARD_HOVER);
            DrawUiTextCentered("Trať >", {1080, 584, 152, 36}, 20, UI_TEXT_MAIN, true);

            DrawRectangleRounded({884, 640, 368, 196}, 0.06f, 8, UI_CARD_BG);
            DrawUiText("MAX. RYCHLOST", 908, 652, 18, UI_ACCENT_2, true);
            for (int n = 1; n <= currentMoto.poc_p; ++n) {
                float vmax = currentMoto.c_ot * currentMoto.konst[n];
                int barY = 678 + (n - 1) * 25;
                DrawUiText(TextFormat("%d. st.", n), 908, static_cast<float>(barY), 18, UI_TEXT_MAIN);
                DrawUiText(TextFormat("%.0f km/h", vmax), 1140, static_cast<float>(barY), 18, UI_TEXT_MAIN);
                DrawRectangleRounded({985, (float)barY + 5, 140, 8}, 0.5f, 4, UI_BG_DARK);
                float fillW = std::clamp((vmax / 320.0f) * 140.0f, 10.0f, 140.0f);
                DrawRectangleRounded({985, (float)barY + 5, fillW, 8}, 0.5f, 4, UI_ACCENT);
            }

            bool hoverStart = (mx >= 442 && mx <= 626 && my >= 425 && my <= 465);
            DrawRectangleRounded({884, 850, 368, 80}, 0.2f, 8, hoverStart ? Color{255, 75, 90, 255} : UI_ACCENT);
            DrawUiTextCentered("VYRAZIT NA TRAŤ", {884, 850, 368, 80}, 28, WHITE, true);
        }
        else if (state == AppState::SCREENSAVER) {
            DrawRectangle(0, 0, VIRT_W, VIRT_H, {10, 12, 18, 255});
            for (int i = 0; i < 3; ++i) {
                DrawLineEx({spPoints[i * 2].x, spPoints[i * 2].y},
                           {spPoints[i * 2 + 1].x, spPoints[i * 2 + 1].y}, 4.0f, spColors[i]);
            }
            DrawUiText(GetTimeString().c_str(), 24, 20, 32, UI_TEXT_MUTED);
        }
        else if (state == AppState::RACE) {
            int poloha = std::clamp(static_cast<int>(mx / 92.0f), 0, 6);
            if (rychlost <= 0.5f) poloha = 3;
            if (wheelie) poloha = std::clamp(poloha, 2, 4);

            DrawRectangleGradientV(0, 0, VIRT_W, 352, {30, 64, 125, 255}, {125, 185, 235, 255});
            float sunX = std::fmod(1020.0f + horizonPan, static_cast<float>(VIRT_W));
            if (sunX < 0.0f) sunX += VIRT_W;
            DrawCircleGradient({sunX, 124.0f}, 84.0f, {255, 250, 200, 255}, {255, 210, 90, 0});
            for (int h = -1; h <= 4; ++h) {
                float hx = std::fmod(h * 340.0f + horizonPan * 1.3f, 1700.0f);
                if (hx < -340.0f) hx += 1700.0f;
                DrawTriangle({hx - 180.0f, 352.0f}, {hx + 180.0f, 352.0f}, {hx, 265.0f + (h % 2) * 25.0f}, {28, 72, 48, 255});
            }

            DrawRectangleGradientV(0, 352, VIRT_W, 368, {34, 110, 52, 255}, {22, 78, 36, 255});

            constexpr int SLICES = 46;
            float roadTopY = 352.0f;
            float roadBotY = 720.0f;
            float sliceH   = (roadBotY - roadTopY) / SLICES;

            for (int s = 0; s < SLICES; ++s) {
                float tTop = static_cast<float>(s) / SLICES;
                float tBot = static_cast<float>(s + 1) / SLICES;
                float dTop = (1.0f - tTop) * (1.0f - tTop);
                float dBot = (1.0f - tBot) * (1.0f - tBot);

                float cxTop = 640.0f + currentCurve * 680.0f * dTop;
                float cxBot = 640.0f + currentCurve * 680.0f * dBot;
                float halfWTop = 110.0f + tTop * 350.0f;
                float halfWBot = 110.0f + tBot * 350.0f;
                float yTop = roadTopY + s * sliceH;
                float yBot = yTop + sliceH + 0.5f;

                float stripePhase = std::fmod(dBot * 6.0f + roadScroll, 1.0f);
                bool altStripe = (stripePhase < 0.5f);

                Color grassCol = altStripe ? Color{30, 102, 48, 255} : Color{25, 88, 40, 255};
                DrawRectangle(0, static_cast<int>(yTop), VIRT_W, static_cast<int>(sliceH + 1), grassCol);

                Vector2 pTL = {cxTop - halfWTop, yTop};
                Vector2 pTR = {cxTop + halfWTop, yTop};
                Vector2 pBR = {cxBot + halfWBot, yBot};
                Vector2 pBL = {cxBot - halfWBot, yBot};

                Color roadCol = altStripe ? Color{54, 58, 68, 255} : Color{48, 52, 62, 255};
                DrawTriangle(pTL, pBL, pBR, roadCol);
                DrawTriangle(pTL, pBR, pTR, roadCol);

                Color edgeCol = (std::abs(currentCurve) > 0.25f && altStripe) ? UI_ACCENT : Color{226, 232, 240, 255};
                DrawLineEx(pTL, pBL, 3.0f + tBot * 4.0f, edgeCol);
                DrawLineEx(pTR, pBR, 3.0f + tBot * 4.0f, edgeCol);

                if (altStripe) {
                    DrawLineEx({cxTop, yTop}, {cxBot, yBot}, 2.0f + tBot * 5.0f, {248, 250, 252, 210});
                }
            }

            float bollardPhase = std::fmod(km / 0.08f, 1.0f);
            for (int b = 0; b < 6; ++b) {
                float u = (b + bollardPhase) / 6.0f;
                float t = u * u;
                float d = (1.0f - t) * (1.0f - t);
                float cx = 640.0f + currentCurve * 680.0f * d;
                float halfW = 110.0f + t * 350.0f;
                float yB = roadTopY + t * (roadBotY - roadTopY);
                int postW = static_cast<int>(4.0f + t * 8.0f);
                int postH = static_cast<int>(9.0f + t * 33.0f);
                int lx = static_cast<int>(cx - halfW - 16.0f - postW);
                int rx = static_cast<int>(cx + halfW + 16.0f);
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

            int vibX = (rychlost > 0.5f) ? GetRandomValue(0, std::abs(pm) > 160 ? 8 : 2) : 0;
            int vibY = (rychlost > 0.5f) ? GetRandomValue(0, std::abs(pm) > 160 ? 8 : 2) : 0;

            DrawEllipse(640 + static_cast<int>(pm * 2.0f), 644, wheelie ? 44 : 68, 16, {0, 0, 0, 95});

            auto DrawMotoScaled = [&](Texture2D tex, int offX, int offY, int vx, int vy) {
                if (!tex.id) return;
                Rectangle src = {0, 0, (float)tex.width, (float)tex.height};
                Rectangle dst = {(offX + pm) * 2.0f + vx, offY * 2.0f + vy, tex.width * 2.0f, tex.height * 2.0f};
                DrawTexturePro(tex, src, dst, {0, 0}, 0.0f, WHITE);
            };

            if (rychlost <= 0.5f) {
                DrawMotoScaled(raceSprites.stopTex, raceSprites.stopOffX, raceSprites.stopOffY, 0, 0);
            } else if (wheelie) {
                DrawMotoScaled(raceSprites.wheelie[poloha - 2], raceSprites.wheelOffX, raceSprites.wheelOffY + 14, vibX, vibY);
            } else {
                DrawMotoScaled(raceSprites.lean[poloha], raceSprites.leanOffX, raceSprites.leanOffY, vibX, vibY);
            }

            for (const auto& sp : smokeParticles) {
                float t = std::clamp(1.0f - (sp.life / sp.maxLife), 0.0f, 1.0f);
                Color c = sp.col;
                c.a = static_cast<unsigned char>(sp.col.a * t);
                DrawCircleV({sp.x, sp.y}, sp.radius, c);
            }

            int currentLap = 1;
            float lapProgress = 0.0f;
            if (!tracks.empty()) {
                float totalLen = 0.0f;
                for (const auto& s : tracks[selectedTrackIdx].segments) totalLen += s.lengthKm;
                if (totalLen > 0.0f) {
                    currentLap = static_cast<int>(km / totalLen) + 1;
                    lapProgress = std::fmod(km, totalLen) / totalLen;
                }
            }

            DrawRectangleRounded({24, 20, 340, 134}, 0.2f, 8, {15, 18, 24, 190});
            int elapsed = static_cast<int>(GetTime() - raceStartTime);
            DrawUiText(TextFormat("ČAS:   %02d:%02d   |  KOLO %d", elapsed / 60, elapsed % 60, currentLap), 44, 32, 20, UI_TEXT_MAIN, true);
            DrawUiText(TextFormat("TRASA: %.2f km (%.0f%%)", km, lapProgress * 100.0f), 44, 60, 20, UI_ACCENT_2);
            if (!tracks.empty()) {
                DrawUiText(tracks[selectedTrackIdx].name.c_str(), 44, 88, 18, UI_TEXT_MUTED);
            }
            DrawRectangleRounded({44, 118, 290, 12}, 0.5f, 4, UI_CARD_BG);
            DrawRectangleRounded({44, 118, std::max(8.0f, 290.0f * lapProgress), 12}, 0.5f, 4, UI_ACCENT);

            if (engineDestroyed) {
                DrawRectangleRounded({440, 20, 400, 48}, 0.3f, 8, {230, 57, 70, 240});
                DrawUiTextCentered("MOTOR ZNIČEN! (R = Restart)", {440, 20, 400, 48}, 24, WHITE, true);
            } else if (neutralMaxRpmTimer >= 3.0f) {
                DrawRectangleRounded({450, 20, 380, 46}, 0.3f, 8, {245, 158, 11, 235});
                DrawUiTextCentered(TextFormat("PŘEHŘÁTÍ MOTORU! %.1f / 10 s", neutralMaxRpmTimer),
                                   {450, 20, 380, 46}, 21, UI_BG_DARK, true);
            } else if (std::abs(currentCurve) > 0.30f) {
                bool isSharp = std::abs(currentCurve) > 0.70f;
                Color bannerCol = isSharp ? Color{230, 57, 70, 235} : Color{245, 158, 11, 225};
                DrawRectangleRounded({500, 20, 280, 46}, 0.3f, 8, bannerCol);
                const char* txt = (currentCurve < 0)
                    ? (isSharp ? "<<< OSTRÁ LEVÁ!" : "<<< ZATÁČKA VLEVO")
                    : (isSharp ? "OSTRÁ PRAVÁ! >>>" : "ZATÁČKA VPRAVO >>>");
                DrawUiTextCentered(txt, {500, 20, 280, 46}, 22, isSharp ? WHITE : UI_BG_DARK, true);
            } else if (wheelie) {
                DrawRectangleRounded({540, 20, 200, 44}, 0.3f, 8, UI_ACCENT);
                DrawUiTextCentered("WHEELIE!", {540, 20, 200, 44}, 24, WHITE, true);
            }

            DrawRectangleRounded({560, 684, 160, 16}, 0.5f, 6, {15, 18, 24, 180});
            float steerPos = 568.0f + (mxHD / static_cast<float>(VIRT_W)) * 144.0f;
            DrawCircle(static_cast<int>(steerPos), 692, 8, UI_ACCENT);

            DrawRectangle(0, 720, VIRT_W, 240, {16, 19, 26, 255});
            DrawLineEx({0, 720}, {VIRT_W, 720}, 2.0f, {51, 65, 85, 255});

            DrawModernTachometer(190, 840, 96.0f, otacky, static_cast<float>(currentMoto.c_ot), static_cast<float>(currentMoto.max_ot));

            DrawRectangleRounded({350, 748, 440, 184}, 0.12f, 8, UI_CARD_BG);
            DrawUiText(TextFormat("%3d", static_cast<int>(rychlost)), 384, 770, 88, UI_TEXT_MAIN, true);
            DrawUiText("km/h", 556, 824, 28, UI_TEXT_MUTED);
            DrawUiText(TextFormat("%5d RPM", static_cast<int>(otacky)), 388, 880, 28, UI_ACCENT_2, true);

            Color gearBg = (stupen == 0) ? Color{34, 197, 94, 255} : UI_ACCENT;
            DrawRectangleRounded({670, 772, 92, 132}, 0.2f, 8, gearBg);
            const char* gearStr = (stupen == 0) ? "N" : TextFormat("%d", stupen);
            DrawUiTextCentered(gearStr, {670, 772, 92, 132}, 64, WHITE, true);

            DrawRectangleRounded({820, 748, 432, 184}, 0.12f, 8, UI_CARD_BG);
            DrawUiText(TextFormat("%s %s", currentMoto.znacka.c_str(), currentMoto.model.c_str()), 844, 768, 28, UI_TEXT_MAIN, true);
            if (engineDestroyed) {
                DrawUiText("Stav: MOTOR ZNIČEN", 844, 816, 22, UI_ACCENT, true);
                DrawUiText("R: Restart | ESC: Zpět do menu", 844, 848, 22, UI_TEXT_MUTED);
            } else {
                DrawUiText("LMB: Plyn  |  RMB: Brzda", 844, 816, 22, UI_TEXT_MUTED);
                DrawUiText("W/S: Řazení | SPACE: Na zadní", 844, 848, 22, UI_TEXT_MUTED);
            }
            DrawUiText(soundMuted ? "Zvuk: VYPNUTO (M)" : "Zvuk: ZAPNUTO (M)", 844, 888, 22,
                       soundMuted ? UI_ACCENT : Color{74, 222, 128, 255}, true);
        }

        EndMode2D();
        EndDrawing();
    }

    void Shutdown() {
        SafeUnloadTexture(demoTex);
        SafeUnloadTexture(menuLogoTex);
        SafeUnloadTexture(subMotoTex);
        raceSprites.Unload();
        audio.Close();
        UnloadUiFonts();
        CloseWindow();
    }
};

#ifdef __EMSCRIPTEN__
static void MainLoopCallback(void* arg) {
    static_cast<AppContext*>(arg)->UpdateAndDraw();
}
#endif

int main(int argc, char* argv[]) {
#ifndef __EMSCRIPTEN__
    if (argc > 0 && argv[0]) {
        std::error_code ec;
        auto exeDir = std::filesystem::path(argv[0]).parent_path();
        if (!exeDir.empty()) std::filesystem::current_path(exeDir, ec);
    }
#else
    (void)argc;
    (void)argv;
#endif

    AppContext app;
    app.Init();

#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop_arg(MainLoopCallback, &app, 0, 1);
#else
    while (!WindowShouldClose() && !app.shouldExit) {
        app.UpdateAndDraw();
    }
    app.Shutdown();
#endif

    return 0;
}
