#pragma once
#if defined(__APPLE__)
#include "MacGuiEditor.h"
namespace HithandGui {
using ConsoleView = HithandMacGui::ConsoleView<HithandDsp::Engine>;
}
#else
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <gdiplus.h>
#include <array>
#include <cmath>
#include <string>
#include <functional>
#include "Vst3Core.h"
#include "DspEngine.h"

namespace HithandGui {

struct KnobDef {
    int paramId;
    const wchar_t* label;
    int row;
    int col;
    int rowCount;
    bool bipolar;
    Gdiplus::ARGB ledColor;
    Gdiplus::RectF bounds;
};
#endif
#endif

class ConsoleView : public Vst3::IPlugView {
public:
    using ParamCallback = std::function<void(int, double, int)>;

    ConsoleView(HithandDsp::Engine& eng, ParamCallback cb)
        : engine(eng), onParamEvent(std::move(cb)) {
        initKnobs();
    }

    ~ConsoleView() {
        removed();
    }

    Vst3::tresult SMTG_API queryInterface(const Vst3::TUID _iid, void** obj) override {
        if (Vst3::iidEqual(_iid, Vst3::IID_FUnknown) || Vst3::iidEqual(_iid, Vst3::IID_IPlugView)) {
            addRef();
            *obj = static_cast<Vst3::IPlugView*>(this);
            return Vst3::kResultOk;
        }
        *obj = nullptr;
        return Vst3::kNoInterface;
    }

    Vst3::uint32 SMTG_API addRef() override { return ++refCount; }
    Vst3::uint32 SMTG_API release() override {
        if (--refCount == 0) {
            delete this;
            return 0;
        }
        return refCount;
    }

    Vst3::tresult SMTG_API isPlatformTypeSupported(Vst3::FIDString type) override {
        return (std::strcmp(type, "HWND") == 0) ? Vst3::kResultOk : Vst3::kNotImplemented;
    }

    Vst3::tresult SMTG_API attached(void* parent, Vst3::FIDString type) override {
        if (std::strcmp(type, "HWND") != 0) return Vst3::kNotImplemented;
        Gdiplus::GdiplusStartupInput gdiInput;
        Gdiplus::GdiplusStartup(&gdiToken, &gdiInput, nullptr);

        WNDCLASSEXW wc {};
        wc.cbSize = sizeof(WNDCLASSEXW);
        wc.lpfnWndProc = wndProc;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.lpszClassName = L"Hithand1ConsoleClass";
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.style = CS_DBLCLKS;
        RegisterClassExW(&wc);

        hwnd = CreateWindowExW(0, L"Hithand1ConsoleClass", L"Hithand1",
            WS_CHILD | WS_VISIBLE, 0, 0, kWidth, kHeight,
            static_cast<HWND>(parent), nullptr, wc.hInstance, this);
        if (hwnd) SetTimer(hwnd, 1, 33, nullptr);
        return hwnd ? Vst3::kResultOk : Vst3::kResultFalse;
    }

    Vst3::tresult SMTG_API removed() override {
        if (hwnd) {
            KillTimer(hwnd, 1);
            DestroyWindow(hwnd);
            hwnd = nullptr;
        }
        if (gdiToken) {
            Gdiplus::GdiplusShutdown(gdiToken);
            gdiToken = 0;
        }
        return Vst3::kResultOk;
    }

    Vst3::tresult SMTG_API onWheel(float distance) override {
        POINT pt;
        GetCursorPos(&pt);
        ScreenToClient(hwnd, &pt);
        int idx = hitTest((float)pt.x, (float)pt.y);
        if (idx >= 0) {
            int pid = knobs[idx].paramId;
            double v = std::clamp(engine.getParamNormalized(pid) + distance * 0.03, 0.0, 1.0);
            engine.setParamNormalized(pid, v);
            if (onParamEvent) {
                onParamEvent(pid, v, 0);
                onParamEvent(pid, v, 1);
                onParamEvent(pid, v, 2);
            }
            InvalidateRect(hwnd, nullptr, FALSE);
            return Vst3::kResultOk;
        }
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
    Vst3::tresult SMTG_API setFrame(Vst3::IPlugFrame* f) override { plugFrame = f; return Vst3::kResultOk; }
    Vst3::tresult SMTG_API canResize() override { return Vst3::kResultFalse; }
    Vst3::tresult SMTG_API checkSizeConstraint(Vst3::ViewRect* r) override {
        if (!r) return Vst3::kInvalidArgument;
        r->right = r->left + kWidth;
        r->bottom = r->top + kHeight;
        return Vst3::kResultOk;
    }

    void repaint() {
        if (hwnd) InvalidateRect(hwnd, nullptr, FALSE);
    }

private:
    static constexpr int kWidth = 680;
    static constexpr int kHeight = 416;
    Vst3::uint32 refCount = 1;
    HWND hwnd = nullptr;
    ULONG_PTR gdiToken = 0;
    Vst3::IPlugFrame* plugFrame = nullptr;
    HithandDsp::Engine& engine;
    ParamCallback onParamEvent;
    std::array<KnobDef, 18> knobs;
    std::array<Gdiplus::RectF, 4> bypassRects;
    int dragIndex = -1;
    int dragStartY = 0;
    double dragStartVal = 0.0;

    void initKnobs() {
        const Gdiplus::ARGB cViolet = Gdiplus::Color::MakeARGB(255, 196, 155, 255);
        const Gdiplus::ARGB cBlue   = Gdiplus::Color::MakeARGB(255, 124, 200, 255);
        const Gdiplus::ARGB cRed    = Gdiplus::Color::MakeARGB(255, 255, 77, 77);

        knobs = {{
            { HithandDsp::kPre0, L"45 Hz",   0, 0, 4, true,  cViolet, {} },
            { HithandDsp::kPre1, L"180 Hz",  0, 1, 4, true,  cViolet, {} },
            { HithandDsp::kPre2, L"600 Hz",  0, 2, 4, true,  cViolet, {} },
            { HithandDsp::kPre3, L"5.5 kHz", 0, 3, 4, true,  cViolet, {} },

            { HithandDsp::kCompThresh,  L"THRESH",  1, 0, 4, false, cBlue, {} },
            { HithandDsp::kCompRatio,   L"RATIO",   1, 1, 4, false, cBlue, {} },
            { HithandDsp::kCompAttack,  L"ATTACK",  1, 2, 4, false, cBlue, {} },
            { HithandDsp::kCompRelease, L"RELEASE", 1, 3, 4, false, cBlue, {} },

            { HithandDsp::kPost0, L"30 Hz",    2, 0, 8, true, cViolet, {} },
            { HithandDsp::kPost1, L"100 Hz",   2, 1, 8, true, cViolet, {} },
            { HithandDsp::kPost2, L"230 Hz",   2, 2, 8, true, cViolet, {} },
            { HithandDsp::kPost3, L"650 Hz",   2, 3, 8, true, cViolet, {} },
            { HithandDsp::kPost4, L"1 kHz",    2, 4, 8, true, cViolet, {} },
            { HithandDsp::kPost5, L"2.2 kHz",  2, 5, 8, true, cViolet, {} },
            { HithandDsp::kPost6, L"7.1 kHz",  2, 6, 8, true, cViolet, {} },
            { HithandDsp::kPost7, L"14.5 kHz", 2, 7, 8, true, cViolet, {} },

            { HithandDsp::kSatIn,  L"INPUT",  3, 0, 2, false, cRed, {} },
            { HithandDsp::kSatOut, L"OUTPUT", 3, 1, 2, true,  cRed, {} }
        }};

        const float margin = 12.0f;
        const float gap = 8.0f;
        float modW = kWidth - margin * 2.0f;
        float modH = (kHeight - margin * 2.0f - gap * 3.0f) / 4.0f;

        for (auto& k : knobs) {
            float modY = margin + k.row * (modH + gap);
            float innerX = margin + 16.0f;
            float innerW = modW - 32.0f;
            float slotW = innerW / (float)k.rowCount;
            float cx = innerX + (k.col + 0.5f) * slotW;
            float cy = modY + 18.0f + (modH - 32.0f) * 0.5f;
            k.bounds = Gdiplus::RectF(cx - 26.0f, cy - 26.0f, 52.0f, 52.0f);
        }

        for (int i = 0; i < 4; ++i) {
            float modY = margin + i * (modH + gap);
            bypassRects[i] = Gdiplus::RectF(margin + 10.0f, modY + modH - 17.0f, 26.0f, 12.0f);
        }
    }

    int hitTest(float x, float y) const {
        for (int i = 0; i < (int)knobs.size(); ++i) {
            if (knobs[i].bounds.Contains(x, y)) return i;
        }
        return -1;
    }

    void drawRoundedRect(Gdiplus::Graphics& g, Gdiplus::RectF r, float radius,
                         Gdiplus::Brush* fill, Gdiplus::Pen* stroke) {
        Gdiplus::GraphicsPath path;
        float d = radius * 2.0f;
        path.AddArc(r.X, r.Y, d, d, 180, 90);
        path.AddArc(r.X + r.Width - d, r.Y, d, d, 270, 90);
        path.AddArc(r.X + r.Width - d, r.Y + r.Height - d, d, d, 0, 90);
        path.AddArc(r.X, r.Y + r.Height - d, d, d, 90, 90);
        path.CloseFigure();
        if (fill) g.FillPath(fill, &path);
        if (stroke) g.DrawPath(stroke, &path);
    }

    void render(HDC hdc) {
        Gdiplus::Bitmap backBuffer(kWidth, kHeight, PixelFormat32bppARGB);
        Gdiplus::Graphics g(&backBuffer);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);

        Gdiplus::SolidBrush frameBrush(Gdiplus::Color(255, 212, 215, 220));
        g.FillRectangle(&frameBrush, 0, 0, kWidth, kHeight);

        Gdiplus::Pen frameBorder(Gdiplus::Color(255, 142, 147, 156), 1.0f);
        g.DrawRectangle(&frameBorder, 0, 0, kWidth - 1, kHeight - 1);

        const wchar_t* titles[4] = {
            L"PRE-EQ", L"OPTO COMPRESSOR", L"POST-EQ", L"TUBE SATURATOR"
        };

        Gdiplus::FontFamily fontFamily(L"Segoe UI");
        Gdiplus::Font titleFont(&fontFamily, 11.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font labelFont(&fontFamily, 10.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::SolidBrush titleBrush(Gdiplus::Color(255, 236, 239, 244));
        Gdiplus::SolidBrush labelBrush(Gdiplus::Color(255, 214, 217, 223));

        Gdiplus::StringFormat centerFormat;
        centerFormat.SetAlignment(Gdiplus::StringAlignmentCenter);
        centerFormat.SetLineAlignment(Gdiplus::StringAlignmentCenter);

        const float margin = 12.0f;
        const float gap = 8.0f;
        float modW = kWidth - margin * 2.0f;
        float modH = (kHeight - margin * 2.0f - gap * 3.0f) / 4.0f;

        for (int i = 0; i < 4; ++i) {
            Gdiplus::RectF r(margin, margin + i * (modH + gap), modW, modH);
            Gdiplus::LinearGradientBrush modGrad(
                Gdiplus::PointF(r.X, r.Y), Gdiplus::PointF(r.X, r.Y + r.Height),
                Gdiplus::Color(255, 74, 78, 84), Gdiplus::Color(255, 27, 29, 33));
            Gdiplus::Pen modBorder(Gdiplus::Color(255, 28, 30, 34), 1.0f);
            drawRoundedRect(g, r, 4.0f, &modGrad, &modBorder);

            Gdiplus::Pen hiPen(Gdiplus::Color(45, 255, 255, 255), 1.0f);
            g.DrawLine(&hiPen, r.X + 4.0f, r.Y + 1.0f, r.X + r.Width - 4.0f, r.Y + 1.0f);

            Gdiplus::RectF tRect(r.X, r.Y + 2.0f, r.Width, 16.0f);
            g.DrawString(titles[i], -1, &titleFont, tRect, &centerFormat, &titleBrush);

            int bParamId = HithandDsp::kPreOn + i;
            bool isOn = engine.getParamNormalized(bParamId) >= 0.5;
            Gdiplus::RectF br = bypassRects[i];
            Gdiplus::Color btnCol = (i == 1)
                ? Gdiplus::Color(255, 124, 200, 255)
                : ((i == 3) ? Gdiplus::Color(255, 255, 77, 77) : Gdiplus::Color(255, 196, 155, 255));

            Gdiplus::SolidBrush btnBg(isOn ? Gdiplus::Color(55, btnCol.GetR(), btnCol.GetG(), btnCol.GetB()) : Gdiplus::Color(255, 22, 24, 28));
            Gdiplus::Pen btnBorder(isOn ? btnCol : Gdiplus::Color(255, 65, 70, 78), 1.0f);
            drawRoundedRect(g, br, 2.5f, &btnBg, &btnBorder);

            Gdiplus::Font btnFont(&fontFamily, 7.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
            Gdiplus::SolidBrush btnText(isOn ? btnCol : Gdiplus::Color(255, 110, 115, 125));
            g.DrawString(L"ON", -1, &btnFont, br, &centerFormat, &btnText);

            if (i == 0) {
                Gdiplus::Font brandFont(&fontFamily, 8.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
                Gdiplus::SolidBrush brandBrush(Gdiplus::Color(175, 214, 217, 223));
                Gdiplus::StringFormat leftFmt;
                leftFmt.SetAlignment(Gdiplus::StringAlignmentNear);
                leftFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
                Gdiplus::RectF bRect(r.X + 10.0f, r.Y + 2.0f, 140.0f, 16.0f);
                g.DrawString(L"HITHAND AUDIO", -1, &brandFont, bRect, &leftFmt, &brandBrush);
            }

            if (i == 1) {
                float grDb = engine.getGainReductionDb();
                const int numSegs = 12;
                float segW = 5.5f;
                float segH = 4.0f;
                float segGap = 2.0f;
                float totalW = numSegs * segW + (numSegs - 1) * segGap;
                float startX = r.X + r.Width - 10.0f - totalW;
                float segY = r.Y + 8.0f;
                for (int s = 0; s < numSegs; ++s) {
                    int idxFromRight = (numSegs - 1) - s;
                    float thresholdStep = (idxFromRight + 0.5f) * (18.0f / (float)numSegs);
                    bool active = isOn && (grDb >= thresholdStep);
                    float sx = startX + s * (segW + segGap);
                    if (active) {
                        Gdiplus::SolidBrush glowB(Gdiplus::Color(85, 124, 200, 255));
                        g.FillRectangle(&glowB, sx - 1.0f, segY - 1.0f, segW + 2.0f, segH + 2.0f);
                        Gdiplus::SolidBrush ledB(Gdiplus::Color(255, 124, 200, 255));
                        g.FillRectangle(&ledB, sx, segY, segW, segH);
                    } else {
                        Gdiplus::SolidBrush offB(Gdiplus::Color(255, 22, 24, 28));
                        g.FillRectangle(&offB, sx, segY, segW, segH);
                    }
                }
            }

            if (i == 3) {
                float outDb = engine.getOutputLevelDb();
                float lufs  = engine.getOutputLufs();
                float normLevel = std::clamp((outDb + 36.0f) / 42.0f, 0.0f, 1.0f);
                float mcx = r.X + r.Width * 0.5f;
                float mcy = r.Y + r.Height * 0.5f - 2.0f;

                const int numLeds = 24;
                float ringR = 24.5f;
                for (int l = 0; l < numLeds; ++l) {
                    float t = (float)l / (float)(numLeds - 1);
                    float ang = -2.3561945f + t * 4.712389f;
                    float lx = mcx + ringR * std::sin(ang);
                    float ly = mcy - ringR * std::cos(ang);
                    bool isOver = (t > 0.857f);
                    bool isLit = (normLevel >= t - 0.01f) && (outDb > -55.0f);

                    if (isLit) {
                        Gdiplus::Color c = isOver
                            ? Gdiplus::Color(255, 255, 65, 65)
                            : Gdiplus::Color(255, 124, 200, 255);
                        Gdiplus::SolidBrush glow(Gdiplus::Color(85, c.GetR(), c.GetG(), c.GetB()));
                        g.FillEllipse(&glow, lx - 3.0f, ly - 3.0f, 6.0f, 6.0f);
                        Gdiplus::SolidBrush dot(c);
                        g.FillEllipse(&dot, lx - 1.6f, ly - 1.6f, 3.2f, 3.2f);
                    } else {
                        Gdiplus::SolidBrush offDot(Gdiplus::Color(255, 34, 37, 41));
                        g.FillEllipse(&offDot, lx - 1.3f, ly - 1.3f, 2.6f, 2.6f);
                    }
                }

                float lcdW = 34.0f;
                float lcdH = 16.0f;
                Gdiplus::RectF lcdRect(mcx - lcdW * 0.5f, mcy - lcdH * 0.5f, lcdW, lcdH);
                Gdiplus::SolidBrush lcdBg(Gdiplus::Color(255, 148, 162, 152));
                Gdiplus::Pen lcdBorder(Gdiplus::Color(255, 20, 22, 25), 1.2f);
                drawRoundedRect(g, lcdRect, 2.0f, &lcdBg, &lcdBorder);

                Gdiplus::Pen lcdShadow(Gdiplus::Color(70, 0, 0, 0), 1.0f);
                g.DrawLine(&lcdShadow, lcdRect.X + 1.5f, lcdRect.Y + 1.5f, lcdRect.X + lcdRect.Width - 1.5f, lcdRect.Y + 1.5f);

                wchar_t lufsBuf[16] {};
                if (lufs <= -55.0f) {
                    wcscpy_s(lufsBuf, L"--.-");
                } else {
                    swprintf_s(lufsBuf, L"%.1f", lufs);
                }

                Gdiplus::FontFamily monoFamily(L"Consolas");
                Gdiplus::Font lcdFont(&monoFamily, 11.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
                Gdiplus::SolidBrush lcdInk(Gdiplus::Color(235, 18, 24, 20));
                g.DrawString(lufsBuf, -1, &lcdFont, lcdRect, &centerFormat, &lcdInk);

                Gdiplus::Font lufsTagFont(&fontFamily, 7.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
                Gdiplus::SolidBrush tagBrush(Gdiplus::Color(180, 200, 204, 212));
                Gdiplus::RectF tagRect(mcx - 20.0f, mcy + 10.0f, 40.0f, 10.0f);
                g.DrawString(L"LUFS", -1, &lufsTagFont, tagRect, &centerFormat, &tagBrush);

                Gdiplus::Font creditFont(&fontFamily, 8.5f, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
                Gdiplus::SolidBrush creditBrush(Gdiplus::Color(150, 200, 204, 212));
                Gdiplus::RectF cRect(r.X, r.Y + r.Height - 14.0f, r.Width, 13.0f);
                g.DrawString(L"BY Dwane Kimbrough", -1, &creditFont, cRect, &centerFormat, &creditBrush);
            }
        }

        const float startAng = -2.3561945f;
        const float endAng   =  2.3561945f;

        for (const auto& k : knobs) {
            float pos = static_cast<float>(engine.getParamNormalized(k.paramId));
            float cx = k.bounds.X + k.bounds.Width * 0.5f;
            float cy = k.bounds.Y + k.bounds.Height * 0.5f;
            bool rowOn = engine.getParamNormalized(HithandDsp::kPreOn + k.row) >= 0.5;

            const int numLeds = 21;
            float ledR = 23.0f;
            for (int i = 0; i < numLeds; ++i) {
                float norm = (float)i / (float)(numLeds - 1);
                float ang = startAng + norm * (endAng - startAng);
                bool lit = k.bipolar
                    ? ((pos >= 0.5f) ? (norm >= 0.49f && norm <= pos + 0.02f) : (norm <= 0.51f && norm >= pos - 0.02f))
                    : (norm <= pos + 0.01f);

                float lx = cx + ledR * std::sin(ang);
                float ly = cy - ledR * std::cos(ang);

                if (lit && rowOn) {
                    Gdiplus::Color c(k.ledColor);
                    Gdiplus::SolidBrush glow(Gdiplus::Color(85, c.GetR(), c.GetG(), c.GetB()));
                    g.FillEllipse(&glow, lx - 3.0f, ly - 3.0f, 6.0f, 6.0f);
                    Gdiplus::SolidBrush core(c);
                    g.FillEllipse(&core, lx - 1.6f, ly - 1.6f, 3.2f, 3.2f);
                } else {
                    Gdiplus::SolidBrush offBrush(Gdiplus::Color(255, 34, 37, 41));
                    g.FillEllipse(&offBrush, lx - 1.3f, ly - 1.3f, 2.6f, 2.6f);
                }
            }

            float kr = 16.5f;
            Gdiplus::SolidBrush shadow(Gdiplus::Color(140, 0, 0, 0));
            g.FillEllipse(&shadow, cx - kr, cy - kr + 2.5f, kr * 2.0f, kr * 2.0f);

            Gdiplus::LinearGradientBrush bevel(
                Gdiplus::PointF(cx - kr, cy - kr), Gdiplus::PointF(cx + kr, cy + kr),
                Gdiplus::Color(255, 245, 247, 250), Gdiplus::Color(255, 80, 84, 92));
            g.FillEllipse(&bevel, cx - kr, cy - kr, kr * 2.0f, kr * 2.0f);

            float cr = kr - 2.2f;
            Gdiplus::LinearGradientBrush cap(
                Gdiplus::PointF(cx - cr, cy - cr), Gdiplus::PointF(cx + cr, cy + cr),
                Gdiplus::Color(255, 232, 235, 240), Gdiplus::Color(255, 152, 158, 168));
            g.FillEllipse(&cap, cx - cr, cy - cr, cr * 2.0f, cr * 2.0f);

            Gdiplus::Pen specPen(Gdiplus::Color(120, 255, 255, 255), 0.8f);
            g.DrawEllipse(&specPen, cx - cr, cy - cr, cr * 2.0f, cr * 2.0f);

            float curAng = startAng + pos * (endAng - startAng);
            float px1 = cx + (cr * 0.28f) * std::sin(curAng);
            float py1 = cy - (cr * 0.28f) * std::cos(curAng);
            float px2 = cx + (cr * 0.88f) * std::sin(curAng);
            float py2 = cy - (cr * 0.88f) * std::cos(curAng);
            Gdiplus::Pen ptrPen(Gdiplus::Color(255, 28, 30, 34), 2.0f);
            ptrPen.SetStartCap(Gdiplus::LineCapRound);
            ptrPen.SetEndCap(Gdiplus::LineCapRound);
            g.DrawLine(&ptrPen, px1, py1, px2, py2);

            Gdiplus::RectF lRect(cx - 34.0f, cy + 23.0f, 68.0f, 13.0f);
            g.DrawString(k.label, -1, &labelFont, lRect, &centerFormat, &labelBrush);
        }

        Gdiplus::Graphics front(hdc);
        front.DrawImage(&backBuffer, 0, 0);
    }

    static LRESULT CALLBACK wndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        ConsoleView* self = reinterpret_cast<ConsoleView*>(GetWindowLongPtrW(hWnd, GWLP_USERDATA));
        if (msg == WM_NCCREATE) {
            auto cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
            self = static_cast<ConsoleView*>(cs->lpCreateParams);
            SetWindowLongPtrW(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
            return TRUE;
        }
        if (!self) return DefWindowProcW(hWnd, msg, wParam, lParam);

        switch (msg) {
        case WM_TIMER: {
            if (wParam == 1) InvalidateRect(hWnd, nullptr, FALSE);
            return 0;
        }
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hWnd, &ps);
            self->render(hdc);
            EndPaint(hWnd, &ps);
            return 0;
        }
        case WM_LBUTTONDOWN: {
            float x = (float)(short)LOWORD(lParam);
            float y = (float)(short)HIWORD(lParam);
            for (int b = 0; b < 4; ++b) {
                if (self->bypassRects[b].Contains(x, y)) {
                    int pid = HithandDsp::kPreOn + b;
                    double nv = (self->engine.getParamNormalized(pid) >= 0.5) ? 0.0 : 1.0;
                    self->engine.setParamNormalized(pid, nv);
                    if (self->onParamEvent) {
                        self->onParamEvent(pid, nv, 0);
                        self->onParamEvent(pid, nv, 1);
                        self->onParamEvent(pid, nv, 2);
                    }
                    InvalidateRect(hWnd, nullptr, FALSE);
                    return 0;
                }
            }
            int idx = self->hitTest(x, y);
            if (idx >= 0) {
                self->dragIndex = idx;
                self->dragStartY = (short)HIWORD(lParam);
                int pid = self->knobs[idx].paramId;
                self->dragStartVal = self->engine.getParamNormalized(pid);
                SetCapture(hWnd);
                if (self->onParamEvent) self->onParamEvent(pid, self->dragStartVal, 0);
            }
            return 0;
        }
        case WM_MOUSEMOVE: {
            if (self->dragIndex >= 0) {
                int curY = (short)HIWORD(lParam);
                double sens = (GetKeyState(VK_SHIFT) & 0x8000) ? 0.0015 : 0.0055;
                double delta = (self->dragStartY - curY) * sens;
                double nv = std::clamp(self->dragStartVal + delta, 0.0, 1.0);
                int pid = self->knobs[self->dragIndex].paramId;
                self->engine.setParamNormalized(pid, nv);
                if (self->onParamEvent) self->onParamEvent(pid, nv, 1);
                InvalidateRect(hWnd, nullptr, FALSE);
            }
            return 0;
        }
        case WM_LBUTTONUP: {
            if (self->dragIndex >= 0) {
                int pid = self->knobs[self->dragIndex].paramId;
                double nv = self->engine.getParamNormalized(pid);
                self->dragIndex = -1;
                ReleaseCapture();
                if (self->onParamEvent) self->onParamEvent(pid, nv, 2);
            }
            return 0;
        }
        case WM_LBUTTONDBLCLK: {
            float x = (float)(short)LOWORD(lParam);
            float y = (float)(short)HIWORD(lParam);
            int idx = self->hitTest(x, y);
            if (idx >= 0) {
                int pid = self->knobs[idx].paramId;
                double def = HithandDsp::defaultNorm(pid);
                self->engine.setParamNormalized(pid, def);
                if (self->onParamEvent) {
                    self->onParamEvent(pid, def, 0);
                    self->onParamEvent(pid, def, 1);
                    self->onParamEvent(pid, def, 2);
                }
                InvalidateRect(hWnd, nullptr, FALSE);
            }
            return 0;
        }
        case WM_MOUSEWHEEL: {
            float delta = (float)GET_WHEEL_DELTA_WPARAM(wParam) / (float)WHEEL_DELTA;
            self->onWheel(delta);
            return 0;
        }
        }
        return DefWindowProcW(hWnd, msg, wParam, lParam);
    }
};

}


