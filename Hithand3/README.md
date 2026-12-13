# Hithand3 — Etalonomizer (Master & Translation Analyzer VST3)

**Hithand3 (Etalonomizer)** is a free, open-source, zero-latency psychoacoustic mixing & mastering analyzer (VST3) designed by **Dwane Kimbrough** (`HITHAND AUDIO`). Built from the ground up in pure C++17 with zero third-party runtime dependencies, it translates complex spectral, phase, dynamic, and groove metrics into an intuitive 10-ring LED console matrix.

Instead of distracting real-time FFT curves, **Hithand3** evaluates how your mix translates across consumer playback systems—from smartphone speakers and budget Bluetooth units to club sound systems and studio monitors.

## Key Features & Architecture

* **10-Ring Directional LED Matrix:**
  * **Top Module (Tonal & Translation):** `SUB 40Hz` (20–60 Hz foundation), `BT-PUNCH` (60–180 Hz small-speaker bass translation), `WARMTH` (180–550 Hz body vs. boxiness), `PRESENCE` (2.0–4.8 kHz ear-fatigue threshold), and `SILK AIR` (8–16 kHz high-frequency air, resilient to lossy codecs).
  * **Middle Module (Space, Dynamics & Entrainment):** `MONO SAFE` (L/R phase correlation), `LOW MONO` (sub-130 Hz center focus vs. stereo width), `PUNCH` (Crest Factor peak-to-RMS density), `HYPNOSIS` (low-frequency envelope modulation depth at 0.4 Hz and 2.1 Hz), and `LOUDNESS` (ITU-R BS.1770 K-weighted LUFS target matching).
* **Intuitive Color & Direction System:**
  * **Ice Blue (Full Ring + Center Dot):** Optimal commercial balance.
  * **Green / Yellow / Red (`-` Sign, Partial Left Arc):** Energy deficit or narrow stereo image—boost or widen the corresponding band.
  * **Yellow / Red (`+` Sign, Right Overload Arc):** Excess energy, low-end stereo smear, phase cancellation, or over-limiting—attenuate or tighten.
* **Master Summation & Reference Capture:**
  * **Target Selector:** Switch between `STREAM (-14 LUFS)`, `CLUB (-9 LUFS)`, and `LOUD (-7 LUFS)`.
  * **ETALON MATCH LCD:** Combines all 10 metrics into a single `0%–100%` score (`LOCKED` above `82%`).
  * **CAPTURE / RESET:** Capture a live 2.5-second acoustic fingerprint from any reference track (`REF ON`), or press `RESET` to restore the built-in studio target.

## Installation (Windows x64)

### Option 1: One-Click Installer (Recommended)
1. Download **`Hithand3_Setup.exe`** from the **Releases** page.
2. Run it and confirm the Windows administrator prompt—the plugin installs automatically to `C:\Program Files\Common Files\VST3\`.
3. Rescan plugins in your DAW (**Reaper, FL Studio, Ableton Live, Cubase, Studio One, Bitwig**).

### Option 2: Manual Installation
1. Extract **`Hithand3.vst3`** from the release archive.
2. Copy the **`Hithand3.vst3`** bundle folder into `C:\Program Files\Common Files\VST3\`.

## Building from Source

Requires Windows 10/11 (x64), Visual Studio 2022 (Desktop development with C++), and CMake 3.15+:

```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

## License & Credits

* **Created by:** Dwane Kimbrough (`HITHAND AUDIO`)
* **License:** Released under the [MIT License](https://opensource.org). Free for personal and commercial music production.
* *VST is a trademark of Steinberg Media Technologies GmbH.*
