<div align="center">

# BSOD-Surprise

**Ultra-lightweight native C Windows & Linux Wayland BSOD overlay with a smooth sliding text twist — plus a zero-install Web Edition.**

[![Version](https://img.shields.io/badge/Version-v0.0.1-0078D7?style=for-the-badge)](https://github.com/ractopen/BSOD-Surprise/releases/tag/v0.0.1)
[![Linux Wayland](https://img.shields.io/badge/Linux-Wayland_Native_(~72_KB)-0078D7?style=for-the-badge&logo=wayland&logoColor=white)](#linux-wayland-quick-start)
[![Windows](https://img.shields.io/badge/Windows-Win32_MSI_%2F_EXE-006600?style=for-the-badge&logo=windows&logoColor=white)](#windows-edition-classic-control-panel--msi)
[![Web Edition](https://img.shields.io/badge/Live_Demo-GitHub_Pages-1E88E5?style=for-the-badge&logo=githubpages&logoColor=white)](https://ractopen.github.io/BSOD-Surprise/)
[![License](https://img.shields.io/badge/License-PolyForm_Noncommercial_1.0.0-424242?style=for-the-badge)](LICENSE)

Start with an authentic Windows 10/11 Blue (or Black) Screen of Death (`0%` -> `99%`), then smoothly slide-reveal your custom message, subtitle, and stop code — with **0% GPU**, **0% idle CPU**, **multi-monitor support**, and **every element editable**.

**[Try Online (No Install)](https://ractopen.github.io/BSOD-Surprise/)** | [Animated Previews](#animated-previews) | [Windows Edition](#windows-edition-classic-control-panel--msi) | [Linux Wayland](#linux-wayland-quick-start) | [Performance](#architecture--performance) | [Customization](#customization--presets) | [Manual Build](#manual-compilation)

</div>

---

## Animated Previews

<table>
  <tr>
    <td width="50%">
      <strong>Blue Mode (<code>mahal</code> — Classic Windows 10/11 Blue)</strong><br />
      Starts as a real <code>#0078D7</code> BSOD, climbs to 99%, then smoothly slide-reveals your twist message &amp; stop code.
      <br /><br />
      <img src="assets/demo-blue.gif" alt="Blue BSOD Smooth Slide Reveal GIF" />
    </td>
    <td width="50%">
      <strong>Black Mode (<code>black</code> — Windows 11 Black Screen)</strong><br />
      Matches the modern <code>#111111</code> Windows 11 Black Screen of Death with the same silky-smooth sliding transition.
      <br /><br />
      <img src="assets/demo-black.gif" alt="Black BSOD Smooth Slide Reveal GIF" />
    </td>
  </tr>
  <tr>
    <td colspan="2" align="center">
      <strong>Continuous Sliding Ticker (<code>marquee</code>)</strong><br />
      Smooth horizontal sliding ribbon across the BSOD message slot.
      <br /><br />
      <img src="assets/demo-marquee.gif" alt="Continuous Marquee Sliding Ticker GIF" width="70%" />
    </td>
  </tr>
</table>

---

## Three Ways to Run

| Edition | Best For | Requirements | Link |
| :--- | :--- | :--- | :--- |
| **Web Edition (GitHub Pages)** | Zero-install instant use on any PC, laptop, or phone | Any modern browser | [ractopen.github.io/BSOD-Surprise](https://ractopen.github.io/BSOD-Surprise/) |
| **Windows Native (`.msi` / `.exe`)** | Classic Windows 10 Control Panel UI, multi-monitor cover, global hotkeys, System Tray | Windows 7/8/10/11 (x64), zero external DLLs | [Latest Release](https://github.com/ractopen/BSOD-Surprise/releases/latest) |
| **Linux Wayland Native (`~72 KB`)** | Hyprland, Sway, Niri, River, KDE KWin, COSMIC, GNOME, Weston | `wayland-client`, `cairo`, `pangocairo`, `xkbcommon` | [Linux Quick Start](#linux-wayland-quick-start) |

---

## Windows Edition (Classic Control Panel + MSI)

Built in pure native C11 Win32 (`user32`, `gdi32`, `comctl32`, `msimg32`) with zero .NET, zero Electron, and zero runtime dependencies:

- **Classic Windows 10 Control Panel UI**: Clean white surface, deep-blue `#003399` header, green `#006600` category sections, native `ComCtl32` v6 controls, built-in Windows color picker (`ChooseColor`), live color swatch, and System Tray icon.
- **Per-Monitor V2 HiDPI & Multi-Monitor Responsive**: Enumerates all screens via `EnumDisplayMonitors()` with three configurable modes (`all`, `mirror`, `primary`), dynamically scaling typography and layout metrics to every monitor resolution (720p, 1080p, 1440p, 4K, ultrawide, portrait).
- **Global Hotkeys, Silent Tray Arming & Panic Safety**: Register `Ctrl+Alt+B`, `Win+Shift+B`, `Ctrl+Shift+B`, or `Alt+Shift+B` directly inside the UI, hide to System Tray while armed, and dismiss cleanly with `Ctrl+Q`, triple-tap `Esc`, or frantic key-mashing (8 keys within 1.5s auto-closes for safety so nobody ever hard-reboots the PC).
- **Zero-Admin `.msi` Installer**: Per-user WiX MSI installs cleanly into `%LOCALAPPDATA%\Programs\BSOD-Surprise` with Start Menu & Desktop shortcuts and Add/Remove Programs uninstaller.
- **Shared Config Format**: Saves to `%APPDATA%\BSOD-Surprise\config.conf` using the exact same `key = value` format as Linux Wayland.

### Windows CLI Flags (Optional)

```powershell
bsod-surprise.exe                        # Opens Classic Control Panel GUI
bsod-surprise.exe test                   # Instant BSOD preview (Esc exits)
bsod-surprise.exe test --preset black    # Instant Windows 11 Black Screen preview
bsod-surprise.exe arm --delay 60         # Silent 60s background countdown
bsod-surprise.exe test --monitors mirror # Full BSOD mirrored on every monitor
```

---

## Linux Wayland Quick Start

### Option A: Interactive Installer (Checks Dependencies + Builds + Installs)

```bash
git clone https://github.com/ractopen/BSOD-Surprise.git
cd BSOD-Surprise
./scripts/install.sh
```

The installer checks your compiler and Wayland/Cairo/Pango libraries, prints the exact package command for your distro if anything is missing, compiles the native binary, installs it (`~/.local/bin` or `/usr/local/bin`), and offers to launch the interactive preset & keybind wizard.

### Option B: Interactive Setup Wizard & Everyday Commands

```bash
bsod-surprise                    # launches interactive setup & custom preset maker
bsod-surprise doctor             # checks Wayland socket, backend, monitors & fonts
bsod-surprise test               # instant preview (Esc exits)
bsod-surprise test black         # preview Windows 11 Black Screen mode
bsod-surprise test marquee       # preview continuous sliding ticker
bsod-surprise test --monitors mirror  # mirror BSOD across all connected monitors
bsod-surprise arm                # arm countdown (default 60s; Ctrl+Q or 3x Esc exits)
bsod-surprise toggle             # arm if idle, or cancel if already armed/active
bsod-surprise cancel             # cancel pending countdown or active screen
```

---

## Architecture & Performance

Measured on an Intel Core i7-8550U / UHD 620 laptop at `1920x1080@60Hz` (Fedora 44 / Hyprland):

| State | Memory (RSS) | CPU Usage | GPU Context | Notes |
| :--- | :--- | :--- | :--- | :--- |
| **Linux binary on disk** | `~72 KB` | — | None | Stripped native ELF (`-O3 -flto --gc-sections`) |
| **Armed countdown (`delay=60`)** | **`2.2 MB`** | **`0.0%`** | **None** | Pure `nanosleep()`; Wayland & framebuffers not allocated yet |
| **Active 60fps slide transition** | **`~32 MB`** | **`0.13s` total** | **0% (CPU SHM)** | Pre-rendered text bitmaps + dirty-rect-only blits |
| **Settled reveal (idle)** | **`~32 MB`** | **`0.0%`** | **0%** | Frame callbacks stop; blocks in `poll()` (0 wakeups/sec) |

### Why It Uses Almost Zero Resources

1. **Lazy Buffer Allocation**: During a countdown, no Wayland display connection or pixel buffers are allocated until the timer expires.
2. **Zero Per-Frame Font Shaping**: Static BSOD elements (`:(`, 25x25 vector QR matrix, support lines) paint once; animated text blocks are pre-rendered into compact `ARGB32` / premultiplied DIB surfaces so 60fps frames only perform small clipped alpha composites.
3. **Overlap-Proof Dynamic Layout**: Every font size is set in exact pixels and every block height is measured before placing the next block — preventing clipping or overlapping text on any resolution, DPI, or multi-line message.
4. **Deterministic Cleanup**: Verified with `-Wall -Wextra -Wpedantic -Werror` and `gcc -fanalyzer` (zero leaks).

---

## Wayland Compositor Compatibility

Works across virtually all Wayland compositors without requiring Hyprland or any specific keybind setup:

| Compositor / Desktop | Backend Used | Multi-Monitor Modes (`all` / `mirror` / `primary`) |
| :--- | :--- | :--- |
| **Hyprland** | `zwlr_layer_shell_v1` | Full native overlay on all outputs |
| **Sway / River / Wayfire / Labwc** | `zwlr_layer_shell_v1` | Full native overlay on all outputs |
| **Niri / KDE Plasma (KWin) / COSMIC** | `zwlr_layer_shell_v1` | Full native overlay on all outputs |
| **GNOME (Mutter) / Weston** | `xdg_wm_base` fallback | Automatic fullscreen fallback (`--backend xdg`) |

<details>
<summary><strong>Optional Compositor Keybind Snippets</strong> (bind <code>bsod-surprise toggle</code>)</summary>

- **Hyprland (`hyprland.conf`)**: `bind = SUPER SHIFT, B, exec, bsod-surprise toggle`
- **Hyprland (`hyprland.lua`)**: `hl.bind("SUPER + SHIFT + B", hl.dsp.exec_cmd("bsod-surprise toggle"))`
- **Sway (`~/.config/sway/config`)**: `bindsym $mod+Shift+b exec bsod-surprise toggle`
- **Niri (`~/.config/niri/config.kdl`)**: `Mod+Shift+B { spawn "bsod-surprise" "toggle"; }`
- **River (`~/.config/river/init`)**: `riverctl map normal Super+Shift B spawn 'bsod-surprise toggle'`
- **KDE Plasma / GNOME**: System Settings -> Keyboard Shortcuts -> Add custom command `bsod-surprise toggle`.

</details>

---

## Customization & Presets

Uses standard **XDG paths** on Linux (`~/.config/bsod-surprise/config.conf` + `presets/`) and **`%APPDATA%\BSOD-Surprise\config.conf`** on Windows. Both platforms share the exact same config format.

### Built-in Presets

| Preset | Theme Color | Style | Headline | Stop Code |
| :--- | :--- | :--- | :--- | :--- |
| `mahal` *(default)* | `#0078D7` (Blue) | `reveal` | `Mahal mo pa ba ako?` | `MAHAL_MO_PA_BA_AKO` |
| `black` | `#111111` (Win11 Black) | `reveal` | `Mahal mo pa ba ako?` | `MAHAL_MO_PA_BA_AKO` |
| `marquee` | `#0078D7` (Blue) | `marquee` | `Mahal mo pa ba ako?` (ticker) | `MAHAL_MO_PA_BA_AKO` |
| `lambing` | `#0078D7` (Blue) | `reveal` | `Pahug nga ako :(` | `CRITICAL_LAMBING_DEFICIENCY` |
| `miss` | `#0078D7` (Blue) | `reveal` | `Miss na kita.` | `MISS_NA_KITA_OVERFLOW` |
| `classic` | `#0078D7` (Blue) | `classic` | Pure Windows BSOD (99%) | `CRITICAL_PROCESS_DIED` |

### All Editable Config Keys & CLI Flags

| Config Key | CLI Flag | Default | Description |
| :--- | :--- | :--- | :--- |
| `preset` | `-p, --preset <name>` | `mahal` | Base preset (`mahal`, `black`, `marquee`, `lambing`, `miss`, `classic`, or custom) |
| `delay` | `-d, --delay <sec>` | `60` | Countdown seconds before overlay appears (`0` via `-n` / `test`) |
| `twist_delay` | `-t, --twist-delay <sec>` | `3.0` | Seconds of legit BSOD before sliding twist begins |
| `style` | `-s, --style <mode>` | `reveal` | `reveal`, `marquee`, or `classic` |
| `monitors` | `--monitors <mode>` | `all` | `all` (BSOD + cover), `mirror` (BSOD on all monitors), or `primary` |
| `marquee_speed` | `--marquee-speed <px>` | `155` | Horizontal scroll speed in pixels/sec (`marquee` style) |
| `face` | `--face <text>` | `:(` | Large top emoticon |
| `color` | `--color <#RRGGBB>` | `#0078D7` | Background hex color (`#0078D7` blue, `#111111` Win11 black, or any hex) |
| `font` | `--font <family>` | `Segoe UI, Noto Sans, ...` | Font family fallback stack |
| `msg` | `-m, --msg <text>` | `Mahal mo pa ba ako?` | Twist headline message |
| `sub` | `--sub <text>` | *(see preset)* | Twist subtitle (supports `\n` for line breaks) |
| `stopcode` | `--stopcode <text>` | `MAHAL_MO_PA_BA_AKO` | Stop code shown after twist |
| `wait_text` | `--wait-text <text>` | `Waiting for your answer...` | Replacement for `99% complete` |
| `bsod_msg` | `--bsod-msg <text>` | *(Windows copy)* | Initial Phase 1 BSOD message |
| `initial_stopcode` | `--initial-stopcode <s>` | `CRITICAL_PROCESS_DIED` | Initial Phase 1 stop code |
| `url_text` | `--url-text <text>` | *(windows.com/stopcode)* | Support URL line next to QR code |
| `support_text` | `--support-text <text>` | *(call a support person)* | Support label line above stop code |
| `strict` | `--strict` / `--easy-exit` | `true` when armed | Require `Ctrl+Q` or triple-`Esc` to dismiss |

---

## Manual Compilation

### Linux (Wayland)

**1. Install dependencies:**
- **Arch / CachyOS / Manjaro:** `sudo pacman -S --needed base-devel wayland wayland-protocols cairo pango libxkbcommon`
- **Fedora / Nobara / RHEL:** `sudo dnf install gcc make pkgconf-pkg-config wayland-devel wayland-protocols-devel cairo-devel pango-devel libxkbcommon-devel`
- **Debian / Ubuntu / Pop!_OS:** `sudo apt update && sudo apt install build-essential pkg-config libwayland-dev wayland-protocols libcairo2-dev libpango1.0-dev libxkbcommon-dev`
- **openSUSE:** `sudo zypper install gcc make pkg-config wayland-devel wayland-protocols-devel cairo-devel pango-devel libxkbcommon-devel`
- **Void Linux:** `sudo xbps-install -S base-devel pkg-config wayland-devel wayland-protocols cairo-devel pango-devel libxkbcommon-devel`
- **Alpine Linux:** `sudo apk add build-base pkgconf wayland-dev wayland-protocols cairo-dev pango-dev libxkbcommon-dev`

**2. Compile & install:**
```bash
git clone https://github.com/ractopen/BSOD-Surprise.git
cd BSOD-Surprise
make check-deps
make
make user-install    # ~/.local/bin/bsod-surprise (or `sudo make install` for /usr/local/bin)
make package         # builds portable dist/bsod-surprise-0.0.1-linux-<arch>.tar.gz
```

### Windows (`.exe` + `.msi`)

Using **MSYS2 (MinGW64 / UCRT64)** and **WiX Toolset v5**:

```powershell
# Compile standalone native Win32 executable (~80 KB)
make -f windows/Makefile.win

# Build per-user Windows MSI installer
dotnet tool install --global wix --version 5.0.2
make -f windows/Makefile.win msi
```

---

## License

Licensed under the **[PolyForm Noncommercial License 1.0.0](LICENSE)**.

Free to use, modify, and share for any **noncommercial** purpose. Commercial use requires separate written permission. See [LICENSE](LICENSE) for full terms.
