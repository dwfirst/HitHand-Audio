#pragma once
#include <array>
#include <cmath>
#include <algorithm>
#include <atomic>

namespace HithandDsp {

constexpr int kNumParams = 22;

enum ParamIndex {
    kPre0 = 0, kPre1, kPre2, kPre3,
    kCompThresh, kCompRatio, kCompAttack, kCompRelease,
    kPost0, kPost1, kPost2, kPost3, kPost4, kPost5, kPost6, kPost7,
    kSatIn, kSatOut,
    kPreOn, kCompOn, kPostOn, kSatOn
};

constexpr std::array<float, 4> kPreFreqs  { 45.0f, 180.0f, 600.0f, 5500.0f };
constexpr std::array<float, 8> kPostFreqs { 30.0f, 100.0f, 230.0f, 650.0f, 1000.0f, 2200.0f, 7100.0f, 14500.0f };

inline float dbToGain(float db) {
    return std::pow(10.0f, db * 0.05f);
}

inline float gainToDb(float g) {
    return 20.0f * std::log10(std::max(g, 1e-7f));
}

inline double normToPlain(int id, double norm) {
    norm = std::clamp(norm, 0.0, 1.0);
    if (id >= kPre0 && id <= kPre3)   return -12.0 + norm * 24.0;
    if (id >= kPost0 && id <= kPost7) return -12.0 + norm * 24.0;
    if (id == kCompThresh)            return -40.0 + norm * 40.0;
    if (id == kCompRatio)             return 1.5 + std::pow(norm, 1.4) * 8.5;
    if (id == kCompAttack)            return 0.5 + std::pow(norm, 2.0) * 99.5;
    if (id == kCompRelease)           return 50.0 + std::pow(norm, 2.0) * 1450.0;
    if (id == kSatIn)                 return norm * 24.0;
    if (id == kSatOut)                return -24.0 + norm * 36.0;
    return norm;
}

inline double defaultNorm(int id) {
    if (id >= kPre0 && id <= kPre3)   return 0.5;
    if (id >= kPost0 && id <= kPost7) return 0.5;
    if (id == kCompThresh)            return 1.0;
    if (id == kCompRatio)             return 0.25;
    if (id == kCompAttack)            return 0.38;
    if (id == kCompRelease)           return 0.37;
    if (id == kSatIn)                 return 0.0;
    if (id == kSatOut)                return 24.0 / 36.0;
    if (id >= kPreOn && id <= kSatOn) return 1.0;
    return 0.0;
}

struct Biquad {
    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f;
    float a1 = 0.0f, a2 = 0.0f;
    float z1 = 0.0f, z2 = 0.0f;

    void reset() { z1 = z2 = 0.0f; }

    void setPeak(double sampleRate, float freq, float q, float gainDb) {
        if (std::abs(gainDb) < 0.01f) {
            b0 = 1.0f; b1 = 0.0f; b2 = 0.0f; a1 = 0.0f; a2 = 0.0f;
            return;
        }
        double A = std::pow(10.0, gainDb / 40.0);
        double w0 = 2.0 * 3.14159265358979323846 * std::min((double)freq, sampleRate * 0.48) / sampleRate;
        double sinW = std::sin(w0);
        double cosW = std::cos(w0);
        double alpha = sinW / (2.0 * q);

        double a0 = 1.0 + alpha / A;
        b0 = static_cast<float>((1.0 + alpha * A) / a0);
        b1 = static_cast<float>((-2.0 * cosW) / a0);
        b2 = static_cast<float>((1.0 - alpha * A) / a0);
        a1 = static_cast<float>((-2.0 * cosW) / a0);
        a2 = static_cast<float>((1.0 - alpha / A) / a0);
    }

    void setHighPass(double sampleRate, float freq, float q) {
        double w0 = 2.0 * 3.14159265358979323846 * std::min((double)freq, sampleRate * 0.48) / sampleRate;
        double sinW = std::sin(w0);
        double cosW = std::cos(w0);
        double alpha = sinW / (2.0 * q);
        double a0 = 1.0 + alpha;
        b0 = static_cast<float>(((1.0 + cosW) * 0.5) / a0);
        b1 = static_cast<float>(-(1.0 + cosW) / a0);
        b2 = b0;
        a1 = static_cast<float>((-2.0 * cosW) / a0);
        a2 = static_cast<float>((1.0 - alpha) / a0);
    }

    void setLowPass(double sampleRate, float freq, float q) {
        double w0 = 2.0 * 3.14159265358979323846 * std::min((double)freq, sampleRate * 0.48) / sampleRate;
        double sinW = std::sin(w0);
        double cosW = std::cos(w0);
        double alpha = sinW / (2.0 * q);

        double a0 = 1.0 + alpha;
        b0 = static_cast<float>(((1.0 - cosW) * 0.5) / a0);
        b1 = static_cast<float>((1.0 - cosW) / a0);
        b2 = b0;
        a1 = static_cast<float>((-2.0 * cosW) / a0);
        a2 = static_cast<float>((1.0 - alpha) / a0);
    }

    inline float process(float x) {
        float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
};

class Engine {
public:
    static constexpr int kNumParams = HithandDsp::kNumParams;

    Engine() {
        for (int i = 0; i < kNumParams; ++i) {
            params[i].store(defaultNorm(i));
        }
    }

    void prepare(double sr) {
        sampleRate = sr > 0.0 ? sr : 44100.0;
        for (int ch = 0; ch < 2; ++ch) {
            for (auto& f : preEq[ch])  f.reset();
            for (auto& f : postEq[ch]) f.reset();
            upFilter1[ch].reset();
            upFilter2[ch].reset();
            downFilter1[ch].reset();
            downFilter2[ch].reset();
            float nyquistBase = static_cast<float>(sampleRate * 0.44);
            upFilter1[ch].setLowPass(sampleRate * 4.0, nyquistBase, 0.541f);
            upFilter2[ch].setLowPass(sampleRate * 4.0, nyquistBase, 1.307f);
            downFilter1[ch].setLowPass(sampleRate * 4.0, nyquistBase, 0.541f);
            downFilter2[ch].setLowPass(sampleRate * 4.0, nyquistBase, 1.307f);
        }
        optoFast = 0.0f;
        optoSlow = 0.0f;
        lufsMeanSquare = 0.0f;
        for (int ch = 0; ch < 2; ++ch) {
            kShelf[ch].reset();
            kHighPass[ch].reset();
            kShelf[ch].setPeak(sampleRate, 1681.97f, 0.707f, 4.0f);
            kHighPass[ch].setHighPass(sampleRate, 38.13f, 0.500f);
        }
    }

    void setParamNormalized(int id, double val) {
        if (id >= 0 && id < kNumParams)
            params[id].store(std::clamp(val, 0.0, 1.0));
    }

    float getOutputLevelDb() const {
        return currentOutDb.load();
    }

    float getOutputLufs() const {
        return currentLufs.load();
    }

    float getGainReductionDb() const {
        return currentGrDb.load();
    }

    double getParamNormalized(int id) const {
        if (id >= 0 && id < kNumParams)
            return params[id].load();
        return 0.0;
    }

    void processStereo(float* left, float* right, int numSamples) {
        if (numSamples <= 0) return;

        const float qOctave = 1.41421356f;
        for (int i = 0; i < 4; ++i) {
            float g = static_cast<float>(normToPlain(kPre0 + i, params[kPre0 + i].load()));
            preEq[0][i].setPeak(sampleRate, kPreFreqs[i], qOctave, g);
            preEq[1][i].setPeak(sampleRate, kPreFreqs[i], qOctave, g);
        }
        for (int i = 0; i < 8; ++i) {
            float g = static_cast<float>(normToPlain(kPost0 + i, params[kPost0 + i].load()));
            postEq[0][i].setPeak(sampleRate, kPostFreqs[i], qOctave, g);
            postEq[1][i].setPeak(sampleRate, kPostFreqs[i], qOctave, g);
        }

        float threshDb  = static_cast<float>(normToPlain(kCompThresh,  params[kCompThresh].load()));
        float ratio     = static_cast<float>(normToPlain(kCompRatio,   params[kCompRatio].load()));
        float attackMs  = static_cast<float>(normToPlain(kCompAttack,  params[kCompAttack].load()));
        float releaseMs = static_cast<float>(normToPlain(kCompRelease, params[kCompRelease].load()));

        float attCoeff     = std::exp(-1.0f / (0.001f * attackMs * static_cast<float>(sampleRate)));
        float relFastCoeff = std::exp(-1.0f / (0.001f * (releaseMs * 0.25f) * static_cast<float>(sampleRate)));
        float relSlowCoeff = std::exp(-1.0f / (0.001f * (releaseMs * 1.60f) * static_cast<float>(sampleRate)));
        const float knee = 8.0f;

        float satInGain  = dbToGain(static_cast<float>(normToPlain(kSatIn,  params[kSatIn].load())));
        float satOutGain = dbToGain(static_cast<float>(normToPlain(kSatOut, params[kSatOut].load())));
        const float bias = 0.14f;
        const float biasOffset = std::tanh(bias);
        bool preActive  = params[kPreOn].load()  >= 0.5;
        bool compActive = params[kCompOn].load() >= 0.5;
        bool postActive = params[kPostOn].load() >= 0.5;
        bool satActive  = params[kSatOn].load()  >= 0.5;
        float maxBlockGr = 0.0f;
        float maxBlockOut = 0.0f;
        float lufsAlpha = std::exp(-1.0f / (0.400f * static_cast<float>(sampleRate)));

        for (int s = 0; s < numSamples; ++s) {
            float l = left[s];
            float r = right ? right[s] : l;

            if (preActive) {
                for (int b = 0; b < 4; ++b) {
                    l = preEq[0][b].process(l);
                    r = preEq[1][b].process(r);
                }
            }

            if (compActive) {
                float det = std::max(std::abs(l), std::abs(r));
                float inDb = gainToDb(det);
                float over = inDb - threshDb;
                float grDb = 0.0f;

                if (2.0f * over >= -knee) {
                    if (2.0f * std::abs(over) <= knee) {
                        float t = over + knee * 0.5f;
                        grDb = (1.0f / ratio - 1.0f) * (t * t) / (2.0f * knee);
                    } else {
                        grDb = (1.0f / ratio - 1.0f) * over;
                    }
                }

                float targetGr = -grDb;
                optoFast = (targetGr > optoFast)
                    ? (attCoeff * optoFast + (1.0f - attCoeff) * targetGr)
                    : (relFastCoeff * optoFast + (1.0f - relFastCoeff) * targetGr);
                optoSlow = (targetGr > optoSlow)
                    ? (attCoeff * optoSlow + (1.0f - attCoeff) * targetGr)
                    : (relSlowCoeff * optoSlow + (1.0f - relSlowCoeff) * targetGr);

                float activeGr = 0.65f * optoFast + 0.35f * optoSlow;
                maxBlockGr = std::max(maxBlockGr, activeGr);
                float compGain = dbToGain(-activeGr);
                l *= compGain;
                r *= compGain;
            } else {
                optoFast = 0.0f;
                optoSlow = 0.0f;
            }

            if (postActive) {
                for (int b = 0; b < 8; ++b) {
                    l = postEq[0][b].process(l);
                    r = postEq[1][b].process(r);
                }
            }

            float finalL = l;
            float finalR = r;
            if (satActive) {
                float outL = 0.0f, outR = 0.0f;
                for (int os = 0; os < 4; ++os) {
                    float inL = (os == 0) ? (l * 4.0f) : 0.0f;
                    float inR = (os == 0) ? (r * 4.0f) : 0.0f;

                    float upL = upFilter2[0].process(upFilter1[0].process(inL)) * satInGain;
                    float upR = upFilter2[1].process(upFilter1[1].process(inR)) * satInGain;

                    float satL = (std::tanh(upL + bias) - biasOffset) / 1.05f;
                    float satR = (std::tanh(upR + bias) - biasOffset) / 1.05f;

                    float dnL = downFilter2[0].process(downFilter1[0].process(satL));
                    float dnR = downFilter2[1].process(downFilter1[1].process(satR));
                    if (os == 0) {
                        outL = dnL;
                        outR = dnR;
                    }
                }
                finalL = outL * satOutGain;
                finalR = outR * satOutGain;
            }
            left[s] = finalL;
            if (right) right[s] = finalR;
            maxBlockOut = std::max(maxBlockOut, std::max(std::abs(finalL), std::abs(finalR)));
            float kl = kHighPass[0].process(kShelf[0].process(finalL));
            float kr = kHighPass[1].process(kShelf[1].process(finalR));
            float sq = kl * kl + kr * kr;
            lufsMeanSquare = lufsAlpha * lufsMeanSquare + (1.0f - lufsAlpha) * sq;
        }
        float lufsVal = (lufsMeanSquare > 1e-9f) ? (-0.691f + 10.0f * std::log10(lufsMeanSquare)) : -60.0f;
        currentLufs.store(lufsVal);
        currentGrDb.store(maxBlockGr);
        float outDb = gainToDb(maxBlockOut);
        float prevOut = currentOutDb.load();
        currentOutDb.store(outDb > prevOut ? outDb : (prevOut * 0.82f + outDb * 0.18f));
        currentGrDb.store(maxBlockGr);
    }

private:
    double sampleRate = 44100.0;
    std::array<std::atomic<double>, kNumParams> params;
    std::array<std::array<Biquad, 4>, 2> preEq;
    std::array<std::array<Biquad, 8>, 2> postEq;
    std::array<Biquad, 2> upFilter1, upFilter2, downFilter1, downFilter2;
    float optoFast = 0.0f;
    float optoSlow = 0.0f;
    std::atomic<float> currentGrDb { 0.0f };
    std::atomic<float> currentOutDb { -60.0f };
    std::atomic<float> currentLufs { -60.0f };
    std::array<Biquad, 2> kShelf, kHighPass;
    float lufsMeanSquare = 0.0f;
};

}




