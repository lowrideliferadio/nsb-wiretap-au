#pragma once

// ============================================================================
// N.S.B Wiretap — Real-Time C++20 DSP
// Airy telephone & 16-band phone-vocoder engine with 6 phone variations.
// Zero latency, zero allocations in process(), denormal-safe.
// ============================================================================

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <complex>
#include <cstdint>
#include <vector>

namespace nsb {

constexpr float kPi = 3.14159265358979323846f;
constexpr float kTwoPi = 6.28318530717958647692f;
constexpr int kNumBands = 16;
constexpr int kNumModels = 6;
constexpr int kSpecBins = 48;

inline float dbToGain(float db) noexcept { return std::pow(10.0f, db * 0.05f); }
inline float gainToDb(float g) noexcept { return 20.0f * std::log10(std::max(g, 1.0e-7f)); }
inline float clampf(float v, float lo, float hi) noexcept { return std::max(lo, std::min(hi, v)); }
inline float flushDenormal(float x) noexcept { return (std::abs(x) < 1.0e-18f) ? 0.0f : x; }

inline float timeCoeff(float seconds, float sr) noexcept {
    return std::exp(-1.0f / std::max(1.0f, seconds * sr));
}

// ---------------------------------------------------------------- RNG
struct Rng {
    uint32_t s = 0x9e3779b9u;
    inline float bipolar() noexcept { // uniform [-1, 1)
        s ^= s << 13; s ^= s >> 17; s ^= s << 5;
        return static_cast<float>(static_cast<int32_t>(s)) * (1.0f / 2147483648.0f);
    }
    inline float uni() noexcept { return bipolar() * 0.5f + 0.5f; }
};

// ---------------------------------------------------------------- Biquad (RBJ, DF2T)
struct Biquad {
    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
    float z1 = 0.0f, z2 = 0.0f;

    void reset() noexcept { z1 = z2 = 0.0f; }

    inline float process(float x) noexcept {
        const float y = b0 * x + z1;
        z1 = flushDenormal(b1 * x - a1 * y + z2);
        z2 = flushDenormal(b2 * x - a2 * y);
        return y;
    }

    static float clampF(float f, float sr) noexcept { return clampf(f, 10.0f, sr * 0.45f); }

    void setHighPass(float sr, float f, float q) noexcept {
        f = clampF(f, sr);
        const float w0 = kTwoPi * f / sr, c = std::cos(w0), s = std::sin(w0), al = s / (2.0f * q);
        const float a0 = 1.0f + al;
        b0 = ((1.0f + c) * 0.5f) / a0; b1 = -(1.0f + c) / a0; b2 = b0;
        a1 = (-2.0f * c) / a0; a2 = (1.0f - al) / a0;
    }
    void setLowPass(float sr, float f, float q) noexcept {
        f = clampF(f, sr);
        const float w0 = kTwoPi * f / sr, c = std::cos(w0), s = std::sin(w0), al = s / (2.0f * q);
        const float a0 = 1.0f + al;
        b0 = ((1.0f - c) * 0.5f) / a0; b1 = (1.0f - c) / a0; b2 = b0;
        a1 = (-2.0f * c) / a0; a2 = (1.0f - al) / a0;
    }
    // Constant 0 dB peak gain band-pass
    void setBandPass(float sr, float f, float q) noexcept {
        f = clampF(f, sr);
        const float w0 = kTwoPi * f / sr, c = std::cos(w0), s = std::sin(w0), al = s / (2.0f * q);
        const float a0 = 1.0f + al;
        b0 = al / a0; b1 = 0.0f; b2 = -al / a0;
        a1 = (-2.0f * c) / a0; a2 = (1.0f - al) / a0;
    }
    void setPeaking(float sr, float f, float q, float gainDb) noexcept {
        f = clampF(f, sr);
        const float A = std::pow(10.0f, gainDb * 0.025f);
        const float w0 = kTwoPi * f / sr, c = std::cos(w0), s = std::sin(w0), al = s / (2.0f * q);
        const float a0 = 1.0f + al / A;
        b0 = (1.0f + al * A) / a0; b1 = (-2.0f * c) / a0; b2 = (1.0f - al * A) / a0;
        a1 = (-2.0f * c) / a0; a2 = (1.0f - al / A) / a0;
    }
    void setHighShelf(float sr, float f, float q, float gainDb) noexcept {
        f = clampF(f, sr);
        const float A = std::pow(10.0f, gainDb * 0.025f);
        const float w0 = kTwoPi * f / sr, c = std::cos(w0), s = std::sin(w0), al = s / (2.0f * q);
        const float sq = 2.0f * std::sqrt(A) * al;
        const float a0 = (A + 1.0f) - (A - 1.0f) * c + sq;
        b0 = (A * ((A + 1.0f) + (A - 1.0f) * c + sq)) / a0;
        b1 = (-2.0f * A * ((A - 1.0f) + (A + 1.0f) * c)) / a0;
        b2 = (A * ((A + 1.0f) + (A - 1.0f) * c - sq)) / a0;
        a1 = (2.0f * ((A - 1.0f) - (A + 1.0f) * c)) / a0;
        a2 = ((A + 1.0f) - (A - 1.0f) * c - sq) / a0;
    }
};

// ---------------------------------------------------------------- Delay line
struct DelayLine {
    std::vector<float> buf;
    int w = 0;
    void prepare(int maxLen) { buf.assign(static_cast<size_t>(std::max(4, maxLen)), 0.0f); w = 0; }
    void reset() noexcept { std::fill(buf.begin(), buf.end(), 0.0f); w = 0; }
    inline void push(float x) noexcept {
        buf[static_cast<size_t>(w)] = x;
        if (++w >= static_cast<int>(buf.size())) w = 0;
    }
    inline float readInt(int d) const noexcept {
        int i = w - 1 - d;
        const int n = static_cast<int>(buf.size());
        while (i < 0) i += n;
        return buf[static_cast<size_t>(i)];
    }
    inline float readFrac(float d) const noexcept {
        d = std::max(0.0f, d);
        const int i0 = static_cast<int>(d);
        const float fr = d - static_cast<float>(i0);
        const float a = readInt(i0), b = readInt(i0 + 1);
        return a + (b - a) * fr;
    }
};

// ---------------------------------------------------------------- Parameters
struct Parameters {
    int   model   = 0;     // 0..5
    float air     = 0.72f; // 0..1
    float vocoder = 0.18f; // 0..1
    float crunch  = 0.22f; // 0..1
    float staticAmt = 0.14f; // 0..1
    float booth   = 0.12f; // 0..1
    float mix     = 1.0f;  // 0..1
    float outDb   = 0.0f;  // -18..+12
    bool  bypass  = false;
};

struct Telemetry {
    std::atomic<float> inputPeakDb{-100.0f};
    std::atomic<float> outputPeakDb{-100.0f};
    std::atomic<float> outputRmsDb{-100.0f};
    std::atomic<float> signalStrength{0.0f};   // 0..1
    std::atomic<float> voiceGate{0.0f};        // 0..1
    std::atomic<float> squelch{0.0f};          // 0..1
    std::atomic<float> staticGate{0.0f};       // 0..1
    std::atomic<float> agcGrDb{0.0f};
    std::atomic<int>   activeModel{0};
    std::array<std::atomic<float>, kNumBands> bands;   // vocoder/phone band envelope 0..1
    std::array<std::atomic<float>, kSpecBins> spectrum; // output spectrum 0..1 (display)
    Telemetry() {
        for (auto& b : bands) b.store(0.0f);
        for (auto& s : spectrum) s.store(0.0f);
    }
};

// ---------------------------------------------------------------- Model voicing
struct ModelSpec {
    const char* name;
    float hp, hpQ2;      // high-pass corner (cascaded)
    float lp, lpQ2;
    float pk1F, pk1Q, pk1G;
    float pk2F, pk2Q, pk2G;
    float drive;         // saturation drive
    float asym;          // asymmetry (even harmonics)
    float makeupDb;
};

inline const ModelSpec& modelSpec(int m) noexcept {
    static const ModelSpec specs[kNumModels] = {
        // name              hp     hpQ2   lp     lpQ2   pk1F   pk1Q pk1G   pk2F   pk2Q pk2G  drive asym  makeup
        { "90s LANDLINE",     320.f, 0.80f, 3300.f, 0.80f, 1850.f, 1.1f, 4.5f,  950.f, 1.0f, 1.5f, 2.2f, 0.22f,  3.0f },
        { "2G CELL / NEXTEL", 300.f, 0.72f, 3400.f, 0.72f, 2400.f, 1.3f, 3.5f, 1200.f, 0.9f, 2.0f, 1.6f, 0.05f,  3.0f },
        { "JAIL COLLECT",     380.f, 0.75f, 3200.f, 0.75f, 1400.f, 3.2f, 9.0f, 2600.f, 3.6f, 7.5f, 2.8f, 0.10f, -1.0f },
        { "SPEAKERPHONE",     880.f, 0.90f, 2750.f, 0.90f, 1250.f, 2.2f, 6.0f, 2300.f, 2.0f, 4.0f, 2.4f, 0.08f,  6.0f },
        { "WALKIE / SCANNER", 450.f, 0.72f, 4200.f, 0.72f, 3100.f, 1.2f, 3.0f, 1800.f, 1.0f, 1.0f, 3.2f, 0.04f,  2.0f },
        { "VOICEMAIL TAPE",   300.f, 0.70f, 3000.f, 0.62f, 1100.f, 0.9f, 2.5f, 2200.f, 1.0f,-2.0f, 1.8f, 0.18f,  3.5f },
    };
    return specs[std::clamp(m, 0, kNumModels - 1)];
}

// ============================================================================
class WiretapDSP {
public:
    Telemetry telemetry;

    void prepare(double sampleRate, int /*maxBlock*/) {
        sr = static_cast<float>(sampleRate > 1000.0 ? sampleRate : 48000.0);
        const int maxD = static_cast<int>(sr * 0.25f) + 8;
        for (auto& d : boothDelay) d.prepare(maxD);
        for (auto& d : boothAp) d.prepare(maxD);
        wowDelay.prepare(static_cast<int>(sr * 0.02f) + 8);
        slapDelay.prepare(static_cast<int>(sr * 0.2f) + 8);
        for (int k = 0; k < kSpecBins; ++k)
            specCoeff[static_cast<size_t>(k)] = std::exp(std::complex<float>(0.0f, -kTwoPi * specFreq(k) / sr));
        configureModel(0, true);
        reset();
        // smoothing
        smCoeff = timeCoeff(0.015f, sr);
    }

    static float specFreq(int k) noexcept {
        return 80.0f * std::pow(10000.0f / 80.0f, static_cast<float>(k) / static_cast<float>(kSpecBins - 1));
    }
    static float bandFreq(int b) noexcept {
        return 250.0f * std::pow(5500.0f / 250.0f, static_cast<float>(b) / static_cast<float>(kNumBands - 1));
    }

    void reset() {
        for (auto& f : hp) f.reset();
        for (auto& f : lp) f.reset();
        pk1.reset(); pk2.reset(); preEmph.reset(); deEmph.reset();
        airHp1.reset(); airHp2.reset(); airLp.reset(); airExcHp.reset();
        hissHp.reset(); hissLp.reset(); humLp.reset(); sqLp.reset(); sqHp.reset(); carLp.reset();
        for (auto& d : boothDelay) d.reset();
        for (auto& d : boothAp) d.reset();
        wowDelay.reset(); slapDelay.reset();
        for (int b = 0; b < kNumBands; ++b) {
            modBp[b][0].reset(); modBp[b][1].reset();
            carBp[b][0].reset(); carBp[b][1].reset();
            vocEnv[b] = 0.0f;
        }
        for (auto& s : specState) s = {0.0f, 0.0f};
        envFast = envSlow = 0.0f; gate = 0.0f; holdCounter = 0;
        agcEnv = 0.0f; agcGain = 1.0f; pumpEnv = 0.0f; pumpGain = 1.0f;
        dropPhase = 0; dropGain = 1.0f; dropLen = 0;
        shPhase = 0; shVal = 0.0f;
        wowPhase = flutPhase = humPhase = 0.0f;
        sqEnv = 0.0f; sqArmed = false; sqTimer = 0;
        airExcLp = 0.0f;
        boothLpState = 0.0f;
        smAir = p.air; smVoc = p.vocoder; smCrunch = p.crunch; smStatic = p.staticAmt;
        smBooth = p.booth; smMix = p.mix; smOut = dbToGain(p.outDb);
        fade = 1.0f; fadingOut = false; primed = false;
        rng.s = 0x9e3779b9u; rng2.s = 0x2545f491u;
        inPeak = outPeak = 0.0f; outRmsSq = 0.0f;
    }

    void process(float* const* chans, int numIn, int numOut, int n, const Parameters& prm) {
        if (n <= 0 || numOut <= 0) return;
        p = prm;
        if (!primed) {
            primed = true;
            smAir = p.air; smVoc = p.vocoder; smCrunch = p.crunch; smStatic = p.staticAmt;
            smBooth = p.booth; smMix = p.mix; smOut = dbToGain(p.outDb);
        }
        p.model = std::clamp(p.model, 0, kNumModels - 1);

        float* L = chans[0];
        float* R = (numOut > 1) ? chans[1] : nullptr;
        const bool stereoIn = numIn > 1 && R != nullptr;

        float blkInPk = 0.0f, blkOutPk = 0.0f;
        double blkOutSq = 0.0;

        for (int i = 0; i < n; ++i) {
            const float inL = L[i];
            const float inR = stereoIn ? R[i] : inL;
            const float dry = stereoIn ? 0.5f * (inL + inR) : inL;
            blkInPk = std::max(blkInPk, std::max(std::abs(inL), std::abs(inR)));

            // Model switching with a short crossfade to avoid clicks
            if (!fadingOut && p.model != activeModel) fadingOut = true;
            if (fadingOut) {
                fade -= 1.0f / (0.006f * sr);
                if (fade <= 0.0f) {
                    fade = 0.0f;
                    configureModel(p.model, false);
                    fadingOut = false;
                }
            } else if (fade < 1.0f) {
                fade = std::min(1.0f, fade + 1.0f / (0.006f * sr));
            }

            smAir    += (p.air - smAir) * (1.0f - smCoeff);
            smVoc    += (p.vocoder - smVoc) * (1.0f - smCoeff);
            smCrunch += (p.crunch - smCrunch) * (1.0f - smCoeff);
            smStatic += (p.staticAmt - smStatic) * (1.0f - smCoeff);
            smBooth  += (p.booth - smBooth) * (1.0f - smCoeff);
            smMix    += (p.mix - smMix) * (1.0f - smCoeff);
            smOut    += (dbToGain(p.outDb) - smOut) * (1.0f - smCoeff);

            const float wet = processSample(dry) * fade;

            float outL, outR;
            if (p.bypass) {
                outL = inL; outR = inR;
            } else {
                const float m = smMix;
                // mono->stereo / stereo: phone is a mono line; keep dry stereo image on the dry side
                outL = inL * (1.0f - m) + wet * m;
                outR = inR * (1.0f - m) + wet * m;
                outL = softClip(outL * smOut);
                outR = softClip(outR * smOut);
            }
            if (!std::isfinite(outL)) outL = 0.0f;
            if (!std::isfinite(outR)) outR = 0.0f;
            L[i] = outL;
            if (R != nullptr) R[i] = outR;
            const float pk = std::max(std::abs(outL), std::abs(outR));
            blkOutPk = std::max(blkOutPk, pk);
            blkOutSq += 0.5 * (double(outL) * outL + double(outR) * outR);
        }

        // meters
        const float rel = std::pow(0.80f, static_cast<float>(n) / (sr * 0.02f));
        inPeak = std::max(blkInPk, inPeak * rel);
        outPeak = std::max(blkOutPk, outPeak * rel);
        const float rmsBlk = static_cast<float>(blkOutSq / std::max(1, n));
        outRmsSq += (rmsBlk - outRmsSq) * 0.3f;
        telemetry.inputPeakDb.store(gainToDb(inPeak), std::memory_order_relaxed);
        telemetry.outputPeakDb.store(gainToDb(outPeak), std::memory_order_relaxed);
        telemetry.outputRmsDb.store(gainToDb(std::sqrt(outRmsSq)), std::memory_order_relaxed);
        telemetry.signalStrength.store(clampf((gainToDb(envSlow) + 60.0f) / 54.0f, 0.0f, 1.0f), std::memory_order_relaxed);
        telemetry.voiceGate.store(gate, std::memory_order_relaxed);
        telemetry.squelch.store(clampf(sqEnv, 0.0f, 1.0f), std::memory_order_relaxed);
        telemetry.staticGate.store(staticGateVal, std::memory_order_relaxed);
        telemetry.agcGrDb.store(gainToDb(std::min(agcGain, pumpGain)), std::memory_order_relaxed);
        telemetry.activeModel.store(activeModel, std::memory_order_relaxed);
        float mx = 1.0e-6f;
        for (int b = 0; b < kNumBands; ++b) mx = std::max(mx, vocEnv[b]);
        for (int b = 0; b < kNumBands; ++b)
            telemetry.bands[static_cast<size_t>(b)].store(clampf(std::sqrt(vocEnv[b] / mx) * clampf(envSlow * 6.0f, 0.0f, 1.0f), 0.0f, 1.0f), std::memory_order_relaxed);
        float smx = 1.0e-7f;
        std::array<float, kSpecBins> mags{};
        for (int k = 0; k < kSpecBins; ++k) {
            mags[static_cast<size_t>(k)] = std::abs(specState[static_cast<size_t>(k)]);
            smx = std::max(smx, mags[static_cast<size_t>(k)]);
        }
        for (int k = 0; k < kSpecBins; ++k) {
            const float db = gainToDb(mags[static_cast<size_t>(k)] / smx);
            telemetry.spectrum[static_cast<size_t>(k)].store(clampf((db + 60.0f) / 60.0f, 0.0f, 1.0f) * clampf(outPeak * 8.0f, 0.0f, 1.0f), std::memory_order_relaxed);
        }
    }

    int getActiveModel() const noexcept { return activeModel; }

private:
    static float softClip(float x) noexcept {
        // transparent below -1 dBFS, smooth ceiling at ~ -0.3 dBFS
        const float a = std::abs(x);
        constexpr float th = 0.89f;
        if (a <= th) return x;
        const float y = th + (1.0f - th) * std::tanh((a - th) / (1.0f - th));
        return std::copysign(std::min(y, 0.966f), x);
    }

    void configureModel(int m, bool initial) {
        activeModel = std::clamp(m, 0, kNumModels - 1);
        const auto& s = modelSpec(activeModel);
        for (int k = 0; k < 2; ++k) {
            hp[k].setHighPass(sr, s.hp, k == 0 ? 0.7071f : s.hpQ2);
            lp[k].setLowPass(sr, s.lp, k == 0 ? 0.7071f : s.lpQ2);
        }
        pk1.setPeaking(sr, s.pk1F, s.pk1Q, s.pk1G);
        pk2.setPeaking(sr, s.pk2F, s.pk2Q, s.pk2G);
        preEmph.setHighShelf(sr, 1200.0f, 0.7071f, 7.0f);
        deEmph.setHighShelf(sr, 1200.0f, 0.7071f, -5.0f);
        if (!initial) {
            for (auto& f : hp) f.reset();
            for (auto& f : lp) f.reset();
            pk1.reset(); pk2.reset();
        }
        // vocoder bands
        for (int b = 0; b < kNumBands; ++b) {
            const float f = bandFreq(b);
            for (int k = 0; k < 2; ++k) {
                modBp[b][k].setBandPass(sr, f, 4.2f);
                carBp[b][k].setBandPass(sr, f, 4.2f);
            }
        }
        airHp1.setHighPass(sr, 2200.0f, 0.7071f);
        airHp2.setHighPass(sr, 2200.0f, 0.7071f);
        airLp.setLowPass(sr, 6500.0f, 0.7071f);
        airExcHp.setHighPass(sr, 1800.0f, 0.7071f);
        hissHp.setHighPass(sr, 900.0f, 0.7071f);
        hissLp.setLowPass(sr, 7000.0f, 0.7071f);
        humLp.setLowPass(sr, 200.0f, 0.7071f);
        sqHp.setHighPass(sr, 500.0f, 0.7071f);
        sqLp.setLowPass(sr, 4500.0f, 0.7071f);
        carLp.setLowPass(sr, 5500.0f, 0.7071f);

        vocAtk = timeCoeff(0.003f, sr); vocRel = timeCoeff(0.028f, sr);
        envFastAtk = timeCoeff(0.002f, sr); envFastRel = timeCoeff(0.040f, sr);
        envSlowAtk = timeCoeff(0.010f, sr); envSlowRel = timeCoeff(0.180f, sr);
        gateAtk = timeCoeff(0.004f, sr); gateRel = timeCoeff(0.220f, sr);
        holdSamples = static_cast<int>(0.35f * sr);
    }

    inline float processSample(float x) noexcept {
        const int m = activeModel;
        const auto& spec = modelSpec(m);

        // ---------------- envelope / voice gate (drives static gate, air, squelch)
        const float ax = std::abs(x);
        envFast = ax + (envFast - ax) * (ax > envFast ? envFastAtk : envFastRel);
        envSlow = ax + (envSlow - ax) * (ax > envSlow ? envSlowAtk : envSlowRel);
        const bool voiceNow = envFast > 0.004f && envFast > envSlow * 0.25f;
        if (voiceNow) { holdCounter = holdSamples; gate += (1.0f - gate) * (1.0f - gateAtk); }
        else if (holdCounter > 0) { --holdCounter; gate += (1.0f - gate) * (1.0f - gateAtk); }
        else gate += (0.0f - gate) * (1.0f - gateRel);
        gate = flushDenormal(gate);

        float v = x;

        // ---------------- model pre-processing
        if (m == 4) v = preEmph.process(v);            // walkie FM pre-emphasis

        if (m == 5) {                                   // microcassette wow & flutter
            wowDelay.push(v);
            wowPhase += kTwoPi * 0.55f / sr; if (wowPhase > kTwoPi) wowPhase -= kTwoPi;
            flutPhase += kTwoPi * 6.3f / sr; if (flutPhase > kTwoPi) flutPhase -= kTwoPi;
            const float mod = 1.0f + 0.0022f * std::sin(wowPhase) + 0.0006f * std::sin(flutPhase);
            const float d = (0.006f * sr) * mod;
            v = wowDelay.readFrac(d);
        }

        // ---------------- codec crunch: sample-rate + bit-depth reduction + carbon saturation
        {
            const float c = smCrunch;
            float modelRate = 0.0f;   // 0 = no inherent SR reduction
            float modelBits = 0.0f;
            if (m == 1) { modelRate = 8000.0f; modelBits = 8.0f; }   // GSM/AMR-era narrowband
            if (m == 4) { modelBits = 10.0f; }
            float targetRate = sr;
            if (modelRate > 0.0f) targetRate = modelRate;
            if (c > 0.001f) {
                const float userRate = sr * std::pow(6000.0f / sr, c); // down to 6 kHz
                targetRate = std::min(targetRate, std::max(userRate, 4000.0f) + (1.0f - c) * sr * 0.0f);
                if (c < 0.05f && modelRate <= 0.0f) targetRate = sr;
            }
            const float step = clampf(targetRate / sr, 0.02f, 1.0f);
            shPhase += step;
            if (shPhase >= 1.0f) { shPhase -= 1.0f; shVal = v; }
            if (step < 0.999f) v = shVal;

            float bits = 16.0f;
            if (modelBits > 0.0f) bits = modelBits;
            if (c > 0.001f) bits = std::min(bits, 16.0f - 9.0f * c);
            if (bits < 15.9f) {
                // mu-law-ish companded quantization for codec grit
                const float mu = 32.0f;
                const float sgn = v < 0.0f ? -1.0f : 1.0f;
                float u = std::log1p(mu * std::min(std::abs(v), 4.0f)) / std::log1p(mu);
                const float levels = std::pow(2.0f, bits - 1.0f);
                u = std::round(u * levels) / levels;
                v = sgn * std::expm1(u * std::log1p(mu)) / mu;
            }

            const float drive = spec.drive * (1.0f + 2.5f * c);
            const float asym = spec.asym;
            const float t = std::tanh(drive * (v + asym * v * v * 2.0f)) / std::tanh(drive);
            const float satMix = clampf(0.35f + 0.65f * c + (m == 0 ? 0.2f : 0.0f), 0.0f, 1.0f);
            v = v * (1.0f - satMix) + t * satMix;
        }

        // ---------------- telephone band shaping (steep 4th-order band-pass + model resonances)
        v = hp[0].process(v); v = hp[1].process(v);
        v = lp[0].process(v); v = lp[1].process(v);
        v = pk1.process(v); v = pk2.process(v);
        if (m == 4) v = deEmph.process(v);

        // ---------------- dynamics per model
        if (m == 2) { // JAIL: smashed AGC
            const float a = std::abs(v);
            agcEnv = a + (agcEnv - a) * (a > agcEnv ? timeCoeff(0.002f, sr) : timeCoeff(0.060f, sr));
            const float target = 0.22f;
            float g = agcEnv > 1.0e-4f ? std::pow(target / agcEnv, 0.85f) : 4.0f;
            g = clampf(g, 0.08f, 6.0f);
            agcGain += (g - agcGain) * (1.0f - timeCoeff(0.010f, sr));
            v = std::tanh(v * agcGain * 1.3f) * 0.85f;
        } else if (m == 3) { // SPEAKERPHONE: aggressive auto-leveling pump
            const float a = std::abs(v);
            pumpEnv = a + (pumpEnv - a) * (a > pumpEnv ? timeCoeff(0.001f, sr) : timeCoeff(0.045f, sr));
            float g = pumpEnv > 1.0e-4f ? std::pow(0.18f / pumpEnv, 0.8f) : 5.0f;
            g = clampf(g, 0.1f, 5.0f);
            pumpGain += (g - pumpGain) * (1.0f - timeCoeff(0.006f, sr));
            v = std::tanh(v * pumpGain * 1.2f) * 0.8f;
        } else if (m == 4) { // WALKIE: hard limiter crunch
            v = clampf(v * 2.2f, -0.7f, 0.7f) * 1.25f;
            v = std::tanh(v * 1.4f) * 0.8f;
        } else {
            agcGain = 1.0f; pumpGain = 1.0f;
        }

        // ---------------- 2G packet micro-dropouts (voice gated)
        if (m == 1) {
            if (++dropPhase >= static_cast<int>(0.020f * sr)) { // 20 ms GSM frame
                dropPhase = 0;
                if (gate > 0.3f && rng2.uni() < 0.045f) dropLen = static_cast<int>((0.012f + 0.02f * rng2.uni()) * sr);
            }
            const float tgt = dropLen > 0 ? 0.06f : 1.0f;
            if (dropLen > 0) --dropLen;
            dropGain += (tgt - dropGain) * (1.0f - timeCoeff(0.0015f, sr));
            v *= dropGain;
        }

        v *= dbToGain(spec.makeupDb);

        const float phoneVoice = v;

        // ---------------- 16-band channel vocoder
        float voc = 0.0f;
        {
            // carrier: airy telephone noise + metallic telecom buzz (harmonics)
            const float nz = rng.bipolar();
            carrierPhase += 118.0f / sr; if (carrierPhase >= 1.0f) carrierPhase -= 1.0f;
            const float ph = carrierPhase;
            float buzz = 0.0f;
            for (int h = 1; h <= 9; ++h) buzz += std::sin(kTwoPi * ph * static_cast<float>(h)) / static_cast<float>(h);
            const float carrier = carLp.process(nz * 0.55f + buzz * 0.16f);
            for (int b = 0; b < kNumBands; ++b) {
                float md = modBp[b][0].process(x);
                md = modBp[b][1].process(md);
                const float a = std::abs(md);
                float& e = vocEnv[b];
                e = a + (e - a) * (a > e ? vocAtk : vocRel);
                e = flushDenormal(e);
                float cb = carBp[b][0].process(carrier);
                cb = carBp[b][1].process(cb);
                voc += cb * e;
            }
            voc *= 7.5f;
        }
        const float vocAmt = smVoc;
        float y = phoneVoice * (1.0f - 0.85f * vocAmt) + voc * vocAmt * 1.15f;

        // ---------------- AIR / BREATH: envelope-tracked 2.2–6.5 kHz airy shimmer + formant sheen
        {
            float airBand = airHp1.process(x);
            airBand = airHp2.process(airBand);
            airBand = airLp.process(airBand);
            // breathy noise shaped by the same air band envelope
            float exc = airExcHp.process(rng.bipolar());
            airExcLp += (std::abs(airBand) - airExcLp) * (1.0f - timeCoeff(0.012f, sr));
            const float breath = exc * airExcLp * 1.6f;
            // harmonic sheen: rectified air band adds airy upper harmonics
            const float sheen = airLp.process(std::abs(airBand) - airSheenDc(std::abs(airBand)));
            const float airSig = airBand * 1.35f + breath * 0.9f + sheen * 0.8f;
            const float envTrack = clampf(gate * 1.1f, 0.0f, 1.0f);
            y += airSig * smAir * 6.5f * envTrack;
        }

        // ---------------- BOOTH / SPACE: compact metallic early reflections
        {
            float refl = 0.0f;
            static constexpr float tapsMs[4] = { 7.3f, 11.9f, 17.1f, 23.7f };
            static constexpr float tapsG[4]  = { 0.62f, -0.48f, 0.37f, -0.28f };
            const float modelBoost = (m == 2) ? 1.6f : (m == 3 ? 1.3f : 1.0f);
            for (int t = 0; t < 4; ++t) {
                boothDelay[t].push(y);
                refl += tapsG[t] * boothDelay[t].readInt(static_cast<int>(tapsMs[t] * 0.001f * sr));
            }
            // metallic comb colour
            float ap = refl;
            boothLpState += (ap - boothLpState) * 0.45f;
            refl = boothLpState;
            if (m == 3) { // speakerphone box slapback
                slapDelay.push(y);
                refl += 0.55f * slapDelay.readInt(static_cast<int>(0.046f * sr));
            }
            y += refl * smBooth * 0.9f * modelBoost;
        }

        // ---------------- STATIC: hiss + crackle + hum, gated by voice activity
        {
            staticGateVal += ((gate > 0.02f ? 1.0f : 0.0f) - staticGateVal) * 0.002f;
            float hiss = hissLp.process(hissHp.process(rng.bipolar()));
            float crackle = 0.0f;
            if (rng2.uni() < 0.0009f) crackle = rng2.bipolar() * 0.9f;
            crackleState = crackleState * 0.82f + crackle;
            humPhase += kTwoPi * 60.0f / sr; if (humPhase > kTwoPi) humPhase -= kTwoPi;
            float hum = std::sin(humPhase) + 0.35f * std::sin(2.0f * humPhase);
            const float humAmt = (m == 0) ? 0.35f : (m == 5 ? 0.12f : 0.08f);
            float st = hiss * 0.10f + crackleState * 0.25f + hum * 0.02f * humAmt * 4.0f;
            float amt = smStatic;
            if (m == 5) amt = std::min(1.0f, amt + 0.18f); // tape hiss inherent to voicemail
            y += st * amt * gate;
        }

        // ---------------- WALKIE squelch tail when voice pauses
        if (m == 4) {
            // fast detector: fires ~25 ms after the voice drops, independent of the long static hold
            const bool active = envFast > 0.006f;
            if (active) { sqArmed = true; sqTimer = 0; sqFired = false; }
            else if (sqArmed) {
                ++sqTimer;
                if (!sqFired && sqTimer >= static_cast<int>(0.025f * sr)) { sqEnv = 1.0f; sqFired = true; }
                if (sqTimer > static_cast<int>(0.6f * sr)) sqArmed = false;
            }
            sqEnv *= timeCoeff(0.085f, sr);
            sqEnv = flushDenormal(sqEnv);
            if (sqEnv > 1.0e-4f) {
                float sq = sqLp.process(sqHp.process(rng.bipolar()));
                y += sq * sqEnv * 0.55f;
            }
        } else {
            sqEnv = 0.0f; sqArmed = false; sqFired = false;
        }

        // ---------------- output spectrum analyser (sliding DFT resonators)
        for (int k = 0; k < kSpecBins; ++k) {
            auto& s = specState[static_cast<size_t>(k)];
            const float r = 0.9965f;
            const auto c = specCoeff[static_cast<size_t>(k)];
            const std::complex<float> ns = std::complex<float>(y, 0.0f) * (1.0f - r) + r * c * s;
            s = ns;
        }
        return y;
    }

    inline float airSheenDc(float a) noexcept {
        airDc += (a - airDc) * (1.0f - timeCoeff(0.030f, sr));
        return airDc;
    }

    float sr = 48000.0f;
    Parameters p;
    int activeModel = 0;
    float fade = 1.0f; bool fadingOut = false; bool primed = false;
    float smCoeff = 0.999f;
    float smAir = 0, smVoc = 0, smCrunch = 0, smStatic = 0, smBooth = 0, smMix = 1, smOut = 1;

    Biquad hp[2], lp[2], pk1, pk2, preEmph, deEmph;
    Biquad airHp1, airHp2, airLp, airExcHp, hissHp, hissLp, humLp, sqHp, sqLp, carLp;
    Biquad modBp[kNumBands][2], carBp[kNumBands][2];
    float vocEnv[kNumBands] = {};
    float vocAtk = 0.9f, vocRel = 0.99f;
    float carrierPhase = 0.0f;

    DelayLine boothDelay[4], boothAp[4], wowDelay, slapDelay;
    float boothLpState = 0.0f;

    float envFast = 0, envSlow = 0, gate = 0;
    float envFastAtk = 0.9f, envFastRel = 0.99f, envSlowAtk = 0.9f, envSlowRel = 0.999f;
    float gateAtk = 0.9f, gateRel = 0.999f;
    int holdCounter = 0, holdSamples = 16000;
    float staticGateVal = 0.0f;
    float crackleState = 0.0f;
    float humPhase = 0.0f;

    float agcEnv = 0, agcGain = 1, pumpEnv = 0, pumpGain = 1;
    int dropPhase = 0, dropLen = 0; float dropGain = 1.0f;
    float shPhase = 0.0f, shVal = 0.0f;
    float wowPhase = 0, flutPhase = 0;
    float sqEnv = 0; bool sqArmed = false; bool sqFired = false; int sqTimer = 0;
    float airExcLp = 0, airDc = 0;

    std::array<std::complex<float>, kSpecBins> specState{};
    std::array<std::complex<float>, kSpecBins> specCoeff{};

    Rng rng, rng2;
    float inPeak = 0, outPeak = 0, outRmsSq = 0;
};

} // namespace nsb
