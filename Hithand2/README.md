# Hithand2 — Glossy R&B Vocal Space & Reverb (VST3)

**Hithand2** is a free, open-source, zero-latency stereo reverberator engineered specifically for upfront R&B, pop, and modern vocal production. Designed by **Dwane Kimbrough** (`HITHAND AUDIO`), it packs an entire studio vocal-send chain—high-pass filtering, harmonic high-frequency shimmer excitation, 4-stage All-Pass diffusion, 8-channel modulated Hadamard FDN tank, and automatic dry-vocal ducking—into a distraction-free two-module console.

Built from the ground up in pure C++17 with zero third-party runtime dependencies, **Hithand2** delivers lush, silky vocal tails without muddying low-end warmth or pushing the lead vocal back in the mix.

## Key Features & Architecture

* **Three Curated Vocal Spaces:**
  * **SILK PLATE:** Bright, dense, fast-blooming plate (~2.4s decay, 85 ms pre-delay) for verses and rhythmic vocals.
  * **VELVET HALL:** Deep, wide, enveloping studio hall (~4.2s decay, 110 ms pre-delay) for choruses and ballads.
  * **SAND CLOUD:** Expansive, airy cloud (~6.5s decay, 130 ms pre-delay) with enhanced high-frequency shimmer for ad-libs, falsetto, and sustained notes.
* **Built-In Vocal Clarity Chain:**
  * **12 dB/oct Input HPF (580 Hz):** Keeps chest resonances and low-end mud completely out of the reverb tail.
  * **High-Frequency Sand Exciter & 4-Stage All-Pass Diffuser:** Imparts silky analog air while eliminating metallic ringing on sharp consonants.
  * **Smart Auto-Ducking:** Dynamically attenuates the wet tail while the vocalist sings and blooms smoothly into pauses.
* **Tactile Console Metering:**
  * **Active Space Input Ring:** 21-LED circular meter around the selected space button showing real-time input drive.
  * **Dual Return Meters:** Dedicated 12-segment horizontal LED bars for **ECHO / DELAY** (pre-delay energy) and **REVERB TAIL** (wet decay), paired with a smooth quadratic **MIX** control.

## Shortcuts

* **Fine Tuning:** Hold `Shift + Drag` on the `MIX` knob for precision micro-adjustments.
* **Mouse Wheel:** Hover over `MIX` and scroll smoothly.
* **Instant Reset:** Double-click the `MIX` knob to reset to default (`18%`).

## Installation (Windows x64)

### Option 1: One-Click Installer (Recommended)
1. Download **`Hithand2_Setup.exe`** from the **Releases** page.
2. Run it and confirm the Windows administrator prompt—the plugin will automatically install to `C:\Program Files\Common Files\VST3\`.
3. Rescan plugins in your DAW (**Reaper, FL Studio, Ableton Live, Cubase, Studio One, Bitwig**).

### Option 2: Manual Installation
1. Download **`Hithand2_v1.0_Win64.zip`** from the **Releases** page and extract it.
2. Copy the **`Hithand2.vst3`** folder into `C:\Program Files\Common Files\VST3\`.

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

