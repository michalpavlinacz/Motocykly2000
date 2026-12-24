#pragma once
#include <cstdint>
#include "raylib.h"

// WebAudio ve prohlížeči potřebuje větší buffer, aby se zvuk při 60 FPS nezadrhával.
#ifdef __EMSCRIPTEN__
constexpr int AUDIO_BUF_FRAMES = 2048;
#else
constexpr int AUDIO_BUF_FRAMES = 1024;
#endif

// Procedurální syntezátor zvuku bez externích zvukových souborů (44 100 Hz, 16bit mono).
// Generuje zvuk motoru podle otáček a plynu, pípání v menu, úvodní znělku i zvuk poruchy.
struct EngineAudio {
    AudioStream stream{};
    float phase1 = 0.0f;
    float phase2 = 0.0f;
    float phase3 = 0.0f;
    float currentRpm = 0.0f;
    bool throttleOpen = false;
    int motoType = 2;      // 1 = Chopper, 2 = Silniční, 3 = Cross
    bool onGrass = false;  // Jízda mimo vozovku (šustění trávy)
    float speedKmh = 0.0f; // Rychlost pro intenzitu šustění trávy
    bool active = false;
    float beepHz = 0.0f;
    float beepTimeLeft = 0.0f;
    float shiftClunkTimeLeft = 0.0f;
    float shiftClunkTotal = 0.065f;
    float shiftClunkPhase = 0.0f;
    float overRevSkidTimeLeft = 0.0f;
    float overRevSkidTotal = 0.30f;
    float overRevSkidPhase = 0.0f;
    float grassFilter = 0.0f;
    float breakdownTimeLeft = 0.0f;
    float breakdownTotal = 1.6f;
    float breakdownPhase = 0.0f;
    uint32_t noiseState = 0x12345678u;

    void Init();
    void Close();

    // Krátké pípnutí pro odezvu tlačítek v menu.
    void Beep(float hz, float duration = 0.045f);

    // Krátké mechanické cvaknutí při přeřazení převodovky.
    void TriggerShiftClunk();

    // Krátké písknutí/prokluz zadního kola při podřazení do přetočení.
    void TriggerOverRevSkid(float duration = 0.30f);

    // Spustí jednorázový zvuk zadření / zničení motoru.
    void TriggerBreakdown();
    void ResetBreakdown();

    // Aktualizuje audio stream během jízdy nebo v menu (při rpm < 100 hraje ticho).
    void Update(float rpm, bool throttle, bool enabled,
                int typ_m = 2, bool grass = false, float speed = 0.0f);

    // Přehrává retro znělku během úvodního dema podle uplynulého času.
    void UpdateIntro(float elapsed, bool enabled);

private:
    float NextNoise();
};
