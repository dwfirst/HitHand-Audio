#pragma once
#include <array>
#include <vector>
#include <cmath>
#include <algorithm>
#include <atomic>

namespace HithandReverb {

constexpr int kNumParams = 2;

enum ParamIds {
    kSpaceMode = 0,
    kMix
};

inline double defaultNorm(int id) {
    if (id == kSpaceMode) return 0.5;
    if (id == kMix)       return 0.18;
    return 0.0;
}

inline double normToPlain(int id, double norm) {
    if (id == kSpaceMode) {
        if (norm < 0.25) return 0.0;
        if (norm < 0.75) return 1.0;
        return 2.0;
    }
    return norm * 100.0;
}

struct AllPass {
    std::vector<float> buf;
    int idx = 0;
    float g = 0.62f;

    void init(int len, float feedback) {
        buf.assign(std::max(4, len), 0.0f);
        idx = 0;
        g = feedback;
    }

    float process(float x) {
        float d = buf[idx];
        float v = x - g * d;
        buf[idx] = v;
        idx = (idx + 1) % static_cast<int>(buf.size());
        float y = d + g * v;
        return (std::abs(y) < 1e-15f) ? 0.0f : y;
    }
};

struct OnePole {
    float z = 0.0f;
    float a = 0.0f;

    void setLowPass(double sr, float freq) {
        double w = 2.0 * 3.14159265358979323846 * std::min((double)freq, sr * 0.45) / sr;
        a = static_cast<float>(w / (1.0 + w));
    }

    void reset() { z = 0.0f; }

    float processLP(float x) {
        z += a * (x - z);
        if (std::abs(z) < 1e-15f) z = 0.0f;
        return z;
    }

    float processHP(float x) {
        return x - processLP(x);
    }
};

class Engine {
public:
    static constexpr int kNumParams = HithandReverb::kNumParams;

    Engine() {
        for (int i = 0; i < kNumParams; ++i)
            params[i].store(defaultNorm(i));
        prepare(44100.0);
    }

    void prepare(double sr) {
        sampleRate = (sr > 8000.0) ? sr : 44100.0;
        int maxPre = static_cast<int>(sampleRate * 0.25) + 16;
        preDelayL.assign(maxPre, 0.0f);
        preDelayR.assign(maxPre, 0.0f);
        preWriteIdx = 0;

        static const float baseMs[8] = {
            31.7f, 37.3f, 43.1f, 49.9f, 56.3f, 61.9f, 68.3f, 75.1f
        };
        for (int c = 0; c < 8; ++c) {
            baseDelays[c] = static_cast<float>(baseMs[c] * 0.001 * sampleRate);
            int bufSize = static_cast<int>(baseDelays[c]) + 128;
            fdnBuf[c].assign(bufSize, 0.0f);
            fdnWrite[c] = 0;
            dampFilter[c].reset();
            lfoPhase[c] = static_cast<float>(c) * 0.785398f;
        }

        inHpL.reset(); inHpR.reset();
        inHpL2.reset(); inHpR2.reset();
        inHpL.setLowPass(sampleRate, 580.0f);
        inHpR.setLowPass(sampleRate, 580.0f);
        inHpL2.setLowPass(sampleRate, 580.0f);
        inHpR2.setLowPass(sampleRate, 580.0f);

        static const int apLens[4] = { 142, 211, 317, 443 };
        double scale = sampleRate / 44100.0;
        for (int a = 0; a < 4; ++a) {
            diffL[a].init(static_cast<int>(apLens[a] * scale), 0.64f);
            diffR[a].init(static_cast<int>((apLens[a] + 19) * scale), 0.64f);
        }

        exciteHpL.reset(); exciteHpR.reset();
        exciteHpL.setLowPass(sampleRate, 6200.0f);
        exciteHpR.setLowPass(sampleRate, 6200.0f);

        outAirL.reset(); outAirR.reset();
        outAirL.setLowPass(sampleRate, 4800.0f);
        outAirR.setLowPass(sampleRate, 4800.0f);
        deEssLpL.reset(); deEssLpR.reset();
        deEssLpL.setLowPass(sampleRate, 13500.0f); deEssLpR.setLowPass(sampleRate, 13500.0f);
        tailSmoothL.reset(); tailSmoothR.reset();
        tailSmoothL.setLowPass(sampleRate, 14500.0f); tailSmoothR.setLowPass(sampleRate, 14500.0f);

        duckEnv = 0.0f;
        duckAtt = std::exp(-1.0f / (0.008f * static_cast<float>(sampleRate)));
        duckRel = std::exp(-1.0f / (0.280f * static_cast<float>(sampleRate)));
    }

    void setParamNormalized(int id, double val) {
        if (id >= 0 && id < kNumParams)
            params[id].store(std::clamp(val, 0.0, 1.0));
    }

    double getParamNormalized(int id) const {
        if (id >= 0 && id < kNumParams)
            return params[id].load();
        return 0.0;
    }

    float getInputLevelDb() const { return inputDb.load(); }
    float getEchoLevelDb() const  { return echoDb.load(); }
    float getTailLevelDb() const  { return tailDb.load(); }

    void processStereo(float* left, float* right, int numSamples) {
        if (!left || numSamples <= 0) return;

        double modeNorm = params[kSpaceMode].load();
        int mode = (modeNorm < 0.25) ? 0 : ((modeNorm < 0.75) ? 1 : 2);
        float mix = static_cast<float>(params[kMix].load());

        float preMs = (mode == 0) ? 85.0f : ((mode == 1) ? 110.0f : 130.0f);
        float rtFeedback = (mode == 0) ? 0.76f : ((mode == 1) ? 0.855f : 0.905f);
        float dampFreq = (mode == 0) ? 10500.0f : ((mode == 1) ? 8500.0f : 12500.0f);
        float sandDrive = (mode == 0) ? 1.8f : ((mode == 1) ? 2.2f : 3.2f);
        float modDepth = (mode == 0) ? 2.5f : ((mode == 1) ? 4.2f : 6.5f);
        float modRate = (mode == 0) ? 0.65f : ((mode == 1) ? 0.45f : 0.35f);

        for (int c = 0; c < 8; ++c)
            dampFilter[c].setLowPass(sampleRate, dampFreq);

        int preSamples = std::clamp(static_cast<int>(preMs * 0.001 * sampleRate), 1, (int)preDelayL.size() - 2);
        int preSize = static_cast<int>(preDelayL.size());
        float lfoInc = static_cast<float>(2.0 * 3.14159265358979323846 * modRate / sampleRate);

        float maxIn = 0.0f;
        float maxEcho = 0.0f;
        float maxTail = 0.0f;

        for (int s = 0; s < numSamples; ++s) {
            float dryL = left[s];
            float dryR = right ? right[s] : dryL;
            float inPeak = std::max(std::abs(dryL), std::abs(dryR));
            maxIn = std::max(maxIn, inPeak);

            duckEnv = (inPeak > duckEnv)
                ? (duckAtt * duckEnv + (1.0f - duckAtt) * inPeak)
                : (duckRel * duckEnv + (1.0f - duckRel) * inPeak);
            float duckGain = 1.0f / (1.0f + duckEnv * 3.8f);

            float hpL = inHpL2.processHP(inHpL.processHP(dryL));
            float hpR = inHpR2.processHP(inHpR.processHP(dryR));

            float hiL = exciteHpL.processHP(hpL);
            float hiR = exciteHpR.processHP(hpR);
            float sandL = std::tanh(hiL * sandDrive) * 0.55f;
            float sandR = std::tanh(hiR * sandDrive) * 0.55f;

            float sendL = deEssLpL.processLP(hpL + sandL * 1.05f);
            float sendR = deEssLpR.processLP(hpR + sandR * 1.05f);
            for (int a = 0; a < 4; ++a) {
                sendL = diffL[a].process(sendL);
                sendR = diffR[a].process(sendR);
            }

            preDelayL[preWriteIdx] = sendL;
            preDelayR[preWriteIdx] = sendR;
            int preReadIdx = preWriteIdx - preSamples;
            if (preReadIdx < 0) preReadIdx += preSize;
            float echoL = preDelayL[preReadIdx];
            float echoR = preDelayR[preReadIdx];
            preWriteIdx = (preWriteIdx + 1) % preSize;

            maxEcho = std::max(maxEcho, std::max(std::abs(echoL), std::abs(echoR)));

            float tap[8];
            for (int c = 0; c < 8; ++c) {
                lfoPhase[c] += lfoInc;
                if (lfoPhase[c] > 6.2831853f) lfoPhase[c] -= 6.2831853f;
                float mod = std::sin(lfoPhase[c]) * modDepth;
                float delaySamp = baseDelays[c] + mod;
                int dInt = static_cast<int>(delaySamp);
                float frac = delaySamp - static_cast<float>(dInt);

                int bSize = static_cast<int>(fdnBuf[c].size());
                int idx1 = fdnWrite[c] - dInt;
                if (idx1 < 0) idx1 += bSize;
                int idx2 = idx1 - 1;
                if (idx2 < 0) idx2 += bSize;

                float delayed = fdnBuf[c][idx1] * (1.0f - frac) + fdnBuf[c][idx2] * frac;
                tap[c] = dampFilter[c].processLP(delayed) * rtFeedback;
            }

            float h0 = tap[0] + tap[1]; float h1 = tap[0] - tap[1];
            float h2 = tap[2] + tap[3]; float h3 = tap[2] - tap[3];
            float h4 = tap[4] + tap[5]; float h5 = tap[4] - tap[5];
            float h6 = tap[6] + tap[7]; float h7 = tap[6] - tap[7];

            float f0 = h0 + h2; float f1 = h1 + h3; float f2 = h0 - h2; float f3 = h1 - h3;
            float f4 = h4 + h6; float f5 = h5 + h7; float f6 = h4 - h6; float f7 = h5 - h7;

            const float norm8 = 0.35355339f;
            float fb[8] = {
                (f0 + f4) * norm8, (f1 + f5) * norm8, (f2 + f6) * norm8, (f3 + f7) * norm8,
                (f0 - f4) * norm8, (f1 - f5) * norm8, (f2 - f6) * norm8, (f3 - f7) * norm8
            };

            for (int c = 0; c < 8; ++c) {
                float inj = (c % 2 == 0) ? echoL : echoR;
                fdnBuf[c][fdnWrite[c]] = inj * 0.35f + fb[c];
                fdnWrite[c] = (fdnWrite[c] + 1) % static_cast<int>(fdnBuf[c].size());
            }

            float wetL = (tap[0] + tap[2] + tap[4] + tap[6]) * 0.42f;
            float wetR = (tap[1] + tap[3] + tap[5] + tap[7]) * 0.42f;

            wetL += outAirL.processHP(wetL) * 0.38f;
            wetR += outAirR.processHP(wetR) * 0.38f;

            wetL = tailSmoothL.processLP(wetL) * duckGain * 1.15f;
            wetR = tailSmoothR.processLP(wetR) * duckGain * 1.15f;

            maxTail = std::max(maxTail, std::max(std::abs(wetL), std::abs(wetR)));

            float wetGain = mix * mix * 0.75f;
            left[s] = dryL + wetL * wetGain;
            if (right) right[s] = dryR + wetR * wetGain;
        }

        auto toDb = [](float v) { return (v > 1e-6f) ? (20.0f * std::log10(v)) : -60.0f; };
        float curIn = toDb(maxIn);
        float curEcho = toDb(maxEcho);
        float curTail = toDb(maxTail);

        float pIn = inputDb.load();
        float pEc = echoDb.load();
        float pTl = tailDb.load();

        inputDb.store(curIn > pIn ? curIn : (pIn * 0.78f + curIn * 0.22f));
        echoDb.store(curEcho > pEc ? curEcho : (pEc * 0.80f + curEcho * 0.20f));
        tailDb.store(curTail > pTl ? curTail : (pTl * 0.86f + curTail * 0.14f));
    }

private:
    double sampleRate = 44100.0;
    std::array<std::atomic<double>, kNumParams> params;

    std::vector<float> preDelayL, preDelayR;
    int preWriteIdx = 0;

    std::array<std::vector<float>, 8> fdnBuf;
    std::array<int, 8> fdnWrite {};
    std::array<float, 8> baseDelays {};
    std::array<float, 8> lfoPhase {};
    std::array<OnePole, 8> dampFilter;

    OnePole inHpL, inHpR;
    OnePole inHpL2, inHpR2;
    std::array<AllPass, 4> diffL, diffR;
    OnePole exciteHpL, exciteHpR;
    OnePole outAirL, outAirR;
    OnePole deEssLpL, deEssLpR;
    OnePole tailSmoothL, tailSmoothR;

    float duckEnv = 0.0f;
    float duckAtt = 0.0f;
    float duckRel = 0.0f;

    std::atomic<float> inputDb { -60.0f };
    std::atomic<float> echoDb  { -60.0f };
    std::atomic<float> tailDb  { -60.0f };
};

}



