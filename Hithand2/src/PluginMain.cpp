#include "Vst3Core.h"
#include "ReverbEngine.h"
#include "GuiEditor.h"
#include <cstdio>
#include <atomic>

using namespace Vst3;

namespace {

DECLARE_UID(CID_Hithand2, 0x48697468, 0x616E6432, 0x41756469, 0x6F527662);

void copyAsciiToUtf16(const char* src, TChar* dst, int maxChars) {
    int i = 0;
    for (; i < maxChars - 1 && src[i] != '\0'; ++i) {
        dst[i] = static_cast<TChar>(static_cast<unsigned char>(src[i]));
    }
    dst[i] = 0;
}

class Hithand2Plugin : public IComponent, public IAudioProcessor, public IEditController {
public:
    tresult SMTG_API queryInterface(const TUID _iid, void** obj) override {
        if (iidEqual(_iid, IID_FUnknown) || iidEqual(_iid, IID_IPluginBase) || iidEqual(_iid, IID_IComponent)) {
            addRef();
            *obj = static_cast<IComponent*>(this);
            return kResultOk;
        }
        if (iidEqual(_iid, IID_IAudioProcessor)) {
            addRef();
            *obj = static_cast<IAudioProcessor*>(this);
            return kResultOk;
        }
        if (iidEqual(_iid, IID_IEditController)) {
            addRef();
            *obj = static_cast<IEditController*>(this);
            return kResultOk;
        }
        *obj = nullptr;
        return kNoInterface;
    }

    uint32 SMTG_API addRef() override { return ++refCount; }
    uint32 SMTG_API release() override {
        if (--refCount == 0) {
            delete this;
            return 0;
        }
        return refCount;
    }

    tresult SMTG_API initialize(FUnknown*) override {
        engine.prepare(44100.0);
        return kResultOk;
    }

    tresult SMTG_API terminate() override {
        activeView = nullptr;
        if (handler) {
            handler->release();
            handler = nullptr;
        }
        return kResultOk;
    }

    tresult SMTG_API getControllerClassId(TUID classId) override {
        std::memset(classId, 0, 16);
        return kNotImplemented;
    }

    tresult SMTG_API setIoMode(int32) override { return kResultOk; }

    int32 SMTG_API getBusCount(int32 type, int32 dir) override {
        if (type == 0 && (dir == 0 || dir == 1)) return 1;
        return 0;
    }

    tresult SMTG_API getBusInfo(int32 type, int32 dir, int32 index, BusInfo& bus) override {
        if (type != 0 || index != 0 || (dir != 0 && dir != 1)) return kInvalidArgument;
        bus.mediaType = 0;
        bus.direction = dir;
        bus.channelCount = 2;
        copyAsciiToUtf16(dir == 0 ? "Stereo In" : "Stereo Out", bus.name, 128);
        bus.busType = 0;
        bus.flags = 1;
        return kResultOk;
    }

    tresult SMTG_API getRoutingInfo(RoutingInfo& inInfo, RoutingInfo& outInfo) override {
        outInfo = inInfo;
        return kResultOk;
    }

    tresult SMTG_API activateBus(int32, int32, int32, uint8_t) override { return kResultOk; }
    tresult SMTG_API setActive(uint8_t) override { return kResultOk; }

    tresult SMTG_API setState(IBStream* state) override {
        if (!state) return kInvalidArgument;
        double vals[HithandReverb::kNumParams] {};
        int32 bytesRead = 0;
        if (state->read(vals, sizeof(vals), &bytesRead) == kResultOk && bytesRead == sizeof(vals)) {
            for (int i = 0; i < HithandReverb::kNumParams; ++i)
                engine.setParamNormalized(i, vals[i]);
            if (activeView) activeView->repaint();
        }
        return kResultOk;
    }

    tresult SMTG_API getState(IBStream* state) override {
        if (!state) return kInvalidArgument;
        double vals[HithandReverb::kNumParams] {};
        for (int i = 0; i < HithandReverb::kNumParams; ++i)
            vals[i] = engine.getParamNormalized(i);
        int32 written = 0;
        return state->write(vals, sizeof(vals), &written);
    }

    tresult SMTG_API setBusArrangements(uint64_t* inputs, int32 numIns, uint64_t* outputs, int32 numOuts) override {
        if (numIns == 1 && numOuts == 1 && inputs[0] == 3 && outputs[0] == 3)
            return kResultOk;
        return kResultFalse;
    }

    tresult SMTG_API getBusArrangement(int32, int32 index, uint64_t& arr) override {
        if (index != 0) return kInvalidArgument;
        arr = 3;
        return kResultOk;
    }

    tresult SMTG_API canProcessSampleSize(int32 symbolicSampleSize) override {
        return (symbolicSampleSize == 0) ? kResultOk : kResultFalse;
    }

    uint32 SMTG_API getLatencySamples() override { return 0; }

    tresult SMTG_API setupProcessing(ProcessSetup& setup) override {
        engine.prepare(setup.sampleRate);
        return kResultOk;
    }

    tresult SMTG_API setProcessing(uint8_t) override { return kResultOk; }

    tresult SMTG_API process(ProcessData& data) override {
        if (data.inputParameterChanges) {
            int32 count = data.inputParameterChanges->getParameterCount();
            for (int32 i = 0; i < count; ++i) {
                auto* q = data.inputParameterChanges->getParameterData(i);
                if (q && q->getPointCount() > 0) {
                    int32 offset = 0;
                    ParamValue val = 0.0;
                    if (q->getPoint(q->getPointCount() - 1, offset, val) == kResultOk) {
                        engine.setParamNormalized(static_cast<int>(q->getParameterId()), val);
                    }
                }
            }
        }

        if (data.numSamples <= 0 || data.numInputs == 0 || data.numOutputs == 0)
            return kResultOk;

        float** inCh = data.inputs[0].channelBuffers32;
        float** outCh = data.outputs[0].channelBuffers32;
        int32 numCh = std::min(data.inputs[0].numChannels, data.outputs[0].numChannels);
        if (numCh <= 0 || !inCh || !outCh) return kResultOk;

        for (int32 c = 0; c < numCh; ++c) {
            if (inCh[c] != outCh[c])
                std::memcpy(outCh[c], inCh[c], sizeof(float) * data.numSamples);
        }

        float* left = outCh[0];
        float* right = (numCh > 1) ? outCh[1] : nullptr;
        engine.processStereo(left, right, data.numSamples);
        return kResultOk;
    }

    uint32 SMTG_API getTailSamples() override { return 0; }
    tresult SMTG_API setComponentState(IBStream* state) override { return setState(state); }

    int32 SMTG_API getParameterCount() override { return HithandReverb::kNumParams; }

    tresult SMTG_API getParameterInfo(int32 paramIndex, ParameterInfo& info) override {
        if (paramIndex < 0 || paramIndex >= HithandReverb::kNumParams) return kInvalidArgument;
        static const char* names[HithandReverb::kNumParams] = { "Space Mode", "Mix" };
        static const char* units[HithandReverb::kNumParams] = { "", "%" };
        std::memset(&info, 0, sizeof(ParameterInfo));
        info.id = static_cast<ParamID>(paramIndex);
        copyAsciiToUtf16(names[paramIndex], info.title, 128);
        copyAsciiToUtf16(names[paramIndex], info.shortTitle, 128);
        copyAsciiToUtf16(units[paramIndex], info.units, 128);
        info.stepCount = (paramIndex == HithandReverb::kSpaceMode) ? 2 : 0;
        info.defaultNormalizedValue = HithandReverb::defaultNorm(paramIndex);
        info.unitId = 0;
        info.flags = 1;
        return kResultOk;
    }

    tresult SMTG_API getParamStringByValue(ParamID id, ParamValue valueNormalized, TChar* string) override {
        if (id >= HithandReverb::kNumParams || !string) return kInvalidArgument;
        if (id == HithandReverb::kSpaceMode) {
            const char* m = (valueNormalized < 0.25) ? "Silk Plate" : ((valueNormalized < 0.75) ? "Velvet Hall" : "Sand Cloud");
            copyAsciiToUtf16(m, string, 128);
            return kResultOk;
        }
        char buf[64] {};
        std::snprintf(buf, sizeof(buf), "%.1f", valueNormalized * 100.0);
        copyAsciiToUtf16(buf, string, 128);
        return kResultOk;
    }

    tresult SMTG_API getParamValueByString(ParamID, TChar*, ParamValue&) override { return kNotImplemented; }

    ParamValue SMTG_API normalizedParamToPlain(ParamID id, ParamValue valueNormalized) override {
        return HithandReverb::normToPlain(static_cast<int>(id), valueNormalized);
    }

    ParamValue SMTG_API plainParamToNormalized(ParamID id, ParamValue plainValue) override {
        if (id == HithandReverb::kSpaceMode) return std::clamp(plainValue / 2.0, 0.0, 1.0);
        return std::clamp(plainValue / 100.0, 0.0, 1.0);
    }

    ParamValue SMTG_API getParamNormalized(ParamID id) override {
        return engine.getParamNormalized(static_cast<int>(id));
    }

    tresult SMTG_API setParamNormalized(ParamID id, ParamValue value) override {
        engine.setParamNormalized(static_cast<int>(id), value);
        if (activeView) activeView->repaint();
        return kResultOk;
    }

    tresult SMTG_API setComponentHandler(IComponentHandler* h) override {
        if (handler) handler->release();
        handler = h;
        if (handler) handler->addRef();
        return kResultOk;
    }

    IPlugView* SMTG_API createView(FIDString name) override {
        if (!name || std::strcmp(name, "editor") != 0) return nullptr;
        auto* view = new HithandReverbGui::ConsoleView(engine, [this](int pid, double val, int stage) {
            if (!handler) return;
            ParamID id = static_cast<ParamID>(pid);
            if (stage == 0) handler->beginEdit(id);
            else if (stage == 1) handler->performEdit(id, val);
            else if (stage == 2) handler->endEdit(id);
        });
        activeView = view;
        return view;
    }

private:
    std::atomic<uint32> refCount { 1 };
    HithandReverb::Engine engine;
    IComponentHandler* handler = nullptr;
    HithandReverbGui::ConsoleView* activeView = nullptr;
};

class Hithand2Factory : public IPluginFactory2 {
public:
    tresult SMTG_API queryInterface(const TUID _iid, void** obj) override {
        if (iidEqual(_iid, IID_FUnknown) || iidEqual(_iid, IID_IPluginFactory) || iidEqual(_iid, IID_IPluginFactory2)) {
            addRef();
            *obj = static_cast<IPluginFactory2*>(this);
            return kResultOk;
        }
        *obj = nullptr;
        return kNoInterface;
    }

    uint32 SMTG_API addRef() override { return 1; }
    uint32 SMTG_API release() override { return 1; }

    tresult SMTG_API getFactoryInfo(PFactoryInfo* info) override {
        if (!info) return kInvalidArgument;
        std::memset(info, 0, sizeof(PFactoryInfo));
        std::strcpy(info->vendor, "HithandAudio");
        std::strcpy(info->url, "https://hithandaudio.local");
        std::strcpy(info->email, "info@hithandaudio.local");
        info->flags = 16;
        return kResultOk;
    }

    int32 SMTG_API countClasses() override { return 1; }

    tresult SMTG_API getClassInfo(int32 index, PClassInfo* info) override {
        if (index != 0 || !info) return kInvalidArgument;
        std::memset(info, 0, sizeof(PClassInfo));
        std::memcpy(info->cid, CID_Hithand2, 16);
        info->cardinality = 0x7FFFFFFF;
        std::strcpy(info->category, "Audio Module Class");
        std::strcpy(info->name, "Hithand2");
        return kResultOk;
    }

    tresult SMTG_API getClassInfo2(int32 index, PClassInfo2* info) override {
        if (index != 0 || !info) return kInvalidArgument;
        std::memset(info, 0, sizeof(PClassInfo2));
        std::memcpy(info->cid, CID_Hithand2, 16);
        info->cardinality = 0x7FFFFFFF;
        std::strcpy(info->category, "Audio Module Class");
        std::strcpy(info->name, "Hithand2");
        info->classFlags = 0;
        std::strcpy(info->subCategories, "Fx|Reverb");
        std::strcpy(info->vendor, "HithandAudio");
        std::strcpy(info->version, "1.0.0");
        std::strcpy(info->sdkVersion, "VST 3.7.0");
        return kResultOk;
    }

    tresult SMTG_API createInstance(FIDString cid, FIDString _iid, void** obj) override {
        if (!cid || !iidEqual(cid, CID_Hithand2)) {
            *obj = nullptr;
            return kNoInterface;
        }
        auto* inst = new Hithand2Plugin();
        tresult res = inst->queryInterface(_iid, obj);
        inst->release();
        return res;
    }
};

}

SMTG_EXPORT IPluginFactory* SMTG_API GetPluginFactory() {
    static Hithand2Factory factory;
    return &factory;
}

SMTG_EXPORT bool InitDll() { return true; }
SMTG_EXPORT bool ExitDll() { return true; }
