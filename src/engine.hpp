#pragma once
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include "raylib.h"

inline std::string ResolveAssetPath(const std::string& filename) {
    namespace fs = std::filesystem;
    if (filename.empty()) return filename;
    std::error_code ec;
    if (fs::exists(filename, ec)) return filename;
    std::string targetLower = filename;
    for (char& c : targetLower) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    const char* dirs[] = {".", "data/katalog", "data/motocykly", "data/grafika", "data/trate", "data"};
    for (const char* d : dirs) {
        if (!fs::exists(d, ec)) continue;
        std::string direct = std::string(d) + "/" + filename;
        if (fs::exists(direct, ec)) return direct;
        for (const auto& entry : fs::directory_iterator(d, ec)) {
            if (!entry.is_regular_file(ec)) continue;
            std::string cand = entry.path().filename().string();
            std::string candLower = cand;
            for (char& c : candLower) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            if (candLower == targetLower) return entry.path().string();
        }
    }
    return filename;
}

namespace fs = std::filesystem;

constexpr int VIRT_W = 1280;
constexpr int VIRT_H = 960;
constexpr int WIN_W  = 1280;
constexpr int WIN_H  = 960;

#ifdef __EMSCRIPTEN__
constexpr int AUDIO_BUF_FRAMES = 2048;
#else
constexpr int AUDIO_BUF_FRAMES = 1024;
#endif

constexpr Color UI_BG_DARK    = {22, 25, 32, 255};
constexpr Color UI_CARD_BG    = {32, 37, 48, 255};
constexpr Color UI_CARD_HOVER = {45, 52, 68, 255};
constexpr Color UI_ACCENT     = {230, 57, 70, 255};
constexpr Color UI_ACCENT_2   = {56, 189, 248, 255};
constexpr Color UI_TEXT_MAIN  = {241, 245, 249, 255};
constexpr Color UI_TEXT_MUTED = {148, 163, 184, 255};

inline std::array<Color, 16> g_palette = {{
    {0, 0, 0, 255},       {0, 0, 128, 255},     {0, 128, 0, 255},     {0, 128, 128, 255},
    {128, 0, 0, 255},     {128, 0, 128, 255},   {128, 128, 0, 255},   {192, 192, 192, 255},
    {128, 128, 128, 255}, {0, 0, 255, 255},     {0, 255, 0, 255},     {0, 255, 255, 255},
    {255, 0, 0, 255},     {255, 0, 255, 255},   {255, 255, 0, 255},   {255, 255, 255, 255}
}};

struct EngineAudio {
    AudioStream stream{};
    float phase1 = 0.0f;
    float phase2 = 0.0f;
    float currentRpm = 0.0f;
    bool throttleOpen = false;
    bool active = false;
    float beepHz = 0.0f;
    float beepTimeLeft = 0.0f;

    void Beep(float hz, float duration = 0.045f) {
        beepHz = hz;
        beepTimeLeft = duration;
    }

    void Init() {
        InitAudioDevice();
        SetAudioStreamBufferSizeDefault(AUDIO_BUF_FRAMES);
        stream = LoadAudioStream(44100, 16, 1);
        PlayAudioStream(stream);
        active = true;
    }

    void Update(float rpm, bool throttle, bool enabled) {
        if (!active) return;
        currentRpm = enabled ? rpm : 0.0f;
        throttleOpen = throttle;

        while (IsAudioStreamProcessed(stream)) {
            short samples[AUDIO_BUF_FRAMES];
            for (int i = 0; i < AUDIO_BUF_FRAMES; ++i) {
                if (beepTimeLeft > 0.0f && enabled) {
                    beepTimeLeft -= 1.0f / 44100.0f;
                    phase1 += beepHz / 44100.0f;
                    if (phase1 >= 1.0f) phase1 -= 1.0f;
                    samples[i] = (phase1 < 0.5f) ? 6000 : -6000;
                } else if (currentRpm < 100.0f) {
                    samples[i] = 0;
                } else {
                    float baseFreq = (currentRpm / 48.0f) + 18.0f;
                    phase1 += baseFreq / 44100.0f;
                    phase2 += (baseFreq * 2.0f) / 44100.0f;
                    if (phase1 >= 1.0f) phase1 -= 1.0f;
                    if (phase2 >= 1.0f) phase2 -= 1.0f;

                    float saw = (phase1 * 2.0f - 1.0f);
                    float sub = (phase2 < 0.5f) ? 0.5f : -0.5f;
                    float vol = throttleOpen ? 0.22f : 0.11f;
                    float wave = (saw * 0.65f + sub * 0.35f) * vol;
                    samples[i] = static_cast<short>(std::clamp(wave, -1.0f, 1.0f) * 32000.0f);
                }
            }
            UpdateAudioStream(stream, samples, AUDIO_BUF_FRAMES);
        }
    }

    void UpdateIntro(float elapsed, bool enabled) {
        if (!active) return;
        if (!enabled || elapsed > 4.6f) {
            Update(0.0f, false, false);
            return;
        }
        float hz = 0.0f;
        if (elapsed < 0.25f) hz = 65.0f;
        else if (elapsed < 0.40f) hz = 0.0f;
        else if (elapsed < 0.65f) hz = 80.0f;
        else if (elapsed < 0.80f) hz = 0.0f;
        else if (elapsed < 2.20f) hz = 95.0f + ((elapsed - 0.80f) / 1.40f) * 185.0f;
        else if (elapsed < 2.40f) hz = 155.0f;
        else if (elapsed < 3.80f) hz = 155.0f + ((elapsed - 2.40f) / 1.40f) * 265.0f;
        else hz = 110.0f;

        while (IsAudioStreamProcessed(stream)) {
            short samples[AUDIO_BUF_FRAMES];
            for (int i = 0; i < AUDIO_BUF_FRAMES; ++i) {
                if (hz <= 1.0f) {
                    samples[i] = 0;
                } else {
                    phase1 += hz / 44100.0f;
                    if (phase1 >= 1.0f) phase1 -= 1.0f;
                    samples[i] = (phase1 < 0.5f) ? 9500 : -9500;
                }
            }
            UpdateAudioStream(stream, samples, AUDIO_BUF_FRAMES);
        }
    }

    void Close() {
        if (!active) return;
        UnloadAudioStream(stream);
        CloseAudioDevice();
        active = false;
    }
};

inline std::string Trim(const std::string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

inline std::string ToUpper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::toupper(c); });
    return s;
}

inline std::string ResolveFile(const std::string& filename) {
    if (fs::exists(filename)) return filename;
    std::string target = ToUpper(fs::path(filename).filename().string());
    for (const auto& entry : fs::directory_iterator(".")) {
        if (ToUpper(entry.path().filename().string()) == target) {
            return entry.path().string();
        }
    }
    return filename;
}

inline std::vector<std::string> ReadLines(const std::string& filename) {
    std::vector<std::string> lines;
    std::ifstream file(ResolveAssetPath(filename));
    if (!file.is_open()) return lines;
    std::string line;
    while (std::getline(file, line)) {
        std::string trimmed = Trim(line);
        if (!trimmed.empty()) lines.push_back(trimmed);
    }
    return lines;
}

inline std::string GetTimeString() {
    std::time_t now = std::time(nullptr);
    std::tm* lt = std::localtime(&now);
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%02d:%02d", lt->tm_hour, lt->tm_min);
    return buf;
}

inline bool LoadVgaPalette(const std::string& filename) {
    std::ifstream f(ResolveAssetPath(filename), std::ios::binary);
    if (!f.is_open()) return false;
    unsigned char raw[64];
    f.read(reinterpret_cast<char*>(raw), 64);
    if (f.gcount() < 64) return false;
    for (int i = 0; i < 16; ++i) {
        g_palette[i] = Color{raw[i * 4 + 2], raw[i * 4 + 1], raw[i * 4 + 0], 255};
    }
    return true;
}

inline Texture2D LoadTexSprite(const std::string& filename, int width, int height, int transparentIndex) {
    Image img = GenImageColor(width, height, BLANK);
    std::ifstream f(ResolveAssetPath(filename), std::ios::binary);
    if (f.is_open()) {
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
    SetTextureFilter(tex, TEXTURE_FILTER_POINT);
    UnloadImage(img);
    return tex;
}

inline int ReadLE32(const unsigned char* p) {
    return static_cast<int>(
        static_cast<uint32_t>(p[0]) |
        (static_cast<uint32_t>(p[1]) << 8) |
        (static_cast<uint32_t>(p[2]) << 16) |
        (static_cast<uint32_t>(p[3]) << 24)
    );
}

inline short ReadLE16(const unsigned char* p) {
    return static_cast<short>(
        static_cast<uint16_t>(p[0]) |
        (static_cast<uint16_t>(p[1]) << 8)
    );
}

inline Texture2D LoadBmp16(const std::string& filename) {
    std::ifstream f(ResolveAssetPath(filename), std::ios::binary);
    if (!f.is_open()) return Texture2D{0};

    unsigned char header[54];
    f.read(reinterpret_cast<char*>(header), 54);
    if (f.gcount() < 54 || header[0] != 'B' || header[1] != 'M') return Texture2D{0};

    int offset = ReadLE32(&header[10]);
    int width  = ReadLE32(&header[18]);
    int height = ReadLE32(&header[22]);
    short bpp  = ReadLE16(&header[28]);

    if (bpp != 4) return LoadTexture(ResolveAssetPath(filename).c_str());

    unsigned char palbmp[64];
    f.read(reinterpret_cast<char*>(palbmp), 64);
    std::array<Color, 16> localPal;
    for (int i = 0; i < 16; ++i) {
        localPal[i] = Color{palbmp[i * 4 + 2], palbmp[i * 4 + 1], palbmp[i * 4 + 0], 255};
    }

    f.seekg(offset, std::ios::beg);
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

struct MotoData {
    std::string fileStem;
    std::string znacka;
    std::string model;
    float prim_p = 1.0f;
    float sek_p  = 1.0f;
    int poc_p    = 5;
    std::vector<float> prevod;
    int c_ot     = 6500;
    int max_ot   = 8500;
    int typ_m    = 1;
    int sirka_pneu = 180;
    int proc_vyska = 70;
    int vel_kola   = 16;
    std::vector<float> konst;

    void SpoctiKonstanty() {
        double obvod = PI * ((vel_kola * 2.54 / 100.0) + (2.0 * (sirka_pneu / 1000.0) * (proc_vyska / 100.0)));
        konst.assign(poc_p + 1, 0.0f);
        for (int n = 1; n <= poc_p; ++n) {
            konst[n] = static_cast<float>(obvod * 0.06 * (1.0 / (prim_p * sek_p * prevod[n - 1])));
        }
    }
};

inline bool LoadMotoData(const std::string& datFile, MotoData& out) {
    std::ifstream f(ResolveAssetPath(datFile));
    if (!f.is_open()) return false;
    out.fileStem = fs::path(datFile).stem().string();
    std::getline(f, out.znacka); out.znacka = Trim(out.znacka);
    std::getline(f, out.model);  out.model  = Trim(out.model);
    if (!(f >> out.prim_p >> out.sek_p >> out.poc_p)) return false;
    out.prevod.resize(out.poc_p);
    for (int i = 0; i < out.poc_p; ++i) f >> out.prevod[i];
    f >> out.c_ot >> out.max_ot >> out.typ_m >> out.sirka_pneu >> out.proc_vyska >> out.vel_kola;
    out.SpoctiKonstanty();
    return true;
}

struct TrackSegment {
    float lengthKm;
    float curvature;
};

struct TrackInfo {
    int id = 0;
    std::string bmpFile;
    std::string name;
    std::vector<TrackSegment> segments;
};

inline std::vector<TrackInfo> DiscoverTracks() {
    std::vector<TrackInfo> list;
    const char* defaultNames[3] = {"Rovinka (Top speed)", "Okreska (zatacky)", "Horske serpentiny"};
    for (int i = 0; i < 32; ++i) {
        std::string bmp = std::to_string(i) + ".bmp";
        std::string resolved = ResolveAssetPath(bmp);
        bool exists = std::filesystem::exists(resolved);
        if (!exists && i >= 3) break;
        TrackInfo t;
        t.bmpFile = bmp;
        t.name = (i < 3) ? defaultNames[i] : ("Trat #" + std::to_string(i));
        if (i % 3 == 0) {
            t.segments = {{4.0f, 0.0f}};
        } else if (i % 3 == 1) {
            t.segments = {{0.8f, 0.0f}, {0.45f, 0.55f}, {0.6f, 0.0f}, {0.5f, -0.65f}, {0.7f, 0.35f}, {0.55f, -0.45f}};
        } else {
            t.segments = {{0.5f, 0.0f}, {0.35f, 0.85f}, {0.25f, -0.85f}, {0.4f, 0.75f}, {0.3f, -0.80f}, {0.45f, 0.45f}};
        }
        list.push_back(t);
    }
    return list;
}

inline void SafeUnloadTexture(Texture2D& tex) { if (tex.id > 1) UnloadTexture(tex); tex.id = 0; }
inline void DrawTrackVectorPreview(const TrackInfo& track, Rectangle box) {
    DrawRectangleRounded(box, 0.08f, 8, UI_BG_DARK);
    DrawRectangleLinesEx(box, 1.5f, {51, 65, 85, 255});
    if (track.segments.empty()) return;
    float totalKm = 0.0f;
    int turns = 0;
    for (const auto& s : track.segments) {
        totalKm += s.lengthKm;
        if (std::abs(s.curvature) > 0.15f) turns++;
    }
    std::vector<Vector2> pts;
    float x = 0.0f, y = 0.0f, ang = 0.0f;
    pts.push_back({x, y});
    for (const auto& seg : track.segments) {
        int steps = std::max(4, static_cast<int>(seg.lengthKm * 45.0f));
        float stepLen = seg.lengthKm / steps;
        for (int i = 0; i < steps; ++i) {
            ang += seg.curvature * stepLen * 5.2f;
            x += std::cos(ang) * stepLen;
            y += std::sin(ang) * stepLen;
            pts.push_back({x, y});
        }
    }
    float minX = pts[0].x, maxX = pts[0].x, minY = pts[0].y, maxY = pts[0].y;
    for (const auto& p : pts) {
        minX = std::min(minX, p.x); maxX = std::max(maxX, p.x);
        minY = std::min(minY, p.y); maxY = std::max(maxY, p.y);
    }
    float spanX = std::max(0.05f, maxX - minX);
    float spanY = std::max(0.05f, maxY - minY);
    float scale = std::min((box.width - 68.0f) / spanX, (box.height - 74.0f) / spanY);
    float cx = box.x + box.width * 0.5f;
    float cy = box.y + (box.height - 16.0f) * 0.5f;
    float midX = (minX + maxX) * 0.5f, midY = (minY + maxY) * 0.5f;
    for (size_t i = 1; i < pts.size(); ++i) {
        Vector2 a = {cx + (pts[i - 1].x - midX) * scale, cy + (pts[i - 1].y - midY) * scale};
        Vector2 b = {cx + (pts[i].x - midX) * scale, cy + (pts[i].y - midY) * scale};
        DrawLineEx(a, b, 9.0f, {71, 85, 105, 255});
        DrawLineEx(a, b, 4.0f, UI_ACCENT_2);
    }
    Vector2 st = {cx + (pts[0].x - midX) * scale, cy + (pts[0].y - midY) * scale};
    DrawCircleV(st, 6.5f, UI_ACCENT);
    DrawCircleLines(static_cast<int>(st.x), static_cast<int>(st.y), 7.5f, WHITE);
    DrawText(TextFormat("Delka: %.2f km  |  Zatacek: %d", totalKm, turns), static_cast<int>(box.x + 14), static_cast<int>(box.y + box.height - 22), 16, UI_TEXT_MUTED);
}

struct CategorySprites {
    std::array<Texture2D, 7> lean{};
    std::array<Texture2D, 3> wheelie{};
    Texture2D stopTex{};
    int leanOffX = 275, leanOffY = 200;
    int wheelOffX = 282, wheelOffY = 165;
    int stopOffX = 295, stopOffY = 180;

    void Load(int typ_m) {
        if (typ_m == 1) {
            const char* fn[7] = {"h3levo.tex","h2levo.tex","h1levo.tex","hrovne.tex","h1pravo.tex","h2pravo.tex","h3pravo.tex"};
            const char* wh[3] = {"hwheel.tex","hwheer.tex","hwheep.tex"};
            leanOffX = 275; leanOffY = 200; wheelOffX = 275; wheelOffY = 190; stopOffX = 272; stopOffY = 205;
            for (int i = 0; i < 7; ++i) lean[i] = LoadTexSprite(fn[i], 98, 121, 2);
            for (int i = 0; i < 3; ++i) wheelie[i] = LoadTexSprite(wh[i], 98, 121, 2);
            stopTex = LoadTexSprite("hstop.tex", 98, 121, 2);
        } else if (typ_m == 3) {
            const char* fn[7] = {"c3levo.tex","c2levo.tex","c1levo.tex","crovne.tex","c1pravo.tex","c2pravo.tex","c3pravo.tex"};
            const char* wh[3] = {"cwheel.tex","cwheer.tex","cwheep.tex"};
            leanOffX = 275; leanOffY = 200; wheelOffX = 282; wheelOffY = 165; stopOffX = 286; stopOffY = 192;
            for (int i = 0; i < 7; ++i) lean[i] = LoadTexSprite(fn[i], 90, 127, 2);
            for (int i = 0; i < 3; ++i) wheelie[i] = LoadTexSprite(wh[i], 68, 157, 2);
            stopTex = LoadTexSprite("cstop.tex", 72, 136, 2);
        } else {
            const char* fn[7] = {"3levo.tex","2levo.tex","1levo.tex","rovne.tex","1pravo.tex","2pravo.tex","3pravo.tex"};
            const char* wh[3] = {"wheel.tex","wheer.tex","wheep.tex"};
            leanOffX = 275; leanOffY = 200; wheelOffX = 282; wheelOffY = 165; stopOffX = 295; stopOffY = 180;
            for (int i = 0; i < 7; ++i) lean[i] = LoadTexSprite(fn[i], 90, 120, 9);
            for (int i = 0; i < 3; ++i) wheelie[i] = LoadTexSprite(wh[i], 68, 146, 9);
            stopTex = LoadTexSprite("stop.tex", 56, 145, 9);
        }
    }

    void Unload() {
        for (auto& t : lean) SafeUnloadTexture(t);
        for (auto& t : wheelie) SafeUnloadTexture(t);
        SafeUnloadTexture(stopTex);
    }
};

inline void DrawModernTachometer(int cx, int cy, float radius, float rpm, float redRpm, float maxRpm) {
    DrawCircle(cx, cy, radius + 5, {15, 18, 24, 255});
    DrawCircle(cx, cy, radius, {28, 33, 44, 255});
    DrawCircleLines(cx, cy, radius + 5, {100, 116, 139, 255});

    float startAngle = 135.0f;
    float sweepAngle = 270.0f;

    if (maxRpm > redRpm && maxRpm > 0) {
        float redStart = startAngle + (redRpm / maxRpm) * sweepAngle;
        DrawRing({static_cast<float>(cx), static_cast<float>(cy)},
                 radius - 14.0f, radius - 4.0f, redStart, startAngle + sweepAngle, 32, UI_ACCENT);
    }

    int maxK = static_cast<int>(maxRpm / 1000);
    for (int k = 0; k <= maxK; ++k) {
        float frac = (k * 1000.0f) / maxRpm;
        float ang = (startAngle + frac * sweepAngle) * DEG2RAD;
        Color tickCol = (k * 1000 >= redRpm) ? UI_ACCENT : UI_TEXT_MAIN;
        DrawLineEx(
            {cx + std::cos(ang) * (radius - 14.0f), cy + std::sin(ang) * (radius - 14.0f)},
            {cx + std::cos(ang) * (radius - 4.0f), cy + std::sin(ang) * (radius - 4.0f)},
            3.0f, tickCol
        );
        if (k % 2 == 0 || k == maxK) {
            float txtR = radius - 26.0f;
            int tx = static_cast<int>(cx + std::cos(ang) * txtR) - 6;
            int ty = static_cast<int>(cy + std::sin(ang) * txtR) - 7;
            DrawText(TextFormat("%d", k), tx, ty, 14, tickCol);
        }
    }

    float clampedRpm = std::clamp(rpm, 0.0f, maxRpm);
    float needleAng = (startAngle + (clampedRpm / maxRpm) * sweepAngle) * DEG2RAD;
    Vector2 tip = {cx + std::cos(needleAng) * (radius - 8.0f), cy + std::sin(needleAng) * (radius - 8.0f)};
    Vector2 tail = {cx - std::cos(needleAng) * 14.0f, cy - std::sin(needleAng) * 14.0f};
    DrawLineEx(tail, tip, 4.5f, {255, 75, 75, 255});
    DrawCircle(cx, cy, 9.0f, UI_TEXT_MAIN);
    DrawCircle(cx, cy, 4.0f, UI_BG_DARK);
}

#ifndef __EMSCRIPTEN__
inline void SpravaMotocykluKonzole() {
    std::cout << "\n=== SPRAVA MOTOCYKLU ===\n1) Pridat motocykl\n2) Smazat motocykl\n3) Zpet\nVolba: ";
    int volba = 0;
    std::cin >> volba;
    std::cin.ignore(10000, '\n');

    if (volba == 1) {
        MotoData m;
        std::string typs;
        std::cout << "Znacka: "; std::getline(std::cin, m.znacka);
        std::cout << "Model: "; std::getline(std::cin, m.model);
        std::cout << "Nazev souboru bez pripony (napr. CBR600F): "; std::getline(std::cin, typs);
        std::cout << "Primarni prevod: "; std::cin >> m.prim_p;
        std::cout << "Sekundarni prevod: "; std::cin >> m.sek_p;
        std::cout << "Pocet prevodu: "; std::cin >> m.poc_p;
        m.prevod.resize(m.poc_p);
        for (int i = 0; i < m.poc_p; ++i) {
            std::cout << "Prevod " << i + 1 << ": ";
            std::cin >> m.prevod[i];
        }
        std::cout << "Cervene otacky: "; std::cin >> m.c_ot;
        std::cout << "Maximalni otacky: "; std::cin >> m.max_ot;
        std::cout << "Typ (1=Chopper, 2=Silnice, 3=Cross): "; std::cin >> m.typ_m;
        std::cout << "Sirka pneu (mm): "; std::cin >> m.sirka_pneu;
        std::cout << "Vyska pneu (%): "; std::cin >> m.proc_vyska;
        std::cout << "Rafek (palce): "; std::cin >> m.vel_kola;

        std::ofstream fw(typs + ".dat");
        fw << m.znacka << "\n" << m.model << "\n" << m.prim_p << "\n" << m.sek_p << "\n" << m.poc_p << "\n";
        for (float p : m.prevod) fw << p << "\n";
        fw << m.c_ot << "\n" << m.max_ot << "\n" << m.typ_m << "\n"
           << m.sirka_pneu << "\n" << m.proc_vyska << "\n" << m.vel_kola << "\n";
        fw.close();

        auto znacky = ReadLines("znacky.ini");
        bool found = false;
        for (const auto& z : znacky) if (ToUpper(z) == ToUpper(m.znacka)) found = true;
        if (!found) {
            std::ofstream fz(ResolveFile("znacky.ini"), std::ios::app);
            fz << "\n" << m.znacka;
        }
        std::string zFile = m.znacka + ".txt";
        auto modely = ReadLines(zFile);
        found = false;
        for (const auto& mod : modely) if (ToUpper(mod) == ToUpper(typs)) found = true;
        if (!found) {
            std::ofstream fm(ResolveFile(zFile), std::ios::app);
            if (!modely.empty()) fm << "\n";
            fm << typs;
        }
        std::cout << "Ulozeno.\n";
    } else if (volba == 2) {
        std::vector<fs::path> dats;
        for (const auto& e : fs::directory_iterator(".")) {
            if (ToUpper(e.path().extension().string()) == ".DAT") dats.push_back(e.path());
        }
        for (size_t i = 0; i < dats.size(); ++i) std::cout << i + 1 << ") " << dats[i].stem().string() << "  ";
        std::cout << "\nCislo ke smazani (0 = zpet): ";
        int idx = 0;
        std::cin >> idx;
        if (idx >= 1 && idx <= static_cast<int>(dats.size())) {
            fs::path p = dats[idx - 1];
            fs::remove(p);
            fs::remove(p.replace_extension(".bmp"));
            fs::remove(p.replace_extension(".inf"));
            std::cout << "Smazano.\n";
        }
    }
}
#endif
