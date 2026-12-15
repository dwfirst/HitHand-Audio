#pragma once
#include "Vst3Core.h"
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>

namespace HithandMacGui {

struct ParamAdapter {
    void* context;
    double (*getParam)(void*, int);
    void (*setParam)(void*, int, double, int);
};

void* hithandMacCreateView(void* parent, int width, int height, int paramCount, HithandMacGui::ParamAdapter* adapter);
void hithandMacRemoveView(void* view);
void hithandMacRepaint(void* view);

template <typename Engine>
class ConsoleView : public Vst3::IPlugView {
public:
    using ParamCallback = std::function<void(int, double, int)>;

    ConsoleView(Engine& eng, ParamCallback cb)
        : engine(eng), onParamEvent(std::move(cb)), adapter{this, &getParamStatic, &setParamStatic} {}

    ~ConsoleView() { removed(); }

    Vst3::tresult SMTG_API queryInterface(const Vst3::TUID iid, void** obj) override {
        if (Vst3::iidEqual(iid, Vst3::IID_FUnknown) || Vst3::iidEqual(iid, Vst3::IID_IPlugView)) {
            addRef();
            *obj = static_cast<Vst3::IPlugView*>(this);
            return Vst3::kResultOk;
        }
        *obj = nullptr;
        return Vst3::kNoInterface;
    }

    Vst3::uint32 SMTG_API addRef() override { return ++refCount; }
    Vst3::uint32 SMTG_API release() override {
        if (--refCount == 0) { delete this; }
        return refCount;
    }

    Vst3::tresult SMTG_API isPlatformTypeSupported(Vst3::FIDString type) override {
        return (std::strcmp(type, "NSView") == 0) ? Vst3::kResultOk : Vst3::kNotImplemented;
    }

    Vst3::tresult SMTG_API attached(void* parent, Vst3::FIDString type) override {
        if (std::strcmp(type, "NSView") != 0) return Vst3::kNotImplemented;
        macView = hithandMacCreateView(parent, kWidth, kHeight, Engine::kNumParams, &adapter);
        return macView ? Vst3::kResultOk : Vst3::kResultFalse;
    }

    Vst3::tresult SMTG_API removed() override {
        if (macView) {
            hithandMacRemoveView(macView);
            macView = nullptr;
        }
        return Vst3::kResultOk;
    }

    Vst3::tresult SMTG_API onWheel(float distance) override {
        (void)distance;
        return Vst3::kResultFalse;
    }
    Vst3::tresult SMTG_API onKeyDown(char16_t, int16_t, int16_t) override { return Vst3::kResultFalse; }
    Vst3::tresult SMTG_API onKeyUp(char16_t, int16_t, int16_t) override { return Vst3::kResultFalse; }
    Vst3::tresult SMTG_API getSize(Vst3::ViewRect* size) override {
        if (!size) return Vst3::kInvalidArgument;
        size->left = 0; size->top = 0; size->right = kWidth; size->bottom = kHeight;
        return Vst3::kResultOk;
    }
    Vst3::tresult SMTG_API onSize(Vst3::ViewRect*) override { return Vst3::kResultOk; }
    Vst3::tresult SMTG_API onFocus(uint8_t) override { return Vst3::kResultOk; }
    Vst3::tresult SMTG_API setFrame(Vst3::IPlugFrame* frame) override { plugFrame = frame; return Vst3::kResultOk; }
    Vst3::tresult SMTG_API canResize() override { return Vst3::kResultFalse; }
    Vst3::tresult SMTG_API checkSizeConstraint(Vst3::ViewRect* rect) override {
        if (!rect) return Vst3::kInvalidArgument;
        rect->right = rect->left + kWidth;
        rect->bottom = rect->top + kHeight;
        return Vst3::kResultOk;
    }

    void repaint() {
        if (macView) hithandMacRepaint(macView);
    }

private:
    static constexpr int kWidth = 680;
    static constexpr int kHeight = 416;
    static double getParamStatic(void* context, int id) {
        return static_cast<ConsoleView*>(context)->engine.getParamNormalized(id);
    }
    static void setParamStatic(void* context, int id, double value, int stage) {
        auto* self = static_cast<ConsoleView*>(context);
        self->engine.setParamNormalized(id, value);
        if (self->onParamEvent) self->onParamEvent(id, value, stage);
    }

    Vst3::uint32 refCount = 1;
    Engine& engine;
    ParamCallback onParamEvent;
    ParamAdapter adapter;
    void* macView = nullptr;
    Vst3::IPlugFrame* plugFrame = nullptr;
};

}
