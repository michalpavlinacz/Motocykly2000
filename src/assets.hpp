#pragma once
#include <array>
#include <string>
#include <vector>
#include "raylib.h"

// Virtuální HD rozlišení, ve kterém se kreslí celá hra (škáluje se do okna pomocí Camera2D).
constexpr int VIRT_W = 1280;
constexpr int VIRT_H = 960;
constexpr int WIN_W  = 1280;
constexpr int WIN_H  = 960;

// Globální 16barevná VGA paleta načítaná ze souboru barvy.pal pro retro .tex sprity.
extern std::array<Color, 16> g_palette;

// Základní práce s textem
std::string Trim(const std::string& s);
std::string ToUpper(std::string s);
std::string ToLower(std::string s);

// Převede text z kódování Windows-1250 na UTF-8, pokud již není validním UTF-8.
// Původní soubory katalogu z roku 2000 jsou totiž uložené v CP1250.
std::string EnsureUtf8FromCp1250(const std::string& s);

// Vyhledá soubor bez ohledu na velikost písmen v kořenové složce i podsložkách data/.
std::string ResolveAssetPath(const std::string& filename);

// Načte neprázdné oříznuté řádky ze souboru a převede je do UTF-8.
std::vector<std::string> ReadLines(const std::string& filename);

// Vrátí aktuální systémový čas ve formátu HH:MM.
std::string GetTimeString();

// Načte 16barevnou VGA paletu (64 bajtů ve formátu BGRA) do g_palette.
bool LoadVgaPalette(const std::string& filename);

// Načte původní 4bitový rastrový sprite (.tex) — dva pixely na bajt s indexem průhlednosti.
Texture2D LoadTexSprite(const std::string& filename, int width, int height, int transparentIndex);

// Načte 16barevné (4bpp) BMP včetně jeho lokální palety; u jiných bpp použije standardní LoadTexture.
Texture2D LoadBmp16(const std::string& filename);

// Bezpečně uvolní texturu z GPU paměti (přeskočí neplatné nebo výchozí ID).
void SafeUnloadTexture(Texture2D& tex);
