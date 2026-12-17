# HitHand Audio™

**Zero-latency, pure C++17 boutique VST3 audio plugins engineered for modern mixing, vocal production, and mastering translation.**

**Author:** Dwane Kimbrough (`dwfirst`)  
**Status:** Active Release (`v1.0`) · Windows x64 / macOS Universal (VST3)

[![Download Latest Release](https://img.shields.io/github/v/release/dwfirst/HitHand-Audio?style=for-the-badge&label=Download%20Latest&color=brightgreen)](https://github.com/dwfirst/HitHand-Audio/releases/latest) [![Total Downloads](https://img.shields.io/github/downloads/dwfirst/HitHand-Audio/total?style=for-the-badge&color=blue)](https://github.com/dwfirst/HitHand-Audio/releases/latest)

[![Plugins](https://img.shields.io/badge/Plugins-Suite-2ea44f?style=flat-square)](#plugin-suite) [![Windows](https://img.shields.io/badge/Install-Windows_x64-0078D6?style=flat-square&logo=windows&logoColor=white)](#installation-windows-x64) [![macOS](https://img.shields.io/badge/Install-macOS_Universal-000000?style=flat-square&logo=apple&logoColor=white)](#installation-macos-universal) [![Build](https://img.shields.io/badge/Build-From_Source-555555?style=flat-square&logo=cmake&logoColor=white)](#building-from-source-windows-x64) [![Donate](https://img.shields.io/badge/Support-Crypto-F7931A?style=flat-square&logo=bitcoin&logoColor=white)](#support-the-project)

---

## Philosophy

Most modern audio plugins are bloated with heavy frameworks, background telemetry, cloud DRM, and high CPU overhead. **HitHand Audio** is built from the ground up in **pure C++17** with **zero third-party runtime dependencies**—delivering instant load times, alias-free DSP, tactile analog ergonomics, and complete system autonomy.

* **Zero Latency:** Real-time tracking and mixing without lookahead delay.
* **No Bloat / No DRM:** Portable `.vst3` bundles and lightweight one-click installers—no iLok, no background services.
* **Console Ergonomics:** Machined-aluminum rotary controls, color-coded LED rings, `Shift + Drag` micro-tuning, mouse-wheel support, and double-click reset across the entire suite.

---

## Plugin Suite

| Plugin | Category | Core Architecture | Status |
| :--- | :--- | :--- | :--- |
| **[Hithand1](./Hithand1)** | Console Channel Strip | 4-Band Pre-EQ ➔ Optical Tube Compressor ➔ 8-Band Post-EQ ➔ 4x Oversampled Class-A Tube Saturator | [![v1.0](https://img.shields.io/badge/Release-v1.0-brightgreen?style=flat-square)](https://github.comdwfirst/HitHand-Audio/releases/tag/v1.0.0) |
| **[Hithand2](./Hithand2)** | Vocal Space & Reverb | 580 Hz HPF ➔ Sand Shimmer Exciter ➔ 4-Stage All-Pass ➔ 8-Ch Hadamard FDN + Smart Auto-Ducking | [![v1.0](https://img.shields.io/badge/Release-v1.0-brightgreen?style=flat-square)](https://github.comdwfirst/HitHand-Audio/releases/tag/v1.0.0) |
| **[Hithand3](./Hithand3)** | Master & Translation Analyzer | 10-Ring Psychoacoustic LED Matrix, Stereo/Mono Safety, Groove Entrainment & Reference Fingerprint Capture | [![v1.0](https://img.shields.io/badge/Release-v1.0-brightgreen?style=flat-square)](https://github.comdwfirst/HitHand-Audio/releases/tag/v1.0.0) |

---

## Quick Overview

### 1. [Hithand1](./Hithand1) — Analog-Modeled Console Channel Strip
A focused vocal and mix channel strip with a complementary split-EQ grid (`45 Hz–5.5 kHz` surgical Pre-EQ + `30 Hz–14.5 kHz` musical Post-EQ), program-dependent optical leveling, 4x polyphase oversampled asymmetric tube saturation, and an ITU-R BS.1770 K-weighted LUFS meter.

### 2. [Hithand2](./Hithand2) — Glossy R&B Vocal Space & Reverb
A stereo vocal reverberator featuring three curated spaces (**Silk Plate**, **Velvet Hall**, **Sand Cloud**), built-in low-end mud filtering (`580 Hz`), high-frequency air excitation, and automatic dry-vocal ducking that keeps lead vocals upfront.

### 3. [Hithand3](./Hithand3) — Etalonomizer (Master & Translation Analyzer)
A psychoacoustic mix & mastering analyzer that replaces distracting FFT graphs with a 10-ring directional LED matrix—evaluating playback translation across smartphones, Bluetooth speakers, clubs, and studio monitors, complete with a 2.5-second live reference capture engine.

---

## Installation (Windows x64)

1. Download the one-click installers (`Hithand1_Setup.exe`, `Hithand2_Setup.exe`, `Hithand3_Setup.exe`) or portable `.zip` archives from the **[Releases](https://github.com)** page.
2. Run the setup executable, or manually extract the `.vst3` bundles into:
   ```text
   C:\Program Files\Common Files\VST3\
   ```
3. Rescan plugins in your DAW (**Reaper, FL Studio, Ableton Live, Cubase, Studio One, Bitwig**).

---

## Installation (macOS Universal)

Download `Hithand1_macOS.pkg`, `Hithand2_macOS.pkg`, or `Hithand3_macOS.pkg` from [**Releases**](https://github.com/dwfirst/HitHand-Audio/releases/latest). Each installer places the corresponding `.vst3` bundle in:

```text
/Library/Audio/Plug-Ins/VST3/
```

After installation, rescan plugins in your DAW. The packages contain universal binaries for both Apple Silicon and Intel Macs.

---

## Building from Source (Windows x64)

### Requirements
* Windows 10/11 (x64)
* Visual Studio 2022 (*Desktop development with C++* workload)
* CMake 3.15+

### Build Commands
```powershell
git clone https://github.com/dwfirst/HitHand-Audio.git

cd HitHand-Audio\Hithand1 # (or Hithand2 / Hithand3)
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```
The compiled `.vst3` bundle will be generated inside `build\Release\`.

---

## Repository Structure

```text
HitHand-Audio/
├── Hithand1/          # Console Channel Strip (src/, CMakeLists.txt, README.md)
├── Hithand2/          # R&B Vocal Space & Reverb (src/, CMakeLists.txt, README.md)
├── Hithand3/          # Etalonomizer Translation Analyzer (src/, CMakeLists.txt, build.bat, README.md)
├── .gitignore         # Build artifacts & local scratch exclusions
├── LICENSE            # MIT License
└── README.md          # Suite overview & documentation
```


---

## Support the Project

**HitHand Audio™** plugins are 100% free and open-source. If they help your mixes and workflow, you can support independent development:

* **Bitcoin (BTC — Native Bitcoin Network ONLY):**  
  `bc1qqy8h89ptfxsvnaxtzgjlj0rhdq8x4rph20m9he`
* **Ethereum (ETH — Ethereum Mainnet ONLY):**  
  `0x8cBbafc63B9462164229174467aC7735eA5FE870`

> ⚠️ **Network Notice:** Please send funds **only via their native networks** (Bitcoin Mainnet for BTC, Ethereum Mainnet for ETH). Transfers via other networks (BEP-20, TRC-20, etc.) are not supported and will be lost.

---

## Acknowledgments

* **Concept, DSP Architecture, Sonic Tuning & Validation:** Dwane Kimbrough (`dwfirst`).
* **AI Coding Collaboration:** Developed with iterative code generation and refactoring assistance from AI tools. Every DSP algorithm, UI component, and audio threshold was reviewed, compiled, and aurally validated in real DAW sessions by the author.
* *VST is a trademark of Steinberg Media Technologies GmbH.*

---

## License & Brand

Copyright © 2026 **Dwane Kimbrough** (`dwfirst`).

* **Source Code:** Released under the [MIT License](./LICENSE). Free for personal and commercial music production.
* **Brand & Trademarks:** The brand name **HitHand Audio™** and product names (**Hithand1**, **Hithand2**, **Hithand3**) belong to the author. Please use a distinct project name if distributing modified forks.


