#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>

namespace CafeDSP
{
    inline constexpr float kTwoPi = 6.28318530717958647692f;
    inline constexpr float kPi    = 3.14159265358979323846f;

    struct VoiceProfile
    {
        const char* name;
        float minHz;
        float maxHz;
    };

    inline constexpr std::array<VoiceProfile, 6> kVoiceProfiles {{
        { "Soprano",      240.0f, 1150.0f },
        { "Alto / Tenor", 160.0f,  780.0f },
        { "Tenor",        125.0f,  620.0f },
        { "Baritone",      95.0f,  500.0f },
        { "Low Male",      75.0f,  420.0f },
        { "Full Range",    65.0f, 1200.0f }
    }};

    struct ScaleDef
    {
        const char* name;
        uint16_t mask; // bit 0 = C, ..., bit 11 = B (relativo a la tonica)
    };

    // Ordenado de Cromatica / Menor hasta Mayor
    inline constexpr std::array<ScaleDef, 12> kScales {{
        { "Chromatic",        0b111111111111u },
        { "Natural Minor",    0b010110101101u }, // 0,2,3,5,7,8,10
        { "Harmonic Minor",   0b100110101101u }, // 0,2,3,5,7,8,11
        { "Melodic Minor",    0b101010101101u }, // 0,2,3,5,7,9,11
        { "Minor Pentatonic", 0b010010101001u }, // 0,3,5,7,10
        { "Blues",            0b010011101001u }, // 0,3,5,6,7,10
        { "Phrygian",         0b010110101011u }, // 0,1,3,5,7,8,10
        { "Dorian",           0b011010101101u }, // 0,2,3,5,7,9,10
        { "Mixolydian",       0b011010110101u }, // 0,2,4,5,7,9,10
        { "Lydian",           0b101011010101u }, // 0,2,4,6,7,9,11
        { "Major Pentatonic", 0b001010010101u }, // 0,2,4,7,9
        { "Major",            0b101010110101u }  // 0,2,4,5,7,9,11
    }};

    inline uint16_t rotateScaleMask (uint16_t baseMask, int rootKey) noexcept
    {
        const int shift = ((rootKey % 12) + 12) % 12;
        uint16_t out = 0;
        for (int i = 0; i < 12; ++i)
        {
            if ((baseMask & (1u << i)) != 0u)
                out |= static_cast<uint16_t> (1u << ((i + shift) % 12));
        }
        return out;
    }

    inline float freqToMidi (float hz) noexcept
    {
        return 69.0f + 12.0f * std::log2 (std::max (20.0f, hz) / 440.0f);
    }

    inline float midiToFreq (float midi) noexcept
    {
        return 440.0f * std::pow (2.0f, (midi - 69.0f) / 12.0f);
    }

    inline float snapMidiToMask (float midi, uint16_t noteMask) noexcept
    {
        const uint16_t safeMask = (noteMask & 0x0FFFu) == 0u ? 0x0FFFu : static_cast<uint16_t> (noteMask & 0x0FFFu);
        const int base = static_cast<int> (std::lround (midi));
        int bestMidi = base;
        float bestDist = 100.0f;

        for (int d = -6; d <= 6; ++d)
        {
            const int candidate = base + d;
            const int pc = ((candidate % 12) + 12) % 12;
            if ((safeMask & (1u << pc)) != 0u)
            {
                const float dist = std::fabs (static_cast<float> (candidate) - midi);
                if (dist < bestDist)
                {
                    bestDist = dist;
                    bestMidi = candidate;
                }
            }
        }
        return static_cast<float> (bestMidi);
    }

    // Motor DSP de ultra-bajos recursos:
    // - Cero asignaciones dinamicas en tiempo real
    // - Deteccion por autocorrelacion normalizada con interpolacion parabolica
    // - Pitch shifter dual-tap Hann de baja latencia (~28 ms de ventana)
    // - Filtro calido de un polo opcional (Warmth)
    class LowCpuPitchEngine
    {
    public:
        static constexpr int kAnalysisSize = 1024;
        static constexpr int kAnalysisMask = kAnalysisSize - 1;
        static constexpr int kDelaySize    = 4096;
        static constexpr int kDelayMask    = kDelaySize - 1;
        static constexpr int kHopSize      = 256;

        void prepare (double newSampleRate) noexcept
        {
            sampleRate = static_cast<float> (std::max (22050.0, newSampleRate));
            grainSize  = std::clamp (sampleRate * 0.028f, 256.0f, 1800.0f);
            reset();
        }

        void reset() noexcept
        {
            analysisBuf.fill (0.0f);
            delayL.fill (0.0f);
            delayR.fill (0.0f);
            analysisWrite = 0;
            delayWrite    = 0;
            hopCounter    = 0;
            grainPhase    = 0.0f;
            currentRatio  = 1.0f;
            targetRatio   = 1.0f;
            smoothMidi    = 60.0f;
            lastValidMidi = 60.0f;
            warmthStateL  = 0.0f;
            warmthStateR  = 0.0f;
            vibratoEnv    = 0.0f;
            energyRms     = 0.0f;

            detectedHz.store (0.0f, std::memory_order_relaxed);
            targetHz.store (0.0f, std::memory_order_relaxed);
            centsError.store (0.0f, std::memory_order_relaxed);
            activeNote.store (-1, std::memory_order_relaxed);
            signalLevel.store (0.0f, std::memory_order_relaxed);
        }

        struct Params
        {
            int      voiceIndex = 1;
            uint16_t noteMask   = 0x0FFFu;
            float    retuneMs   = 35.0f;
            float    humanize   = 0.30f;
            float    vibrato    = 0.45f;
            float    warmth     = 0.25f;
            float    mix        = 1.0f;
            float    outputGain = 1.0f;
            bool     bypass     = false;
        };

        void processBlock (float* left, float* right, int numSamples, const Params& p) noexcept
        {
            if (left == nullptr || numSamples <= 0)
                return;

            const bool isStereo = (right != nullptr);

            // Coeficiente de suavizado del retune (0 ms = rapido, 250 ms = muy calmado)
            const float effectiveMs = std::max (1.5f, p.retuneMs + p.humanize * 42.0f);
            const float retuneAlpha = 1.0f - std::exp (-1.0f / (sampleRate * (effectiveMs * 0.001f)));

            // Coeficiente de filtro calido (suave tilt de agudos, ~14 kHz a 0% -> ~4.8 kHz a 100%)
            const float cutoffHz = 14000.0f - std::clamp (p.warmth, 0.0f, 1.0f) * 9000.0f;
            const float lpAlpha  = 1.0f - std::exp (-kTwoPi * cutoffHz / sampleRate);

            for (int i = 0; i < numSamples; ++i)
            {
                const float dryL = left[i];
                const float dryR = isStereo ? right[i] : dryL;
                const float mono = 0.5f * (dryL + dryR);

                // Guardar en buffer de analisis y delay
                analysisBuf[static_cast<size_t> (analysisWrite)] = mono;
                analysisWrite = (analysisWrite + 1) & kAnalysisMask;

                delayL[static_cast<size_t> (delayWrite)] = dryL;
                delayR[static_cast<size_t> (delayWrite)] = dryR;

                // Envelope RMS ultra-ligero
                energyRms = 0.996f * energyRms + 0.004f * (mono * mono);

                if (++hopCounter >= kHopSize)
                {
                    hopCounter = 0;
                    updatePitchEstimate (p);
                }

                // Interpolacion suave del ratio de afinacion
                currentRatio += retuneAlpha * (targetRatio - currentRatio);
                currentRatio = std::clamp (currentRatio, 0.5f, 2.0f);

                // Pitch shifter dual-tap con ventana Hann (sin FFT, <1% CPU)
                const float phaseSpeed = (1.0f - currentRatio) / grainSize;
                grainPhase += phaseSpeed;
                grainPhase -= std::floor (grainPhase);

                const float phase2 = grainPhase + 0.5f - std::floor (grainPhase + 0.5f);

                const float w1 = 0.5f * (1.0f - std::cos (kTwoPi * grainPhase));
                const float w2 = 0.5f * (1.0f - std::cos (kTwoPi * phase2));

                const float d1 = 2.0f + grainPhase * grainSize;
                const float d2 = 2.0f + phase2 * grainSize;

                float wetL = readLinear (delayL, delayWrite, d1) * w1
                           + readLinear (delayL, delayWrite, d2) * w2;
                float wetR = isStereo
                           ? (readLinear (delayR, delayWrite, d1) * w1 + readLinear (delayR, delayWrite, d2) * w2)
                           : wetL;

                // Filtro calido opcional
                warmthStateL += lpAlpha * (wetL - warmthStateL);
                warmthStateR += lpAlpha * (wetR - warmthStateR);
                const float toneL = p.warmth > 0.01f ? (wetL + p.warmth * (warmthStateL - wetL)) : wetL;
                const float toneR = p.warmth > 0.01f ? (wetR + p.warmth * (warmthStateR - wetR)) : wetR;

                delayWrite = (delayWrite + 1) & kDelayMask;

                if (p.bypass)
                {
                    left[i] = dryL;
                    if (isStereo)
                        right[i] = dryR;
                }
                else
                {
                    const float outL = (dryL * (1.0f - p.mix) + toneL * p.mix) * p.outputGain;
                    const float outR = (dryR * (1.0f - p.mix) + toneR * p.mix) * p.outputGain;

                    left[i] = std::isfinite (outL) ? std::clamp (outL, -2.0f, 2.0f) : 0.0f;
                    if (isStereo)
                        right[i] = std::isfinite (outR) ? std::clamp (outR, -2.0f, 2.0f) : 0.0f;
                }
            }

            signalLevel.store (std::sqrt (std::max (0.0f, energyRms)), std::memory_order_relaxed);
        }

        // Telemetria lock-free para la interfaz (30 Hz)
        std::atomic<float> detectedHz  { 0.0f };
        std::atomic<float> targetHz    { 0.0f };
        std::atomic<float> centsError  { 0.0f };
        std::atomic<int>   activeNote  { -1 };
        std::atomic<float> signalLevel { 0.0f };

    private:
        static float readLinear (const std::array<float, kDelaySize>& buf, int writePos, float delaySamples) noexcept
        {
            float readPos = static_cast<float> (writePos) - delaySamples;
            while (readPos < 0.0f)
                readPos += static_cast<float> (kDelaySize);

            const int i0 = static_cast<int> (readPos) & kDelayMask;
            const int i1 = (i0 + 1) & kDelayMask;
            const float frac = readPos - std::floor (readPos);
            return buf[static_cast<size_t> (i0)] + frac * (buf[static_cast<size_t> (i1)] - buf[static_cast<size_t> (i0)]);
        }

        void updatePitchEstimate (const Params& p) noexcept
        {
            const float rms = std::sqrt (std::max (0.0f, energyRms));
            if (rms < 0.009f || p.bypass)
            {
                targetRatio = 1.0f;
                if (rms < 0.006f)
                {
                    detectedHz.store (0.0f, std::memory_order_relaxed);
                    targetHz.store (0.0f, std::memory_order_relaxed);
                    centsError.store (0.0f, std::memory_order_relaxed);
                    activeNote.store (-1, std::memory_order_relaxed);
                }
                return;
            }

            const auto& profile = kVoiceProfiles[static_cast<size_t> (std::clamp (p.voiceIndex, 0, static_cast<int> (kVoiceProfiles.size()) - 1))];
            const int minLag = std::max (16, static_cast<int> (sampleRate / profile.maxHz));
            const int maxLag = std::min (kAnalysisSize / 2 - 2, static_cast<int> (sampleRate / profile.minHz));

            if (minLag >= maxLag)
                return;

            // Autocorrelacion normalizada ligera (salto de 2 muestras para reducir 50% el uso de CPU)
            const int windowLen = kAnalysisSize / 2;
            float bestScore = 0.0f;
            int bestLag = -1;

            float prevScore = 0.0f;
            float nextScore = 0.0f;

            for (int lag = minLag; lag <= maxLag; ++lag)
            {
                float num = 0.0f;
                float denA = 0.0f;
                float denB = 0.0f;

                for (int n = 0; n < windowLen; n += 2)
                {
                    const int idxA = (analysisWrite - windowLen + n) & kAnalysisMask;
                    const int idxB = (idxA - lag) & kAnalysisMask;
                    const float a = analysisBuf[static_cast<size_t> (idxA)];
                    const float b = analysisBuf[static_cast<size_t> (idxB)];
                    num  += a * b;
                    denA += a * a;
                    denB += b * b;
                }

                const float denom = std::sqrt (denA * denB) + 1e-9f;
                const float score = num / denom;

                if (score > bestScore)
                {
                    bestScore = score;
                    bestLag = lag;
                }
            }

            if (bestLag <= minLag || bestLag >= maxLag || bestScore < 0.45f)
            {
                targetRatio = 1.0f;
                return;
            }

            // Interpolacion parabolica simple en torno al pico
            auto evalScore = [&] (int lag) noexcept
            {
                float num = 0.0f, denA = 0.0f, denB = 0.0f;
                for (int n = 0; n < windowLen; n += 2)
                {
                    const int idxA = (analysisWrite - windowLen + n) & kAnalysisMask;
                    const int idxB = (idxA - lag) & kAnalysisMask;
                    const float a = analysisBuf[static_cast<size_t> (idxA)];
                    const float b = analysisBuf[static_cast<size_t> (idxB)];
                    num  += a * b;
                    denA += a * a;
                    denB += b * b;
                }
                return num / (std::sqrt (denA * denB) + 1e-9f);
            };

            prevScore = evalScore (bestLag - 1);
            nextScore = evalScore (bestLag + 1);
            const float denomP = (prevScore - 2.0f * bestScore + nextScore);
            const float shift = std::fabs (denomP) > 1e-5f
                              ? std::clamp (0.5f * (prevScore - nextScore) / denomP, -0.5f, 0.5f)
                              : 0.0f;

            const float refinedLag = static_cast<float> (bestLag) + shift;
            const float hz = sampleRate / std::max (8.0f, refinedLag);

            if (hz < profile.minHz * 0.9f || hz > profile.maxHz * 1.1f)
                return;

            const float rawMidi = freqToMidi (hz);

            // Filtro anti-saltos de octava bruscos
            if (std::fabs (rawMidi - lastValidMidi) > 10.0f)
                smoothMidi = rawMidi;
            else
                smoothMidi = 0.65f * rawMidi + 0.35f * smoothMidi;

            lastValidMidi = rawMidi;

            const float snappedMidi = snapMidiToMask (smoothMidi, p.noteMask);

            // Preservacion suave de vibrato natural
            const float diffSemitones = snappedMidi - rawMidi;
            vibratoEnv = 0.85f * vibratoEnv + 0.15f * std::fabs (diffSemitones);
            const float vibratoKeep = (vibratoEnv < 0.45f) ? (p.vibrato * 0.65f) : 0.0f;
            const float correctedDiff = diffSemitones * (1.0f - vibratoKeep);

            // Limitar la correccion maxima a +/- 12 semitonos por seguridad
            const float clampedDiff = std::clamp (correctedDiff, -12.0f, 12.0f);
            targetRatio = std::pow (2.0f, clampedDiff / 12.0f);

            const float goalHz = midiToFreq (snappedMidi);
            detectedHz.store (hz, std::memory_order_relaxed);
            targetHz.store (goalHz, std::memory_order_relaxed);
            centsError.store ((rawMidi - snappedMidi) * 100.0f, std::memory_order_relaxed);
            activeNote.store (static_cast<int> (std::lround (snappedMidi)), std::memory_order_relaxed);
        }

        float sampleRate   = 44100.0f;
        float grainSize    = 1235.0f;
        int   analysisWrite = 0;
        int   delayWrite    = 0;
        int   hopCounter    = 0;
        float grainPhase    = 0.0f;
        float currentRatio  = 1.0f;
        float targetRatio   = 1.0f;
        float smoothMidi    = 60.0f;
        float lastValidMidi = 60.0f;
        float warmthStateL  = 0.0f;
        float warmthStateR  = 0.0f;
        float vibratoEnv    = 0.0f;
        float energyRms     = 0.0f;

        std::array<float, kAnalysisSize> analysisBuf {};
        std::array<float, kDelaySize>    delayL {};
        std::array<float, kDelaySize>    delayR {};
    };
}
