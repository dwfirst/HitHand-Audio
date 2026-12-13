
Hithand1 — Analog-Modeled Console Channel Strip (VST3)

Hithand1 is a zero-latency, boutique console channel strip engineered for modern mixing and vocal production. Designed by Dwane Kimbrough (HITHAND AUDIO) around the tactile "set-and-forget" philosophy of classic analog studio hardware, it unites a custom dual-stage proportional-Q equalizer, a smooth optical tube-style compressor, and a Class-A asymmetric tube saturator into a focused, distraction-free console.
Built from the ground up in pure C++17 with zero third-party runtime dependencies, Hithand1 delivers pristine, alias-free audio processing, instant load times, ultra-low CPU overhead, and complete system autonomy—no background services, no iLok, and no cloud telemetry.

Why Hithand1? (Signature Sound & Engineering)

• Custom Complementary Frequency Grid: Unlike generic equalizers, Hithand1 splits equalization into two specialized, non-overlapping stages—a 4-band surgical Pre-EQ to clean up resonances before dynamics, and an 8-band musical Post-EQ with shifted centers to sculpt weight, warmth, and air after compression.
• Pristine, Alias-Free Signal Path: Every filter runs in high-precision floating-point math with zero latency, while the nonlinear Class-A tube stage operates at 4x internal oversampling (polyphase IIR Butterworth filtering) with active DC-offset compensation—delivering rich even-order harmonics without digital harshness.
• Tactile Console Ergonomics: Machined-aluminum rotary controls with color-coded LED rings, dedicated per-module ON/OFF bypass switches for instant A/B comparison, a 12-segment optical gain-reduction bar, and a circular output meter featuring an ITU-R BS.1770 K-weighted LUFS monochrome LCD readout.

Signal Flow & Controls
[Input] ──▶ [Pre-EQ (4-Band)] ──▶ [Opto-Compressor] ──▶ [Post-EQ (8-Band)] ──▶ [Tube Saturator] ──▶ [Output]

Показать код
Скачать диаграмму в формате SVG
1. PRE-EQ (4-Band Proportional-Q Shaping)
	• Fixed Frequencies: 45 Hz, 180 Hz, 600 Hz, 5.5 kHz (±12 dB, 1-octave bandwidth / Q ≈ 1.41).
	• Role: Subtractive cleanup and tonal balancing prior to compression—preventing low-end buildup or harsh midrange peaks from triggering unwanted gain reduction.
2. OPTO COMPRESSOR (Optical Tube Dynamics)
	• Controls: Threshold (-40 to 0 dB), Ratio (1.5:1 to 10:1), Attack (0.5 to 100 ms), Release (50 to 1500 ms), plus a 12-LED Gain Reduction meter.
	• Role: Inspired by classic optical leveling amplifiers, featuring an 8 dB soft knee and a program-dependent dual-stage release curve that glues vocals, bass, and buses smoothly without pumping.
3. POST-EQ (8-Band Musical Sculpting)
	• Fixed Frequencies: 30 Hz, 100 Hz, 230 Hz, 650 Hz, 1 kHz, 2.2 kHz, 7.1 kHz, 14.5 kHz (±12 dB, 1-octave bandwidth / Q ≈ 1.41).
	• Role: Broad, phase-coherent tonal sculpting after compression—adding sub-weight, chest warmth, vocal presence, and silky top-end air.
4. TUBE SATURATOR (4x Oversampled Class-A Stage)
	• Controls: Input (0 to +24 dB drive), Output (-24 to +12 dB trim), paired with a 24-LED peak ring and central LUFS display.
	• Role: Asymmetric vacuum-tube transfer curve running at 4x oversampling to impart analog density and gentle peak rounding.

Console Shortcuts & Workflow

• Independent ON Switches: Each of the four modules features a dedicated ON/OFF bypass button in its bottom-left corner (fully automatable in your DAW).
• Fine Adjustment: Hold Shift while dragging any knob for precision micro-adjustments.
• Mouse Wheel: Hover over any control and scroll to adjust smoothly.
• Instant Reset: Double-click any knob to reset it to its default neutral position.

Installation (Windows x64)

Run **`Hithand1_Setup.exe`** for one-click installation, or install the portable `.vst3` bundle manually:
1. Download the Hithand1.vst3 bundle folder (or extract it from the release .zip archive).
2. Copy the entire Hithand1.vst3 folder into your system VST3 directory:text
C:\Program Files\Common Files\VST3\
(Alternatively, for a single user without administrator privileges: %LOCALAPPDATA%\Programs\Common\VST3\)
3. Open your DAW (Reaper, FL Studio, Ableton Live, Cubase, Studio One, Bitwig) and run a plugin rescan.
4. Insert Hithand1 on any track or bus (found under VST3 / HithandAudio or categories EQ / Dynamics).

Building from Source (Windows x64)


Requirements

• Windows 10/11 (x64)
• Visual Studio 2022 (with Desktop development with C++ workload)
• CMake 3.15+

Build Commands

powershell
git clone https://github.com/dwfirst/HitHand-Audio.git
cd Hithand1
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
Используйте код с осторожностью.
The compiled binary will be generated at build\Release\Hithand1.vst3.

License & Credits

• Design & Concept: Dwane Kimbrough (HITHAND AUDIO)
• License: Released under the [MIT License](../LICENSE). Free for personal and commercial music production.
• VST is a trademark of Steinberg Media Technologies GmbH.


