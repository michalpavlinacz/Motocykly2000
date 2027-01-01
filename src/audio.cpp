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
    beepTotal = std::max(0.015f, duration);
    beepTimeLeft = beepTotal;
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

void EngineAudio::TriggerCrossingBump() {
    crossingBumpTimeLeft = crossingBumpTotal;
    crossingBumpPhase = 0.0f;
}

void EngineAudio::TriggerBreakdown() {
    breakdownTimeLeft = breakdownTotal;
    breakdownPhase = 0.0f;
}

void EngineAudio::ResetBreakdown() {
    breakdownTimeLeft = 0.0f;
    shiftClunkTimeLeft = 0.0f;
    overRevSkidTimeLeft = 0.0f;
    crossingBumpTimeLeft = 0.0f;
    crossingBellTimer = 0.0f;
    trainRumbleFilter = 0.0f;
    trainHornTimer = 0.0f;
    grassFilter = 0.0f;
    windFilter = 0.0f;
    tunnelBlend = 0.0f;
    tunnelLowpass = 0.0f;
    std::fill(echoBuf, echoBuf + kEchoSamples, 0.0f);
    echoIdx = 0;
}

float EngineAudio::NextNoise() {
    // Jednoduchý Xorshift32 generátor bílého šumu pro efekt syčení páry/kouře a trávy.
    noiseState ^= noiseState << 13;
    noiseState ^= noiseState >> 17;
    noiseState ^= noiseState << 5;
    return static_cast<int32_t>(noiseState) / 2147483648.0f;
}

void EngineAudio::Update(float rpm, bool throttle, bool enabled,
                         int typ_m, bool grass, float speed,
                         bool tunnel, bool crossing, bool train) {
    if (!active) return;
    currentRpm = enabled ? rpm : 0.0f;
    throttleOpen = throttle;
    motoType = typ_m;
    onGrass = enabled && grass;
    speedKmh = speed;
    inTunnel = enabled && tunnel;
    nearCrossing = enabled && crossing;
    trainPassing = enabled && train;

    constexpr float kSampleRate = 44100.0f;
    constexpr float kInvRate = 1.0f / kSampleRate;

    while (IsAudioStreamProcessed(stream)) {
        short samples[AUDIO_BUF_FRAMES];
        for (int i = 0; i < AUDIO_BUF_FRAMES; ++i) {
            float out = 0.0f;
            float targetTunnel = inTunnel ? 1.0f : 0.0f;
            tunnelBlend += (targetTunnel - tunnelBlend) * 0.0040f;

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
                // Plynulá obálka fade-in (~4 ms) / fade-out (~8 ms) proti lupání při přechodu tónů.
                float elapsed = beepTotal - beepTimeLeft;
                float envIn = std::min(1.0f, elapsed / 0.004f);
                float envOut = std::min(1.0f, beepTimeLeft / 0.008f);
                float env = std::min(envIn, envOut);
                beepTimeLeft -= kInvRate;
                phase1 += beepHz * kInvRate;
                if (phase1 >= 1.0f) phase1 -= 1.0f;
                out = ((phase1 < 0.5f) ? 0.1875f : -0.1875f) * env;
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

                // Výraznější dvojité drncnutí kol přes koleje železničního přejezdu ("da-dum").
                if (crossingBumpTimeLeft > 0.0f) {
                    float elapsed = crossingBumpTotal - crossingBumpTimeLeft;
                    crossingBumpTimeLeft -= kInvRate;
                    float hit1 = (elapsed < 0.14f) ? std::exp(-elapsed * 22.0f) : 0.0f;
                    float hit2 = (elapsed >= 0.14f) ? std::exp(-(elapsed - 0.14f) * 20.0f) : 0.0f;
                    float env = hit1 + hit2 * 0.95f;
                    crossingBumpPhase += (72.0f + env * 65.0f) * kInvRate;
                    if (crossingBumpPhase >= 1.0f) crossingBumpPhase -= 1.0f;
                    float thud = std::sin(crossingBumpPhase * 6.2831853f) * env * 0.52f;
                    float clack = NextNoise() * env * 0.22f;
                    out += thud + clack;
                }

                // Výstražné cinkání v blízkosti železničního přejezdu.
                if (nearCrossing) {
                    float bellPeriod = trainPassing ? 0.36f : 0.48f;
                    crossingBellTimer += kInvRate;
                    if (crossingBellTimer >= bellPeriod) crossingBellTimer -= bellPeriod;
                    float bellEnv = std::exp(-crossingBellTimer * 7.5f);
                    crossingBellPhase += 1260.0f * kInvRate;
                    if (crossingBellPhase >= 1.0f) crossingBellPhase -= 1.0f;
                    float ding = (std::sin(crossingBellPhase * 6.2831853f)
                                + 0.45f * std::sin(crossingBellPhase * 12.56637f)) * bellEnv * (trainPassing ? 0.18f : 0.13f);
                    out += ding;
                } else {
                    crossingBellTimer = 0.0f;
                }

                // Rachot a houkačka projíždějícího vlaku.
                if (trainPassing) {
                    float tn = NextNoise();
                    trainRumbleFilter = trainRumbleFilter * 0.88f + tn * 0.12f;
                    trainHornTimer += kInvRate;
                    float hornEnv = (trainHornTimer < 1.2f)
                        ? std::min(1.0f, trainHornTimer / 0.08f) * std::min(1.0f, (1.2f - trainHornTimer) / 0.25f)
                        : 0.0f;
                    trainHornPhase1 += 247.0f * kInvRate; // B3
                    trainHornPhase2 += 311.0f * kInvRate; // D#4
                    if (trainHornPhase1 >= 1.0f) trainHornPhase1 -= 1.0f;
                    if (trainHornPhase2 >= 1.0f) trainHornPhase2 -= 1.0f;
                    float horn = (std::sin(trainHornPhase1 * 6.2831853f)
                                + std::sin(trainHornPhase2 * 6.2831853f)) * 0.11f * hornEnv;
                    out += trainRumbleFilter * 0.45f + horn;
                } else {
                    trainHornTimer = 0.0f;
                    trainRumbleFilter *= 0.995f;
                }

                // Šustění trávy při vyjetí mimo vozovku.
                if (onGrass && speedKmh > 2.0f) {
                    float intensity = std::min(1.0f, speedKmh / 90.0f);
                    float n = NextNoise();
                    grassFilter = grassFilter * 0.72f + n * 0.28f;
                    out += grassFilter * 0.24f * intensity;
                }

                // Aerodynamický šum větru podle rychlosti (střední úroveň: slyšitelný, ale nepřehluší motor).
                if (speedKmh > 25.0f) {
                    float wNorm = std::min(1.0f, (speedKmh - 25.0f) / 175.0f);
                    float wGain = (wNorm * 0.075f + wNorm * wNorm * 0.135f) * (1.0f - tunnelBlend * 0.30f);
                    float wn = NextNoise();
                    float lpCoeff = 0.78f - wNorm * 0.24f + tunnelBlend * 0.08f;
                    windFilter = windFilter * lpCoeff + wn * (1.0f - lpCoeff);
                    out += windFilter * wGain;
                }

                // Zřetelné tlumení a ozvěna motoru uvnitř tunelu.
                tunnelLowpass = tunnelLowpass * 0.82f + out * 0.18f;
                float echoed = echoBuf[echoIdx];
                float dry = out * (1.0f - tunnelBlend * 0.42f) + tunnelLowpass * (tunnelBlend * 0.42f);
                echoBuf[echoIdx] = dry + echoed * (tunnelBlend * 0.48f);
                if (++echoIdx >= kEchoSamples) echoIdx = 0;
                out = dry + echoed * (tunnelBlend * 0.52f);
            }

            samples[i] = static_cast<short>(std::clamp(out, -1.0f, 1.0f) * 32000.0f);
        }
        UpdateAudioStream(stream, samples, AUDIO_BUF_FRAMES);
    }
}

void EngineAudio::UpdateIntro(float elapsed, bool enabled) {
    if (!active) return;
    if (!enabled || elapsed > 4.6f) {
        introEnv = 0.0f;
        introCurHz = 0.0f;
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

    float targetEnv = (hz > 1.0f) ? 1.0f : 0.0f;

    while (IsAudioStreamProcessed(stream)) {
        short samples[AUDIO_BUF_FRAMES];
        for (int i = 0; i < AUDIO_BUF_FRAMES; ++i) {
            // Plynulý přechod hlasitosti i frekvence proti lupání.
            introEnv += (targetEnv - introEnv) * 0.008f;
            if (hz > 1.0f) {
                if (introCurHz < 1.0f) introCurHz = hz;
                else introCurHz += (hz - introCurHz) * 0.02f;
            }
            if (introEnv < 0.001f || introCurHz <= 1.0f) {
                samples[i] = 0;
            } else {
                phase1 += introCurHz / 44100.0f;
                if (phase1 >= 1.0f) phase1 -= 1.0f;
                float sq = (phase1 < 0.5f) ? 9500.0f : -9500.0f;
                samples[i] = static_cast<short>(sq * introEnv);
            }
        }
        UpdateAudioStream(stream, samples, AUDIO_BUF_FRAMES);
    }
}
