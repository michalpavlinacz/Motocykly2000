#include "screens.hpp"
#include "assets.hpp"
#include "ui.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>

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
constexpr Rectangle kBtnPrevTrack    = {904, 592, 152, 32};
constexpr Rectangle kBtnNextTrack    = {1080, 592, 152, 32};
constexpr Rectangle kBtnTrackRecords = {904, 562, 328, 26};
constexpr Rectangle kBtnStartRace    = {884, 850, 368, 80};
constexpr Rectangle kBtnMotoParams   = {730, 20, 214, 44};
constexpr Rectangle kBtnCloseParams  = {490, 790, 300, 56};
constexpr int kTrackRecordVisibleRows = 14;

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
#endif
    if (IsUiClicked(kBtnManageMoto, mouseHD)) {
        if (!app.soundMuted) app.audio.Beep(880.0f, 0.045f);
        app.EnterManageMoto();
        return;
    }

    for (size_t i = 0; i < app.znacky.size(); ++i) {
        Rectangle itemBox = {40, 96.0f + i * 48.0f, 348, 44};
        if (IsUiClicked(itemBox, mouseHD)) {
            app.selectedBrandIdx = static_cast<int>(i);
            if (!app.soundMuted) app.audio.Beep(880.0f, 0.04f);
            app.modelyZnacky = DiscoverModels(app.znacky[i]);
            return;
        }
    }

    if (app.selectedBrandIdx >= 0) {
        for (size_t l = 0; l < app.modelyZnacky.size(); ++l) {
            Rectangle itemBox = {432, 96.0f + l * 48.0f, 404, 44};
            if (IsUiClicked(itemBox, mouseHD)) {
                if (!app.soundMuted) app.audio.Beep(1046.0f, 0.05f);
                app.EnterSubmenu(app.znacky[app.selectedBrandIdx], app.modelyZnacky[l]);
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

    DrawUiButton(kBtnManageMoto, "Správa motocyklů", mouseHD, UI_CARD_BG, UI_ACCENT_2, UI_TEXT_MAIN, UI_BG_DARK, 26.0f, 0.2f);

    if (app.showHelpModal) {
        DrawHelpModal();
    }
}

void DrawMotoParamsModal(const MotoData& moto) {
    DrawRectangle(0, 0, VIRT_W, VIRT_H, {10, 12, 18, 225});
    DrawRectangleRounded({160, 80, 960, 800}, 0.04f, 10, UI_CARD_BG);
    DrawRectangleLinesEx({160, 80, 960, 800}, 2.0f, UI_ACCENT_2);

    DrawUiText(TextFormat("PARAMETRY (.DAT) // %s %s", moto.znacka.c_str(), moto.model.c_str()),
               200, 110, 30, UI_ACCENT_2, true);
    DrawUiText(TextFormat("Soubor: %s/%s.dat", moto.modelDir.c_str(), moto.fileStem.c_str()),
               200, 152, 19, UI_TEXT_MUTED);

    const char* typName = (moto.typ_m == 1) ? "1 - Chopper"
                        : (moto.typ_m == 3) ? "3 - Cross / Enduro"
                                            : "2 - Silniční / Sportovní";
    double obvod = PI * ((moto.vel_kola * 2.54 / 100.0) + (2.0 * (moto.sirka_pneu / 1000.0) * (moto.proc_vyska / 100.0)));

    // Levý sloupec: motor, převodovka, kolo
    DrawUiText("MOTOR A KATEGORIE", 200, 202, 22, UI_ACCENT, true);
    DrawUiText(TextFormat("Kategorie (typ_m): %s", typName), 200, 236, 20, UI_TEXT_MAIN);
    DrawUiText(TextFormat("Červené otáčky (c_ot): %d ot/min", moto.c_ot), 200, 266, 20, UI_TEXT_MAIN);
    DrawUiText(TextFormat("Max. otáčky (max_ot): %d ot/min", moto.max_ot), 200, 296, 20, UI_TEXT_MAIN);

    DrawUiText("PŘEVODY", 200, 348, 22, UI_ACCENT, true);
    DrawUiText(TextFormat("Primární převod (prim_p): %.3f", moto.prim_p), 200, 382, 20, UI_TEXT_MAIN);
    DrawUiText(TextFormat("Sekundární převod (sek_p): %.3f", moto.sek_p), 200, 412, 20, UI_TEXT_MAIN);
    DrawUiText(TextFormat("Počet stupňů (poc_p): %d", moto.poc_p), 200, 442, 20, UI_TEXT_MAIN);

    DrawUiText("ZADNÍ KOLO A PNEU", 200, 494, 22, UI_ACCENT, true);
    DrawUiText(TextFormat("Šířka pneu: %d mm", moto.sirka_pneu), 200, 528, 20, UI_TEXT_MAIN);
    DrawUiText(TextFormat("Profil pneu: %d %%", moto.proc_vyska), 200, 558, 20, UI_TEXT_MAIN);
    DrawUiText(TextFormat("Průměr ráfku: %d\"", moto.vel_kola), 200, 588, 20, UI_TEXT_MAIN);
    DrawUiText(TextFormat("Obvod kola: %.3f m", obvod), 200, 618, 20, UI_TEXT_MUTED);

    // Pravý sloupec: tabulka rychlostních stupňů
    DrawUiText("RYCHLOSTNÍ STUPNĚ", 680, 202, 22, UI_ACCENT, true);
    DrawUiText("Stupeň", 680, 236, 18, UI_TEXT_MUTED, true);
    DrawUiText("Převod", 770, 236, 18, UI_TEXT_MUTED, true);
    DrawUiText("Konstanta", 865, 236, 18, UI_TEXT_MUTED, true);
    DrawUiText("Vmax (c_ot)", 975, 236, 18, UI_TEXT_MUTED, true);

    for (int i = 0; i < moto.poc_p; ++i) {
        float rowY = 268.0f + i * 32.0f;
        float konst = (i + 1 < static_cast<int>(moto.konst.size())) ? moto.konst[i + 1] : 0.0f;
        float vmax = moto.c_ot * konst;
        DrawUiText(TextFormat("%d.", i + 1), 690, rowY, 20, UI_ACCENT_2, true);
        DrawUiText(TextFormat("%.3f", moto.prevod[i]), 770, rowY, 20, UI_TEXT_MAIN);
        DrawUiText(TextFormat("%.5f", konst), 865, rowY, 20, UI_TEXT_MUTED);
        DrawUiText(TextFormat("%.0f km/h", vmax), 980, rowY, 20, UI_TEXT_MAIN);
    }

    DrawRectangleRounded(kBtnCloseParams, 0.25f, 8, UI_ACCENT);
    DrawUiTextCentered("ZAVŘÍT", kBtnCloseParams, 22, WHITE, true);
}

void DrawTrackRecordsModal(const AppContext& app, const TrackInfo& track, Vector2 mouseHD) {
    DrawRectangle(0, 0, VIRT_W, VIRT_H, {10, 12, 18, 230});
    DrawRectangleRounded({160, 80, 960, 800}, 0.04f, 10, UI_CARD_BG);
    DrawRectangleLinesEx({160, 80, 960, 800}, 2.0f, UI_ACCENT_2);
    DrawUiText(TextFormat("REKORDY KOL // %s", track.name.c_str()), 200, 108, 32, UI_ACCENT_2, true);
    DrawUiText("Nejlepší čas každého modelu na této trati", 200, 151, 19, UI_TEXT_MUTED);

    DrawRectangleRounded({192, 190, 896, 42}, 0.12f, 6, {15, 18, 24, 255});
    DrawUiText("#", 212, 201, 18, UI_TEXT_MUTED, true);
    DrawUiText("MODEL", 256, 201, 16, UI_TEXT_MUTED, true);
    DrawUiText("KOLO", 570, 201, 14, UI_TEXT_MUTED, true);
    DrawUiText("PRŮMĚR km/h", 732, 201, 14, UI_TEXT_MUTED, true);
    DrawUiText("MAX km/h", 934, 201, 14, UI_TEXT_MUTED, true);

    constexpr int rowY = 238;
    constexpr int rowHeight = 36;
    const float trackLengthKm = track.TotalLengthKm();
    DrawRectangleRounded({192, 236, 896, 510}, 0.08f, 8, {15, 18, 24, 180});
    if (app.trackLapRecords.empty()) {
        DrawUiTextCentered("Tato trať zatím nemá uložené časy kol.",
                           {192, 236, 896, 510}, 23, UI_TEXT_MUTED);
    } else {
        for (int row = 0; row < kTrackRecordVisibleRows; ++row) {
            size_t index = static_cast<size_t>(app.trackRecordsScroll + row);
            if (index >= app.trackLapRecords.size()) break;
            const TrackLapRecord& record = app.trackLapRecords[index];
            Rectangle box = {204, static_cast<float>(rowY + row * rowHeight),
                             872, 32};
            if (index == 0) DrawRectangleRounded(box, 0.12f, 6, {34, 197, 94, 42});
            else if (row % 2 == 1) DrawRectangleRounded(box, 0.12f, 6, {255, 255, 255, 10});

            int tenths = static_cast<int>(std::round(record.bestLap * 10.0));
            const char* lapText = TextFormat("%02d:%02d.%d", tenths / 600, (tenths / 10) % 60, tenths % 10);
            int avgSpeed = (trackLengthKm > 0.0f)
                ? static_cast<int>(std::round(trackLengthKm / (record.bestLap / 3600.0)))
                : 0;
            const char* avgText = (avgSpeed > 0) ? TextFormat("%d", avgSpeed) : "--";
            const char* maxText = (record.maxSpeedKmh > 0.0f)
                ? TextFormat("%d", static_cast<int>(std::round(record.maxSpeedKmh)))
                : "--";
            Color rowColor = index == 0 ? Color{74, 222, 128, 255} : UI_TEXT_MAIN;
            DrawUiText(TextFormat("%d.", static_cast<int>(index + 1)),
                       216, static_cast<float>(rowY + row * rowHeight + 7), 18,
                       index == 0 ? Color{74, 222, 128, 255} : UI_TEXT_MUTED, index == 0);
            DrawUiText(record.model.c_str(), 256, static_cast<float>(rowY + row * rowHeight + 7),
                       17, rowColor, index == 0);
            DrawUiText(lapText, 570, static_cast<float>(rowY + row * rowHeight + 7),
                       17, rowColor, true);
            DrawUiText(avgText, 775, static_cast<float>(rowY + row * rowHeight + 7),
                       17, rowColor, true);
            DrawUiText(maxText, 970, static_cast<float>(rowY + row * rowHeight + 7),
                       17, rowColor, true);
        }
    }

    int firstShown = app.trackLapRecords.empty() ? 0 : app.trackRecordsScroll + 1;
    int lastShown = std::min(static_cast<int>(app.trackLapRecords.size()),
                             app.trackRecordsScroll + kTrackRecordVisibleRows);
    DrawUiText(TextFormat("%d-%d z %d modelů", firstShown, lastShown,
                          static_cast<int>(app.trackLapRecords.size())),
               200, 755, 17, UI_TEXT_MUTED);
    if (app.trackLapRecords.size() > kTrackRecordVisibleRows) {
        DrawUiText("Kolečko myši nebo šipky nahoru/dolů: posun tabulky",
                   470, 755, 17, UI_TEXT_MUTED);
    }
    DrawUiButton(kBtnCloseParams, "ZAVŘÍT", mouseHD, UI_ACCENT, {255, 75, 90, 255},
                 WHITE, WHITE, 22.0f, 0.2f);
}

void UpdateSubmenu(AppContext& app, Vector2 mouseHD) {
    app.audio.Update(0.0f, false, !app.soundMuted);

    if (app.showTrackRecordsModal) {
        if (IsKeyPressed(KEY_ESCAPE) || IsMouseButtonPressed(MOUSE_RIGHT_BUTTON) ||
            IsUiClicked(kBtnCloseParams, mouseHD)) {
            app.showTrackRecordsModal = false;
            if (!app.soundMuted) app.audio.Beep(440.0f, 0.04f);
            return;
        }
        int maxScroll = std::max(0, static_cast<int>(app.trackLapRecords.size()) -
                                    kTrackRecordVisibleRows);
        float wheel = GetMouseWheelMove();
        if (wheel != 0.0f) {
            app.trackRecordsScroll = std::clamp(
                app.trackRecordsScroll - static_cast<int>(std::round(wheel)), 0, maxScroll);
        }
        if (IsKeyPressed(KEY_UP)) app.trackRecordsScroll = std::max(0, app.trackRecordsScroll - 1);
        if (IsKeyPressed(KEY_DOWN)) app.trackRecordsScroll = std::min(maxScroll, app.trackRecordsScroll + 1);
        return;
    }

    if (app.showParamsModal) {
        if (IsKeyPressed(KEY_ESCAPE) || IsMouseButtonPressed(MOUSE_RIGHT_BUTTON) || IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            app.showParamsModal = false;
            if (!app.soundMuted) app.audio.Beep(440.0f, 0.04f);
        }
        return;
    }

    if (IsKeyPressed(KEY_ESCAPE) || IsMouseButtonPressed(MOUSE_RIGHT_BUTTON)) {
        if (!app.soundMuted) app.audio.Beep(440.0f, 0.045f);
        app.EnterMenu();
        return;
    }

    if (IsUiClicked(kBtnMotoParams, mouseHD)) {
        app.showParamsModal = true;
        if (!app.soundMuted) app.audio.Beep(880.0f, 0.04f);
        return;
    }

    if (IsUiClicked(kBtnTrackRecords, mouseHD) && !app.tracks.empty()) {
        const TrackInfo& track = app.tracks[app.selectedTrackIdx];
        app.trackLapRecords = GetTrackLapRecords(&track);
        app.trackRecordsScroll = 0;
        app.showTrackRecordsModal = true;
        if (!app.soundMuted) app.audio.Beep(880.0f, 0.04f);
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
            if (ToUpper(app.modelyZnacky[i]) == ToUpper(app.currentMoto.modelFolder)) {
                idx = static_cast<int>(i);
                break;
            }
        }
        idx += prevModel ? -1 : 1;
        if (idx < 0) idx = static_cast<int>(app.modelyZnacky.size()) - 1;
        if (idx >= static_cast<int>(app.modelyZnacky.size())) idx = 0;
        if (!app.soundMuted) app.audio.Beep(740.0f, 0.035f);
        app.EnterSubmenu(app.currentMoto.brandFolder, app.modelyZnacky[idx]);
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
    DrawUiButton(kBtnMotoParams, "Parametry (.dat)", mouseHD, UI_CARD_BG, UI_ACCENT_2, UI_TEXT_MAIN, UI_BG_DARK, 20.0f, 0.25f);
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
    DrawUiButton(kBtnTrackRecords, "VŠECHNY REKORDY KOL", mouseHD,
                 UI_CARD_HOVER, UI_ACCENT_2, UI_TEXT_MAIN, UI_BG_DARK, 17.0f);
    DrawUiButton(kBtnPrevTrack, "< Trať", mouseHD, UI_CARD_HOVER,
                 UI_ACCENT_2, UI_TEXT_MAIN, UI_BG_DARK, 18.0f);
    DrawUiButton(kBtnNextTrack, "Trať >", mouseHD, UI_CARD_HOVER,
                 UI_ACCENT_2, UI_TEXT_MAIN, UI_BG_DARK, 18.0f);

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

    DrawUiButton(kBtnStartRace, "VYRAZIT NA TRAŤ", mouseHD, UI_ACCENT, {255, 75, 90, 255}, WHITE, WHITE, 28.0f, 0.2f);

    if (app.showParamsModal) {
        DrawMotoParamsModal(app.currentMoto);
    } else if (app.showTrackRecordsModal && !app.tracks.empty()) {
        DrawTrackRecordsModal(app, app.tracks[app.selectedTrackIdx], mouseHD);
    }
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

// --- Grafická správa motocyklů (přidání / smazání) ---

constexpr int kTireWidths[]   = {100, 110, 120, 130, 140, 150, 160, 170, 180, 190, 200};
constexpr int kTireProfiles[] = {50, 55, 60, 65, 70, 75, 80, 90, 100};
constexpr int kRimSizes[]     = {15, 16, 17, 18, 19, 21};
constexpr int kRedRpmOpts[]   = {5000, 6500, 8000, 10000, 12500, 14000};
constexpr int kMaxRpmOpts[]   = {6500, 8500, 9500, 11500, 13500, 15000};

constexpr Rectangle kMgmtTabAdd     = {570, 14, 210, 44};
constexpr Rectangle kMgmtTabDelete  = {792, 14, 200, 44};
constexpr Rectangle kMgmtBtnBack    = {1110, 14, 138, 44};
constexpr Rectangle kMgmtBtnReset   = {780, 878, 210, 56};
constexpr Rectangle kMgmtBtnSave    = {1008, 878, 242, 56};
constexpr Rectangle kMgmtBtnDelDo   = {960, 878, 290, 56};

constexpr Rectangle kFldBrand  = {48, 234, 562, 36};
constexpr Rectangle kFldModel  = {48, 306, 272, 36};
constexpr Rectangle kFldStem   = {338, 306, 272, 36};
constexpr Rectangle kFldRedRpm = {670, 152, 140, 34};
constexpr Rectangle kFldMaxRpm = {670, 220, 140, 34};
constexpr Rectangle kFldPrim   = {670, 322, 170, 34};
constexpr Rectangle kFldSek    = {860, 322, 170, 34};
constexpr Rectangle kFldInf    = {670, 676, 562, 164};

enum class FieldKind { TEXT, STEM, INT, FLOAT, MULTILINE };

float ParseFloatSafe(const std::string& s, float fallback = 0.0f) {
    if (s.empty()) return fallback;
    char* end = nullptr;
    float v = std::strtof(s.c_str(), &end);
    return (end == s.c_str()) ? fallback : v;
}

int ParseIntSafe(const std::string& s, int fallback = 0) {
    if (s.empty()) return fallback;
    char* end = nullptr;
    long v = std::strtol(s.c_str(), &end, 10);
    return (end == s.c_str()) ? fallback : static_cast<int>(v);
}

void AppendCodepointUtf8(std::string& s, int cp) {
    if (cp < 0x80) {
        s.push_back(static_cast<char>(cp));
    } else if (cp < 0x800) {
        s.push_back(static_cast<char>(0xC0 | (cp >> 6)));
        s.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp < 0x10000) {
        s.push_back(static_cast<char>(0xE0 | (cp >> 12)));
        s.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        s.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else {
        s.push_back(static_cast<char>(0xF0 | (cp >> 18)));
        s.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
        s.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        s.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
}

void PopLastUtf8Char(std::string& s) {
    while (!s.empty() && (static_cast<unsigned char>(s.back()) & 0xC0) == 0x80) {
        s.pop_back();
    }
    if (!s.empty()) s.pop_back();
}

std::string MakeSlugFromModel(const std::string& model) {
    std::string out;
    for (unsigned char c : model) {
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_') {
            out.push_back(static_cast<char>(c));
        }
    }
    return out;
}

void HandleTextFieldInput(std::string& target, FieldKind kind, size_t maxLen) {
    int cp = 0;
    while ((cp = GetCharPressed()) > 0) {
        if (target.size() >= maxLen) continue;
        if (kind == FieldKind::INT) {
            if (cp >= '0' && cp <= '9') target.push_back(static_cast<char>(cp));
        } else if (kind == FieldKind::FLOAT) {
            if (cp == ',') cp = '.';
            if ((cp >= '0' && cp <= '9') || (cp == '.' && target.find('.') == std::string::npos)) {
                target.push_back(static_cast<char>(cp));
            }
        } else if (kind == FieldKind::STEM) {
            if ((cp >= 'A' && cp <= 'Z') || (cp >= 'a' && cp <= 'z') ||
                (cp >= '0' && cp <= '9') || cp == '-' || cp == '_') {
                target.push_back(static_cast<char>(cp));
            }
        } else {
            if (cp >= 32) AppendCodepointUtf8(target, cp);
        }
    }
    if (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) {
        PopLastUtf8Char(target);
    }
    if (kind == FieldKind::MULTILINE && IsKeyPressed(KEY_ENTER) && target.size() + 1 < maxLen) {
        target.push_back('\n');
    }
}

void DrawSelectChip(Rectangle box, const char* label, bool selected, Vector2 mouseHD, float fontSize = 18.0f) {
    bool hov = IsUiHovered(box, mouseHD);
    Color bg = selected ? UI_ACCENT_2 : (hov ? UI_CARD_HOVER : Color{22, 26, 35, 255});
    Color fg = selected ? UI_BG_DARK : UI_TEXT_MAIN;
    DrawRectangleRounded(box, 0.22f, 6, bg);
    if (!selected) DrawRectangleLinesEx(box, 1.0f, {55, 65, 85, 255});
    DrawUiTextCentered(label, box, fontSize, fg, selected);
}

void DrawTextInputBox(Rectangle box, const std::string& value, const char* placeholder,
                      bool focused, Vector2 mouseHD, float fontSize = 19.0f) {
    bool hov = IsUiHovered(box, mouseHD);
    DrawRectangleRounded(box, 0.16f, 6, {18, 21, 28, 255});
    DrawRectangleLinesEx(box, focused ? 2.0f : 1.0f,
                         focused ? UI_ACCENT_2 : (hov ? UI_TEXT_MUTED : Color{55, 65, 85, 255}));
    bool showCursor = focused && (static_cast<int>(GetTime() * 2.0) % 2 == 0);
    if (value.empty() && !focused) {
        DrawUiText(placeholder, box.x + 10.0f, box.y + (box.height - fontSize) * 0.5f, fontSize, UI_TEXT_MUTED);
    } else {
        std::string disp = showCursor ? (value + "|") : value;
        DrawUiText(disp.c_str(), box.x + 10.0f, box.y + (box.height - fontSize) * 0.5f, fontSize, UI_TEXT_MAIN);
    }
}

struct BrandChipLayout {
    Rectangle box;
    std::string label;
    bool isCustom = false;
};

std::vector<BrandChipLayout> BuildBrandChips(const std::vector<std::string>& brands) {
    std::vector<BrandChipLayout> chips;
    float x = 48.0f;
    float y = 150.0f;
    const float maxX = 610.0f;
    const float h = 30.0f;
    for (const auto& b : brands) {
        float w = std::max(68.0f, MeasureUiText(b.c_str(), 17.0f, true).x + 20.0f);
        if (x + w > maxX && x > 48.0f) {
            x = 48.0f;
            y += 36.0f;
        }
        chips.push_back({{x, y, w, h}, b, false});
        x += w + 6.0f;
    }
    float customW = 84.0f;
    if (x + customW > maxX && x > 48.0f) {
        x = 48.0f;
        y += 36.0f;
    }
    chips.push_back({{x, y, customW, h}, "+ Jiná", true});
    return chips;
}

Rectangle GearFieldRect(int gearIdx) {
    int col = gearIdx / 4;
    int row = gearIdx % 4;
    return {670.0f + col * 290.0f + 30.0f, 462.0f + row * 42.0f, 108.0f, 34.0f};
}

Rectangle TireWidthRect(int idx) {
    int row = idx / 6;
    int col = idx % 6;
    return {48.0f + col * 94.0f, 502.0f + row * 36.0f, 88.0f, 30.0f};
}

Rectangle TireProfileRect(int idx) {
    int row = idx / 5;
    int col = idx % 5;
    return {48.0f + col * 114.0f, 604.0f + row * 36.0f, 106.0f, 30.0f};
}

Rectangle RimSizeRect(int idx) {
    return {48.0f + idx * 94.0f, 706.0f, 88.0f, 34.0f};
}

Rectangle RpmChipRect(float y, int idx) {
    return {820.0f + idx * 69.0f, y, 64.0f, 34.0f};
}

MotoData BuildMotoFromForm(const ManageMotoState& m) {
    MotoData d;
    d.znacka = Trim(m.znacka);
    d.model = Trim(m.model);
    d.fileStem = Trim(m.fileStem);
    d.typ_m = m.typ_m;
    d.poc_p = m.poc_p;
    d.prim_p = ParseFloatSafe(m.primStr, 0.0f);
    d.sek_p = ParseFloatSafe(m.sekStr, 0.0f);
    d.prevod.resize(m.poc_p);
    for (int i = 0; i < m.poc_p; ++i) {
        d.prevod[i] = ParseFloatSafe(m.prevodStr[i], 0.0f);
    }
    d.c_ot = ParseIntSafe(m.cOtStr, 0);
    d.max_ot = ParseIntSafe(m.maxOtStr, 0);
    d.sirka_pneu = m.sirka_pneu;
    d.proc_vyska = m.proc_vyska;
    d.vel_kola = m.vel_kola;
    if (d.prim_p > 0.0f && d.sek_p > 0.0f) {
        bool ok = true;
        for (float p : d.prevod) if (p <= 0.0f) ok = false;
        if (ok) d.SpoctiKonstanty();
    }
    return d;
}

void RefreshDeleteEntries(ManageMotoState& m) {
    m.deleteEntries.clear();
    for (const auto& b : DiscoverBrands()) {
        for (const auto& mod : DiscoverModels(b)) {
            m.deleteEntries.push_back({b, mod});
        }
    }
    m.deleteSelectedIdx = -1;
    m.deleteScroll = 0;
    m.confirmDelete = false;
}

void UpdateManageMoto(AppContext& app, Vector2 mouseHD) {
    app.audio.Update(0.0f, false, !app.soundMuted);
    ManageMotoState& m = app.manage;

    if (IsKeyPressed(KEY_ESCAPE) || IsUiClicked(kMgmtBtnBack, mouseHD)) {
        if (!app.soundMuted) app.audio.Beep(440.0f, 0.045f);
        app.EnterMenu();
        return;
    }

    if (IsUiClicked(kMgmtTabAdd, mouseHD)) {
        m.tab = 0;
        m.activeField = -1;
        m.statusMsg.clear();
        if (!app.soundMuted) app.audio.Beep(880.0f, 0.04f);
        return;
    }
    if (IsUiClicked(kMgmtTabDelete, mouseHD)) {
        m.tab = 1;
        m.activeField = -1;
        m.statusMsg.clear();
        RefreshDeleteEntries(m);
        if (!app.soundMuted) app.audio.Beep(880.0f, 0.04f);
        return;
    }

    if (m.tab == 1) {
        float wheel = GetMouseWheelMove();
        int maxRows = std::max(0, static_cast<int>(m.deleteEntries.size()) - 14);
        if (wheel != 0.0f) {
            m.deleteScroll = std::clamp(m.deleteScroll - static_cast<int>(wheel * 2.0f), 0, maxRows);
        }
        for (int i = 0; i < 14; ++i) {
            int idx = m.deleteScroll + i;
            if (idx >= static_cast<int>(m.deleteEntries.size())) break;
            Rectangle rowBox = {48, 150.0f + i * 48.0f, 1184, 42};
            if (IsUiClicked(rowBox, mouseHD)) {
                m.deleteSelectedIdx = idx;
                m.confirmDelete = false;
                m.statusMsg.clear();
                if (!app.soundMuted) app.audio.Beep(880.0f, 0.035f);
                return;
            }
        }
        if (m.deleteSelectedIdx >= 0 && m.deleteSelectedIdx < static_cast<int>(m.deleteEntries.size()) &&
            IsUiClicked(kMgmtBtnDelDo, mouseHD)) {
            if (!m.confirmDelete) {
                m.confirmDelete = true;
                if (!app.soundMuted) app.audio.Beep(660.0f, 0.04f);
            } else {
                const auto& sel = m.deleteEntries[m.deleteSelectedIdx];
                std::string err;
                if (DeleteMotoFromCatalog(sel.brand, sel.model, err)) {
                    m.statusMsg = "Smazáno: " + sel.brand + " / " + sel.model;
                    m.statusIsError = false;
                    app.znacky = DiscoverBrands();
                    RefreshDeleteEntries(m);
                    if (!app.soundMuted) app.audio.Beep(1046.0f, 0.05f);
                } else {
                    m.statusMsg = err;
                    m.statusIsError = true;
                }
            }
        }
        return;
    }

    // Tab 0: Přidat motocykl
    auto chips = BuildBrandChips(app.znacky);
    for (const auto& c : chips) {
        if (IsUiClicked(c.box, mouseHD)) {
            if (c.isCustom) {
                m.customBrand = true;
                m.znacka.clear();
                m.activeField = 0;
            } else {
                m.customBrand = false;
                m.znacka = c.label;
                m.activeField = -1;
            }
            if (!app.soundMuted) app.audio.Beep(880.0f, 0.035f);
            return;
        }
    }

    // Kliknutí na textová pole
    if (IsUiClicked(kFldBrand, mouseHD))  { m.activeField = 0; m.customBrand = true; return; }
    if (IsUiClicked(kFldModel, mouseHD))  { m.activeField = 1; return; }
    if (IsUiClicked(kFldStem, mouseHD))   { m.activeField = 2; return; }
    if (IsUiClicked(kFldPrim, mouseHD))   { m.activeField = 3; return; }
    if (IsUiClicked(kFldSek, mouseHD))    { m.activeField = 4; return; }
    if (IsUiClicked(kFldRedRpm, mouseHD)) { m.activeField = 5; return; }
    if (IsUiClicked(kFldMaxRpm, mouseHD)) { m.activeField = 6; return; }
    if (IsUiClicked(kFldInf, mouseHD))    { m.activeField = 7; return; }
    for (int g = 0; g < m.poc_p; ++g) {
        if (IsUiClicked(GearFieldRect(g), mouseHD)) {
            m.activeField = 10 + g;
            return;
        }
    }

    // Výběr kategorie (typ_m)
    for (int t = 1; t <= 3; ++t) {
        Rectangle box = {48.0f + (t - 1) * 191.0f, 388.0f, 180.0f, 42.0f};
        if (IsUiClicked(box, mouseHD)) {
            m.typ_m = t;
            if (!app.soundMuted) app.audio.Beep(880.0f, 0.035f);
            return;
        }
    }

    // Výběr šířky pneu
    for (int i = 0; i < static_cast<int>(std::size(kTireWidths)); ++i) {
        if (IsUiClicked(TireWidthRect(i), mouseHD)) {
            m.sirka_pneu = kTireWidths[i];
            if (!app.soundMuted) app.audio.Beep(880.0f, 0.03f);
            return;
        }
    }

    // Výběr profilu pneu
    for (int i = 0; i < static_cast<int>(std::size(kTireProfiles)); ++i) {
        if (IsUiClicked(TireProfileRect(i), mouseHD)) {
            m.proc_vyska = kTireProfiles[i];
            if (!app.soundMuted) app.audio.Beep(880.0f, 0.03f);
            return;
        }
    }

    // Výběr průměru ráfku
    for (int i = 0; i < static_cast<int>(std::size(kRimSizes)); ++i) {
        if (IsUiClicked(RimSizeRect(i), mouseHD)) {
            m.vel_kola = kRimSizes[i];
            if (!app.soundMuted) app.audio.Beep(880.0f, 0.03f);
            return;
        }
    }

    // Výběr červených a max. otáček
    for (int i = 0; i < static_cast<int>(std::size(kRedRpmOpts)); ++i) {
        if (IsUiClicked(RpmChipRect(152.0f, i), mouseHD)) {
            m.cOtStr = std::to_string(kRedRpmOpts[i]);
            if (ParseIntSafe(m.maxOtStr) < kRedRpmOpts[i]) {
                m.maxOtStr = std::to_string(kRedRpmOpts[i] + 1500);
            }
            if (!app.soundMuted) app.audio.Beep(880.0f, 0.03f);
            return;
        }
    }
    for (int i = 0; i < static_cast<int>(std::size(kMaxRpmOpts)); ++i) {
        if (IsUiClicked(RpmChipRect(220.0f, i), mouseHD)) {
            m.maxOtStr = std::to_string(kMaxRpmOpts[i]);
            if (!app.soundMuted) app.audio.Beep(880.0f, 0.03f);
            return;
        }
    }

    // Výběr počtu stupňů (1..8)
    for (int g = 1; g <= 8; ++g) {
        Rectangle box = {670.0f + (g - 1) * 71.0f, 392.0f, 65.0f, 32.0f};
        if (IsUiClicked(box, mouseHD)) {
            m.poc_p = g;
            if (m.activeField >= 10 + g) m.activeField = -1;
            if (!app.soundMuted) app.audio.Beep(880.0f, 0.035f);
            return;
        }
    }

    // Tlačítko Vymazat formulář
    if (IsUiClicked(kMgmtBtnReset, mouseHD)) {
        m = ManageMotoState{};
        if (!app.znacky.empty()) m.znacka = app.znacky[0];
        if (!app.soundMuted) app.audio.Beep(523.0f, 0.04f);
        return;
    }

    // Tlačítko Uložit motocykl
    if (IsUiClicked(kMgmtBtnSave, mouseHD)) {
        MotoData d = BuildMotoFromForm(m);
        std::string err;
        if (SaveMotoToCatalog(d, m.infText, err)) {
            app.znacky = DiscoverBrands();
            m.statusMsg = "Uloženo: " + d.znacka + " " + d.model + " (připraveno k jízdě v katalogu).";
            m.statusIsError = false;
            m.activeField = -1;
            if (!app.soundMuted) app.audio.Beep(1175.0f, 0.06f);
        } else {
            m.statusMsg = err;
            m.statusIsError = true;
            if (!app.soundMuted) app.audio.Beep(330.0f, 0.06f);
        }
        return;
    }

    // Klávesnice pro aktivní textové pole
    if (m.activeField >= 0) {
        if (IsKeyPressed(KEY_TAB)) {
            if (m.activeField < 7) m.activeField++;
            else if (m.activeField == 7) m.activeField = 10;
            else if (m.activeField < 10 + m.poc_p - 1) m.activeField++;
            else m.activeField = 0;
            return;
        }
        if (m.activeField != 7 && IsKeyPressed(KEY_ENTER)) {
            m.activeField = -1;
            return;
        }
        switch (m.activeField) {
            case 0: HandleTextFieldInput(m.znacka, FieldKind::TEXT, 32); break;
            case 1: {
                std::string before = m.model;
                HandleTextFieldInput(m.model, FieldKind::TEXT, 40);
                if (m.model != before && !m.stemEditedManually) {
                    m.fileStem = MakeSlugFromModel(m.model);
                }
                break;
            }
            case 2: {
                std::string before = m.fileStem;
                HandleTextFieldInput(m.fileStem, FieldKind::STEM, 24);
                if (m.fileStem != before) m.stemEditedManually = !m.fileStem.empty();
                break;
            }
            case 3: HandleTextFieldInput(m.primStr, FieldKind::FLOAT, 10); break;
            case 4: HandleTextFieldInput(m.sekStr, FieldKind::FLOAT, 10); break;
            case 5: HandleTextFieldInput(m.cOtStr, FieldKind::INT, 6); break;
            case 6: HandleTextFieldInput(m.maxOtStr, FieldKind::INT, 6); break;
            case 7: HandleTextFieldInput(m.infText, FieldKind::MULTILINE, 400); break;
            default:
                if (m.activeField >= 10 && m.activeField < 10 + m.poc_p) {
                    HandleTextFieldInput(m.prevodStr[m.activeField - 10], FieldKind::FLOAT, 10);
                }
                break;
        }
    }
}

void DrawManageMoto(const AppContext& app, Vector2 mouseHD) {
    const ManageMotoState& m = app.manage;

    // Horní lišta
    DrawRectangle(0, 0, VIRT_W, 72, {15, 18, 24, 255});
    DrawUiText("MOTOCYKLY 2000 // SPRÁVA KATALOGU", 32, 21, 28, UI_TEXT_MAIN, true);

    DrawUiButton(kMgmtTabAdd, "+ Přidat motocykl", mouseHD,
                 m.tab == 0 ? UI_ACCENT_2 : UI_CARD_BG, UI_ACCENT_2,
                 m.tab == 0 ? UI_BG_DARK : UI_TEXT_MAIN, UI_BG_DARK, 20.0f, 0.22f);
    DrawUiButton(kMgmtTabDelete, "Smazat motocykl", mouseHD,
                 m.tab == 1 ? UI_ACCENT : UI_CARD_BG, UI_ACCENT,
                 m.tab == 1 ? WHITE : UI_TEXT_MAIN, WHITE, 20.0f, 0.22f);
    DrawUiButton(kMgmtBtnBack, "Zpět (ESC)", mouseHD, UI_CARD_BG, UI_CARD_HOVER, UI_TEXT_MAIN, UI_TEXT_MAIN, 20.0f, 0.22f);

    if (m.tab == 1) {
        DrawRectangleRounded({28, 84, 1224, 776}, 0.03f, 8, UI_CARD_BG);
        DrawUiText("VYBERTE MOTOCYKL KE SMAZÁNÍ", 48, 104, 22, UI_ACCENT, true);
        if (m.deleteEntries.empty()) {
            DrawUiTextCentered("V katalogu nejsou žádné motocykly.", {28, 150, 1224, 650}, 24, UI_TEXT_MUTED);
        } else {
            for (int i = 0; i < 14; ++i) {
                int idx = m.deleteScroll + i;
                if (idx >= static_cast<int>(m.deleteEntries.size())) break;
                const auto& e = m.deleteEntries[idx];
                Rectangle rowBox = {48, 150.0f + i * 48.0f, 1184, 42};
                bool sel = (idx == m.deleteSelectedIdx);
                bool hov = IsUiHovered(rowBox, mouseHD);
                DrawRectangleRounded(rowBox, 0.18f, 6, sel ? UI_ACCENT : (hov ? UI_CARD_HOVER : Color{22, 26, 35, 255}));
                DrawUiText(TextFormat("%s  /  %s", e.brand.c_str(), e.model.c_str()),
                           66, rowBox.y + 10.0f, 22, sel ? WHITE : UI_TEXT_MAIN, sel);
            }
        }
        if (!m.statusMsg.empty()) {
            DrawUiText(m.statusMsg.c_str(), 32, 892, 20, m.statusIsError ? UI_ACCENT : Color{74, 222, 128, 255}, true);
        }
        if (m.deleteSelectedIdx >= 0) {
            const char* btnLabel = m.confirmDelete ? "POTVRDIT SMAZÁNÍ" : "Smazat vybraný";
            DrawUiButton(kMgmtBtnDelDo, btnLabel, mouseHD, UI_ACCENT, {255, 75, 90, 255}, WHITE, WHITE, 22.0f, 0.22f);
        }
        return;
    }

    // Tab 0: Levá karta (Značka, model, kategorie, zadní kolo)
    DrawRectangleRounded({28, 84, 602, 776}, 0.03f, 8, UI_CARD_BG);
    DrawUiText("ZÁKLADNÍ ÚDAJE", 48, 98, 20, UI_ACCENT_2, true);
    DrawUiText("Značka (vyberte nebo zadejte vlastní):", 48, 126, 17, UI_TEXT_MUTED);

    auto chips = BuildBrandChips(app.znacky);
    for (const auto& c : chips) {
        bool sel = c.isCustom ? m.customBrand : (!m.customBrand && ToLower(m.znacka) == ToLower(c.label));
        DrawSelectChip(c.box, c.label.c_str(), sel, mouseHD, 17.0f);
    }
    DrawTextInputBox(kFldBrand, m.znacka, "Zadejte název značky...", m.activeField == 0, mouseHD, 19.0f);

    DrawUiText("Název modelu:", 48, 282, 17, UI_TEXT_MUTED);
    DrawTextInputBox(kFldModel, m.model, "např. CBR 600 F", m.activeField == 1, mouseHD, 19.0f);
    DrawUiText("Název složky / souboru:", 338, 282, 17, UI_TEXT_MUTED);
    DrawTextInputBox(kFldStem, m.fileStem, "např. CBR600F", m.activeField == 2, mouseHD, 19.0f);

    DrawUiText("KATEGORIE MOTOCYKLU", 48, 358, 20, UI_ACCENT_2, true);
    const char* catLabels[3] = {"1 - Chopper", "2 - Silniční", "3 - Cross"};
    for (int t = 1; t <= 3; ++t) {
        Rectangle box = {48.0f + (t - 1) * 191.0f, 388.0f, 180.0f, 42.0f};
        DrawSelectChip(box, catLabels[t - 1], m.typ_m == t, mouseHD, 19.0f);
    }

    DrawUiText("ZADNÍ KOLO A PNEUMATIKA", 48, 448, 20, UI_ACCENT_2, true);
    DrawUiText("Šířka pneumatiky (mm):", 48, 478, 17, UI_TEXT_MUTED);
    for (int i = 0; i < static_cast<int>(std::size(kTireWidths)); ++i) {
        DrawSelectChip(TireWidthRect(i), TextFormat("%d", kTireWidths[i]), m.sirka_pneu == kTireWidths[i], mouseHD, 17.0f);
    }
    DrawUiText("Profilové číslo (%):", 48, 580, 17, UI_TEXT_MUTED);
    for (int i = 0; i < static_cast<int>(std::size(kTireProfiles)); ++i) {
        DrawSelectChip(TireProfileRect(i), TextFormat("%d %%", kTireProfiles[i]), m.proc_vyska == kTireProfiles[i], mouseHD, 17.0f);
    }
    DrawUiText("Průměr ráfku (palce):", 48, 682, 17, UI_TEXT_MUTED);
    for (int i = 0; i < static_cast<int>(std::size(kRimSizes)); ++i) {
        DrawSelectChip(RimSizeRect(i), TextFormat("%d\"", kRimSizes[i]), m.vel_kola == kRimSizes[i], mouseHD, 18.0f);
    }

    double obvod = PI * ((m.vel_kola * 2.54 / 100.0) + (2.0 * (m.sirka_pneu / 1000.0) * (m.proc_vyska / 100.0)));
    DrawRectangleRounded({48, 756, 562, 84}, 0.14f, 6, {22, 26, 35, 255});
    DrawUiText(TextFormat("Rozměr: %d/%d R%d   |   Obvod kola: %.3f m", m.sirka_pneu, m.proc_vyska, m.vel_kola, obvod),
               64, 770, 19, UI_TEXT_MAIN, true);
    DrawUiText(TextFormat("Soubor: data/motocykly/%s/%s/%s.dat",
                          m.znacka.empty() ? "?" : m.znacka.c_str(),
                          m.fileStem.empty() ? "?" : m.fileStem.c_str(),
                          m.fileStem.empty() ? "?" : m.fileStem.c_str()),
               64, 804, 16, UI_TEXT_MUTED);

    // Tab 0: Pravá karta (Motor, převodovka, popis)
    DrawRectangleRounded({650, 84, 602, 776}, 0.03f, 8, UI_CARD_BG);
    DrawUiText("MOTOR A OTÁČKY", 670, 98, 20, UI_ACCENT_2, true);

    DrawUiText("Červené otáčky (ot/min):", 670, 128, 17, UI_TEXT_MUTED);
    DrawTextInputBox(kFldRedRpm, m.cOtStr, "10000", m.activeField == 5, mouseHD, 19.0f);
    int curRed = ParseIntSafe(m.cOtStr);
    for (int i = 0; i < static_cast<int>(std::size(kRedRpmOpts)); ++i) {
        DrawSelectChip(RpmChipRect(152.0f, i), TextFormat("%.1fk", kRedRpmOpts[i] / 1000.0f),
                       curRed == kRedRpmOpts[i], mouseHD, 16.0f);
    }

    DrawUiText("Max. otáčky (ot/min):", 670, 196, 17, UI_TEXT_MUTED);
    DrawTextInputBox(kFldMaxRpm, m.maxOtStr, "11500", m.activeField == 6, mouseHD, 19.0f);
    int curMax = ParseIntSafe(m.maxOtStr);
    for (int i = 0; i < static_cast<int>(std::size(kMaxRpmOpts)); ++i) {
        DrawSelectChip(RpmChipRect(220.0f, i), TextFormat("%.1fk", kMaxRpmOpts[i] / 1000.0f),
                       curMax == kMaxRpmOpts[i], mouseHD, 16.0f);
    }

    DrawUiText("PŘEVODOVKA", 670, 268, 20, UI_ACCENT_2, true);
    DrawUiText("Primární převod:", 670, 298, 17, UI_TEXT_MUTED);
    DrawTextInputBox(kFldPrim, m.primStr, "2.00", m.activeField == 3, mouseHD, 19.0f);
    DrawUiText("Sekundární převod:", 860, 298, 17, UI_TEXT_MUTED);
    DrawTextInputBox(kFldSek, m.sekStr, "2.00", m.activeField == 4, mouseHD, 19.0f);

    DrawUiText("Počet převodových stupňů:", 670, 368, 17, UI_TEXT_MUTED);
    for (int g = 1; g <= 8; ++g) {
        Rectangle box = {670.0f + (g - 1) * 71.0f, 392.0f, 65.0f, 32.0f};
        DrawSelectChip(box, TextFormat("%d", g), m.poc_p == g, mouseHD, 18.0f);
    }

    DrawUiText("Převodové poměry a orientační Vmax (při červených ot.):", 670, 436, 17, UI_TEXT_MUTED);
    MotoData previewMoto = BuildMotoFromForm(m);
    for (int g = 0; g < m.poc_p; ++g) {
        Rectangle box = GearFieldRect(g);
        DrawUiText(TextFormat("%d.", g + 1), box.x - 28.0f, box.y + 7.0f, 19, UI_ACCENT_2, true);
        DrawTextInputBox(box, m.prevodStr[g], "1.50", m.activeField == 10 + g, mouseHD, 18.0f);
        float vmax = (g + 1 < static_cast<int>(previewMoto.konst.size())) ? previewMoto.c_ot * previewMoto.konst[g + 1] : 0.0f;
        DrawUiText(vmax > 0.0f ? TextFormat("%.0f km/h", vmax) : "---",
                   box.x + box.width + 10.0f, box.y + 8.0f, 17, UI_TEXT_MUTED);
    }

    DrawUiText("Textový popis (.inf, volitelné):", 670, 652, 17, UI_TEXT_MUTED);
    DrawRectangleRounded(kFldInf, 0.08f, 6, {18, 21, 28, 255});
    DrawRectangleLinesEx(kFldInf, m.activeField == 7 ? 2.0f : 1.0f,
                         m.activeField == 7 ? UI_ACCENT_2 : Color{55, 65, 85, 255});
    if (m.infText.empty() && m.activeField != 7) {
        DrawUiText("Klikněte pro zadání popisu motocyklu...", kFldInf.x + 12.0f, kFldInf.y + 12.0f, 18, UI_TEXT_MUTED);
    } else {
        std::string infDisp = (m.activeField == 7 && (static_cast<int>(GetTime() * 2.0) % 2 == 0))
                                  ? (m.infText + "|")
                                  : m.infText;
        DrawUiTextWrapped(infDisp, kFldInf.x + 12.0f, kFldInf.y + 10.0f, kFldInf.width - 24.0f, 18, 24, UI_TEXT_MAIN);
    }

    // Spodní lišta
    if (!m.statusMsg.empty()) {
        DrawUiText(m.statusMsg.c_str(), 32, 892, 19, m.statusIsError ? UI_ACCENT : Color{74, 222, 128, 255}, true);
    } else {
#ifdef __EMSCRIPTEN__
        DrawUiText("Web režim: přidané motocykly jsou uloženy v paměti prohlížeče po dobu relace.", 32, 894, 17, UI_TEXT_MUTED);
#else
        DrawUiText("Tip: Parametry s modrým zvýrazněním vyberte kliknutím nebo zadejte vlastní hodnotu.", 32, 894, 17, UI_TEXT_MUTED);
#endif
    }
    DrawUiButton(kMgmtBtnReset, "Vymazat", mouseHD, UI_CARD_BG, UI_CARD_HOVER, UI_TEXT_MAIN, UI_TEXT_MAIN, 21.0f, 0.22f);
    DrawUiButton(kMgmtBtnSave, "Uložit motocykl", mouseHD, UI_ACCENT, {255, 75, 90, 255}, WHITE, WHITE, 22.0f, 0.22f);
}

} // namespace

void AppContext::EnterMenu() {
    znacky = DiscoverBrands();
    selectedBrandIdx = -1;
    modelyZnacky.clear();
    showParamsModal = false;
    SafeUnloadTexture(menuLogoTex);
    const char* logos[3] = {"yam.bmp", "hanzlik.bmp", "stojka.bmp"};
    menuLogoTex = LoadBmp16(logos[GetRandomValue(0, 2)]);
    idleTimer = GetTime();
    state = AppState::MENU;
}

void AppContext::EnterSubmenu(const std::string& brandFolder, const std::string& modelFolder) {
    if (!LoadMotoDataFromFolder(brandFolder, modelFolder, currentMoto)) return;
    std::string infPath = FindMotoFileInDir(currentMoto.modelDir, currentMoto.fileStem, ".inf");
    currentInfLines = infPath.empty() ? std::vector<std::string>{} : ReadLines(infPath);
    SafeUnloadTexture(subMotoTex);
    std::string bmpPath = FindMotoFileInDir(currentMoto.modelDir, currentMoto.fileStem, ".bmp");
    subMotoTex = bmpPath.empty() ? Texture2D{0} : LoadBmp16(bmpPath);
    if (!subMotoTex.id) subMotoTex = LoadBmp16("default.bmp");
    showParamsModal = false;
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

void AppContext::EnterManageMoto() {
    manage = ManageMotoState{};
    znacky = DiscoverBrands();
    if (!znacky.empty()) manage.znacka = znacky[0];
    state = AppState::MANAGE_MOTO;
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
    znacky = DiscoverBrands();
    idleTimer = GetTime();
    lastMouse = GetMousePosition();
    tracks = DiscoverTracks();
}

void AppContext::Shutdown() {
    SafeUnloadTexture(demoTex);
    SafeUnloadTexture(menuLogoTex);
    SafeUnloadTexture(subMotoTex);
    race.sprites.Unload();
    race.globalBestGhostSprites.Unload();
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
        case AppState::MANAGE_MOTO:
            UpdateManageMoto(*this, mouseHD);
            break;
        case AppState::RACE:
            if (UpdateRace(race, currentMoto, activeTrack, mouseHD, dt, soundMuted, audio)) {
                EnterSubmenu(currentMoto.brandFolder, currentMoto.modelFolder);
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
        case AppState::MANAGE_MOTO: DrawManageMoto(*this, mouseHD); break;
        case AppState::RACE:        DrawRace(race, currentMoto, activeTrack, mouseHD, soundMuted); break;
    }

    EndMode2D();
    EndDrawing();
}
