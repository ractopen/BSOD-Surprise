<div align="center">

# BSOD-Surprise

**Ultra-lightweight native C Wayland Windows BSOD overlay with a smooth sliding text twist.**

[![Language](https://img.shields.io/badge/Language-C11-0078D7?style=for-the-badge&logo=c&logoColor=white)](#architecture--performance)
[![Wayland](https://img.shields.io/badge/Protocol-Wayland_Native-0078D7?style=for-the-badge&logo=wayland&logoColor=white)](#wayland-compositor-compatibility)
[![Binary Size](https://img.shields.io/badge/Binary-~72_KB-1E88E5?style=for-the-badge)](#architecture--performance)
[![License](https://img.shields.io/badge/License-PolyForm_Noncommercial_1.0.0-424242?style=for-the-badge)](LICENSE)

Start with a convincing Windows 10/11 Blue Screen of Death (`0%` -> `99%`), then smoothly slide-reveal your custom message, subtitle, and stop code — all in a single stripped native binary with **0% GPU**, **0% idle CPU**, and **~2 MB RAM while armed**.

[Preview](#preview) | [Performance](#architecture--performance) | [Quick Start](#quick-start) | [Compositors](#wayland-compositor-compatibility) | [Customization](#customization--presets) | [Manual Build](#manual-compilation)

</div>

---

## Preview

<table>
  <tr>
    <td width="50%">
      <strong>Phase 1 — Authentic Windows BSOD</strong><br />
      Snaps instantly onto the overlay layer with hidden cursor, crisp vector QR matrix, and realistic progress ramp (<code>0%</code> to <code>99%</code>).
      <br /><br />
      <img src="assets/phase1-bsod.png" alt="Phase 1 Authentic Windows BSOD" />
    </td>
    <td width="50%">
      <strong>Phase 2 — Smooth Sliding Twist</strong><br />
      60fps VSync-locked cubic-eased slide reveal replaces the error copy, progress text, and stop code — with zero text overlap or clipping.
      <br /><br />
      <img src="assets/phase2-twist.png" alt="Phase 2 Smooth Sliding Twist Reveal" />
    </td>
  </tr>
</table>

---

## Highlights

- **100% Native C11 Machine Code**: No Electron, no Python, no GTK, no Qt, no SDL, no OpenGL/Vulkan context. Compiles to a single `~72 KB` stripped ELF binary linked only against core desktop libraries already resident in RAM (`wayland-client`, `cairo`, `pangocairo`, `xkbcommon`).
- **Universal Wayland Support**: Uses `zwlr_layer_shell_v1` (`OVERLAY` layer across all monitors with exclusive keyboard focus) on wlroots, Hyprland, KWin, Niri, River, and COSMIC — and **automatically falls back to `xdg_wm_base` fullscreen** on GNOME/Mutter and Weston.
- **Interactive First-Use Setup & Preset Maker**: Run `bsod-surprise` with no arguments to check your Wayland environment, pick or build a custom preset, optionally generate a keybind snippet for your compositor, and preview live.
- **Every Text & Visual Element Editable**: Customize message, subtitle, stop code, waiting text, face, hex background color (e.g. `#0078D7` blue or `#111111` Win11 black), font stack, initial BSOD text, URL/support lines, marquee speed, and timings via XDG config files, presets, or CLI flags.
- **Overlap-Proof Dynamic Typography**: All positions and clip boxes are computed at runtime from exact pixel-sized Pango font metrics (`pango_font_description_set_absolute_size`), preventing text overlap or clipping across any monitor resolution, HiDPI scale, or multi-line message.
- **Safe & Accidental-Dismiss Proof**: Instant test mode (`bsod-surprise test`) closes with a single `Esc`. Delayed prank mode (`bsod-surprise arm` / `toggle`) ignores stray clicks and keys — dismiss cleanly with **`Ctrl + Q`** or **triple-tap `Esc`** within 1.5 seconds.

---

## Architecture & Performance

Measured on an Intel Core i7-8550U / UHD 620 laptop at `1920x1080@60Hz` (Fedora 44 / Hyprland):

| State | Memory (RSS) | CPU Usage | GPU Context | Notes |
| :--- | :--- | :--- | :--- | :--- |
| **Binary on disk** | `~72 KB` | — | None | Stripped native ELF (`-O3 -flto --gc-sections`) |
| **Armed countdown (`--delay 60`)** | **`2.2 MB`** | **`0.0%`** | **None** | Pure `nanosleep()`; Wayland & SHM buffers are not even allocated yet |
| **Active 60fps slide transition** | **`~32 MB`** | **`0.13s` total** | **0% (CPU SHM)** | Pre-rendered text bitmaps + dirty-rect-only blits (`wl_surface_damage_buffer`) |
| **Settled reveal (idle)** | **`~32 MB`** | **`0.0%`** | **0%** | Frame callbacks stop; event loop blocks in `poll()` with 0 wakeups/sec |

### Why It Uses Almost Zero Resources

1. **Lazy Buffer Allocation**: During a countdown (`delay > 0`), the process sleeps before opening a Wayland connection or allocating framebuffers.
2. **Zero Per-Frame Font Shaping**: Static BSOD elements (`:(`, QR matrix, support lines) are painted once per double-buffer slot. Animated text layers are pre-rendered into compact `ARGB32` surfaces once on configure, so 60fps frames perform only small clipped alpha composites.
3. **Dirty-Rect Damage Tracking**: Only the three small animated text boxes are damaged and composited per frame — never the full 1080p screen.
4. **Deterministic Teardown**: Every Wayland proxy, `memfd`, `mmap`, `xkbcommon` object, Cairo surface, and Pango layout is freed cleanly on exit or `SIGINT`/`SIGTERM` (verified with `gcc -fanalyzer`, `-Wall -Wextra -Wpedantic -Werror`).

---

## Quick Start

### Option A: Interactive Installer (Checks Dependencies + Builds + Installs)

```bash
git clone https://github.com/ractopen/BSOD-Surprise.git
cd BSOD-Surprise
./scripts/install.sh
```

The installer checks your compiler and Wayland/Cairo/Pango libraries, prints the exact package command for your distro if anything is missing, compiles the native binary, installs it (`~/.local/bin` or `/usr/local/bin`), and offers to launch the interactive preset & keybind wizard.

### Option B: Run the Interactive Setup & Preset Maker Anytime

```bash
bsod-surprise          # launches interactive setup wizard in any terminal
bsod-surprise doctor   # verifies Wayland socket, shell backend, monitors, and fonts
```

### Everyday Commands (No Keybind Required)

```bash
bsod-surprise test                 # instant preview (Esc to close)
bsod-surprise test marquee         # preview continuous sliding marquee style
bsod-surprise test lambing         # preview built-in "lambing" preset
bsod-surprise arm                  # arm countdown (default 60s; Ctrl+Q or 3x Esc to dismiss)
bsod-surprise arm -d 15            # arm 15-second countdown
bsod-surprise toggle               # arm if idle, or cancel if already armed/active
bsod-surprise cancel               # cancel any pending countdown or active screen
bsod-surprise status               # show armed/idle state, config path, and active preset
```

---

## Wayland Compositor Compatibility

`bsod-surprise` works across virtually all Wayland compositors without requiring Hyprland or any specific keybind setup:

| Compositor / Desktop | Backend Used | Multi-Monitor Cover | Notes |
| :--- | :--- | :--- | :--- |
| **Hyprland** | `zwlr_layer_shell_v1` | Yes (all outputs) | Native overlay above bars & fullscreen apps |
| **Sway / River / Wayfire / Labwc** | `zwlr_layer_shell_v1` | Yes (all outputs) | Native wlroots overlay |
| **Niri** | `zwlr_layer_shell_v1` | Yes (all outputs) | Native overlay |
| **KDE Plasma (KWin)** | `zwlr_layer_shell_v1` | Yes (all outputs) | Native overlay |
| **COSMIC** | `zwlr_layer_shell_v1` | Yes (all outputs) | Native overlay |
| **GNOME (Mutter) / Weston** | `xdg_wm_base` fallback | Primary fullscreen | Automatic fallback; can force via `--backend xdg` |

### Optional Keybind Snippets (If You Want a Discreet Hotkey)

Binding **`bsod-surprise toggle`** lets you press once to arm your configured countdown (e.g., 60s) and press again to cancel silently. You can use any key combination you prefer, or skip keybinds entirely and run `bsod-surprise arm` from a terminal.

<details>
<summary><strong>Hyprland</strong> (<code>hyprland.conf</code> or <code>hyprland.lua</code>)</summary>

```ini
# hyprland.conf
bind = SUPER SHIFT, B, exec, bsod-surprise toggle
```

```lua
-- hyprland.lua
hl.bind("SUPER + SHIFT + B", hl.dsp.exec_cmd("bsod-surprise toggle"))
```

</details>

<details>
<summary><strong>Sway</strong> (<code>~/.config/sway/config</code>)</summary>

```ini
bindsym $mod+Shift+b exec bsod-surprise toggle
```

</details>

<details>
<summary><strong>Niri</strong> (<code>~/.config/niri/config.kdl</code>)</summary>

```kdl
binds {
    Mod+Shift+B { spawn "bsod-surprise" "toggle"; }
}
```

</details>

<details>
<summary><strong>River</strong> (<code>~/.config/river/init</code>)</summary>

```sh
riverctl map normal Super+Shift B spawn 'bsod-surprise toggle'
```

</details>

<details>
<summary><strong>KDE Plasma & GNOME</strong> (GUI Shortcuts)</summary>

- **KDE Plasma**: System Settings -> Keyboard -> Shortcuts -> Add New -> Command -> `bsod-surprise toggle`.
- **GNOME**: Settings -> Keyboard -> View and Customize Shortcuts -> Custom Shortcuts -> Command: `bsod-surprise toggle`.

</details>

---

## Customization & Presets

Follows the **XDG Base Directory Specification** (`$XDG_CONFIG_HOME/bsod-surprise/`, defaulting to `~/.config/bsod-surprise/`).

**Configuration Precedence** (highest to lowest):
1. CLI flags (`--msg`, `--delay`, `--color`, etc.)
2. User config (`~/.config/bsod-surprise/config.conf`)
3. Active preset (`~/.config/bsod-surprise/presets/<name>.conf` or built-in)
4. Compiled-in defaults (`mahal`)

### Built-in Presets

| Preset | Style | Headline | Stop Code |
| :--- | :--- | :--- | :--- |
| `mahal` *(default)* | `reveal` | `Mahal mo pa ba ako?` | `MAHAL_MO_PA_BA_AKO` |
| `marquee` | `marquee` | `Mahal mo pa ba ako?` (continuous ticker) | `MAHAL_MO_PA_BA_AKO` |
| `lambing` | `reveal` | `Pahug nga ako :(` | `CRITICAL_LAMBING_DEFICIENCY` |
| `miss` | `reveal` | `Miss na kita.` | `MISS_NA_KITA_OVERFLOW` |
| `classic` | `classic` | Pure Windows BSOD (stalls at 99%) | `CRITICAL_PROCESS_DIED` |

### Managing & Creating Custom Presets

```bash
bsod-surprise presets             # list all built-in and custom presets
bsod-surprise init                # generate commented ~/.config/bsod-surprise/config.conf
bsod-surprise use marquee         # set default preset for `arm` and `toggle`
bsod-surprise edit                # edit ~/.config/bsod-surprise/config.conf in $EDITOR
bsod-surprise edit anniversary    # create/edit ~/.config/bsod-surprise/presets/anniversary.conf
bsod-surprise test anniversary    # preview custom preset immediately
```

### All Editable Config Keys & CLI Flags

Every field in the BSOD can be customized in `config.conf`, in a preset file (`~/.config/bsod-surprise/presets/<name>.conf`), or on the command line (see [`examples/anniversary.conf`](examples/anniversary.conf)):

| Config Key | CLI Flag | Default | Description |
| :--- | :--- | :--- | :--- |
| `preset` | `-p, --preset <name>` | `mahal` | Base preset to load |
| `delay` | `-d, --delay <sec>` | `60` | Countdown seconds before overlay appears (`0` via `-n`/`--now`) |
| `twist_delay` | `-t, --twist-delay <sec>` | `3.0` | Seconds of authentic BSOD before sliding twist begins |
| `style` | `-s, --style <mode>` | `reveal` | `reveal` (slide-in), `marquee` (continuous ticker), or `classic` |
| `marquee_speed` | `--marquee-speed <px>` | `155` | Horizontal scroll speed in pixels/sec (`marquee` style) |
| `face` | `--face <text>` | `:(` | Large top emoticon |
| `color` | `--color <#RRGGBB>` | `#0078D7` | Background hex color (`#0078D7` Win10/11 blue, `#111111` Win11 black) |
| `font` | `--font <family>` | `Segoe UI, Noto Sans, ...` | Comma-separated Pango/Fontconfig family fallback list |
| `msg` | `-m, --msg <text>` | `Mahal mo pa ba ako?` | Twist headline message |
| `sub` | `--sub <text>` | *(see preset)* | Twist subtitle (supports `\n` for line breaks) |
| `stopcode` | `--stopcode <text>` | `MAHAL_MO_PA_BA_AKO` | Stop code shown after twist |
| `wait_text` | `--wait-text <text>` | `Waiting for your answer...` | Text replacing `99% complete` after twist |
| `bsod_msg` | `--bsod-msg <text>` | *(classic Windows copy)* | Initial BSOD paragraph before twist (supports `\n`) |
| `initial_stopcode` | `--initial-stopcode <s>` | `CRITICAL_PROCESS_DIED` | Initial stop code before twist |
| `url_text` | `--url-text <text>` | *(windows.com/stopcode)* | Support URL line next to QR code |
| `support_text` | `--support-text <text>` | *(call a support person)* | Support label line above stop code |
| `strict` | `--strict` / `--easy-exit` | `true` if `delay > 0` | Require `Ctrl+Q` or triple-`Esc` to dismiss |
| — | `--backend <mode>` | `auto` | Force Wayland backend: `auto`, `layer`, or `xdg` |

---

## Manual Compilation

### 1. Install Build Dependencies

- **Arch Linux / CachyOS / EndeavourOS / Manjaro:**
  ```bash
  sudo pacman -S --needed base-devel wayland wayland-protocols cairo pango libxkbcommon
  ```
- **Fedora / Nobara / RHEL:**
  ```bash
  sudo dnf install gcc make pkgconf-pkg-config wayland-devel wayland-protocols-devel cairo-devel pango-devel libxkbcommon-devel
  ```
- **Debian / Ubuntu / Pop!_OS / Linux Mint:**
  ```bash
  sudo apt update && sudo apt install build-essential pkg-config libwayland-dev wayland-protocols libcairo2-dev libpango1.0-dev libxkbcommon-dev
  ```
- **openSUSE:**
  ```bash
  sudo zypper install gcc make pkg-config wayland-devel wayland-protocols-devel cairo-devel pango-devel libxkbcommon-devel
  ```
- **Void Linux:**
  ```bash
  sudo xbps-install -S base-devel pkg-config wayland-devel wayland-protocols cairo-devel pango-devel libxkbcommon-devel
  ```
- **Alpine Linux:**
  ```bash
  sudo apk add build-base pkgconf wayland-dev wayland-protocols cairo-dev pango-dev libxkbcommon-dev
  ```

### 2. Verify, Compile & Install

```bash
git clone https://github.com/ractopen/BSOD-Surprise.git
cd BSOD-Surprise

make check-deps       # verify compiler, wayland-scanner, and pkg-config libs
make                  # native -O3 -march=native -flto build -> build/bsod-surprise
make user-install     # install to ~/.local/bin/bsod-surprise (no sudo)
# OR system-wide:
sudo make install     # install to /usr/local/bin/bsod-surprise
```

### 3. Packaging & Portable Release Tarball

Build a portable release archive (compiled with `-mtune=generic` for any x86-64/aarch64 CPU + SHA-256 checksum):

```bash
make package          # outputs dist/bsod-surprise-1.0.0-linux-<arch>.tar.gz + .sha256
make analyze          # run GCC -fanalyzer static leak/safety verification
```

An Arch Linux [`packaging/PKGBUILD`](packaging/PKGBUILD) is also included for `makepkg -si`.

---

## License

Licensed under the **[PolyForm Noncommercial License 1.0.0](LICENSE)**.

You are free to use, copy, modify, and share this software for any **noncommercial** purpose (personal use, pranks, education, open-source hacking). Commercial use requires separate written permission from the author. See [LICENSE](LICENSE) for the full legal text.
