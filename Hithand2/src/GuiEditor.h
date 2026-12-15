#pragma once
#if defined(__APPLE__)
#include "MacGuiEditor.h"
namespace HithandReverbGui {
using ConsoleView = HithandMacGui::ConsoleView<HithandReverb::Engine>;
}
#endif
#else
#if defined(__APPLE__)
#include "MacGuiEditor.h"
namespace HithandReverbGui {
using ConsoleView = HithandMacGui::ConsoleView<HithandReverb::Engine>;
}
#endif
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
#include "ReverbEngine.h"

namespace HithandReverbGui {

class ConsoleView : public Vst3::IPlugView {
public:
    using ParamCallback = std::function<void(int, double, int)>;

    ConsoleView(HithandReverb::Engine& eng, ParamCallback cb)
        : engine(eng), onParamEvent(std::move(cb)) {
        initLayout();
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
        wc.lpszClassName = L"Hithand2ConsoleClass";
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.style = CS_DBLCLKS;
        RegisterClassExW(&wc);

        hwnd = CreateWindowExW(0, L"Hithand2ConsoleClass", L"Hithand2",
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
        if (mixBounds.Contains((float)pt.x, (float)pt.y)) {
            double v = std::clamp(engine.getParamNormalized(HithandReverb::kMix) + distance * 0.03, 0.0, 1.0);
            engine.setParamNormalized(HithandReverb::kMix, v);
            if (onParamEvent) {
                onParamEvent(HithandReverb::kMix, v, 0);
                onParamEvent(HithandReverb::kMix, v, 1);
                onParamEvent(HithandReverb::kMix, v, 2);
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
    static constexpr int kWidth = 480;
    static constexpr int kHeight = 216;
    Vst3::uint32 refCount = 1;
    HWND hwnd = nullptr;
    ULONG_PTR gdiToken = 0;
    Vst3::IPlugFrame* plugFrame = nullptr;
    HithandReverb::Engine& engine;
    ParamCallback onParamEvent;

    std::array<Gdiplus::RectF, 3> btnBounds;
    Gdiplus::RectF mixBounds;
    bool draggingMix = false;
    int dragStartY = 0;
    double dragStartVal = 0.0;

    void initLayout() {
        const float margin = 12.0f;
        const float gap = 8.0f;
        float modW = kWidth - margin * 2.0f;
        float modH = (kHeight - margin * 2.0f - gap) / 2.0f;

        float topCy = margin + 18.0f + (modH - 32.0f) * 0.5f;
        float innerX = margin + 24.0f;
        float innerW = modW - 48.0f;
        for (int i = 0; i < 3; ++i) {
            float cx = innerX + (i + 0.5f) * (innerW / 3.0f);
            btnBounds[i] = Gdiplus::RectF(cx - 26.0f, topCy - 26.0f, 52.0f, 52.0f);
        }

        float botCy = margin + modH + gap + 18.0f + (modH - 32.0f) * 0.5f;
        float mixCx = kWidth * 0.5f;
        mixBounds = Gdiplus::RectF(mixCx - 26.0f, botCy - 26.0f, 52.0f, 52.0f);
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

    void drawLedBar(Gdiplus::Graphics& g, float x, float y, float levelDb, bool rightToLeft, Gdiplus::Color col) {
        const int numSegs = 12;
        float segW = 6.0f;
        float segH = 5.0f;
        float segGap = 2.5f;
        for (int s = 0; s < numSegs; ++s) {
            int idx = rightToLeft ? ((numSegs - 1) - s) : s;
            float thresh = -42.0f + (idx + 0.5f) * (44.0f / (float)numSegs);
            bool active = (levelDb >= thresh) && (levelDb > -55.0f);
            float sx = x + s * (segW + segGap);
            if (active) {
                Gdiplus::SolidBrush glow(Gdiplus::Color(85, col.GetR(), col.GetG(), col.GetB()));
                g.FillRectangle(&glow, sx - 1.0f, y - 1.0f, segW + 2.0f, segH + 2.0f);
                Gdiplus::SolidBrush led(col);
                g.FillRectangle(&led, sx, y, segW, segH);
            } else {
                Gdiplus::SolidBrush off(Gdiplus::Color(255, 22, 24, 28));
                g.FillRectangle(&off, sx, y, segW, segH);
            }
        }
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

        const wchar_t* titles[2] = { L"SPACE ARCHITECTURE", L"MIX & RETURN" };

        Gdiplus::FontFamily fontFamily(L"Segoe UI");
        Gdiplus::Font titleFont(&fontFamily, 11.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font labelFont(&fontFamily, 10.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font subFont(&fontFamily, 8.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::SolidBrush titleBrush(Gdiplus::Color(255, 236, 239, 244));
        Gdiplus::SolidBrush labelBrush(Gdiplus::Color(255, 214, 217, 223));

        Gdiplus::StringFormat centerFormat;
        centerFormat.SetAlignment(Gdiplus::StringAlignmentCenter);
        centerFormat.SetLineAlignment(Gdiplus::StringAlignmentCenter);

        const float margin = 12.0f;
        const float gap = 8.0f;
        float modW = kWidth - margin * 2.0f;
        float modH = (kHeight - margin * 2.0f - gap) / 2.0f;

        for (int i = 0; i < 2; ++i) {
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

            if (i == 0) {
                Gdiplus::Font brandFont(&fontFamily, 8.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
                Gdiplus::SolidBrush brandBrush(Gdiplus::Color(175, 214, 217, 223));
                Gdiplus::StringFormat leftFmt;
                leftFmt.SetAlignment(Gdiplus::StringAlignmentNear);
                leftFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
                Gdiplus::RectF bRect(r.X + 10.0f, r.Y + 2.0f, 140.0f, 16.0f);
                g.DrawString(L"HITHAND AUDIO", -1, &brandFont, bRect, &leftFmt, &brandBrush);
            } else {
                Gdiplus::Font creditFont(&fontFamily, 8.5f, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
                Gdiplus::SolidBrush creditBrush(Gdiplus::Color(150, 200, 204, 212));
                Gdiplus::RectF cRect(r.X, r.Y + r.Height - 14.0f, r.Width, 13.0f);
                g.DrawString(L"BY Dwane Kimbrough", -1, &creditFont, cRect, &centerFormat, &creditBrush);
            }
        }

        double modeNorm = engine.getParamNormalized(HithandReverb::kSpaceMode);
        int activeMode = (modeNorm < 0.25) ? 0 : ((modeNorm < 0.75) ? 1 : 2);
        float inDb = engine.getInputLevelDb();
        float normIn = std::clamp((inDb + 42.0f) / 44.0f, 0.0f, 1.0f);

        const wchar_t* btnNames[3] = { L"SILK PLATE", L"VELVET HALL", L"SAND CLOUD" };
        const Gdiplus::Color modeColors[3] = {
            Gdiplus::Color(255, 196, 155, 255),
            Gdiplus::Color(255, 124, 200, 255),
            Gdiplus::Color(255, 155, 232, 255)
        };
        #endif

        const float startAng = -2.3561945f;
        const float endAng   =  2.3561945f;

        for (int b = 0; b < 3; ++b) {
            float cx = btnBounds[b].X + btnBounds[b].Width * 0.5f;
            float cy = btnBounds[b].Y + btnBounds[b].Height * 0.5f;
            bool isSelected = (b == activeMode);
            Gdiplus::Color mc = modeColors[b];

            const int numLeds = 21;
            float ledR = 23.0f;
            for (int l = 0; l < numLeds; ++l) {
                float norm = (float)l / (float)(numLeds - 1);
                float ang = startAng + norm * (endAng - startAng);
                float lx = cx + ledR * std::sin(ang);
                float ly = cy - ledR * std::cos(ang);

                bool lit = isSelected && (normIn >= norm - 0.01f) && (inDb > -55.0f);
                if (lit) {
                    Gdiplus::SolidBrush glow(Gdiplus::Color(85, mc.GetR(), mc.GetG(), mc.GetB()));
                    g.FillEllipse(&glow, lx - 3.0f, ly - 3.0f, 6.0f, 6.0f);
                    Gdiplus::SolidBrush core(mc);
                    g.FillEllipse(&core, lx - 1.6f, ly - 1.6f, 3.2f, 3.2f);
                } else {
                    Gdiplus::SolidBrush offBrush(Gdiplus::Color(255, 34, 37, 41));
                    g.FillEllipse(&offBrush, lx - 1.3f, ly - 1.3f, 2.6f, 2.6f);
                }
            }

            float kr = 16.5f;
            Gdiplus::SolidBrush shadow(Gdiplus::Color(140, 0, 0, 0));
            g.FillEllipse(&shadow, cx - kr, cy - kr + 2.5f, kr * 2.0f, kr * 2.0f);

            Gdiplus::LinearGradientBrush bezel(
                Gdiplus::PointF(cx - kr, cy - kr), Gdiplus::PointF(cx + kr, cy + kr),
                Gdiplus::Color(255, 235, 238, 242), Gdiplus::Color(255, 76, 80, 88));
            g.FillEllipse(&bezel, cx - kr, cy - kr, kr * 2.0f, kr * 2.0f);

            float cr = kr - 2.3f;
            Gdiplus::LinearGradientBrush padBrush(
                Gdiplus::PointF(cx - cr, cy - cr), Gdiplus::PointF(cx + cr, cy + cr),
                isSelected ? Gdiplus::Color(255, 58, 64, 72) : Gdiplus::Color(255, 34, 37, 42),
                isSelected ? Gdiplus::Color(255, 28, 31, 36) : Gdiplus::Color(255, 18, 20, 24));
            g.FillEllipse(&padBrush, cx - cr, cy - cr, cr * 2.0f, cr * 2.0f);

            if (isSelected) {
                Gdiplus::Pen activeRing(mc, 1.3f);
                g.DrawEllipse(&activeRing, cx - cr + 0.8f, cy - cr + 0.8f, (cr - 0.8f) * 2.0f, (cr - 0.8f) * 2.0f);
                Gdiplus::SolidBrush centerDot(mc);
                g.FillEllipse(&centerDot, cx - 3.2f, cy - 3.2f, 6.4f, 6.4f);
            } else {
                Gdiplus::SolidBrush dimDot(Gdiplus::Color(255, 65, 70, 78));
                g.FillEllipse(&dimDot, cx - 2.5f, cy - 2.5f, 5.0f, 5.0f);
            }

            Gdiplus::RectF lRect(cx - 46.0f, cy + 23.0f, 92.0f, 13.0f);
            g.DrawString(btnNames[b], -1, &labelFont, lRect, &centerFormat, isSelected ? &titleBrush : &labelBrush);
        }

        float mixPos = static_cast<float>(engine.getParamNormalized(HithandReverb::kMix));
        float mcx = mixBounds.X + mixBounds.Width * 0.5f;
        float mcy = mixBounds.Y + mixBounds.Height * 0.5f;

        const int mixLeds = 21;
        float mLedR = 23.0f;
        Gdiplus::Color mixCol(255, 124, 200, 255);
        for (int i = 0; i < mixLeds; ++i) {
            float norm = (float)i / (float)(mixLeds - 1);
            float ang = startAng + norm * (endAng - startAng);
            bool lit = (norm <= mixPos + 0.01f);
            float lx = mcx + mLedR * std::sin(ang);
            float ly = mcy - mLedR * std::cos(ang);

            if (lit) {
                Gdiplus::SolidBrush glow(Gdiplus::Color(85, mixCol.GetR(), mixCol.GetG(), mixCol.GetB()));
                g.FillEllipse(&glow, lx - 3.0f, ly - 3.0f, 6.0f, 6.0f);
                Gdiplus::SolidBrush core(mixCol);
                g.FillEllipse(&core, lx - 1.6f, ly - 1.6f, 3.2f, 3.2f);
            } else {
                Gdiplus::SolidBrush offBrush(Gdiplus::Color(255, 34, 37, 41));
                g.FillEllipse(&offBrush, lx - 1.3f, ly - 1.3f, 2.6f, 2.6f);
            }
        }

        float mkr = 16.5f;
        Gdiplus::SolidBrush mShadow(Gdiplus::Color(140, 0, 0, 0));
        g.FillEllipse(&mShadow, mcx - mkr, mcy - mkr + 2.5f, mkr * 2.0f, mkr * 2.0f);

        Gdiplus::LinearGradientBrush mBevel(
            Gdiplus::PointF(mcx - mkr, mcy - mkr), Gdiplus::PointF(mcx + mkr, mcy + mkr),
            Gdiplus::Color(255, 245, 247, 250), Gdiplus::Color(255, 80, 84, 92));
        g.FillEllipse(&mBevel, mcx - mkr, mcy - mkr, mkr * 2.0f, mkr * 2.0f);

        float mcr = mkr - 2.2f;
        Gdiplus::LinearGradientBrush mCap(
            Gdiplus::PointF(mcx - mcr, mcy - mcr), Gdiplus::PointF(mcx + mcr, mcy + mcr),
            Gdiplus::Color(255, 232, 235, 240), Gdiplus::Color(255, 152, 158, 168));
        g.FillEllipse(&mCap, mcx - mcr, mcy - mcr, mcr * 2.0f, mcr * 2.0f);

        float curAng = startAng + mixPos * (endAng - startAng);
        float px1 = mcx + (mcr * 0.28f) * std::sin(curAng);
        float py1 = mcy - (mcr * 0.28f) * std::cos(curAng);
        float px2 = mcx + (mcr * 0.88f) * std::sin(curAng);
        float py2 = mcy - (mcr * 0.88f) * std::cos(curAng);
        Gdiplus::Pen ptrPen(Gdiplus::Color(255, 28, 30, 34), 2.0f);
        ptrPen.SetStartCap(Gdiplus::LineCapRound);
        ptrPen.SetEndCap(Gdiplus::LineCapRound);
        g.DrawLine(&ptrPen, px1, py1, px2, py2);

        Gdiplus::RectF mlRect(mcx - 34.0f, mcy + 23.0f, 68.0f, 13.0f);
        g.DrawString(L"MIX", -1, &labelFont, mlRect, &centerFormat, &labelBrush);

        float barW = 12 * 6.0f + 11 * 2.5f;
        float leftBarX = mcx - 46.0f - barW;
        float rightBarX = mcx + 46.0f;
        float barY = mcy - 2.5f;

        drawLedBar(g, leftBarX, barY, engine.getEchoLevelDb(), true, Gdiplus::Color(255, 196, 155, 255));
        drawLedBar(g, rightBarX, barY, engine.getTailLevelDb(), false, Gdiplus::Color(255, 124, 200, 255));

        Gdiplus::RectF lBarLbl(leftBarX, barY + 9.0f, barW, 12.0f);
        g.DrawString(L"ECHO / DELAY", -1, &subFont, lBarLbl, &centerFormat, &labelBrush);

        Gdiplus::RectF rBarLbl(rightBarX, barY + 9.0f, barW, 12.0f);
        g.DrawString(L"REVERB TAIL", -1, &subFont, rBarLbl, &centerFormat, &labelBrush);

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
            for (int b = 0; b < 3; ++b) {
                if (self->btnBounds[b].Contains(x, y)) {
                    double nv = (b == 0) ? 0.0 : ((b == 1) ? 0.5 : 1.0);
                    self->engine.setParamNormalized(HithandReverb::kSpaceMode, nv);
                    if (self->onParamEvent) {
                        self->onParamEvent(HithandReverb::kSpaceMode, nv, 0);
                        self->onParamEvent(HithandReverb::kSpaceMode, nv, 1);
                        self->onParamEvent(HithandReverb::kSpaceMode, nv, 2);
                    }
                    InvalidateRect(hWnd, nullptr, FALSE);
                    return 0;
                }
            }
            if (self->mixBounds.Contains(x, y)) {
                self->draggingMix = true;
                self->dragStartY = (short)HIWORD(lParam);
                self->dragStartVal = self->engine.getParamNormalized(HithandReverb::kMix);
                SetCapture(hWnd);
                if (self->onParamEvent) self->onParamEvent(HithandReverb::kMix, self->dragStartVal, 0);
            }
            return 0;
        }
        case WM_MOUSEMOVE: {
            if (self->draggingMix) {
                int curY = (short)HIWORD(lParam);
                double sens = (GetKeyState(VK_SHIFT) & 0x8000) ? 0.0015 : 0.0055;
                double delta = (self->dragStartY - curY) * sens;
                double nv = std::clamp(self->dragStartVal + delta, 0.0, 1.0);
                self->engine.setParamNormalized(HithandReverb::kMix, nv);
                if (self->onParamEvent) self->onParamEvent(HithandReverb::kMix, nv, 1);
                InvalidateRect(hWnd, nullptr, FALSE);
            }
            return 0;
        }
        case WM_LBUTTONUP: {
            if (self->draggingMix) {
                double nv = self->engine.getParamNormalized(HithandReverb::kMix);
                self->draggingMix = false;
                ReleaseCapture();
                if (self->onParamEvent) self->onParamEvent(HithandReverb::kMix, nv, 2);
            }
            return 0;
        }
        case WM_LBUTTONDBLCLK: {
            float x = (float)(short)LOWORD(lParam);
            float y = (float)(short)HIWORD(lParam);
            if (self->mixBounds.Contains(x, y)) {
                double def = HithandReverb::defaultNorm(HithandReverb::kMix);
                self->engine.setParamNormalized(HithandReverb::kMix, def);
                if (self->onParamEvent) {
                    self->onParamEvent(HithandReverb::kMix, def, 0);
                    self->onParamEvent(HithandReverb::kMix, def, 1);
                    self->onParamEvent(HithandReverb::kMix, def, 2);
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
#endif

