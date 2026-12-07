#include "assets.hpp"
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

// Výchozí 16barevná EGA/VGA paleta pro případ, že se nepodaří načíst barvy.pal.
std::array<Color, 16> g_palette = {{
    {0, 0, 0, 255},       {0, 0, 128, 255},     {0, 128, 0, 255},     {0, 128, 128, 255},
    {128, 0, 0, 255},     {128, 0, 128, 255},   {128, 128, 0, 255},   {192, 192, 192, 255},
    {128, 128, 128, 255}, {0, 0, 255, 255},     {0, 255, 0, 255},     {0, 255, 255, 255},
    {255, 0, 0, 255},     {255, 0, 255, 255},   {255, 255, 0, 255},   {255, 255, 255, 255}
}};

namespace {

bool IsValidUtf8(const std::string& s) {
    size_t i = 0;
    while (i < s.size()) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (c <= 0x7F) {
            ++i;
        } else if ((c & 0xE0) == 0xC0 && i + 1 < s.size() &&
                   (static_cast<unsigned char>(s[i + 1]) & 0xC0) == 0x80) {
            i += 2;
        } else if ((c & 0xF0) == 0xE0 && i + 2 < s.size() &&
                   (static_cast<unsigned char>(s[i + 1]) & 0xC0) == 0x80 &&
                   (static_cast<unsigned char>(s[i + 2]) & 0xC0) == 0x80) {
            i += 3;
        } else {
            return false;
        }
    }
    return true;
}

int ReadLE32(const unsigned char* p) {
    return static_cast<int>(
        static_cast<uint32_t>(p[0]) |
        (static_cast<uint32_t>(p[1]) << 8) |
        (static_cast<uint32_t>(p[2]) << 16) |
        (static_cast<uint32_t>(p[3]) << 24)
    );
}

short ReadLE16(const unsigned char* p) {
    return static_cast<short>(
        static_cast<uint16_t>(p[0]) |
        (static_cast<uint16_t>(p[1]) << 8)
    );
}

} // namespace

std::string Trim(const std::string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

std::string ToUpper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return s;
}

std::string ToLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

std::string ResolveAssetPath(const std::string& filename) {
    if (filename.empty()) return filename;
    std::error_code ec;
    if (fs::exists(filename, ec)) return filename;

    std::string targetLower = ToLower(fs::path(filename).filename().string());
    // Prohledáme kořen i všechny standardní podsložky s daty (MS-DOS data ignorovala velikost písmen).
    const char* dirs[] = {".", "data/katalog", "data/motocykly", "data/grafika", "data/trate", "data/fonts", "data"};
    for (const char* d : dirs) {
        if (!fs::exists(d, ec)) continue;
        std::string direct = std::string(d) + "/" + filename;
        if (fs::exists(direct, ec)) return direct;
        for (const auto& entry : fs::directory_iterator(d, ec)) {
            if (!entry.is_regular_file(ec)) continue;
            if (ToLower(entry.path().filename().string()) == targetLower) {
                return entry.path().string();
            }
        }
    }
    return filename;
}

std::string EnsureUtf8FromCp1250(const std::string& s) {
    if (IsValidUtf8(s)) return s;
    static constexpr uint16_t kCp1250[128] = {
        0x20AC, 0x003F, 0x201A, 0x003F, 0x201E, 0x2026, 0x2020, 0x2021,
        0x003F, 0x2030, 0x0160, 0x2039, 0x015A, 0x0164, 0x017D, 0x0179,
        0x003F, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014,
        0x003F, 0x2122, 0x0161, 0x203A, 0x015B, 0x0165, 0x017E, 0x017A,
        0x00A0, 0x02C7, 0x02D8, 0x0141, 0x00A4, 0x0104, 0x00A6, 0x00A7,
        0x00A8, 0x00A9, 0x015E, 0x00AB, 0x00AC, 0x00AD, 0x00AE, 0x017B,
        0x00B0, 0x00B1, 0x02DB, 0x0142, 0x00B4, 0x00B5, 0x00B6, 0x00B7,
        0x00B8, 0x0105, 0x015F, 0x00BB, 0x013D, 0x02DD, 0x013E, 0x017C,
        0x0154, 0x00C1, 0x00C2, 0x0102, 0x00C4, 0x0139, 0x0106, 0x00C7,
        0x010C, 0x00C9, 0x0118, 0x00CB, 0x011A, 0x00CD, 0x00CE, 0x010E,
        0x0110, 0x0143, 0x0147, 0x00D3, 0x00D4, 0x0150, 0x00D6, 0x00D7,
        0x0158, 0x016E, 0x00DA, 0x0170, 0x00DC, 0x00DD, 0x0162, 0x00DF,
        0x0155, 0x00E1, 0x00E2, 0x0103, 0x00E4, 0x013A, 0x0107, 0x00E7,
        0x010D, 0x00E9, 0x0119, 0x00EB, 0x011B, 0x00ED, 0x00EE, 0x010F,
        0x0111, 0x0144, 0x0148, 0x00F3, 0x00F4, 0x0151, 0x00F6, 0x00F7,
        0x0159, 0x016F, 0x00FA, 0x0171, 0x00FC, 0x00FD, 0x0163, 0x02D9
    };
    std::string out;
    out.reserve(s.size() * 2);
    for (unsigned char c : s) {
        if (c < 0x80) {
            out.push_back(static_cast<char>(c));
        } else {
            uint16_t cp = kCp1250[c - 0x80];
            if (cp < 0x80) {
                out.push_back(static_cast<char>(cp));
            } else if (cp < 0x800) {
                out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
                out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
            } else {
                out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
                out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
                out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
            }
        }
    }
    return out;
}

std::vector<std::string> ReadLines(const std::string& filename) {
    std::vector<std::string> lines;
    std::ifstream file(ResolveAssetPath(filename));
    if (!file.is_open()) return lines;
    std::string line;
    while (std::getline(file, line)) {
        std::string trimmed = Trim(line);
        if (!trimmed.empty()) lines.push_back(EnsureUtf8FromCp1250(trimmed));
    }
    return lines;
}

std::string GetTimeString() {
    std::time_t now = std::time(nullptr);
    std::tm* lt = std::localtime(&now);
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%02d:%02d", lt->tm_hour, lt->tm_min);
    return buf;
}

bool LoadVgaPalette(const std::string& filename) {
    std::ifstream f(ResolveAssetPath(filename), std::ios::binary);
    if (!f.is_open()) return false;
    unsigned char raw[64];
    f.read(reinterpret_cast<char*>(raw), 64);
    if (f.gcount() < 64) return false;
    for (int i = 0; i < 16; ++i) {
        // Paleta je uložena jako B, G, R, A (po 4 bajtech na barvu).
        g_palette[i] = Color{raw[i * 4 + 2], raw[i * 4 + 1], raw[i * 4 + 0], 255};
    }
    return true;
}

Texture2D LoadTexSprite(const std::string& filename, int width, int height, int transparentIndex) {
    Image img = GenImageColor(width, height, BLANK);
    std::ifstream f(ResolveAssetPath(filename), std::ios::binary);
    if (f.is_open()) {
        // Formát .tex ukládá 2 pixely (4 bity každý) do jednoho bajtu.
        std::vector<unsigned char> buf((width / 2) * height);
        f.read(reinterpret_cast<char*>(buf.data()), buf.size());
        int idx = 0;
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; x += 2) {
                if (idx >= static_cast<int>(buf.size())) break;
                unsigned char b = buf[idx++];
                int p1 = (b & 0xF0) >> 4;
                int p2 = (b & 0x0F);
                if (p1 != transparentIndex) ImageDrawPixel(&img, x, y, g_palette[p1]);
                if (p2 != transparentIndex) ImageDrawPixel(&img, x + 1, y, g_palette[p2]);
            }
        }
    }
    Texture2D tex = LoadTextureFromImage(img);
    // Pixel-art sprity vykreslujeme bez rozmazání (nearest-neighbor).
    SetTextureFilter(tex, TEXTURE_FILTER_POINT);
    UnloadImage(img);
    return tex;
}

Texture2D LoadBmp16(const std::string& filename) {
    std::string resolved = ResolveAssetPath(filename);
    std::ifstream f(resolved, std::ios::binary);
    if (!f.is_open()) return Texture2D{0};

    unsigned char header[54];
    f.read(reinterpret_cast<char*>(header), 54);
    if (f.gcount() < 54 || header[0] != 'B' || header[1] != 'M') return Texture2D{0};

    int offset = ReadLE32(&header[10]);
    int width  = ReadLE32(&header[18]);
    int height = ReadLE32(&header[22]);
    short bpp  = ReadLE16(&header[28]);

    // Pokud nejde o 4bitové BMP, předáme ho přímo Raylibu.
    if (bpp != 4) return LoadTexture(resolved.c_str());

    unsigned char palbmp[64];
    f.read(reinterpret_cast<char*>(palbmp), 64);
    std::array<Color, 16> localPal;
    for (int i = 0; i < 16; ++i) {
        localPal[i] = Color{palbmp[i * 4 + 2], palbmp[i * 4 + 1], palbmp[i * 4 + 0], 255};
    }

    f.seekg(offset, std::ios::beg);
    // Řádky v BMP jsou zarovnané na násobky 4 bajtů a uložené odspodu nahoru.
    int rowBytes = ((width * 4 + 31) / 32) * 4;
    Image img = GenImageColor(width, height, BLANK);

    std::vector<unsigned char> row(rowBytes);
    for (int y = height - 1; y >= 0; --y) {
        f.read(reinterpret_cast<char*>(row.data()), rowBytes);
        for (int x = 0; x < width; x += 2) {
            unsigned char c = row[x / 2];
            int p1 = (c & 0xF0) >> 4;
            int p2 = (c & 0x0F);
            ImageDrawPixel(&img, x, y, localPal[p1]);
            if (x + 1 < width) ImageDrawPixel(&img, x + 1, y, localPal[p2]);
        }
    }

    Texture2D tex = LoadTextureFromImage(img);
    UnloadImage(img);
    return tex;
}

void SafeUnloadTexture(Texture2D& tex) {
    if (tex.id > 1) UnloadTexture(tex);
    tex.id = 0;
}
