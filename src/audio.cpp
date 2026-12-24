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

void EngineAudio::TriggerShiftClunk() {
    shiftClunkTimeLeft = shiftClunkTotal;
    shiftClunkPhase = 0.0f;
}

void EngineAudio::TriggerOverRevSkid(float duration) {
    overRevSkidTotal = std::max(0.05f, duration);
    overRevSkidTimeLeft = overRevSkidTotal;
    overRevSkidPhase = 0.0f;
}

void EngineAudio::TriggerBreakdown() {
    breakdownTimeLeft = breakdownTotal;
    breakdownPhase = 0.0f;
}

void EngineAudio::ResetBreakdown() {
    breakdownTimeLeft = 0.0f;
    shiftClunkTimeLeft = 0.0f;
    overRevSkidTimeLeft = 0.0f;
    grassFilter = 0.0f;
}

float EngineAudio::NextNoise() {
    // Jednoduchý Xorshift32 generátor bílého šumu pro efekt syčení páry/kouře a trávy.
    noiseState ^= noiseState << 13;
    noiseState ^= noiseState >> 17;
    noiseState ^= noiseState << 5;
    return static_cast<int32_t>(noiseState) / 2147483648.0f;
}

void EngineAudio::Update(float rpm, bool throttle, bool enabled,
                         int typ_m, bool grass, float speed) {
    if (!active) return;
    currentRpm = enabled ? rpm : 0.0f;
    throttleOpen = throttle;
    motoType = typ_m;
    onGrass = enabled && grass;
    speedKmh = speed;

    constexpr float kSampleRate = 44100.0f;
    constexpr float kInvRate = 1.0f / kSampleRate;

    while (IsAudioStreamProcessed(stream)) {
        short samples[AUDIO_BUF_FRAMES];
        for (int i = 0; i < AUDIO_BUF_FRAMES; ++i) {
            float out = 0.0f;

            if (breakdownTimeLeft > 0.0f && enabled) {
                float progress = 1.0f - (breakdownTimeLeft / breakdownTotal);
                breakdownTimeLeft -= kInvRate;
                float freq = 140.0f * (1.0f - progress * 0.78f);
                breakdownPhase += freq * kInvRate;
                if (breakdownPhase >= 1.0f) breakdownPhase -= 1.0f;

                float clunk = (breakdownPhase < 0.5f ? 1.0f : -1.0f) * std::max(0.0f, 1.0f - progress * 2.2f);
                float hiss = NextNoise() * (progress < 0.18f ? 0.85f : 0.45f * (1.0f - progress));
                float sputter = (std::sin(progress * 45.0f) > 0.0f || progress < 0.25f) ? 1.0f : 0.25f;
                out = (clunk * 0.45f + hiss * 0.55f) * sputter * 0.75f;
            } else if (beepTimeLeft > 0.0f && enabled) {
                beepTimeLeft -= kInvRate;
                phase1 += beepHz * kInvRate;
                if (phase1 >= 1.0f) phase1 -= 1.0f;
                out = (phase1 < 0.5f) ? 0.1875f : -0.1875f;
            } else if (currentRpm >= 100.0f) {
                float baseWave = 0.0f;
                float vol = throttleOpen ? 0.22f : 0.11f;

                if (motoType == 1) {
                    // Chopper: hlubší nepravidelný V-twin pulz.
                    float baseFreq = (currentRpm / 62.0f) + 14.0f;
                    phase1 += baseFreq * kInvRate;
                    phase2 += (baseFreq * 1.5f) * kInvRate;
                    phase3 += (baseFreq * 0.5f) * kInvRate;
                    if (phase1 >= 1.0f) phase1 -= 1.0f;
                    if (phase2 >= 1.0f) phase2 -= 1.0f;
                    if (phase3 >= 1.0f) phase3 -= 1.0f;

                    float lope = (phase3 < 0.35f || (phase3 > 0.52f && phase3 < 0.80f)) ? 1.15f : 0.42f;
                    float saw = phase1 * 2.0f - 1.0f;
                    float sub = (phase2 < 0.5f) ? 0.55f : -0.55f;
                    baseWave = (saw * 0.62f + sub * 0.38f) * lope;
                    vol = throttleOpen ? 0.25f : 0.12f;
                } else if (motoType == 3) {
                    // Cross / Enduro: ostřejší jednoválec / dvoutakt s lehkým praskáním.
                    float baseFreq = (currentRpm / 44.0f) + 20.0f;
                    phase1 += baseFreq * kInvRate;
                    phase2 += (baseFreq * 2.0f) * kInvRate;
                    if (phase1 >= 1.0f) phase1 -= 1.0f;
                    if (phase2 >= 1.0f) phase2 -= 1.0f;

                    float pulse = (phase1 < 0.28f) ? 1.0f : -0.65f;
                    float saw = phase2 * 2.0f - 1.0f;
                    float rasp = throttleOpen ? (NextNoise() * 0.14f) : 0.0f;
                    baseWave = pulse * 0.62f + saw * 0.28f + rasp;
                    vol = throttleOpen ? 0.23f : 0.11f;
                } else {
                    // Silniční: čistší vysokootáčkový tón s výraznou 2. harmonickou.
                    float baseFreq = (currentRpm / 38.0f) + 22.0f;
                    phase1 += baseFreq * kInvRate;
                    phase2 += (baseFreq * 2.0f) * kInvRate;
                    if (phase1 >= 1.0f) phase1 -= 1.0f;
                    if (phase2 >= 1.0f) phase2 -= 1.0f;

                    float smoothSaw = (phase1 * 2.0f - 1.0f) * 0.45f + std::sin(phase1 * 6.2831853f) * 0.55f;
                    float harm = std::sin(phase2 * 6.2831853f) * 0.42f;
                    baseWave = smoothSaw * 0.68f + harm * 0.32f;
                    vol = throttleOpen ? 0.21f : 0.10f;
                }

                out = baseWave * vol;
            }

            if (enabled) {
                // Jemné, tiché cvaknutí převodovky při přeřazení.
                if (shiftClunkTimeLeft > 0.0f) {
                    float t = shiftClunkTimeLeft / shiftClunkTotal;
                    shiftClunkTimeLeft -= kInvRate;
                    float clunkFreq = 90.0f + t * 95.0f;
                    shiftClunkPhase += clunkFreq * kInvRate;
                    if (shiftClunkPhase >= 1.0f) shiftClunkPhase -= 1.0f;
                    float body = std::sin(shiftClunkPhase * 6.2831853f) * (t * t) * 0.05f;
                    float snap = NextNoise() * (t * t * t) * 0.03f;
                    out += body + snap;
                }

                // Písknutí / prokluz zadního kola při podřazení do přetočení.
                if (overRevSkidTimeLeft > 0.0f) {
                    float t = overRevSkidTimeLeft / overRevSkidTotal;
                    overRevSkidTimeLeft -= kInvRate;
                    float skidFreq = 920.0f + std::sin(t * 24.0f) * 90.0f;
                    overRevSkidPhase += skidFreq * kInvRate;
                    if (overRevSkidPhase >= 1.0f) overRevSkidPhase -= 1.0f;
                    float chirp = std::sin(overRevSkidPhase * 6.2831853f) * 0.11f * t;
                    float scrub = NextNoise() * 0.09f * t;
                    out += chirp + scrub;
                }

                // Šustění trávy při vyjetí mimo vozovku.
                if (onGrass && speedKmh > 2.0f) {
                    float intensity = std::min(1.0f, speedKmh / 90.0f);
                    float n = NextNoise();
                    grassFilter = grassFilter * 0.72f + n * 0.28f;
                    out += grassFilter * 0.22f * intensity;
                }
            }

            samples[i] = static_cast<short>(std::clamp(out, -1.0f, 1.0f) * 32000.0f);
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
