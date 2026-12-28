// N.S.B Wiretap DSP verification suite
#include "../Source/NSBWiretapDSP.h"
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>
#include <complex>

static int gFail = 0, gPass = 0;
#define CHECK(cond, msg) do { if (cond) { ++gPass; std::cout << "  PASS: " << msg << "\n"; } else { ++gFail; std::cout << "  FAIL: " << msg << "\n"; } } while (0)

constexpr double SR = 48000.0;
constexpr int BLOCK = 256;

// Synthetic "voice": glottal-ish harmonic buzz with syllable amplitude modulation + breath noise
static std::vector<float> makeVoice(double seconds, float f0 = 140.0f, bool syllables = true) {
    size_t n = size_t(seconds * SR);
    std::vector<float> v(n);
    nsb::Rng r; r.s = 777;
    for (size_t i = 0; i < n; ++i) {
        double t = double(i) / SR;
        float s = 0.0f;
        for (int h = 1; h <= 40; ++h) {
            float f = f0 * h;
            if (f > 9000) break;
            // crude formants around 700, 1200, 2600
            float g = 1.0f / h;
            g *= 1.0f + 1.5f * std::exp(-std::pow((f - 700.f) / 150.f, 2.f)) + 1.2f * std::exp(-std::pow((f - 1200.f) / 200.f, 2.f)) + 0.8f * std::exp(-std::pow((f - 2600.f) / 300.f, 2.f));
            s += g * std::sin(float(nsb::kTwoPi * f * t));
        }
        float syll = syllables ? std::pow(0.5f + 0.5f * std::sin(float(nsb::kTwoPi * 3.5 * t)), 1.5f) : 1.0f;
        v[i] = 0.16f * s * syll + 0.01f * r.bipolar() * syll;
    }
    return v;
}

static std::vector<float> run(nsb::WiretapDSP& dsp, const std::vector<float>& in, const nsb::Parameters& p, int channels = 1) {
    std::vector<float> L = in, R = in;
    for (size_t pos = 0; pos < in.size(); pos += BLOCK) {
        int n = int(std::min<size_t>(BLOCK, in.size() - pos));
        float* ptrs[2] = { L.data() + pos, channels > 1 ? R.data() + pos : nullptr };
        dsp.process(ptrs, channels, channels, n, p);
    }
    return L;
}

static bool hasBad(const std::vector<float>& v, bool* denorm = nullptr) {
    bool bad = false;
    for (float x : v) {
        if (!std::isfinite(x)) bad = true;
        if (denorm && x != 0.0f && std::abs(x) < 1.17549435e-38f) *denorm = true;
    }
    return bad;
}

static double rmsDb(const std::vector<float>& v, size_t a, size_t b) {
    double s = 0; b = std::min(b, v.size());
    for (size_t i = a; i < b; ++i) s += double(v[i]) * v[i];
    return 10.0 * std::log10(s / std::max<size_t>(1, b - a) + 1e-20);
}

// Goertzel-ish band energy via DFT bins
static double bandEnergyDb(const std::vector<float>& v, size_t a, size_t b, double fLo, double fHi) {
    b = std::min(b, v.size());
    double total = 0;
    int bins = 0;
    for (double f = fLo; f <= fHi; f += 25.0) {
        double re = 0, im = 0;
        for (size_t i = a; i < b; ++i) {
            double w = 0.5 - 0.5 * std::cos(nsb::kTwoPi * double(i - a) / double(b - a));
            re += v[i] * w * std::cos(nsb::kTwoPi * f * double(i) / SR);
            im -= v[i] * w * std::sin(nsb::kTwoPi * f * double(i) / SR);
        }
        total += re * re + im * im; ++bins;
    }
    return 10.0 * std::log10(total / std::max(1, bins) / double(b - a) / double(b - a) + 1e-24);
}

static nsb::Parameters baseParams(int model) {
    nsb::Parameters p;
    p.model = model; p.air = 0; p.vocoder = 0; p.crunch = 0; p.staticAmt = 0; p.booth = 0; p.mix = 1; p.outDb = 0;
    return p;
}

int main() {
    auto voice = makeVoice(3.0);
    size_t A = size_t(1.0 * SR), B = size_t(3.0 * SR);

    std::cout << "[TEST 1] Six phone models produce distinct spectral signatures\n";
    std::vector<std::vector<double>> sig(6);
    const double edges[] = {80, 200, 320, 500, 800, 1100, 1400, 1800, 2200, 2600, 3000, 3400, 4200, 5500, 7000, 9000};
    for (int m = 0; m < 6; ++m) {
        nsb::WiretapDSP dsp; dsp.prepare(SR, BLOCK);
        auto p = baseParams(m);
        auto out = run(dsp, voice, p);
        CHECK(!hasBad(out), std::string("model ") + nsb::modelSpec(m).name + " finite output");
        double sum = 0;
        for (int k = 0; k < 15; ++k) { double e = bandEnergyDb(out, A, B, edges[k], edges[k+1]); sig[m].push_back(e); sum += e; }
        double mean = sum / 15.0;
        for (auto& e : sig[m]) e -= mean;
        printf("   %-18s out RMS %.1f dBFS\n", nsb::modelSpec(m).name, rmsDb(out, A, B));
    }
    double minDist = 1e9; int mi = 0, mj = 0;
    for (int i = 0; i < 6; ++i) for (int j = i + 1; j < 6; ++j) {
        double d = 0; for (int k = 0; k < 15; ++k) d += std::pow(sig[i][k] - sig[j][k], 2.0);
        d = std::sqrt(d / 15.0);
        printf("   distance %-18s vs %-18s = %.2f dB\n", nsb::modelSpec(i).name, nsb::modelSpec(j).name, d);
        if (d < minDist) { minDist = d; mi = i; mj = j; }
    }
    CHECK(minDist > 1.5, "every model pair differs by > 1.5 dB RMS spectral distance (min " + std::to_string(minDist) + " dB)");

    std::cout << "[TEST 2] Telephone band-limiting: sine gains at 100 Hz and 8 kHz vs 1 kHz (landline)\n";
    {
        auto sineGainDb = [&](float f) {
            nsb::WiretapDSP dsp; dsp.prepare(SR, BLOCK);
            std::vector<float> x(size_t(2.0 * SR));
            for (size_t i = 0; i < x.size(); ++i) x[i] = 0.1f * std::sin(float(nsb::kTwoPi * f * double(i) / SR));
            auto o = run(dsp, x, baseParams(0));
            double si = 0, so = 0;
            for (size_t i = SR; i < x.size(); ++i) { si += double(x[i]) * x[i]; so += double(o[i]) * o[i]; }
            return 10.0 * std::log10(so / si + 1e-24);
        };
        double g100 = sineGainDb(100.f), g1k = sineGainDb(1000.f), g8k = sineGainDb(8000.f);
        printf("   100 Hz %.1f dB, 1 kHz %.1f dB, 8 kHz %.1f dB\n", g100, g1k, g8k);
        CHECK(g1k - g100 > 20.0, "landline attenuates 100 Hz rumble by > 20 dB relative to 1 kHz");
        CHECK(g1k - g8k > 20.0, "landline attenuates 8 kHz by > 20 dB relative to 1 kHz (air off)");
    }

    std::cout << "[TEST 3] AIR / BREATH boosts the 2.2-6.5 kHz air band\n";
    {
        nsb::WiretapDSP d0; d0.prepare(SR, BLOCK);
        nsb::WiretapDSP d1; d1.prepare(SR, BLOCK);
        auto p0 = baseParams(0); auto p1 = baseParams(0); p1.air = 1.0f;
        auto o0 = run(d0, voice, p0); auto o1 = run(d1, voice, p1);
        double a0 = bandEnergyDb(o0, A, B, 2200, 6500), a1 = bandEnergyDb(o1, A, B, 2200, 6500);
        double m0 = bandEnergyDb(o0, A, B, 500, 1500), m1 = bandEnergyDb(o1, A, B, 500, 1500);
        printf("   air band: off %.1f dB, on %.1f dB (delta %.1f dB); mids delta %.1f dB\n", a0, a1, a1 - a0, m1 - m0);
        CHECK(a1 - a0 > 8.0, "Air at 100% lifts 2.2-6.5 kHz by > 8 dB");
        CHECK(std::abs(m1 - m0) < 1.5, "Air leaves the telephone mid band essentially unchanged");
        CHECK(!hasBad(o1), "air output finite");
    }

    std::cout << "[TEST 4] 16-band vocoder envelope tracking\n";
    {
        // Loud vs quiet voice: vocoder output should follow modulator level
        auto loud = makeVoice(2.0), quiet = loud;
        for (auto& s : quiet) s *= 0.1f;
        nsb::Parameters p = baseParams(0); p.vocoder = 1.0f;
        nsb::WiretapDSP d1; d1.prepare(SR, BLOCK);
        nsb::WiretapDSP d2; d2.prepare(SR, BLOCK);
        auto o1 = run(d1, loud, p); auto o2 = run(d2, quiet, p);
        double r1 = rmsDb(o1, SR, 2 * SR), r2 = rmsDb(o2, SR, 2 * SR);
        printf("   vocoder out: loud %.1f dB, quiet(-20 dB) %.1f dB, difference %.1f dB\n", r1, r2, r1 - r2);
        CHECK(r1 - r2 > 12.0, "vocoder output tracks modulator level (within ~8 dB of 20 dB input change)");
        // Silence in -> vocoder silent
        std::vector<float> sil(size_t(2.0 * SR), 0.0f);
        nsb::WiretapDSP d3; d3.prepare(SR, BLOCK);
        auto o3 = run(d3, sil, p);
        double r3 = rmsDb(o3, SR, 2 * SR);
        printf("   vocoder out on silence: %.1f dB\n", r3);
        CHECK(r3 < -90.0, "vocoder produces no carrier leakage on silent input");
        // Band envelopes respond in the band of the excitation
        std::vector<float> tone(size_t(1.5 * SR));
        for (size_t i = 0; i < tone.size(); ++i) tone[i] = 0.3f * std::sin(float(nsb::kTwoPi * nsb::WiretapDSP::bandFreq(8) * double(i) / SR));
        nsb::WiretapDSP d4; d4.prepare(SR, BLOCK);
        run(d4, tone, p);
        int best = 0; float bv = -1;
        for (int b = 0; b < nsb::kNumBands; ++b) { float e = d4.telemetry.bands[b].load(); if (e > bv) { bv = e; best = b; } }
        printf("   tone at band 8 (%.0f Hz): strongest vocoder band = %d\n", nsb::WiretapDSP::bandFreq(8), best);
        CHECK(std::abs(best - 8) <= 1, "vocoder band envelopes peak at the excited band");
        // Vocoder audibly changes the timbre
        nsb::WiretapDSP d5; d5.prepare(SR, BLOCK);
        auto plain = run(d5, loud, baseParams(0));
        double diff = 0, ref = 0;
        for (size_t i = SR; i < o1.size(); ++i) { diff += std::pow(o1[i] - plain[i], 2.0); ref += plain[i] * plain[i]; }
        printf("   vocoder vs plain difference energy ratio %.2f\n", diff / ref);
        CHECK(diff / ref > 0.2, "vocoder blend substantially changes the signal");
    }

    std::cout << "[TEST 5] STATIC gate silences on zero input\n";
    {
        std::vector<float> sil(size_t(3.0 * SR), 0.0f);
        for (int m = 0; m < 6; ++m) {
            nsb::WiretapDSP d; d.prepare(SR, BLOCK);
            auto p = baseParams(m); p.staticAmt = 1.0f; p.air = 1.0f; p.vocoder = 0.5f; p.booth = 1.0f;
            auto o = run(d, sil, p);
            double r = rmsDb(o, SR, 3 * SR);
            float pk = 0; for (float x : o) pk = std::max(pk, std::abs(x));
            printf("   %-18s silence out RMS %.1f dB, peak %.2e\n", nsb::modelSpec(m).name, r, pk);
            CHECK(pk < 1.0e-5f, std::string("idle silence stays silent on ") + nsb::modelSpec(m).name);
        }
        // Static audible while voice present
        nsb::WiretapDSP d; d.prepare(SR, BLOCK);
        auto p = baseParams(0); p.staticAmt = 1.0f;
        auto withStatic = run(d, voice, p);
        nsb::WiretapDSP d2; d2.prepare(SR, BLOCK);
        auto noStatic = run(d2, voice, baseParams(0));
        double diff = 0; for (size_t i = A; i < B; ++i) diff += std::pow(withStatic[i] - noStatic[i], 2.0);
        CHECK(diff > 1e-6, "static is present while voice is active");
        // After voice stops, static decays to silence
        std::vector<float> burst = makeVoice(1.0);
        burst.resize(size_t(4.0 * SR), 0.0f);
        nsb::WiretapDSP d3; d3.prepare(SR, BLOCK);
        auto p3 = baseParams(0); p3.staticAmt = 1.0f;
        auto o3 = run(d3, burst, p3);
        double tail = rmsDb(o3, size_t(3.5 * SR), size_t(4.0 * SR));
        printf("   static tail 2.5 s after voice stops: %.1f dB\n", tail);
        CHECK(tail < -80.0, "static gate closes after the voice stops");
    }

    std::cout << "[TEST 6] Walkie squelch tail after voice pause\n";
    {
        std::vector<float> burst = makeVoice(1.0);
        burst.resize(size_t(2.0 * SR), 0.0f);
        nsb::WiretapDSP d; d.prepare(SR, BLOCK);
        auto o = run(d, burst, baseParams(4));
        nsb::WiretapDSP d2; d2.prepare(SR, BLOCK);
        auto o2 = run(d2, burst, baseParams(0));
        double tailW = rmsDb(o, size_t(1.12 * SR), size_t(1.30 * SR));
        double tailL = rmsDb(o2, size_t(1.12 * SR), size_t(1.30 * SR));
        printf("   tail 120-300 ms after voice: walkie %.1f dB, landline %.1f dB\n", tailW, tailL);
        CHECK(tailW > -60.0 && tailW > tailL + 15.0, "walkie emits a squelch noise tail when the voice pauses");
    }

    std::cout << "[TEST 7] Numerical robustness: NaN/Inf/denormals, extreme settings, rates, block sizes\n";
    {
        const double rates[] = { 22050, 44100, 48000, 96000, 192000 };
        const int blocks[] = { 1, 16, 64, 333, 1024, 4096 };
        bool denorm = false; bool bad = false; float maxPk = 0;
        for (double sr : rates) for (int blk : blocks) for (int m = 0; m < 6; ++m) {
            nsb::WiretapDSP d; d.prepare(sr, blk);
            nsb::Parameters p; p.model = m; p.air = 1; p.vocoder = 1; p.crunch = 1; p.staticAmt = 1; p.booth = 1; p.mix = 1; p.outDb = 12;
            std::vector<float> L(size_t(sr * 0.5)), R(size_t(sr * 0.5));
            for (size_t i = 0; i < L.size(); ++i) {
                double t = double(i) / sr;
                float env = (i < L.size() / 2) ? 0.9f : 1.0e-25f; // loud then denormal-level input
                L[i] = env * std::sin(float(nsb::kTwoPi * 220.0 * t));
                R[i] = env * std::sin(float(nsb::kTwoPi * 330.0 * t));
            }
            for (size_t pos = 0; pos < L.size(); pos += size_t(blk)) {
                int n = int(std::min<size_t>(size_t(blk), L.size() - pos));
                float* ptrs[2] = { L.data() + pos, R.data() + pos };
                d.process(ptrs, 2, 2, n, p);
            }
            bad |= hasBad(L, &denorm) || hasBad(R, &denorm);
            for (float x : L) maxPk = std::max(maxPk, std::abs(x));
        }
        printf("   max peak across extremes: %.3f\n", maxPk);
        CHECK(!bad, "no NaN/Inf at extreme settings across 5 sample rates and 6 block sizes");
        CHECK(!denorm, "no denormal outputs");
        CHECK(maxPk <= 0.97f, "output soft-clip ceiling holds at +12 dB output");
    }

    std::cout << "[TEST 8] Model switching mid-stream, bypass, mix\n";
    {
        nsb::WiretapDSP d; d.prepare(SR, BLOCK);
        std::vector<float> L = voice;
        float maxJump = 0;
        for (size_t pos = 0; pos < L.size(); pos += BLOCK) {
            int n = int(std::min<size_t>(BLOCK, L.size() - pos));
            auto p = baseParams(int((pos / BLOCK) % 6));
            p.air = 0.7f; p.staticAmt = 0.2f;
            float* ptrs[1] = { L.data() + pos };
            d.process(ptrs, 1, 1, n, p);
        }
        for (size_t i = 1; i < L.size(); ++i) maxJump = std::max(maxJump, std::abs(L[i] - L[i-1]));
        printf("   max sample-to-sample jump while cycling models: %.3f\n", maxJump);
        CHECK(!hasBad(L), "model cycling output finite");
        CHECK(maxJump < 0.6f, "no hard clicks when switching phone models");

        nsb::WiretapDSP d2; d2.prepare(SR, BLOCK);
        auto p = baseParams(2); p.bypass = true;
        auto o = run(d2, voice, p);
        float md = 0; for (size_t i = 0; i < o.size(); ++i) md = std::max(md, std::abs(o[i] - voice[i]));
        CHECK(md == 0.0f, "bypass passes input unchanged");

        nsb::WiretapDSP d3; d3.prepare(SR, BLOCK);
        auto p3 = baseParams(2); p3.mix = 0.0f;
        auto o3 = run(d3, voice, p3);
        md = 0; for (size_t i = 0; i < o3.size(); ++i) md = std::max(md, std::abs(o3[i] - voice[i]));
        CHECK(md < 1.0e-6f, "mix 0% returns dry signal");
    }

    std::cout << "\n==== RESULT: " << gPass << " passed, " << gFail << " failed ====\n";
    return gFail == 0 ? 0 : 1;
}
