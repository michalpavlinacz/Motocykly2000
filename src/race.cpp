#include "race.hpp"
#include "assets.hpp"
#include "ui.hpp"
#include <algorithm>
#include <array>
#include <cmath>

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
    if (typ_m == 3) return "CROSS";
    return "SILNIČNÍ";
}

int RoundSpeedTo5(float kmh) {
    return std::max(30, static_cast<int>(std::round(kmh / 5.0f)) * 5);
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

void UpdateEngineOverheat(RaceState& race, float dt, bool lmb, float maxNeutralRpm, EngineAudio& audio) {
    float engX = 640.0f + race.pm * 2.0f;
    float engY = 538.0f;

    // Držení plného plynu na neutrál v omezovači přehřeje motor a po 10 s jej zničí.
    if (!race.engineDestroyed && race.stupen == 0 && lmb && race.otacky >= maxNeutralRpm * 0.99f) {
        race.neutralMaxRpmTimer += dt;
        if (race.neutralMaxRpmTimer >= 10.0f) {
            race.engineDestroyed = true;
            race.wheelie = false;
            audio.TriggerBreakdown();
            for (int i = 0; i < 22; ++i) {
                Color puff = (i < 6) ? Color{251, 146, 60, 220} : Color{75, 85, 99, 210};
                SpawnSmoke(race, engX, engY, puff, 12.0f, 1.4f + (i % 5) * 0.25f, 85.0f, 65.0f, 165.0f);
            }
        }
    } else if (!race.engineDestroyed) {
        race.neutralMaxRpmTimer = std::max(0.0f, race.neutralMaxRpmTimer - dt * 1.5f);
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

    // Levý horní panel s časem, kolem, postupem tratí a sklonem vozovky.
    DrawRectangleRounded({24, 20, 355, 138}, 0.2f, 8, {15, 18, 24, 190});
    int elapsed = static_cast<int>(GetTime() - race.raceStartTime);
    DrawUiText(TextFormat("ČAS:   %02d:%02d   |  KOLO %d", elapsed / 60, elapsed % 60, currentLap), 44, 32, 20, UI_TEXT_MAIN, true);
    DrawUiText(TextFormat("TRASA: %.2f km (%.0f%%)", race.km, lapProgress * 100.0f), 44, 60, 20, UI_ACCENT_2);
    int slopePct = static_cast<int>(std::round(race.currentSlope * 10.0f));
    const char* slopeLabel = (slopePct > 1)
        ? TextFormat("SKLON: +%d%% (DO KOPCE)", slopePct)
        : (slopePct < -1 ? TextFormat("SKLON: %d%% (Z KOPCE)", slopePct) : "SKLON: 0% (ROVINA)");
    Color slopeCol = (slopePct > 1) ? Color{245, 158, 11, 255} : (slopePct < -1 ? UI_ACCENT_2 : UI_TEXT_MUTED);
    DrawUiText(slopeLabel, 44, 88, 18, slopeCol);
    DrawRectangleRounded({44, 118, 310, 12}, 0.5f, 4, UI_CARD_BG);
    DrawRectangleRounded({44, 118, std::max(8.0f, 310.0f * lapProgress), 12}, 0.5f, 4, UI_ACCENT);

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
        } else if (race.wheelie) {
            DrawRectangleRounded({540, 20, 200, 44}, 0.3f, 8, UI_ACCENT);
            DrawUiTextCentered("WHEELIE!", {540, 20, 200, 44}, 24, WHITE, true);
        }
    }

    // Indikátor polohy myši (řízení) nad spodním panelem.
    DrawRectangleRounded({560, 684, 160, 16}, 0.5f, 6, {15, 18, 24, 180});
    float steerPos = 568.0f + (mouseHD.x / static_cast<float>(VIRT_W)) * 144.0f;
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
    DrawUiTextCentered(gearStr, {670, 772, 92, 132}, 64, WHITE, true);

    DrawRectangleRounded({820, 748, 432, 184}, 0.12f, 8, UI_CARD_BG);
    DrawUiText(TextFormat("%s %s", moto.znacka.c_str(), moto.model.c_str()), 844, 764, 26, UI_TEXT_MAIN, true);
    DrawUiText(MotoCategoryLabel(moto.typ_m), 844, 794, 16, UI_ACCENT_2, true);
    if (race.engineDestroyed) {
        DrawUiText("Stav: MOTOR ZNIČEN", 844, 822, 22, UI_ACCENT, true);
        DrawUiText("R: Restart | ESC: Zpět do menu", 844, 852, 22, UI_TEXT_MUTED);
    } else {
        DrawUiText("LMB: Plyn  |  RMB: Brzda", 844, 822, 22, UI_TEXT_MUTED);
        DrawUiText("W/S: Řazení | SPACE: Na zadní", 844, 852, 22, UI_TEXT_MUTED);
    }
    DrawUiText(soundMuted ? "Zvuk: VYPNUTO (M)" : "Zvuk: ZAPNUTO (M)", 844, 888, 22,
               soundMuted ? UI_ACCENT : Color{74, 222, 128, 255}, true);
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
    DrawCircleGradient({sunX, sunY}, 105.0f, {255, 248, 205, 220}, {255, 210, 110, 0});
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

void InitRace(RaceState& race, const MotoData& moto, EngineAudio& audio) {
    LoadVgaPalette("barvy.pal");
    race.sprites.Unload();
    race.sprites.Load(moto.typ_m);

    race.rychlost = 0.0f;
    race.otacky   = 0.0f;
    race.stupen   = 0;
    race.bstupen  = 0;
    race.wheelie  = false;
    race.pm       = 0.0f;
    race.km       = 0.0f;
    race.roadScroll = 0.0f;
    race.currentCurve = 0.0f;
    race.currentSlope = 0.0f;
    race.horizonPan   = 0.0f;
    race.speedNeutral = 0.0f;
    race.neutralMaxRpmTimer = 0.0f;
    race.smokeSpawnTimer    = 0.0f;
    race.engineDestroyed    = false;
    race.smokeParticles.clear();
    audio.ResetBreakdown();
    race.raceStartTime = GetTime();
}

bool UpdateRace(RaceState& race, const MotoData& moto, const TrackInfo* track,
                Vector2 mouseHD, float dt, bool soundMuted, EngineAudio& audio) {
    if (IsKeyPressed(KEY_ESCAPE)) {
        audio.ResetBreakdown();
        audio.Update(0.0f, false, false);
        race.sprites.Unload();
        return true;
    }

    if (race.engineDestroyed && IsKeyPressed(KEY_R)) {
        InitRace(race, moto, audio);
        return false;
    }

    // Fyzika byla původně laděna pro 60 FPS; dt60 normalizuje přírůstky na libovolnou obnovovací frekvenci.
    float dt60 = dt * 60.0f;
    float mx = mouseHD.x * 0.5f; // Přepočet do šířky původního řízení 0..640

    bool lmb = IsMouseButtonDown(MOUSE_LEFT_BUTTON);
    bool rmb = IsMouseButtonDown(MOUSE_RIGHT_BUTTON);
    bool lmbPressed = IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
    bool rmbPressed = IsMouseButtonPressed(MOUSE_RIGHT_BUTTON);

    float plus_ot = (moto.c_ot / 70.0f) * 0.45f * dt60;

    bool shiftUp   = (lmb && rmbPressed) || IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W);
    bool shiftDown = (rmb && lmbPressed) || IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S);

    // Klasický start na zadní kolo: z neutrálu nad 65 % c_ot rovnou zařadit 1. stupeň.
    if (!race.engineDestroyed && race.stupen == 0 && shiftUp && race.otacky > moto.c_ot * 0.65f) {
        race.wheelie = true;
        race.otacky = moto.c_ot * 0.80f;
    }

    if (shiftUp) race.stupen++;
    if (shiftDown) race.stupen--;
    race.stupen = std::clamp(race.stupen, 0, moto.poc_p);

    // Aktuální zakřivení a sklon přímo pod motorkou (plynulost zajišťují samotné úseky tratě).
    race.currentCurve = track ? track->EvaluateCurvatureAt(race.km) : 0.0f;
    race.currentSlope = track ? track->EvaluateSlopeAt(race.km) : 0.0f;

    bool gasOn = !race.engineDestroyed && lmb && (!rmb || race.wheelie);
    if (gasOn) {
        if (race.stupen == 0) {
            race.otacky += 2.0f * plus_ot;
        } else {
            // Zjednodušená křivka nárůstu otáček podle zóny a zařazeného stupně.
            if (race.otacky <= moto.c_ot * 0.25f)      race.otacky += plus_ot * 2.1f / (race.stupen + 1);
            else if (race.otacky <= moto.c_ot * 0.50f) race.otacky += plus_ot * 1.8f / (race.stupen + 1);
            else if (race.otacky < moto.c_ot * 0.75f)  race.otacky += plus_ot * 2.1f / (race.stupen + 1);
            else if (race.otacky < moto.c_ot * 0.875f) race.otacky += plus_ot * 1.4f / (race.stupen + 1);
            else                                       race.otacky += plus_ot * 0.6f / (race.stupen + 1);
        }
    } else if (race.engineDestroyed) {
        race.otacky -= std::max(250.0f, static_cast<float>(moto.max_ot) * 1.8f) * dt;
    } else {
        race.otacky -= 6.0f * 0.45f * dt60;
    }

    // Vliv sklonu vozovky: do kopce motor ztrácí tah (nutné podřadit), z kopce zrychluje.
    if (!race.engineDestroyed && race.stupen > 0 && race.rychlost > 1.0f) {
        race.otacky -= race.currentSlope * 0.42f * plus_ot;
    }

    if (rmb && !lmb && race.stupen != 0) {
        race.rychlost = std::max(0.0f, race.rychlost - 1.5f * dt60);
        if (moto.konst[race.stupen] > 0.0f) race.otacky = race.rychlost / moto.konst[race.stupen];
    }

    if (race.stupen == 1 && rmb && !lmb) race.speedNeutral = race.otacky * moto.konst[1];

    // Při přeřazení přepočítáme otáčky z aktuální rychlosti a nové převodové konstanty.
    if (race.bstupen != race.stupen && race.stupen > 0 && moto.konst[race.stupen] > 0.0f) {
        if (!(race.bstupen == 0 && race.stupen == 1 && race.wheelie)) {
            race.otacky = race.rychlost / moto.konst[race.stupen];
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

            if (rmb) race.speedNeutral -= 2.5f * dt60;
            race.speedNeutral -= race.currentSlope * 0.45f * dt60;
            race.speedNeutral = std::max(0.0f, race.speedNeutral - 0.5f * dt60);
            race.rychlost = race.speedNeutral;
        }
    } else {
        if (race.engineDestroyed) {
            race.rychlost = std::max(0.0f, race.rychlost - (rmb ? 2.0f : 0.45f) * dt60);
            race.otacky = (moto.konst[race.stupen] > 0.0f) ? (race.rychlost / moto.konst[race.stupen]) : 0.0f;
        } else {
            race.otacky = std::clamp(race.otacky, 0.0f, static_cast<float>(moto.c_ot));
            race.rychlost = race.otacky * moto.konst[race.stupen];
            if (race.bstupen == 0 && race.stupen == 1 && race.rychlost < 10.0f) {
                race.rychlost = 10.0f;
                race.otacky = race.rychlost / moto.konst[1];
            }
        }
    }

    UpdateEngineOverheat(race, dt, lmb, maxNeutralRpm, audio);

    if (!race.engineDestroyed && IsKeyPressed(KEY_SPACE) && (race.stupen == 1 || race.stupen == 2) &&
        lmb && race.otacky > moto.c_ot * 0.30f) {
        race.wheelie = true;
    }

    if (race.wheelie) {
        if ((rmb && !lmb) || !lmb || race.otacky < moto.c_ot * 0.25f || race.stupen == 0 || race.rychlost <= 0.5f) {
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

        // Vyjetí na trávu (|pm| > 160): crosska projede téměř bez ztráty, silniční výrazně zpomalí.
        if (std::abs(race.pm) > 160.0f) {
            float grassDrag = (moto.typ_m == 3) ? 0.35f : ((moto.typ_m == 1) ? 1.20f : 1.45f);
            race.rychlost = std::max(0.0f, race.rychlost - grassDrag * dt60);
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
    race.bstupen = race.stupen;

    audio.Update(race.otacky, gasOn, !soundMuted);
    return false;
}

void DrawRace(const RaceState& race, const MotoData& moto, const TrackInfo* track,
              Vector2 mouseHD, bool soundMuted) {
    float mx = mouseHD.x * 0.5f;
    int poloha = std::clamp(static_cast<int>(mx / 92.0f), 0, 6);
    if (race.rychlost <= 0.5f) poloha = 3;
    if (race.wheelie) poloha = std::clamp(poloha, 2, 4);

    // Pseudo-3D vykreslení silnice po vodorovných pruzích s výhledem dopředu (0.32 km před motorku)
    // včetně stoupání a klesání (2.5D výškový profil).
    constexpr int SLICES = 46;
    constexpr float roadTopY = 352.0f;
    constexpr float roadBotY = 720.0f;
    constexpr float kDrawDistKm = 0.32f;

    // Výhled dopředu začíná od pozice zadního kola motorky (y = 644 -> tBike),
    // aby zatáčka i sklon pod motorkou přesně odpovídaly fyzice v race.km.
    constexpr float tBike = (644.0f - roadTopY) / (roadBotY - roadTopY);
    std::array<float, SLICES + 1> centerX{};
    std::array<float, SLICES + 1> sliceY{};
    centerX[SLICES] = 640.0f;
    sliceY[SLICES]  = roadBotY;

    float ddx = 0.0f;
    float ddy = 0.0f;
    float hillY = 0.0f;
    constexpr float kStepScale  = 1360.0f / (SLICES * SLICES);
    constexpr float kSlopeScale = 190.0f / (SLICES * SLICES);

    for (int s = SLICES - 1; s >= 0; --s) {
        float t = static_cast<float>(s) / SLICES;
        float aheadFrac = std::max(0.0f, (tBike - t) / tBike);
        float lookaheadKm = aheadFrac * kDrawDistKm;
        float effCurv  = track ? track->EvaluateCurvatureAt(race.km + lookaheadKm) : race.currentCurve;
        float effSlope = track ? track->EvaluateSlopeAt(race.km + lookaheadKm)     : race.currentSlope;

        ddx += effCurv * kStepScale;
        centerX[s] = centerX[s + 1] + ddx;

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

    // Druhý průchod: samotná vozovka, krajnice a středová čára.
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

        Vector2 pTL = {cxTop - halfWTop, yTop};
        Vector2 pTR = {cxTop + halfWTop, yTop};
        Vector2 pBR = {cxBot + halfWBot, yBot};
        Vector2 pBL = {cxBot - halfWBot, yBot};

        Color roadCol = altStripe ? Color{54, 58, 68, 255} : Color{48, 52, 62, 255};
        DrawTriangle(pTL, pBL, pBR, roadCol);
        DrawTriangle(pTL, pBR, pTR, roadCol);

        float sliceLookahead = std::max(0.0f, (tBike - tBot) / tBike) * kDrawDistKm;
        float sliceCurv = track ? track->EvaluateCurvatureAt(race.km + sliceLookahead) : race.currentCurve;
        Color edgeCol = (std::abs(sliceCurv) > 0.25f && altStripe) ? UI_ACCENT : Color{226, 232, 240, 255};
        DrawLineEx(pTL, pBL, 2.5f + tBot * 4.5f, edgeCol);
        DrawLineEx(pTR, pBR, 2.5f + tBot * 4.5f, edgeCol);

        if (altStripe) {
            DrawLineEx({cxTop, yTop}, {cxBot, yBot}, 1.5f + tBot * 5.5f, {248, 250, 252, 210});
        }
    }

    // Silniční patníky po obou stranách vozovky (kopírují předpočítanou křivku centerX a výšku sliceY).
    float bollardPhase = std::fmod(race.km / 0.08f, 1.0f);
    for (int b = 0; b < 7; ++b) {
        float u = (b + bollardPhase) / 7.0f;
        float t = u * u;
        float fIdx = t * SLICES;
        int idx0 = std::clamp(static_cast<int>(fIdx), 0, SLICES - 1);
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

    float maxTurnNow = CalcMaxTurnSpeedKmh(race.currentCurve, moto.typ_m);
    int vibAmp = 2;
    if (std::abs(race.pm) > 160.0f) {
        vibAmp = (moto.typ_m == 3) ? 4 : 8;
    } else if (maxTurnNow < 500.0f && race.rychlost > maxTurnNow * 0.90f) {
        vibAmp = 4; // Lehké chvění na hraně přilnavosti
    }
    int vibX = (race.rychlost > 0.5f) ? GetRandomValue(0, vibAmp) : 0;
    int vibY = (race.rychlost > 0.5f) ? GetRandomValue(0, vibAmp) : 0;

    DrawEllipse(640 + static_cast<int>(race.pm * 2.0f), 644, race.wheelie ? 44 : 68, 16, {0, 0, 0, 95});

    auto drawMotoScaled = [&](Texture2D tex, int offX, int offY, int vx, int vy) {
        if (!tex.id) return;
        Rectangle src = {0, 0, static_cast<float>(tex.width), static_cast<float>(tex.height)};
        Rectangle dst = {(offX + race.pm) * 2.0f + vx, offY * 2.0f + vy, tex.width * 2.0f, tex.height * 2.0f};
        DrawTexturePro(tex, src, dst, {0, 0}, 0.0f, WHITE);
    };

    if (race.rychlost <= 0.5f) {
        drawMotoScaled(race.sprites.stopTex, race.sprites.stopOffX, race.sprites.stopOffY, 0, 0);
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

    DrawRaceHud(race, moto, track, mouseHD, soundMuted);
}
