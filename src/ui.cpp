#include "ui.hpp"
#include "assets.hpp"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <vector>

namespace fs = std::filesystem;

namespace {

Font g_fontUI{};
Font g_fontBold{};
bool g_hasCustomFonts = false;

const Font& PickUiFont(bool bold) {
    return bold ? g_fontBold : g_fontUI;
}

float UiFontSpacing(float fontSize) {
    return g_hasCustomFonts ? 0.5f : std::max(1.0f, fontSize / 10.0f);
}

} // namespace

void InitUiFonts() {
    // Načteme znaky ASCII + Latin Extended-A (0x0020–0x017F), aby fungovala česká diakritika.
    std::vector<int> codepoints;
    codepoints.reserve(352);
    for (int cp = 0x0020; cp <= 0x017F; ++cp) codepoints.push_back(cp);

    std::string medPath = ResolveAssetPath("Barlow-Medium.ttf");
    std::string boldPath = ResolveAssetPath("Barlow-Bold.ttf");

    if (fs::exists(medPath)) {
        g_fontUI = LoadFontEx(medPath.c_str(), 32, codepoints.data(), static_cast<int>(codepoints.size()));
        if (g_fontUI.texture.id > 0) SetTextureFilter(g_fontUI.texture, TEXTURE_FILTER_BILINEAR);
    }
    if (fs::exists(boldPath)) {
        g_fontBold = LoadFontEx(boldPath.c_str(), 64, codepoints.data(), static_cast<int>(codepoints.size()));
        if (g_fontBold.texture.id > 0) SetTextureFilter(g_fontBold.texture, TEXTURE_FILTER_BILINEAR);
    }

    if (g_fontUI.texture.id == 0) g_fontUI = GetFontDefault();
    if (g_fontBold.texture.id == 0) g_fontBold = g_fontUI;
    g_hasCustomFonts = (g_fontUI.texture.id != GetFontDefault().texture.id);
}

void UnloadUiFonts() {
    if (g_fontBold.texture.id > 0 && g_fontBold.texture.id != g_fontUI.texture.id &&
        g_fontBold.texture.id != GetFontDefault().texture.id) {
        UnloadFont(g_fontBold);
    }
    if (g_fontUI.texture.id > 0 && g_fontUI.texture.id != GetFontDefault().texture.id) {
        UnloadFont(g_fontUI);
    }
    g_fontUI = Font{};
    g_fontBold = Font{};
    g_hasCustomFonts = false;
}

void DrawUiText(const char* text, float x, float y, float fontSize, Color color, bool bold) {
    const Font& f = PickUiFont(bold);
    DrawTextEx(f, text, {x, y}, fontSize, UiFontSpacing(fontSize), color);
}

Vector2 MeasureUiText(const char* text, float fontSize, bool bold) {
    const Font& f = PickUiFont(bold);
    return MeasureTextEx(f, text, fontSize, UiFontSpacing(fontSize));
}

void DrawUiTextCentered(const char* text, Rectangle box, float fontSize, Color color, bool bold) {
    Vector2 sz = MeasureUiText(text, fontSize, bold);
    float x = box.x + (box.width - sz.x) * 0.5f;
    float y = box.y + (box.height - sz.y) * 0.5f;
    DrawUiText(text, x, y, fontSize, color, bold);
}

int DrawUiTextWrapped(const std::string& text, float x, float y, float maxWidth, float fontSize, float lineStep, Color color, bool bold) {
    if (MeasureUiText(text.c_str(), fontSize, bold).x <= maxWidth) {
        DrawUiText(text.c_str(), x, y, fontSize, color, bold);
        return 1;
    }
    std::string current;
    size_t pos = 0;
    int linesDrawn = 0;
    while (pos < text.size()) {
        size_t nextSpace = text.find(' ', pos);
        std::string word = (nextSpace == std::string::npos) ? text.substr(pos) : text.substr(pos, nextSpace - pos);
        std::string cand = current.empty() ? word : (current + " " + word);
        if (!current.empty() && MeasureUiText(cand.c_str(), fontSize, bold).x > maxWidth) {
            DrawUiText(current.c_str(), x, y + linesDrawn * lineStep, fontSize, color, bold);
            linesDrawn++;
            current = word;
        } else {
            current = cand;
        }
        if (nextSpace == std::string::npos) break;
        pos = nextSpace + 1;
    }
    if (!current.empty()) {
        DrawUiText(current.c_str(), x, y + linesDrawn * lineStep, fontSize, color, bold);
        linesDrawn++;
    }
    return linesDrawn;
}

bool IsUiHovered(Rectangle box, Vector2 mouseHD) {
    return CheckCollisionPointRec(mouseHD, box);
}

bool IsUiClicked(Rectangle box, Vector2 mouseHD) {
    return IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && CheckCollisionPointRec(mouseHD, box);
}

void DrawUiButton(Rectangle box, const char* label, Vector2 mouseHD,
                  Color bg, Color hoverBg, Color textCol, Color hoverTextCol,
                  float fontSize, float roundness) {
    bool hovered = IsUiHovered(box, mouseHD);
    DrawRectangleRounded(box, roundness, 6, hovered ? hoverBg : bg);
    DrawUiTextCentered(label, box, fontSize, hovered ? hoverTextCol : textCol, true);
}

void DrawTrackVectorPreview(const TrackInfo& track, Rectangle box) {
    DrawRectangleRounded(box, 0.08f, 8, UI_BG_DARK);
    DrawRectangleLinesEx(box, 1.5f, {51, 65, 85, 255});
    if (track.segments.empty()) return;

    float totalKm = track.TotalLengthKm();
    int turns = 0;
    for (const auto& s : track.segments) {
        if (std::max(std::abs(s.startCurvature), std::abs(s.endCurvature)) > 0.15f) turns++;
    }

    // Nasimulujeme body křivky tratě v 2D rovině (včetně proměnného poloměru) a vycentrujeme do boxu.
    std::vector<Vector2> pts;
    float x = 0.0f, y = 0.0f, ang = 0.0f;
    pts.push_back({x, y});
    for (const auto& seg : track.segments) {
        int steps = std::max(4, static_cast<int>(seg.lengthKm * 45.0f));
        float stepLen = seg.lengthKm / steps;
        for (int i = 0; i < steps; ++i) {
            float t = (static_cast<float>(i) + 0.5f) / steps;
            float curv = seg.startCurvature + (seg.endCurvature - seg.startCurvature) * t;
            ang += curv * stepLen * 5.2f;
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
    DrawUiText(TextFormat("Délka: %.2f km  |  Zatáček: %d", totalKm, turns), box.x + 14, box.y + box.height - 23, 16, UI_TEXT_MUTED);
}

void DrawModernTachometer(int cx, int cy, float radius, float rpm, float redRpm, float maxRpm) {
    DrawCircle(cx, cy, radius + 5, {15, 18, 24, 255});
    DrawCircle(cx, cy, radius, {28, 33, 44, 255});
    DrawCircleLines(cx, cy, radius + 5, {100, 116, 139, 255});

    constexpr float startAngle = 135.0f;
    constexpr float sweepAngle = 270.0f;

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
            const char* lbl = TextFormat("%d", k);
            Vector2 lsz = MeasureUiText(lbl, 15, true);
            float tx = cx + std::cos(ang) * txtR - lsz.x * 0.5f;
            float ty = cy + std::sin(ang) * txtR - lsz.y * 0.5f;
            DrawUiText(lbl, tx, ty, 15, tickCol, true);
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
