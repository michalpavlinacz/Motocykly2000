#pragma once
#include <string>
#include "moto.hpp"
#include "raylib.h"

// Barevná paleta moderního UI (tmavé pozadí, červený a azurový akcent).
constexpr Color UI_BG_DARK    = {22, 25, 32, 255};
constexpr Color UI_CARD_BG    = {32, 37, 48, 255};
constexpr Color UI_CARD_HOVER = {45, 52, 68, 255};
constexpr Color UI_ACCENT     = {230, 57, 70, 255};
constexpr Color UI_ACCENT_2   = {56, 189, 248, 255};
constexpr Color UI_TEXT_MAIN  = {241, 245, 249, 255};
constexpr Color UI_TEXT_MUTED = {148, 163, 184, 255};

// Správa UI fontů (Barlow-Medium / Barlow-Bold s českou diakritikou).
void InitUiFonts();
void UnloadUiFonts();

// Pomocné funkce pro vykreslování a měření textu.
void DrawUiText(const char* text, float x, float y, float fontSize, Color color, bool bold = false);
Vector2 MeasureUiText(const char* text, float fontSize, bool bold = false);
void DrawUiTextCentered(const char* text, Rectangle box, float fontSize, Color color, bool bold = false);
int DrawUiTextWrapped(const std::string& text, float x, float y, float maxWidth, float fontSize, float lineStep, Color color, bool bold = false);

// Jednotné vyhodnocení najetí a kliknutí myší přímo v HD souřadnicích (1280×960).
bool IsUiHovered(Rectangle box, Vector2 mouseHD);
bool IsUiClicked(Rectangle box, Vector2 mouseHD);
void DrawUiButton(Rectangle box, const char* label, Vector2 mouseHD,
                  Color bg, Color hoverBg, Color textCol, Color hoverTextCol,
                  float fontSize = 22.0f, float roundness = 0.25f);

// Vykreslí vektorový náhled zvolené tratě a její základní statistiky.
void DrawTrackVectorPreview(const TrackInfo& track, Rectangle box);

// Vykreslí analogový otáčkoměr s červenou zónou a ručičkou.
void DrawModernTachometer(int cx, int cy, float radius, float rpm, float redRpm, float maxRpm);
