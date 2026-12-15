#pragma once
#include <array>
#include <atomic>
#include <cmath>
#include <algorithm>

namespace HithandEtalon {

enum ParamIds {
    kTargetMode = 0,
    kResetTrig,
    kCaptureTrig,
    kNumParams
};

enum RingIndex {
    kRingSub = 0,
    kRingBtPunch,
    kRingWarmth,
    kRingPresence,
    kRingAir,
    kRingMonoSafe,
    kRingLowMono,
    kRingDynamicPunch,
    kRingHypnosis,
    kRingLoudness,
    kNumRings
};

struct RingState {
    float fill = 0.0f;
    int dir = 0;      // 0 = деал, -1 = едобор, +1 = еребор
    int severity = 0; // 0 = IceBlue, 1 = Green, 2 = Yellow, 3 = Red
};

inline double defaultNorm(int id) {
    if (id == kTargetMode) return 0.5;
    return 0.0;
}

struct Biquad {
    double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;
    double z1 = 0.0, z2 = 0.0;
    void reset() { z1 = z2 = 0.0; }
    inline double process(double x) {
        double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
    void setBandPass(double fs, double f0, double Q) {
        double w0 = 2.0 * 3.14159265358979323846 * f0 / fs;
        double alpha = std::sin(w0) / (2.0 * Q);
        double cosw = std::cos(w0);
        double a0 = 1.0 + alpha;
        b0 = alpha / a0; b1 = 0.0; b2 = -alpha / a0;
        a1 = (-2.0 * cosw) / a0; a2 = (1.0 - alpha) / a0;
    }
    void setLowPass(double fs, double f0, double Q = 0.70710678) {
        double w0 = 2.0 * 3.14159265358979323846 * f0 / fs;
        double alpha = std::sin(w0) / (2.0 * Q);
        double cosw = std::cos(w0);
        double a0 = 1.0 + alpha;
        b0 = ((1.0 - cosw) * 0.5) / a0; b1 = (1.0 - cosw) / a0; b2 = b0;
        a1 = (-2.0 * cosw) / a0; a2 = (1.0 - alpha) / a0;
    }
    void setHighPass(double fs, double f0, double Q = 0.70710678) {
        double w0 = 2.0 * 3.14159265358979323846 * f0 / fs;
        double alpha = std::sin(w0) / (2.0 * Q);
        double cosw = std::cos(w0);
        double a0 = 1.0 + alpha;
        b0 = ((1.0 + cosw) * 0.5) / a0; b1 = -(1.0 + cosw) / a0; b2 = b0;
        a1 = (-2.0 * cosw) / a0; a2 = (1.0 - alpha) / a0;
    }
    void setHighShelf(double fs, double f0, double gainDb, double S = 1.0) {
        double A = std::pow(10.0, gainDb / 40.0);
        double w0 = 2.0 * 3.14159265358979323846 * f0 / fs;
        double cosw = std::cos(w0);
        double sinw = std::sin(w0);
        double alpha = (sinw / 2.0) * std::sqrt((A + 1.0 / A) * (1.0 / S - 1.0) + 2.0);
        double twoSqrtAAlpha = 2.0 * std::sqrt(A) * alpha;
        double a0 = (A + 1.0) - (A - 1.0) * cosw + twoSqrtAAlpha;
        b0 = (A * ((A + 1.0) + (A - 1.0) * cosw + twoSqrtAAlpha)) / a0;
        b1 = (-2.0 * A * ((A - 1.0) + (A + 1.0) * cosw)) / a0;
        b2 = (A * ((A + 1.0) + (A - 1.0) * cosw - twoSqrtAAlpha)) / a0;
        a1 = (2.0 * ((A - 1.0) - (A + 1.0) * cosw)) / a0;
        a2 = ((A + 1.0) - (A - 1.0) * cosw - twoSqrtAAlpha) / a0;
    }
};
class Engine {
public:
    static constexpr int kNumParams = HithandEtalon::kNumParams;

    Engine() { prepare(44100.0); }

    void prepare(double sampleRate) {
        fs = (sampleRate > 8000.0) ? sampleRate : 44100.0;
        const double freqs[5] = { 42.0, 110.0, 320.0, 3100.0, 9500.0 };
        const double qs[5]    = { 1.1,  1.0,   1.1,   1.2,    0.95 };
        for (int b = 0; b < 5; ++b) {
            bandL[b].setBandPass(fs, freqs[b], qs[b]);
            bandR[b].setBandPass(fs, freqs[b], qs[b]);
        }
        lowLpM.setLowPass(fs, 130.0);
        lowLpS.setLowPass(fs, 130.0);

        kShelfL.setHighShelf(fs, 1681.97, 4.0, 0.7071);
        kShelfR.setHighShelf(fs, 1681.97, 4.0, 0.7071);
        kHpL.setHighPass(fs, 38.13, 0.5);
        kHpR.setHighPass(fs, 38.13, 0.5);

        grooveBeatBp.setBandPass(fs, 2.1, 0.8);
        groovePadBp.setBandPass(fs, 0.4, 0.8);

        alphaFast = 1.0 - std::exp(-1.0 / (0.025 * fs));
        alphaInt  = 1.0 - std::exp(-1.0 / (2.500 * fs));
        alphaPeak = 1.0 - std::exp(-1.0 / (0.005 * fs));
        alphaRel  = 1.0 - std::exp(-1.0 / (0.450 * fs));
        loadFactoryTarget();
        resetStats();
    }

    void loadFactoryTarget() {
        const double defBand[5] = { -6.8, -5.8, -8.2, -12.0, -14.8 };
        for (int b = 0; b < 5; ++b) refBandDb[b] = defBand[b];
        refCrestDb = 9.0;
        refModDepth = 0.20;
        hasCustomRef.store(false, std::memory_order_relaxed);
    }

    void resetStats() {
        for (int b = 0; b < 5; ++b) {
            bandL[b].reset(); bandR[b].reset(); bandEnergy[b] = 1e-12;
        }
        lowLpM.reset(); lowLpS.reset();
        kShelfL.reset(); kShelfR.reset();
        kHpL.reset(); kHpR.reset();
        grooveBeatBp.reset(); groovePadBp.reset();

        totalEnergy = 1e-12;
        corrNum = 0.0; corrDenL = 1e-12; corrDenR = 1e-12;
        lowMidEnergy = 1e-12; lowSideEnergy = 1e-12;
        fastEnv = 0.0; slowRmsSq = 1e-12; peakHold = 1e-6;
        grooveEnergy = 1e-12; kMeanSq = 1e-12;
        hasSignal.store(false, std::memory_order_relaxed);
    }

    void captureCurrentAsReference() {
        if (!hasSignal.load(std::memory_order_relaxed)) return;
        double refTot = std::max(totalEnergy, 1e-12);
        for (int b = 0; b < 5; ++b) {
            refBandDb[b] = 10.0 * std::log10(std::max(bandEnergy[b], 1e-12) / refTot);
        }
        refCrestDb = std::clamp(20.0 * std::log10(std::max(peakHold, 1e-6) / std::sqrt(std::max(slowRmsSq, 1e-12))), 5.0, 16.0);
        refModDepth = std::clamp(std::sqrt(grooveEnergy) / std::max(fastEnv, 1e-6), 0.06, 0.45);
        hasCustomRef.store(true, std::memory_order_relaxed);
    }

    void setParamNormalized(int id, double val) {
        val = std::clamp(val, 0.0, 1.0);
        if (id == kTargetMode) targetMode.store(val, std::memory_order_relaxed);
        else if (id == kResetTrig) {
            if (val > 0.5) { loadFactoryTarget(); resetStats(); }
            resetTrig.store(val, std::memory_order_relaxed);
        } else if (id == kCaptureTrig) {
            if (val > 0.5) captureCurrentAsReference();
            captureTrig.store(val, std::memory_order_relaxed);
        }
    }

    double getParamNormalized(int id) const {
        if (id == kTargetMode) return targetMode.load(std::memory_order_relaxed);
        if (id == kResetTrig) return resetTrig.load(std::memory_order_relaxed);
        if (id == kCaptureTrig) return captureTrig.load(std::memory_order_relaxed);
        return 0.0;
    }

    void processStereo(float* left, float* right, int numSamples) {
        if (!left || numSamples <= 0) return;
        for (int i = 0; i < numSamples; ++i) {
            double l = static_cast<double>(left[i]);
            double r = right ? static_cast<double>(right[i]) : l;
            double mono = 0.5 * (l + r);
            double side = 0.5 * (l - r);
            double sqSum = 0.5 * (l * l + r * r);
            totalEnergy += alphaInt * (sqSum - totalEnergy);

            for (int b = 0; b < 5; ++b) {
                double bl = bandL[b].process(l);
                double br = bandR[b].process(r);
                bandEnergy[b] += alphaInt * (0.5 * (bl * bl + br * br) - bandEnergy[b]);
            }

            corrNum  += alphaInt * ((l * r) - corrNum);
            corrDenL += alphaInt * ((l * l) - corrDenL);
            corrDenR += alphaInt * ((r * r) - corrDenR);

            double lm = lowLpM.process(mono);
            double ls = lowLpS.process(side);
            lowMidEnergy  += alphaInt * ((lm * lm) - lowMidEnergy);
            lowSideEnergy += alphaInt * ((ls * ls) - lowSideEnergy);

            double absMax = std::max(std::abs(l), std::abs(r));
            if (absMax > peakHold) peakHold += alphaPeak * (absMax - peakHold);
            else peakHold += alphaRel * (absMax - peakHold);
            slowRmsSq += alphaInt * (sqSum - slowRmsSq);

            fastEnv += alphaFast * (absMax - fastEnv);
            double wBeat = grooveBeatBp.process(fastEnv);
            double wPad  = groovePadBp.process(fastEnv);
            grooveEnergy += alphaInt * ((wBeat * wBeat + 1.4 * wPad * wPad) - grooveEnergy);

            double kl = kHpL.process(kShelfL.process(l));
            double kr = kHpR.process(kShelfR.process(r));
            kMeanSq += alphaInt * (0.5 * (kl * kl + kr * kr) - kMeanSq);
        }
        double lufs = -0.691 + 10.0 * std::log10(std::max(kMeanSq, 1e-12));
        currentLufs.store(static_cast<float>(lufs), std::memory_order_relaxed);
        bool active = (lufs > -55.0);
        hasSignal.store(active, std::memory_order_relaxed);

        if (!active) {
            for (int r = 0; r < kNumRings; ++r) {
                ringFill[r].store(0.0f, std::memory_order_relaxed);
                ringDir[r].store(0, std::memory_order_relaxed);
                ringSev[r].store(0, std::memory_order_relaxed);
            }
            etalonMatch.store(0.0f, std::memory_order_relaxed);
            return;
        }

        const double tolDb[5] = { 1.9, 1.7, 1.8, 1.6, 2.1 };
        double refTot = std::max(totalEnergy, 1e-12);
        double scoreSum = 0.0;

        auto evalSigned = [&](int idx, double signedErr, double unitTol) {
            double norm = signedErr / unitTol;
            double absN = std::abs(norm);
            int sev = 0;
            if (absN > 1.85) sev = 3;
            else if (absN > 1.10) sev = 2;
            else if (absN > 0.55) sev = 1;

            int dir = 0;
            float fill = 1.0f;
            if (sev > 0) {
                if (norm < 0.0) {
                    dir = -1;
                    fill = static_cast<float>(std::clamp(1.0 - absN * 0.28, 0.15, 0.85));
                } else {
                    dir = 1;
                    fill = static_cast<float>(std::clamp(0.15 + absN * 0.16, 0.20, 0.48));
                }
            }
            ringFill[idx].store(fill, std::memory_order_relaxed);
            ringDir[idx].store(dir, std::memory_order_relaxed);
            ringSev[idx].store(sev, std::memory_order_relaxed);
            scoreSum += std::clamp(1.0 - (absN / 2.35), 0.0, 1.0);
        };

        for (int b = 0; b < 5; ++b) {
            double relDb = 10.0 * std::log10(std::max(bandEnergy[b], 1e-12) / refTot);
            evalSigned(b, relDb - refBandDb[b], tolDb[b]);
        }

        double corr = std::clamp(corrNum / std::sqrt(std::max(corrDenL * corrDenR, 1e-24)), -1.0, 1.0);
        evalSigned(kRingMonoSafe, 0.68 - corr, 0.20);

        double lowRatio = std::sqrt(lowSideEnergy / std::max(lowMidEnergy, 1e-12));
        evalSigned(kRingLowMono, lowRatio - 0.12, 0.11);

        double crestDb = 20.0 * std::log10(std::max(peakHold, 1e-6) / std::sqrt(std::max(slowRmsSq, 1e-12)));
        evalSigned(kRingDynamicPunch, refCrestDb - crestDb, 1.6);

        double modDepth = std::sqrt(grooveEnergy) / std::max(fastEnv, 1e-6);
        evalSigned(kRingHypnosis, modDepth - refModDepth, 0.065);

        double tm = targetMode.load(std::memory_order_relaxed);
        double targetLufs = (tm < 0.25) ? -14.0 : ((tm < 0.75) ? -9.0 : -7.0);
        evalSigned(kRingLoudness, lufs - targetLufs, 1.4);

        float totalPct = static_cast<float>(std::clamp((scoreSum / 10.0) * 100.0, 0.0, 100.0));
        etalonMatch.store(totalPct, std::memory_order_relaxed);
    }

    RingState getRingState(int idx) const {
        if (idx < 0 || idx >= kNumRings) return {};
        return { ringFill[idx].load(std::memory_order_relaxed), ringDir[idx].load(std::memory_order_relaxed), ringSev[idx].load(std::memory_order_relaxed) };
    }
    float getEtalonMatch() const { return etalonMatch.load(std::memory_order_relaxed); }
    float getLufs() const { return currentLufs.load(std::memory_order_relaxed); }
    bool isSignalActive() const { return hasSignal.load(std::memory_order_relaxed); }
    bool isCustomRefActive() const { return hasCustomRef.load(std::memory_order_relaxed); }

private:
    double fs = 44100.0;
    double alphaFast = 0.01, alphaInt = 0.001, alphaPeak = 0.01, alphaRel = 0.001;
    Biquad bandL[5], bandR[5];
    double bandEnergy[5] {};
    Biquad lowLpM, lowLpS, kShelfL, kShelfR, kHpL, kHpR, grooveBeatBp, groovePadBp;
    double totalEnergy = 1e-12, corrNum = 0.0, corrDenL = 1e-12, corrDenR = 1e-12;
    double lowMidEnergy = 1e-12, lowSideEnergy = 1e-12;
    double fastEnv = 0.0, slowRmsSq = 1e-12, peakHold = 1e-6;
    double grooveEnergy = 1e-12, kMeanSq = 1e-12;
    double refBandDb[5] {}, refCrestDb = 9.0, refModDepth = 0.20;

    std::atomic<double> targetMode { 0.5 }, resetTrig { 0.0 }, captureTrig { 0.0 };
    std::atomic<float> ringFill[kNumRings] {};
    std::atomic<int> ringDir[kNumRings] {}, ringSev[kNumRings] {};
    std::atomic<float> etalonMatch { 0.0f }, currentLufs { -90.0f };
    std::atomic<bool> hasSignal { false }, hasCustomRef { false };
};
}
