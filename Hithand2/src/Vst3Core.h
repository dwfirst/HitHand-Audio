#ifndef HITHAND_VST3_CORE_H
#define HITHAND_VST3_CORE_H
#pragma once
#pragma pack(push, 8)
#include <cstdint>
#include <cstring>

#if defined(_WIN32)
#define SMTG_API __stdcall
#define SMTG_EXPORT extern "C" __declspec(dllexport)
#else
#define SMTG_API
#define SMTG_EXPORT extern "C"
#endif

namespace Vst3 {

using TUID = char[16];
using int32 = int32_t;
using uint32 = uint32_t;
using int64 = int64_t;
using tresult = int32_t;
using ParamID = uint32_t;
using ParamValue = double;
using SampleRate = double;
using TChar = char16_t;
using FIDString = const char*;

constexpr tresult kResultOk = 0;
constexpr tresult kResultTrue = 0;
constexpr tresult kResultFalse = 1;
constexpr tresult kNoInterface = static_cast<tresult>(0x80004002L);
constexpr tresult kNotImplemented = static_cast<tresult>(0x80004001L);
constexpr tresult kInvalidArgument = static_cast<tresult>(0x80070057L);

inline bool iidEqual(const TUID a, const TUID b) {
    return std::memcmp(a, b, 16) == 0;
}

#define DECLARE_UID(name, l1, l2, l3, l4) \
    constexpr TUID name = { \
        static_cast<char>(l1 & 0xFF),         static_cast<char>((l1 >> 8) & 0xFF), \
        static_cast<char>((l1 >> 16) & 0xFF), static_cast<char>((l1 >> 24) & 0xFF), \
        static_cast<char>((l2 >> 16) & 0xFF), static_cast<char>((l2 >> 24) & 0xFF), \
        static_cast<char>(l2 & 0xFF),         static_cast<char>((l2 >> 8) & 0xFF), \
        static_cast<char>((l3 >> 24) & 0xFF), static_cast<char>((l3 >> 16) & 0xFF), \
        static_cast<char>((l3 >> 8) & 0xFF),  static_cast<char>(l3 & 0xFF), \
        static_cast<char>((l4 >> 24) & 0xFF), static_cast<char>((l4 >> 16) & 0xFF), \
        static_cast<char>((l4 >> 8) & 0xFF),  static_cast<char>(l4 & 0xFF) \
    }

DECLARE_UID(IID_FUnknown,        0x00000000, 0x00000000, 0xC0000000, 0x00000046);
DECLARE_UID(IID_IPluginFactory,  0x7A4D811C, 0x52114A1F, 0xAED9D2EE, 0x0B43BF9F);
DECLARE_UID(IID_IPluginFactory2, 0x0007B650, 0xF24B4C0B, 0xA464EDB9, 0xF00B2ABB);
DECLARE_UID(IID_IPluginBase,     0x22888DDB, 0x156E45AE, 0x8358B348, 0x08190625);
DECLARE_UID(IID_IComponent,      0xE831FF31, 0xF2D54301, 0x928EBBEE, 0x25697802);
DECLARE_UID(IID_IAudioProcessor, 0x42043F99, 0xB7DA453C, 0xA569E79D, 0x9AAEC33D);
DECLARE_UID(IID_IEditController, 0xDCD7BBE3, 0x7742448D, 0xA874AACC, 0x979C759E);
DECLARE_UID(IID_IPlugView,       0x5BC32507, 0xD06049EA, 0xA6151B52, 0x2B755B29);
DECLARE_UID(IID_IPlugFrame,      0x367FAF01, 0xAFA94693, 0x8D4DA2A0, 0xED0882A3);
DECLARE_UID(CID_Hithand1,        0x48697468, 0x616E6431, 0x41756469, 0x6F50726F);
struct FUnknown {
    virtual tresult SMTG_API queryInterface(const TUID _iid, void** obj) = 0;
    virtual uint32 SMTG_API addRef() = 0;
    virtual uint32 SMTG_API release() = 0;
};

struct PFactoryInfo {
    enum { kURLSize = 256, kEmailSize = 128, kNameSize = 64 };
    char vendor[kNameSize];
    char url[kURLSize];
    char email[kEmailSize];
    int32 flags;
};

struct PClassInfo {
    enum { kCategorySize = 32, kNameSize = 64 };
    TUID cid;
    int32 cardinality;
    char category[kCategorySize];
    char name[kNameSize];
};

struct PClassInfo2 {
    TUID cid;
    int32 cardinality;
    char category[32];
    char name[64];
    uint32 classFlags;
    char subCategories[128];
    char vendor[64];
    char version[64];
    char sdkVersion[64];
};

struct IPluginFactory : public FUnknown {
    virtual tresult SMTG_API getFactoryInfo(PFactoryInfo* info) = 0;
    virtual int32 SMTG_API countClasses() = 0;
    virtual tresult SMTG_API getClassInfo(int32 index, PClassInfo* info) = 0;
    virtual tresult SMTG_API createInstance(FIDString cid, FIDString _iid, void** obj) = 0;
};

struct IPluginFactory2 : public IPluginFactory {
    virtual tresult SMTG_API getClassInfo2(int32 index, PClassInfo2* info) = 0;
};

struct IPluginBase : public FUnknown {
    virtual tresult SMTG_API initialize(FUnknown* context) = 0;
    virtual tresult SMTG_API terminate() = 0;
};

struct BusInfo {
    int32 mediaType;
    int32 direction;
    int32 channelCount;
    TChar name[128];
    int32 busType;
    uint32 flags;
};

struct RoutingInfo {
    int32 mediaType;
    int32 busIndex;
    int32 channel;
};

struct IBStream : public FUnknown {
    virtual tresult SMTG_API read(void* buffer, int32 numBytes, int32* numBytesRead = nullptr) = 0;
    virtual tresult SMTG_API write(void* buffer, int32 numBytes, int32* numBytesWritten = nullptr) = 0;
    virtual tresult SMTG_API seek(int64 pos, int32 mode, int64* result = nullptr) = 0;
    virtual tresult SMTG_API tell(int64* pos) = 0;
};

struct IComponent : public IPluginBase {
    virtual tresult SMTG_API getControllerClassId(TUID classId) = 0;
    virtual tresult SMTG_API setIoMode(int32 mode) = 0;
    virtual int32 SMTG_API getBusCount(int32 type, int32 dir) = 0;
    virtual tresult SMTG_API getBusInfo(int32 type, int32 dir, int32 index, BusInfo& bus) = 0;
    virtual tresult SMTG_API getRoutingInfo(RoutingInfo& inInfo, RoutingInfo& outInfo) = 0;
    virtual tresult SMTG_API activateBus(int32 type, int32 dir, int32 index, uint8_t state) = 0;
    virtual tresult SMTG_API setActive(uint8_t state) = 0;
    virtual tresult SMTG_API setState(IBStream* state) = 0;
    virtual tresult SMTG_API getState(IBStream* state) = 0;
};

struct ProcessSetup {
    int32 processMode;
    int32 symbolicSampleSize;
    int32 maxSamplesPerBlock;
    SampleRate sampleRate;
};

struct AudioBusBuffers {
    int32 numChannels;
    uint64_t silenceFlags;
    union {
        float** channelBuffers32;
        double** channelBuffers64;
    };
};

struct IParamValueQueue : public FUnknown {
    virtual ParamID SMTG_API getParameterId() = 0;
    virtual int32 SMTG_API getPointCount() = 0;
    virtual tresult SMTG_API getPoint(int32 index, int32& sampleOffset, ParamValue& value) = 0;
    virtual tresult SMTG_API addPoint(int32 sampleOffset, ParamValue value, int32& index) = 0;
};

struct IParameterChanges : public FUnknown {
    virtual int32 SMTG_API getParameterCount() = 0;
    virtual IParamValueQueue* SMTG_API getParameterData(int32 index) = 0;
    virtual IParamValueQueue* SMTG_API addParameterData(const ParamID& id, int32& index) = 0;
};

struct ProcessData {
    int32 processMode;
    int32 symbolicSampleSize;
    int32 numSamples;
    int32 numInputs;
    int32 numOutputs;
    AudioBusBuffers* inputs;
    AudioBusBuffers* outputs;
    IParameterChanges* inputParameterChanges;
    IParameterChanges* outputParameterChanges;
    FUnknown* inputEvents;
    FUnknown* outputEvents;
    void* processContext;
};

struct IAudioProcessor : public FUnknown {
    virtual tresult SMTG_API setBusArrangements(uint64_t* inputs, int32 numIns, uint64_t* outputs, int32 numOuts) = 0;
    virtual tresult SMTG_API getBusArrangement(int32 dir, int32 index, uint64_t& arr) = 0;
    virtual tresult SMTG_API canProcessSampleSize(int32 symbolicSampleSize) = 0;
    virtual uint32 SMTG_API getLatencySamples() = 0;
    virtual tresult SMTG_API setupProcessing(ProcessSetup& setup) = 0;
    virtual tresult SMTG_API setProcessing(uint8_t state) = 0;
    virtual tresult SMTG_API process(ProcessData& data) = 0;
    virtual uint32 SMTG_API getTailSamples() = 0;
};

struct ParameterInfo {
    ParamID id;
    TChar title[128];
    TChar shortTitle[128];
    TChar units[128];
    int32 stepCount;
    ParamValue defaultNormalizedValue;
    int32 unitId;
    int32 flags;
};

struct IComponentHandler : public FUnknown {
    virtual tresult SMTG_API beginEdit(ParamID id) = 0;
    virtual tresult SMTG_API performEdit(ParamID id, ParamValue valueNormalized) = 0;
    virtual tresult SMTG_API endEdit(ParamID id) = 0;
    virtual tresult SMTG_API restartComponent(int32 flags) = 0;
};

struct ViewRect {
    int32 left = 0;
    int32 top = 0;
    int32 right = 0;
    int32 bottom = 0;
};

struct IPlugFrame : public FUnknown {
    virtual tresult SMTG_API resizeView(void* view, ViewRect* newSize) = 0;
};

struct IPlugView : public FUnknown {
    virtual tresult SMTG_API isPlatformTypeSupported(FIDString type) = 0;
    virtual tresult SMTG_API attached(void* parent, FIDString type) = 0;
    virtual tresult SMTG_API removed() = 0;
    virtual tresult SMTG_API onWheel(float distance) = 0;
    virtual tresult SMTG_API onKeyDown(char16_t key, int16_t keyCode, int16_t modifiers) = 0;
    virtual tresult SMTG_API onKeyUp(char16_t key, int16_t keyCode, int16_t modifiers) = 0;
    virtual tresult SMTG_API getSize(ViewRect* size) = 0;
    virtual tresult SMTG_API onSize(ViewRect* newSize) = 0;
    virtual tresult SMTG_API onFocus(uint8_t state) = 0;
    virtual tresult SMTG_API setFrame(IPlugFrame* frame) = 0;
    virtual tresult SMTG_API canResize() = 0;
    virtual tresult SMTG_API checkSizeConstraint(ViewRect* rect) = 0;
};

struct IEditController : public IPluginBase {
    virtual tresult SMTG_API setComponentState(IBStream* state) = 0;
    virtual tresult SMTG_API setState(IBStream* state) = 0;
    virtual tresult SMTG_API getState(IBStream* state) = 0;
    virtual int32 SMTG_API getParameterCount() = 0;
    virtual tresult SMTG_API getParameterInfo(int32 paramIndex, ParameterInfo& info) = 0;
    virtual tresult SMTG_API getParamStringByValue(ParamID id, ParamValue valueNormalized, TChar* string) = 0;
    virtual tresult SMTG_API getParamValueByString(ParamID id, TChar* string, ParamValue& valueNormalized) = 0;
    virtual ParamValue SMTG_API normalizedParamToPlain(ParamID id, ParamValue valueNormalized) = 0;
    virtual ParamValue SMTG_API plainParamToNormalized(ParamID id, ParamValue plainValue) = 0;
    virtual ParamValue SMTG_API getParamNormalized(ParamID id) = 0;
    virtual tresult SMTG_API setParamNormalized(ParamID id, ParamValue value) = 0;
    virtual tresult SMTG_API setComponentHandler(IComponentHandler* handler) = 0;
    virtual IPlugView* SMTG_API createView(FIDString name) = 0;
};

}

#pragma pack(pop)



#endif
