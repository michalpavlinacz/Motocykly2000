#include "screens.hpp"
#include "assets.hpp"
#include "ui.hpp"
#include <algorithm>
#include <cmath>

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#endif

namespace {

// Geometrie tlačítek a panelů ve virtuálním HD rozlišení (1280×960).
constexpr Rectangle kBtnHelp         = {950, 16, 140, 44};
#ifndef __EMSCRIPTEN__
constexpr Rectangle kBtnClose        = {1210, 16, 50, 44};
#endif
constexpr Rectangle kBtnManageMoto   = {870, 850, 380, 70};
constexpr Rectangle kBtnPrevModel    = {904, 316, 152, 36};
constexpr Rectangle kBtnNextModel    = {1080, 316, 152, 36};
constexpr Rectangle kBtnPrevTrack    = {904, 584, 152, 36};
constexpr Rectangle kBtnNextTrack    = {1080, 584, 152, 36};
constexpr Rectangle kBtnModeToggle   = {884, 834, 368, 38};
constexpr Rectangle kBtnStartRace    = {884, 880, 368, 56};

void UpdateDemo(AppContext& app) {
    if (app.demoStartTime < 0.0) {
        app.demoStartTime = GetTime();
        app.demoTimer = app.demoStartTime;
    }
    app.audio.UpdateIntro(static_cast<float>(GetTime() - app.demoStartTime), !app.soundMuted);

    if (GetKeyPressed() != 0 || IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        SafeUnloadTexture(app.demoTex);
        if (!app.soundMuted) app.audio.Beep(880.0f, 0.04f);
        app.EnterMenu();
    } else if (GetTime() - app.demoTimer > 1.2) {
        app.demoTimer = GetTime();
        app.demoSlide++;
        if (app.demoSlide > 4) {
            SafeUnloadTexture(app.demoTex);
            app.EnterMenu();
        } else {
            SafeUnloadTexture(app.demoTex);
            app.demoTex = LoadBmp16(std::to_string(app.demoSlide) + "dem.bmp");
        }
    }
}

void DrawDemo(const AppContext& app) {
    DrawRectangleGradientV(0, 0, VIRT_W, VIRT_H, {15, 23, 42, 255}, {30, 41, 59, 255});
    DrawRectangleRounded({310, 120, 660, 430}, 0.08f, 12, UI_CARD_BG);
    if (app.demoTex.id) {
        DrawTexturePro(app.demoTex, {0, 0, static_cast<float>(app.demoTex.width), static_cast<float>(app.demoTex.height)},
                       {330, 140, 620, 390}, {0, 0}, 0.0f, WHITE);
    }
    DrawUiTextCentered("Chcete slintat, nebo jezdit?..", {0, 40, VIRT_W, 50}, 42, UI_ACCENT_2, true);
    DrawUiTextCentered("MOTOCYKLY 2000", {0, 600, VIRT_W, 84}, 76, UI_TEXT_MAIN, true);
    DrawUiTextCentered("Klikněte nebo stiskněte klávesu", {0, 712, VIRT_W, 38}, 28, UI_TEXT_MUTED);
}

void UpdateMenu(AppContext& app, Vector2 mouseHD, Vector2 rawMouse) {
    app.audio.Update(0.0f, false, !app.soundMuted);

    if (IsKeyPressed(KEY_F1) || IsKeyPressed(KEY_H)) {
        app.showHelpModal = !app.showHelpModal;
        if (!app.soundMuted) app.audio.Beep(880.0f, 0.04f);
    }

    if (app.showHelpModal) {
        if (IsKeyPressed(KEY_ESCAPE) || IsMouseButtonPressed(MOUSE_LEFT_BUTTON) || IsMouseButtonPressed(MOUSE_RIGHT_BUTTON)) {
            app.showHelpModal = false;
            if (!app.soundMuted) app.audio.Beep(440.0f, 0.04f);
        }
        return;
    }

#ifndef __EMSCRIPTEN__
    if (IsKeyPressed(KEY_ESCAPE)) app.shouldExit = true;
#endif

    if (rawMouse.x != app.lastMouse.x || rawMouse.y != app.lastMouse.y || IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        app.idleTimer = GetTime();
        app.lastMouse = rawMouse;
    } else if (GetTime() - app.idleTimer > 30.0) {
        app.EnterScreensaver();
        return;
    }

    if (IsUiClicked(kBtnHelp, mouseHD)) {
        app.showHelpModal = true;
        if (!app.soundMuted) app.audio.Beep(880.0f, 0.04f);
        return;
    }

#ifndef __EMSCRIPTEN__
    if (IsUiClicked(kBtnClose, mouseHD)) {
        app.shouldExit = true;
        return;
    }
    if (IsUiClicked(kBtnManageMoto, mouseHD)) {
        if (!app.soundMuted) app.audio.Beep(880.0f, 0.045f);
        SpravaMotocykluKonzole();
        app.EnterMenu();
        return;
    }
#endif

    for (size_t i = 0; i < app.znacky.size(); ++i) {
        Rectangle itemBox = {40, 96.0f + i * 48.0f, 348, 44};
        if (IsUiClicked(itemBox, mouseHD)) {
            app.selectedBrandIdx = static_cast<int>(i);
            if (!app.soundMuted) app.audio.Beep(880.0f, 0.04f);
            app.modelyZnacky = ReadLines(app.znacky[i] + ".txt");
            return;
        }
    }

    if (app.selectedBrandIdx >= 0) {
        for (size_t l = 0; l < app.modelyZnacky.size(); ++l) {
            Rectangle itemBox = {432, 96.0f + l * 48.0f, 404, 44};
            if (IsUiClicked(itemBox, mouseHD)) {
                if (!app.soundMuted) app.audio.Beep(1046.0f, 0.05f);
                app.EnterSubmenu(app.modelyZnacky[l] + ".dat");
                return;
            }
        }
    }
}

void DrawHelpModal() {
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

void DrawMenu(const AppContext& app, Vector2 mouseHD) {
    DrawRectangle(0, 0, VIRT_W, 72, {15, 18, 24, 255});
    DrawUiText("MOTOCYKLY 2000 // KATALOG", 32, 21, 30, UI_TEXT_MAIN, true);

    bool helpActive = IsUiHovered(kBtnHelp, mouseHD) || app.showHelpModal;
    DrawRectangleRounded(kBtnHelp, 0.25f, 6, helpActive ? UI_ACCENT_2 : UI_CARD_BG);
    DrawUiTextCentered("Nápověda", kBtnHelp, 22, helpActive ? UI_BG_DARK : UI_TEXT_MAIN, true);

#ifdef __EMSCRIPTEN__
    DrawUiText(GetTimeString().c_str(), 1150, 22, 28, UI_TEXT_MUTED);
#else
    DrawUiText(GetTimeString().c_str(), 1110, 22, 28, UI_TEXT_MUTED);
    DrawUiButton(kBtnClose, "X", mouseHD, UI_CARD_BG, UI_ACCENT, UI_TEXT_MAIN, UI_TEXT_MAIN, 24.0f);
#endif

    // Levý sloupec: seznam značek
    DrawRectangleRounded({28, 84, 372, 848}, 0.05f, 8, UI_CARD_BG);
    for (size_t i = 0; i < app.znacky.size(); ++i) {
        Rectangle itemBox = {40, 96.0f + i * 48.0f, 348, 44};
        bool isSel = (static_cast<int>(i) == app.selectedBrandIdx);
        bool isHov = IsUiHovered(itemBox, mouseHD);
        if (isSel) DrawRectangleRounded(itemBox, 0.2f, 6, UI_ACCENT);
        else if (isHov) DrawRectangleRounded(itemBox, 0.2f, 6, UI_CARD_HOVER);

        DrawUiText(app.znacky[i].c_str(), 60, itemBox.y + 8.0f, 26, isSel ? WHITE : UI_TEXT_MAIN, isSel);
    }

    // Prostřední sloupec: modely vybrané značky
    DrawRectangleRounded({420, 84, 430, 848}, 0.05f, 8, UI_CARD_BG);
    if (app.selectedBrandIdx >= 0) {
        for (size_t l = 0; l < app.modelyZnacky.size(); ++l) {
            Rectangle itemBox = {432, 96.0f + l * 48.0f, 404, 44};
            bool isHov = IsUiHovered(itemBox, mouseHD);
            if (isHov) DrawRectangleRounded(itemBox, 0.2f, 6, UI_ACCENT_2);
            DrawUiText(app.modelyZnacky[l].c_str(), 452, itemBox.y + 8.0f, 26, isHov ? UI_BG_DARK : UI_TEXT_MAIN, isHov);
        }
    } else {
        DrawUiTextCentered("Vyberte značku", {420, 84, 430, 848}, 28, UI_TEXT_MUTED);
    }

    // Pravý sloupec: logo, stručný návod a správa katalogu
    DrawRectangleRounded({870, 84, 380, 440}, 0.05f, 8, UI_CARD_BG);
    if (app.menuLogoTex.id) {
        DrawTexturePro(app.menuLogoTex, {0, 0, static_cast<float>(app.menuLogoTex.width), static_cast<float>(app.menuLogoTex.height)},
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
    DrawRectangleRounded(kBtnManageMoto, 0.2f, 8, UI_CARD_BG);
    DrawUiTextCentered("WEB EDICE // JEN PRO ČTENÍ", kBtnManageMoto, 22, UI_TEXT_MUTED, true);
#else
    DrawUiButton(kBtnManageMoto, "Správa motocyklů", mouseHD, UI_CARD_BG, UI_ACCENT_2, UI_TEXT_MAIN, UI_BG_DARK, 26.0f, 0.2f);
#endif

    if (app.showHelpModal) {
        DrawHelpModal();
    }
}

void UpdateSubmenu(AppContext& app, Vector2 mouseHD) {
    app.audio.Update(0.0f, false, !app.soundMuted);
    if (IsKeyPressed(KEY_ESCAPE) || IsMouseButtonPressed(MOUSE_RIGHT_BUTTON)) {
        if (!app.soundMuted) app.audio.Beep(440.0f, 0.045f);
        app.EnterMenu();
        return;
    }

    if (IsUiClicked(kBtnModeToggle, mouseHD)) {
        app.timeAttackMode = !app.timeAttackMode;
        if (!app.soundMuted) app.audio.Beep(app.timeAttackMode ? 988.0f : 660.0f, 0.045f);
        return;
    }

    if (IsUiClicked(kBtnStartRace, mouseHD)) {
        if (!app.soundMuted) app.audio.Beep(1175.0f, 0.07f);
        app.EnterRace();
        return;
    }

    bool prevModel = IsUiClicked(kBtnPrevModel, mouseHD);
    bool nextModel = IsUiClicked(kBtnNextModel, mouseHD);
    if ((prevModel || nextModel) && app.modelyZnacky.size() > 1) {
        int idx = 0;
        for (size_t i = 0; i < app.modelyZnacky.size(); ++i) {
            if (ToUpper(app.modelyZnacky[i]) == ToUpper(app.currentMoto.fileStem)) {
                idx = static_cast<int>(i);
                break;
            }
        }
        idx += prevModel ? -1 : 1;
        if (idx < 0) idx = static_cast<int>(app.modelyZnacky.size()) - 1;
        if (idx >= static_cast<int>(app.modelyZnacky.size())) idx = 0;
        if (!app.soundMuted) app.audio.Beep(740.0f, 0.035f);
        app.EnterSubmenu(app.modelyZnacky[idx] + ".dat");
        return;
    }

    bool prevTrack = IsUiClicked(kBtnPrevTrack, mouseHD);
    bool nextTrack = IsUiClicked(kBtnNextTrack, mouseHD);
    if ((prevTrack || nextTrack) && app.tracks.size() > 1) {
        app.selectedTrackIdx += prevTrack ? -1 : 1;
        if (app.selectedTrackIdx < 0) app.selectedTrackIdx = static_cast<int>(app.tracks.size()) - 1;
        if (app.selectedTrackIdx >= static_cast<int>(app.tracks.size())) app.selectedTrackIdx = 0;
        if (!app.soundMuted) app.audio.Beep(740.0f, 0.035f);
    }
}

void DrawSubmenu(const AppContext& app, Vector2 mouseHD) {
    DrawRectangle(0, 0, VIRT_W, 84, {15, 18, 24, 255});
    DrawUiText(TextFormat("%s  %s", app.currentMoto.znacka.c_str(), app.currentMoto.model.c_str()), 36, 20, 44, UI_TEXT_MAIN, true);
    DrawUiText("ESC / Pravé tlačítko: Zpět", 970, 31, 22, UI_TEXT_MUTED);

    // Levý panel: popis motocyklu ze souboru .inf
    DrawRectangleRounded({28, 104, 836, 828}, 0.04f, 8, UI_CARD_BG);
    int y = 126;
    for (const auto& line : app.currentInfLines) {
        bool isHeader = (line == ToUpper(line) && line.length() > 3 && line.find(':') == std::string::npos);
        int linesUsed = DrawUiTextWrapped(line, 52.0f, static_cast<float>(y), 788.0f, 22.0f, 25.0f,
                                          isHeader ? UI_ACCENT_2 : UI_TEXT_MAIN, isHeader);
        y += linesUsed * 26;
        if (y > 900) break;
    }

    // Pravý horní panel: náhled motocyklu + přepínání modelů
    DrawRectangleRounded({884, 104, 368, 256}, 0.06f, 8, UI_CARD_BG);
    if (app.subMotoTex.id) {
        DrawTexturePro(app.subMotoTex, {0, 0, static_cast<float>(app.subMotoTex.width), static_cast<float>(app.subMotoTex.height)},
                       {904, 116, 328, 190}, {0, 0}, 0.0f, WHITE);
    }
    DrawUiButton(kBtnPrevModel, "< Model", mouseHD, UI_CARD_HOVER, UI_ACCENT_2, UI_TEXT_MAIN, UI_BG_DARK, 20.0f);
    DrawUiButton(kBtnNextModel, "Model >", mouseHD, UI_CARD_HOVER, UI_ACCENT_2, UI_TEXT_MAIN, UI_BG_DARK, 20.0f);

    // Pravý střední panel: náhled tratě, rekord tratě + ztráta modelu a výběr profilu tratě
    DrawRectangleRounded({884, 372, 368, 256}, 0.06f, 8, UI_CARD_BG);
    if (!app.tracks.empty()) {
        const TrackInfo& selTrack = app.tracks[app.selectedTrackIdx];
        DrawTrackVectorPreview(selTrack, {904, 380, 328, 114});
        DrawUiText(selTrack.name.c_str(), 904, 498, 19, UI_ACCENT_2, true);

        auto fmtRec = [](double sec) -> const char* {
            if (sec <= 0.0) return "--:--.-";
            int tt = static_cast<int>(std::round(sec * 10.0));
            return TextFormat("%02d:%02d.%d", tt / 600, (tt / 10) % 60, tt % 10);
        };
        float trackLenKm = selTrack.TotalLengthKm();
        auto calcAvg = [&](double sec) -> int {
            if (sec <= 0.0 || trackLenKm <= 0.0f) return 0;
            return static_cast<int>(std::round(trackLenKm / (sec / 3600.0)));
        };
        TrackRecordSummary rec = GetTrackRecordSummary(&selTrack, app.currentMoto);
        if (rec.trackBestLap > 0.0) {
            DrawUiText(TextFormat("Rekord: %s · %d km/h (%s)",
                                  fmtRec(rec.trackBestLap), calcAvg(rec.trackBestLap), rec.trackBestModel.c_str()),
                       904, 524, 14, Color{74, 222, 128, 255}, true);
            if (rec.modelBestLap <= 0.0) {
                DrawUiText("Tento model: zatím bez času", 904, 546, 15, UI_TEXT_MUTED);
            } else {
                double diff = rec.modelBestLap - rec.trackBestLap;
                if (diff <= 0.05) {
                    DrawUiText(TextFormat("Model: %s · %d km/h (REKORD!)",
                                          fmtRec(rec.modelBestLap), calcAvg(rec.modelBestLap)),
                               904, 546, 14, Color{74, 222, 128, 255}, true);
                } else {
                    DrawUiText(TextFormat("Model: %s · %d km/h (+%.1f s)",
                                          fmtRec(rec.modelBestLap), calcAvg(rec.modelBestLap), diff),
                               904, 546, 14, Color{245, 158, 11, 255}, true);
                }
            }
        } else {
            DrawUiText("Rekord tratě: zatím bez času", 904, 528, 15, UI_TEXT_MUTED);
        }
    }
    DrawUiButton(kBtnPrevTrack, "< Trať", mouseHD, UI_CARD_HOVER, UI_ACCENT_2, UI_TEXT_MAIN, UI_BG_DARK, 20.0f);
    DrawUiButton(kBtnNextTrack, "Trať >", mouseHD, UI_CARD_HOVER, UI_ACCENT_2, UI_TEXT_MAIN, UI_BG_DARK, 20.0f);

    // Maximální rychlosti na jednotlivé stupně při c_ot
    DrawRectangleRounded({884, 636, 368, 190}, 0.06f, 8, UI_CARD_BG);
    DrawUiText("MAX. RYCHLOST", 908, 646, 18, UI_ACCENT_2, true);
    for (int n = 1; n <= app.currentMoto.poc_p; ++n) {
        float vmax = app.currentMoto.c_ot * app.currentMoto.konst[n];
        int barY = 670 + (n - 1) * 24;
        DrawUiText(TextFormat("%d. st.", n), 908, static_cast<float>(barY), 18, UI_TEXT_MAIN);
        DrawUiText(TextFormat("%.0f km/h", vmax), 1140, static_cast<float>(barY), 18, UI_TEXT_MAIN);
        DrawRectangleRounded({985, static_cast<float>(barY) + 5, 140, 8}, 0.5f, 4, UI_BG_DARK);
        float fillW = std::clamp((vmax / 320.0f) * 140.0f, 10.0f, 140.0f);
        DrawRectangleRounded({985, static_cast<float>(barY) + 5, fillW, 8}, 0.5f, 4, UI_ACCENT);
    }

    DrawUiButton(kBtnModeToggle,
                 app.timeAttackMode ? "Režim: ČASOVKA (3 kola)" : "Režim: VOLNÁ JÍZDA",
                 mouseHD,
                 app.timeAttackMode ? Color{34, 197, 94, 230} : UI_CARD_BG,
                 UI_ACCENT_2,
                 app.timeAttackMode ? UI_BG_DARK : UI_TEXT_MAIN,
                 UI_BG_DARK, 19.0f, 0.25f);
    DrawUiButton(kBtnStartRace, "VYRAZIT NA TRAŤ", mouseHD, UI_ACCENT, {255, 75, 90, 255}, WHITE, WHITE, 26.0f, 0.2f);
}

void UpdateScreensaver(AppContext& app, float dt) {
    app.audio.Update(0.0f, false, false);
    if (GetKeyPressed() != 0 || IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        app.EnterMenu();
        return;
    }

    float dt60 = dt * 60.0f;
    for (int p = 0; p < 6; ++p) {
        app.spPoints[p].x += std::cos(app.spPoints[p].angle) * 5.0f * dt60;
        app.spPoints[p].y -= std::sin(app.spPoints[p].angle) * 5.0f * dt60;
        if (app.spPoints[p].x <= 0 || app.spPoints[p].x >= VIRT_W) {
            app.spPoints[p].angle = PI - app.spPoints[p].angle;
            app.spPoints[p].x = std::clamp(app.spPoints[p].x, 1.0f, static_cast<float>(VIRT_W - 1));
        }
        if (app.spPoints[p].y <= 0 || app.spPoints[p].y >= VIRT_H) {
            app.spPoints[p].angle = -app.spPoints[p].angle;
            app.spPoints[p].y = std::clamp(app.spPoints[p].y, 1.0f, static_cast<float>(VIRT_H - 1));
        }
    }
}

void DrawScreensaver(const AppContext& app) {
    DrawRectangle(0, 0, VIRT_W, VIRT_H, {10, 12, 18, 255});
    for (int i = 0; i < 3; ++i) {
        DrawLineEx({app.spPoints[i * 2].x, app.spPoints[i * 2].y},
                   {app.spPoints[i * 2 + 1].x, app.spPoints[i * 2 + 1].y}, 4.0f, app.spColors[i]);
    }
    DrawUiText(GetTimeString().c_str(), 24, 20, 32, UI_TEXT_MUTED);
}

} // namespace

void AppContext::EnterMenu() {
    znacky = ReadLines("znacky.ini");
    selectedBrandIdx = -1;
    modelyZnacky.clear();
    SafeUnloadTexture(menuLogoTex);
    const char* logos[3] = {"yam.bmp", "hanzlik.bmp", "stojka.bmp"};
    menuLogoTex = LoadBmp16(logos[GetRandomValue(0, 2)]);
    idleTimer = GetTime();
    state = AppState::MENU;
}

void AppContext::EnterSubmenu(const std::string& datFile) {
    if (!LoadMotoData(datFile, currentMoto)) return;
    currentInfLines = ReadLines(currentMoto.fileStem + ".inf");
    SafeUnloadTexture(subMotoTex);
    subMotoTex = LoadBmp16(currentMoto.fileStem + ".bmp");
    if (!subMotoTex.id) subMotoTex = LoadBmp16("default.bmp");
    state = AppState::SUBMENU;
}

void AppContext::EnterRace() {
    const TrackInfo* tr = (!tracks.empty() && selectedTrackIdx >= 0 &&
                           selectedTrackIdx < static_cast<int>(tracks.size()))
        ? &tracks[selectedTrackIdx] : nullptr;
    InitRace(race, currentMoto, audio, tr, timeAttackMode);
    state = AppState::RACE;
}

void AppContext::EnterScreensaver() {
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

void AppContext::Init() {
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

void AppContext::Shutdown() {
    SafeUnloadTexture(demoTex);
    SafeUnloadTexture(menuLogoTex);
    SafeUnloadTexture(subMotoTex);
    race.sprites.Unload();
    audio.Close();
    UnloadUiFonts();
    CloseWindow();
}

void AppContext::UpdateAndDraw() {
    float dt = std::clamp(GetFrameTime(), 0.0f, 0.05f);

    float scale = std::min(static_cast<float>(GetScreenWidth()) / VIRT_W,
                           static_cast<float>(GetScreenHeight()) / VIRT_H);
    float offsetX = (GetScreenWidth() - VIRT_W * scale) * 0.5f;
    float offsetY = (GetScreenHeight() - VIRT_H * scale) * 0.5f;

    Vector2 rawMouse = GetMousePosition();
    Vector2 mouseHD = {
        std::clamp((rawMouse.x - offsetX) / scale, 0.0f, static_cast<float>(VIRT_W - 1)),
        std::clamp((rawMouse.y - offsetY) / scale, 0.0f, static_cast<float>(VIRT_H - 1))
    };

    if (IsKeyPressed(KEY_M)) soundMuted = !soundMuted;

    const TrackInfo* activeTrack = tracks.empty() ? nullptr : &tracks[selectedTrackIdx];

    switch (state) {
        case AppState::DEMO:
            UpdateDemo(*this);
            break;
        case AppState::MENU:
            UpdateMenu(*this, mouseHD, rawMouse);
            break;
        case AppState::SUBMENU:
            UpdateSubmenu(*this, mouseHD);
            break;
        case AppState::SCREENSAVER:
            UpdateScreensaver(*this, dt);
            break;
        case AppState::RACE:
            if (UpdateRace(race, currentMoto, activeTrack, mouseHD, dt, soundMuted, audio)) {
                EnterSubmenu(currentMoto.fileStem + ".dat");
            }
            break;
    }

    cam.offset = {offsetX, offsetY};
    cam.target = {0.0f, 0.0f};
    cam.rotation = 0.0f;
    cam.zoom = scale;

    BeginDrawing();
    ClearBackground(BLACK);
    BeginMode2D(cam);
    DrawRectangle(0, 0, VIRT_W, VIRT_H, UI_BG_DARK);

    switch (state) {
        case AppState::DEMO:        DrawDemo(*this); break;
        case AppState::MENU:        DrawMenu(*this, mouseHD); break;
        case AppState::SUBMENU:     DrawSubmenu(*this, mouseHD); break;
        case AppState::SCREENSAVER: DrawScreensaver(*this); break;
        case AppState::RACE:        DrawRace(race, currentMoto, activeTrack, mouseHD, soundMuted); break;
    }

    EndMode2D();
    EndDrawing();
}
