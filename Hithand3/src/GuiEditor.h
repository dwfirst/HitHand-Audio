#pragma once
#if defined(__APPLE__)
#include "MacGuiEditor.h"
namespace HithandEtalonGui {
using ConsoleView = HithandMacGui::ConsoleView<HithandEtalon::Engine>;
}
#endif
#else
#if defined(__APPLE__)
#include "MacGuiEditor.h"
namespace HithandEtalonGui {
using ConsoleView = HithandMacGui::ConsoleView<HithandEtalon::Engine>;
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
#include <cstring>
#include <cwchar>
#include <functional>
#include <algorithm>
#include "Vst3Core.h"
#include "EtalonEngine.h"

namespace HithandEtalonGui {

class ConsoleView : public Vst3::IPlugView {
public:
    using ParamCallback = std::function<void(int, double, int)>;

    ConsoleView(HithandEtalon::Engine& eng, ParamCallback cb)
        : engine(eng), onParamEvent(std::move(cb)) {
        initLayout();
    }

    ~ConsoleView() { removed(); }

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
        if (--refCount == 0) { delete this; return 0; }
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
        wc.lpszClassName = L"Hithand3EtalonConsoleClass";
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.style = CS_DBLCLKS;
        RegisterClassExW(&wc);

        hwnd = CreateWindowExW(0, L"Hithand3EtalonConsoleClass", L"Hithand3",
            WS_CHILD | WS_VISIBLE, 0, 0, kWidth, kHeight,
            static_cast<HWND>(parent), nullptr, wc.hInstance, this);
        if (hwnd) SetTimer(hwnd, 1, 33, nullptr);
        return hwnd ? Vst3::kResultOk : Vst3::kResultFalse;
    }

    Vst3::tresult SMTG_API removed() override {
        if (hwnd) { KillTimer(hwnd, 1); DestroyWindow(hwnd); hwnd = nullptr; }
        if (gdiToken) { Gdiplus::GdiplusShutdown(gdiToken); gdiToken = 0; }
        return Vst3::kResultOk;
    }

    Vst3::tresult SMTG_API onWheel(float) override { return Vst3::kResultFalse; }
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
        r->right = r->left + kWidth; r->bottom = r->top + kHeight;
        return Vst3::kResultOk;
    }
    void repaint() { if (hwnd) InvalidateRect(hwnd, nullptr, FALSE); }
private:
    static constexpr int kWidth = 580;
    static constexpr int kHeight = 316;
    Vst3::uint32 refCount = 1;
    HWND hwnd = nullptr;
    ULONG_PTR gdiToken = 0;
    Vst3::IPlugFrame* plugFrame = nullptr;
    HithandEtalon::Engine& engine;
    ParamCallback onParamEvent;

    std::array<Gdiplus::PointF, 10> ringCenters;
    std::array<Gdiplus::RectF, 3> targetBtns;
    Gdiplus::RectF captureBtn;
    Gdiplus::RectF resetBtn;
    Gdiplus::PointF masterCenter;

    void initLayout() {
        const float margin = 12.0f;
        const float gap = 8.0f;
        float modW = kWidth - margin * 2.0f;
        float modH = (kHeight - margin * 2.0f - gap * 2.0f) / 3.0f;

        float innerX = margin + 20.0f;
        float innerW = modW - 40.0f;
        for (int row = 0; row < 2; ++row) {
            float cy = margin + row * (modH + gap) + 18.0f + (modH - 30.0f) * 0.5f;
            for (int col = 0; col < 5; ++col) {
                float cx = innerX + (col + 0.5f) * (innerW / 5.0f);
                ringCenters[row * 5 + col] = Gdiplus::PointF(cx, cy);
            }
        }

        float botModY = margin + 2.0f * (modH + gap);
        float botCy = botModY + 18.0f + (modH - 32.0f) * 0.5f;
        for (int i = 0; i < 3; ++i) {
            float bx = margin + 36.0f + i * 50.0f;
            targetBtns[i] = Gdiplus::RectF(bx - 15.0f, botCy - 15.0f, 30.0f, 30.0f);
        }
        masterCenter = Gdiplus::PointF(kWidth * 0.5f - 8.0f, botCy);
        captureBtn = Gdiplus::RectF(kWidth - margin - 94.0f, botCy - 15.0f, 30.0f, 30.0f);
        resetBtn   = Gdiplus::RectF(kWidth - margin - 46.0f, botCy - 15.0f, 30.0f, 30.0f);
    }

    static Gdiplus::Color getZoneColor(int sev) {
        switch (sev) {
            case 0:  return Gdiplus::Color(255, 130, 218, 255); // ледно-голубой (идеал)
            case 1:  return Gdiplus::Color(255, 95,  228, 148); // еленый (легкое отклонение)
            case 2:  return Gdiplus::Color(255, 255, 200, 82);  // елтый (заметный перекос)
            default: return Gdiplus::Color(255, 255, 82,  82);  // расный (грязь / перегруз)
        }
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

    void drawDirectionalRing(Gdiplus::Graphics& g, float cx, float cy, float radius,
                             int numLeds, HithandEtalon::RingState st, bool active) {
        const float startAng = -2.3561945f;
        const float endAng   =  2.3561945f;
        Gdiplus::Color cyan = getZoneColor(0);
        Gdiplus::Color sevCol = getZoneColor(st.severity);

        for (int l = 0; l < numLeds; ++l) {
            float norm = (float)l / (float)(numLeds - 1);
            float ang = startAng + norm * (endAng - startAng);
            float lx = cx + radius * std::sin(ang);
            float ly = cy - radius * std::cos(ang);

            bool lit = false;
            Gdiplus::Color ledCol = cyan;
            if (active) {
                if (st.dir == 0) {
                    lit = true;
                    ledCol = cyan;
                } else if (st.dir < 0) {
                    // едобор: горит только левая часть дуги цветом отклонения
                    lit = (norm <= st.fill + 0.01f);
                    ledCol = sevCol;
                } else {
                    // еребор: основная дуга голубая, правый хвост горит желтым/красным перегрузом
                    lit = true;
                    ledCol = (norm >= (1.0f - st.fill)) ? sevCol : cyan;
                }
            }

            if (lit) {
                Gdiplus::SolidBrush glow(Gdiplus::Color(85, ledCol.GetR(), ledCol.GetG(), ledCol.GetB()));
                g.FillEllipse(&glow, lx - 3.0f, ly - 3.0f, 6.0f, 6.0f);
                Gdiplus::SolidBrush core(ledCol);
                g.FillEllipse(&core, lx - 1.6f, ly - 1.6f, 3.2f, 3.2f);
            } else {
                Gdiplus::SolidBrush offBrush(Gdiplus::Color(255, 34, 37, 41));
                g.FillEllipse(&offBrush, lx - 1.3f, ly - 1.3f, 2.6f, 2.6f);
            }
        }
    }

    void drawTactileButton(Gdiplus::Graphics& g, Gdiplus::RectF b, bool isSelected, Gdiplus::Color col) {
        float cx = b.X + b.Width * 0.5f;
        float cy = b.Y + b.Height * 0.5f;
        float kr = b.Width * 0.5f;
        Gdiplus::SolidBrush shadow(Gdiplus::Color(140, 0, 0, 0));
        g.FillEllipse(&shadow, cx - kr, cy - kr + 2.0f, kr * 2.0f, kr * 2.0f);

        Gdiplus::LinearGradientBrush bezel(
            Gdiplus::PointF(cx - kr, cy - kr), Gdiplus::PointF(cx + kr, cy + kr),
            Gdiplus::Color(255, 235, 238, 242), Gdiplus::Color(255, 76, 80, 88));
        g.FillEllipse(&bezel, cx - kr, cy - kr, kr * 2.0f, kr * 2.0f);

        float cr = kr - 2.2f;
        Gdiplus::LinearGradientBrush padBrush(
            Gdiplus::PointF(cx - cr, cy - cr), Gdiplus::PointF(cx + cr, cy + cr),
            isSelected ? Gdiplus::Color(255, 58, 64, 72) : Gdiplus::Color(255, 34, 37, 42),
            isSelected ? Gdiplus::Color(255, 28, 31, 36) : Gdiplus::Color(255, 18, 20, 24));
        g.FillEllipse(&padBrush, cx - cr, cy - cr, cr * 2.0f, cr * 2.0f);

        if (isSelected) {
            Gdiplus::Pen activeRing(col, 1.3f);
            g.DrawEllipse(&activeRing, cx - cr + 0.8f, cy - cr + 0.8f, (cr - 0.8f) * 2.0f, (cr - 0.8f) * 2.0f);
            Gdiplus::SolidBrush dot(col);
            g.FillEllipse(&dot, cx - 2.8f, cy - 2.8f, 5.6f, 5.6f);
        } else {
            Gdiplus::SolidBrush dimDot(Gdiplus::Color(255, 65, 70, 78));
            g.FillEllipse(&dimDot, cx - 2.2f, cy - 2.2f, 4.4f, 4.4f);
        }
    }
    void drawLcdBox(Gdiplus::Graphics& g, float cx, float cy, float w, float h, const wchar_t* text, const wchar_t* tag) {
        Gdiplus::RectF r(cx - w * 0.5f, cy - h * 0.5f, w, h);
        Gdiplus::SolidBrush bg(Gdiplus::Color(255, 148, 162, 152));
        Gdiplus::Pen border(Gdiplus::Color(255, 20, 22, 25), 1.2f);
        drawRoundedRect(g, r, 2.0f, &bg, &border);
        Gdiplus::Pen sh(Gdiplus::Color(70, 0, 0, 0), 1.0f);
        g.DrawLine(&sh, r.X + 1.5f, r.Y + 1.5f, r.X + r.Width - 1.5f, r.Y + 1.5f);

        Gdiplus::FontFamily mono(L"Consolas");
        Gdiplus::Font font(&mono, 11.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::SolidBrush ink(Gdiplus::Color(235, 18, 24, 20));
        Gdiplus::StringFormat fmt;
        fmt.SetAlignment(Gdiplus::StringAlignmentCenter);
        fmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        g.DrawString(text, -1, &font, r, &fmt, &ink);

        Gdiplus::FontFamily ui(L"Segoe UI");
        Gdiplus::Font tagF(&ui, 8.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::SolidBrush tagB(Gdiplus::Color(200, 214, 217, 223));
        Gdiplus::RectF tr(cx - 38.0f, cy + h * 0.5f + 2.0f, 76.0f, 11.0f);
        g.DrawString(tag, -1, &tagF, tr, &fmt, &tagB);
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

        Gdiplus::FontFamily ui(L"Segoe UI");
        Gdiplus::Font titleFont(&ui, 11.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font labelFont(&ui, 9.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font signFont(&ui, 13.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::SolidBrush titleBrush(Gdiplus::Color(255, 236, 239, 244));
        Gdiplus::SolidBrush labelBrush(Gdiplus::Color(255, 214, 217, 223));
        Gdiplus::StringFormat cFmt;
        cFmt.SetAlignment(Gdiplus::StringAlignmentCenter);
        cFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);

        const wchar_t* modTitles[3] = {
            L"HITHAND3 — ETALONOMIZER  |  TONAL & TRANSLATION",
            L"SPACE, DYNAMICS & TRANCE ENTRAINMENT",
            L"ETALON TARGET & MASTER SUMMATION"
        };
        #endif
        const float margin = 12.0f, gap = 8.0f;
        float modW = kWidth - margin * 2.0f;
        float modH = (kHeight - margin * 2.0f - gap * 2.0f) / 3.0f;

        for (int i = 0; i < 3; ++i) {
            Gdiplus::RectF r(margin, margin + i * (modH + gap), modW, modH);
            Gdiplus::LinearGradientBrush grad(Gdiplus::PointF(r.X, r.Y), Gdiplus::PointF(r.X, r.Y + r.Height),
                Gdiplus::Color(255, 74, 78, 84), Gdiplus::Color(255, 27, 29, 33));
            Gdiplus::Pen border(Gdiplus::Color(255, 28, 30, 34), 1.0f);
            drawRoundedRect(g, r, 4.0f, &grad, &border);
            Gdiplus::Pen hi(Gdiplus::Color(45, 255, 255, 255), 1.0f);
            g.DrawLine(&hi, r.X + 4.0f, r.Y + 1.0f, r.X + r.Width - 4.0f, r.Y + 1.0f);
            g.DrawString(modTitles[i], -1, &titleFont, Gdiplus::RectF(r.X, r.Y + 2.0f, r.Width, 15.0f), &cFmt, &titleBrush);

            if (i == 0) {
                Gdiplus::Font brandF(&ui, 8.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
                Gdiplus::SolidBrush brandB(Gdiplus::Color(175, 214, 217, 223));
                Gdiplus::StringFormat lFmt; lFmt.SetAlignment(Gdiplus::StringAlignmentNear); lFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
                g.DrawString(L"HITHAND AUDIO", -1, &brandF, Gdiplus::RectF(r.X + 10.0f, r.Y + 2.0f, 120.0f, 15.0f), &lFmt, &brandB);
            } else if (i == 2) {
                Gdiplus::Font credF(&ui, 8.5f, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
                Gdiplus::SolidBrush credB(Gdiplus::Color(150, 200, 204, 212));
                g.DrawString(L"BY Dwane Kimbrough", -1, &credF, Gdiplus::RectF(r.X, r.Y + r.Height - 13.0f, r.Width, 12.0f), &cFmt, &credB);
            }
        }
        const wchar_t* ringNames[10] = {
            L"SUB 40Hz", L"BT-PUNCH", L"WARMTH", L"PRESENCE", L"SILK AIR",
            L"MONO SAFE", L"LOW MONO", L"PUNCH", L"HYPNOSIS", L"LOUDNESS"
        };
        bool sig = engine.isSignalActive();
        for (int i = 0; i < 10; ++i) {
            auto st = engine.getRingState(i);
            Gdiplus::Color zCol = getZoneColor(st.severity);
            float cx = ringCenters[i].X, cy = ringCenters[i].Y;
            drawDirectionalRing(g, cx, cy, 21.0f, 21, st, sig);

            Gdiplus::SolidBrush lens(Gdiplus::Color(255, 24, 26, 30));
            g.FillEllipse(&lens, cx - 13.0f, cy - 13.0f, 26.0f, 26.0f);
            Gdiplus::Pen rim(Gdiplus::Color(255, 65, 70, 78), 1.0f);
            g.DrawEllipse(&rim, cx - 13.0f, cy - 13.0f, 26.0f, 26.0f);

            if (!sig) {
                Gdiplus::SolidBrush dim(Gdiplus::Color(255, 50, 54, 60));
                g.FillEllipse(&dim, cx - 3.5f, cy - 3.5f, 7.0f, 7.0f);
            } else if (st.dir == 0) {
                Gdiplus::SolidBrush dot(zCol);
                g.FillEllipse(&dot, cx - 3.5f, cy - 3.5f, 7.0f, 7.0f);
            } else {
                Gdiplus::SolidBrush txtB(zCol);
                const wchar_t* sym = (st.dir < 0) ? L"-" : L"+";
                g.DrawString(sym, -1, &signFont, Gdiplus::RectF(cx - 10.0f, cy - 10.5f, 20.0f, 20.0f), &cFmt, &txtB);
            }
            g.DrawString(ringNames[i], -1, &labelFont, Gdiplus::RectF(cx - 44.0f, cy + 21.0f, 88.0f, 12.0f), &cFmt, &labelBrush);
        }

        double tm = engine.getParamNormalized(HithandEtalon::kTargetMode);
        int activeMode = (tm < 0.25) ? 0 : ((tm < 0.75) ? 1 : 2);
        const wchar_t* tLabels[3] = { L"STREAM -14", L"CLUB -9", L"LOUD -7" };
        Gdiplus::Color cyanCol = getZoneColor(0);
        for (int b = 0; b < 3; ++b) {
            drawTactileButton(g, targetBtns[b], b == activeMode, cyanCol);
            float bx = targetBtns[b].X + targetBtns[b].Width * 0.5f;
            float by = targetBtns[b].Y + targetBtns[b].Height * 0.5f;
            g.DrawString(tLabels[b], -1, &labelFont, Gdiplus::RectF(bx - 26.0f, by + 16.0f, 52.0f, 11.0f), &cFmt, &labelBrush);
        }

        float match = engine.getEtalonMatch();
        int mSev = (match >= 82.0f) ? 0 : ((match >= 62.0f) ? 1 : ((match >= 40.0f) ? 2 : 3));
        HithandEtalon::RingState mState { match / 100.0f, (match >= 82.0f) ? 0 : -1, mSev };
        drawDirectionalRing(g, masterCenter.X, masterCenter.Y, 27.0f, 24, mState, sig);
        wchar_t mBuf[16] {};
        if (!sig) wcscpy_s(mBuf, L"---%"); else swprintf_s(mBuf, L"%.0f%%", match);
        drawLcdBox(g, masterCenter.X, masterCenter.Y - 2.0f, 40.0f, 16.0f, mBuf, (sig && match >= 82.0f) ? L"LOCKED" : L"ETALON");

        float lufs = engine.getLufs();
        wchar_t lBuf[16] {};
        if (!sig) wcscpy_s(lBuf, L"--.-"); else swprintf_s(lBuf, L"%.1f", lufs);
        drawLcdBox(g, masterCenter.X + 74.0f, masterCenter.Y - 2.0f, 42.0f, 16.0f, lBuf, L"LUFS");

        bool customRef = engine.isCustomRefActive();
        drawTactileButton(g, captureBtn, customRef, getZoneColor(1));
        float cx = captureBtn.X + captureBtn.Width * 0.5f, cy = captureBtn.Y + captureBtn.Height * 0.5f;
        g.DrawString(customRef ? L"REF ON" : L"CAPTURE", -1, &labelFont, Gdiplus::RectF(cx - 24.0f, cy + 16.0f, 48.0f, 11.0f), &cFmt, &labelBrush);

        drawTactileButton(g, resetBtn, false, cyanCol);
        float rx = resetBtn.X + resetBtn.Width * 0.5f, ry = resetBtn.Y + resetBtn.Height * 0.5f;
        g.DrawString(L"RESET", -1, &labelFont, Gdiplus::RectF(rx - 22.0f, ry + 16.0f, 44.0f, 11.0f), &cFmt, &labelBrush);

        Gdiplus::Graphics front(hdc);
        front.DrawImage(&backBuffer, 0, 0);
    }

    static LRESULT CALLBACK wndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        ConsoleView* self = reinterpret_cast<ConsoleView*>(GetWindowLongPtrW(hWnd, GWLP_USERDATA));
        if (msg == WM_NCCREATE) {
            self = static_cast<ConsoleView*>(reinterpret_cast<CREATESTRUCTW*>(lParam)->lpCreateParams);
            SetWindowLongPtrW(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
            return TRUE;
        }
        if (!self) return DefWindowProcW(hWnd, msg, wParam, lParam);
        if (msg == WM_TIMER && wParam == 1) { InvalidateRect(hWnd, nullptr, FALSE); return 0; }
        if (msg == WM_PAINT) { PAINTSTRUCT ps; HDC hdc = BeginPaint(hWnd, &ps); self->render(hdc); EndPaint(hWnd, &ps); return 0; }
        if (msg == WM_LBUTTONDOWN) {
            float x = (float)(short)LOWORD(lParam), y = (float)(short)HIWORD(lParam);
            for (int b = 0; b < 3; ++b) {
                if (self->targetBtns[b].Contains(x, y)) {
                    double nv = (b == 0) ? 0.0 : ((b == 1) ? 0.5 : 1.0);
                    self->engine.setParamNormalized(HithandEtalon::kTargetMode, nv);
                    if (self->onParamEvent) { self->onParamEvent(0, nv, 0); self->onParamEvent(0, nv, 1); self->onParamEvent(0, nv, 2); }
                    InvalidateRect(hWnd, nullptr, FALSE);
                    return 0;
                }
            }
            if (self->captureBtn.Contains(x, y)) {
                self->engine.captureCurrentAsReference();
                InvalidateRect(hWnd, nullptr, FALSE);
                return 0;
            }
            if (self->resetBtn.Contains(x, y)) {
                self->engine.loadFactoryTarget();
                self->engine.resetStats();
                InvalidateRect(hWnd, nullptr, FALSE);
                return 0;
            }
        }
        return DefWindowProcW(hWnd, msg, wParam, lParam);
    }
};
}
#endif

