# Tri-Pent-Tri

![Tri-Pent-Tri User Interface](docs/screenshot.png)

---

A triple-tube harmonic saturation processor inspired by classic dual-pentode/triode mastering hardware, combining a series **6U8A Pentode → 6U8A Triode** main signal path with a selectable-band parallel **12AX7 Triode** saturation circuit, global **Density** drive trim, **Calibration** voicing, and a passive **Air** shelf.

## Features

- **Series 6U8A Main Path (`Pentode` → `Triode`):** Two inverting, strictly monotonic tube stages modeled with inter-stage harmonic interaction, variable triode bias shift above 50%, and smooth dual-rail clipping.
- **Parallel 12AX7 Saturation (`Saturation`, `SAT IN`, `ALT TUBE`, `Harmonics Band`):** Fixed-drive inverting 12AX7 circuit summed ahead of the 6U8A Triode with post-tube **Low / Flat / High** band filtering and **Alt Tube** voicing (higher gain, wider bandwidth, stronger odd harmonics).
- **Calibration (`Dark` / `Norm` / `Bright`):** Input transformer and circuit voicing contour.
- **Density (`-100%` to `+100%`):** Global tube drive trim with automatic post-stage compensation.
- **Passive Air Circuit (`Air`, `AIR IN`):** Sliding-corner 1st-order high-frequency shelf for smooth top-end sheen.
- **8× Linear-Phase Oversampling:** Three-stage symmetric half-band polyphase FIR upsampling and downsampling (29 samples fixed latency) with SIMD-optimized block processing.
- **Studio Interface:** Backlit landscape analog VU meter (switchable `IN`/`OUT`), real-time vacuum tube activity indicators, on-demand editable value readouts, categorized XML preset manager (18 factory presets + user folder), toggleable hover tooltips, and proportional UI scaling (`75%`–`200%`).

## Formats

- VST3 (Linux, macOS, Windows)
- LV2 (Linux, macOS, Windows)
- AU (macOS)
- Standalone (Linux, macOS, Windows)

## Downloads & Installation

Prebuilt binaries for **Linux (`x86_64`)**, **macOS (Universal `arm64` + `x86_64`, macOS 11+)**, and **Windows (`x86_64`)** are available on the [Releases](https://github.com/HagenBarz/Tri-Pent-Tri/releases) page as `.zip` archives with matching `.sha256` checksum files.

### Linux (`x86_64`)

```bash
unzip Tri-Pent-Tri-vX.Y.Z-linux-x86_64.zip
cd Tri-Pent-Tri-vX.Y.Z-linux-x86_64
./install.sh
```

Supports `--vst3-only`, `--lv2-only`, `--uninstall`, and `sudo ./install.sh --system`.

Manual plugin folders:
- **VST3:** `~/.vst3/Haba the Jut/`
- **LV2:** `~/.lv2/`
- **Standalone:** `~/.local/bin/Tri-Pent-Tri`

### macOS (Universal `arm64` + `x86_64`)

```bash
unzip Tri-Pent-Tri-vX.Y.Z-macos-universal.zip
cd Tri-Pent-Tri-vX.Y.Z-macos-universal
./install.sh
```

Release builds are ad-hoc signed (not Apple-notarized); `./install.sh` automatically clears `com.apple.quarantine`. Use `./install.sh --uninstall` to remove.

Manual plugin folders:
- **VST3:** `~/Library/Audio/Plug-Ins/VST3/Haba the Jut/`
- **AU:** `~/Library/Audio/Plug-Ins/Components/`
- **LV2:** `~/Library/Audio/Plug-Ins/LV2/`
- **Standalone:** `/Applications/Tri-Pent-Tri.app`

### Windows (`x86_64`)

Extract `Tri-Pent-Tri-vX.Y.Z-windows-x86_64.zip` and right-click `install.bat` → **Run as administrator** (use `uninstall.bat` to remove).

Manual plugin folders:
- **VST3:** `C:\Program Files\Common Files\VST3\Haba the Jut\`
- **LV2:** `C:\Program Files\Common Files\LV2\`
- **Standalone:** `Standalone\Tri-Pent-Tri.exe`

### Verifying Checksums

```bash
# Linux
sha256sum -c Tri-Pent-Tri-vX.Y.Z-linux-x86_64.sha256

# macOS
shasum -a 256 -c Tri-Pent-Tri-vX.Y.Z-macos-universal.sha256
```

```powershell
# Windows (PowerShell)
Get-FileHash .\Tri-Pent-Tri-vX.Y.Z-windows-x86_64.zip -Algorithm SHA256
Get-Content .\Tri-Pent-Tri-vX.Y.Z-windows-x86_64.sha256
```

## Building from Source

### CMake (Recommended, Cross-Platform)

Requirements:

- CMake 3.22+
- A C++17 compiler (GCC/Clang on Linux, Xcode/Clang on macOS, MSVC on Windows)
- JUCE 9 (fetched automatically via CMake `FetchContent`, or pass a local checkout via `-DJUCE_DIR=/path/to/JUCE`)

Configure and build (Release):

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

The built plugins are written to `build/TriPentTri_artefacts/Release/`. To automatically copy plugins to your plugin directories after building (including VST3 into `.../VST3/Haba the Jut/`), add `-DPLUGIN_COPY_AFTER_BUILD=ON`.

---

## Credits & Third-Party Libraries

- **[JUCE Framework](https://juce.com/) ([GitHub](https://github.com/juce-framework/JUCE))**  
  Cross-platform C++ audio plugin and GUI framework by Raw Material Software Limited.  
  *License: GNU General Public License v3.0 (GPL-3.0) / JUCE Commercial License.*

- **[Steinberg VST3 Interface](https://www.steinberg.net/)**  
  VST is a registered trademark of Steinberg Media Technologies GmbH.

---

## License

Because this project uses the open-source edition of the **JUCE** framework, it is distributed under the **[GNU General Public License v3.0 (GPL-3.0)](LICENSE)**.

---

## Author

**Hagen Barz** – [hagenbarz.de](https://hagenbarz.de)
