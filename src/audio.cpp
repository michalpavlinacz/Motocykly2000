#include "audio.hpp"
#include <algorithm>
#include <cmath>

void EngineAudio::Init() {
    InitAudioDevice();
    SetAudioStreamBufferSizeDefault(AUDIO_BUF_FRAMES);
    stream = LoadAudioStream(44100, 16, 1);
    PlayAudioStream(stream);
    active = true;
}

void EngineAudio::Close() {
    if (!active) return;
    UnloadAudioStream(stream);
    CloseAudioDevice();
    active = false;
}

void EngineAudio::Beep(float hz, float duration) {
    beepHz = hz;
    beepTimeLeft = duration;
}

void EngineAudio::TriggerBreakdown() {
    breakdownTimeLeft = breakdownTotal;
    breakdownPhase = 0.0f;
}

void EngineAudio::ResetBreakdown() {
    breakdownTimeLeft = 0.0f;
}

float EngineAudio::NextNoise() {
    // Jednoduchý Xorshift32 generátor bílého šumu pro efekt syčení páry/kouře.
    noiseState ^= noiseState << 13;
    noiseState ^= noiseState >> 17;
    noiseState ^= noiseState << 5;
    return static_cast<int32_t>(noiseState) / 2147483648.0f;
}

void EngineAudio::Update(float rpm, bool throttle, bool enabled) {
    if (!active) return;
    currentRpm = enabled ? rpm : 0.0f;
    throttleOpen = throttle;

    while (IsAudioStreamProcessed(stream)) {
        short samples[AUDIO_BUF_FRAMES];
        for (int i = 0; i < AUDIO_BUF_FRAMES; ++i) {
            if (breakdownTimeLeft > 0.0f && enabled) {
                float progress = 1.0f - (breakdownTimeLeft / breakdownTotal);
                breakdownTimeLeft -= 1.0f / 44100.0f;
                float freq = 140.0f * (1.0f - progress * 0.78f);
                breakdownPhase += freq / 44100.0f;
                if (breakdownPhase >= 1.0f) breakdownPhase -= 1.0f;

                float clunk = (breakdownPhase < 0.5f ? 1.0f : -1.0f) * std::max(0.0f, 1.0f - progress * 2.2f);
                float hiss = NextNoise() * (progress < 0.18f ? 0.85f : 0.45f * (1.0f - progress));
                float sputter = (std::sin(progress * 45.0f) > 0.0f || progress < 0.25f) ? 1.0f : 0.25f;
                float wave = (clunk * 0.45f + hiss * 0.55f) * sputter * 0.75f;
                samples[i] = static_cast<short>(std::clamp(wave, -1.0f, 1.0f) * 32000.0f);
            } else if (beepTimeLeft > 0.0f && enabled) {
                beepTimeLeft -= 1.0f / 44100.0f;
                phase1 += beepHz / 44100.0f;
                if (phase1 >= 1.0f) phase1 -= 1.0f;
                samples[i] = (phase1 < 0.5f) ? 6000 : -6000;
            } else if (currentRpm < 100.0f) {
                samples[i] = 0;
            } else {
                // Základní frekvence motoru + první harmonická pro plnější zvuk.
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

void EngineAudio::UpdateIntro(float elapsed, bool enabled) {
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
