#!/usr/bin/env bash
set -euo pipefail

# BSOD-Surprise Interactive Dependency Checker, Builder & Installer
# Works across Arch, Fedora, Debian/Ubuntu, openSUSE, Void, and Alpine Linux.

REPO_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
REQUIRED_CMDS=(pkg-config wayland-scanner make)
REQUIRED_PKGS=(wayland-client cairo pangocairo xkbcommon wayland-protocols)

bold()  { printf '\033[1m%s\033[0m\n' "$*"; }
ok()    { printf '  [OK]   %s\n' "$*"; }
warn()  { printf '  [WARN] %s\n' "$*"; }
fail()  { printf '  [MISS] %s\n' "$*"; }

detect_distro_install_hint() {
    if [[ -r /etc/os-release ]]; then
        # shellcheck disable=SC1091
        source /etc/os-release
        case "${ID:-}:${ID_LIKE:-}" in
            *arch*|*cachyos*|*endeavouros*|*manjaro*)
                echo "sudo pacman -S --needed base-devel wayland wayland-protocols cairo pango libxkbcommon"
                return
                ;;
            *fedora*|*rhel*|*nobara*)
                echo "sudo dnf install gcc make pkgconf-pkg-config wayland-devel wayland-protocols-devel cairo-devel pango-devel libxkbcommon-devel"
                return
                ;;
            *debian*|*ubuntu*|*pop*|*mint*)
                echo "sudo apt update && sudo apt install build-essential pkg-config libwayland-dev wayland-protocols libcairo2-dev libpango1.0-dev libxkbcommon-dev"
                return
                ;;
            *opensuse*|*suse*)
                echo "sudo zypper install gcc make pkg-config wayland-devel wayland-protocols-devel cairo-devel pango-devel libxkbcommon-devel"
                return
                ;;
            *void*)
                echo "sudo xbps-install -S base-devel pkg-config wayland-devel wayland-protocols cairo-devel pango-devel libxkbcommon-devel"
                return
                ;;
            *alpine*)
                echo "sudo apk add build-base pkgconf wayland-dev wayland-protocols cairo-dev pango-dev libxkbcommon-dev"
                return
                ;;
        esac
    fi
    echo "Install: gcc (or clang), make, pkg-config, wayland-scanner, wayland-client, wayland-protocols, cairo, pangocairo, libxkbcommon"
}

echo "============================================================"
bold "  BSOD-Surprise -- Dependency Check & Installer"
echo "============================================================"
echo ""
echo "[1/3] Checking build dependencies..."

missing=0
CC_BIN="${CC:-}"
if [[ -z "$CC_BIN" ]]; then
    if command -v gcc >/dev/null 2>&1; then
        CC_BIN="gcc"
    elif command -v clang >/dev/null 2>&1; then
        CC_BIN="clang"
    fi
fi

if [[ -n "$CC_BIN" ]]; then
    ok "C compiler ($CC_BIN)"
else
    fail "C compiler (gcc or clang)"
    missing=1
fi

for cmd in "${REQUIRED_CMDS[@]}"; do
    if command -v "$cmd" >/dev/null 2>&1; then
        ok "$cmd"
    else
        fail "$cmd"
        missing=1
    fi
done

if command -v pkg-config >/dev/null 2>&1; then
    for pkg in "${REQUIRED_PKGS[@]}"; do
        if pkg-config --exists "$pkg" 2>/dev/null; then
            ok "$pkg ($(pkg-config --modversion "$pkg"))"
        else
            fail "$pkg (pkg-config)"
            missing=1
        fi
    done
fi

if [[ "$missing" -ne 0 ]]; then
    echo ""
    bold "Missing required dependencies."
    echo "Install them with:"
    echo "  $(detect_distro_install_hint)"
    echo ""
    echo "Then re-run: ./scripts/install.sh"
    exit 1
fi

echo ""
echo "[2/3] Compiling optimized native binary..."
cd "$REPO_DIR"
make CC="$CC_BIN" clean
make CC="$CC_BIN" all
ok "Built $(ls -lh build/bsod-surprise | awk '{print $5}') binary at build/bsod-surprise"

echo ""
echo "[3/3] Installation target:"
echo "  1) User install   (~/.local/bin/bsod-surprise)  [no sudo]"
echo "  2) System install (/usr/local/bin/bsod-surprise) [requires sudo]"
echo "  3) Skip install   (keep ./build/bsod-surprise only)"
echo ""

choice="1"
if [[ -t 0 ]]; then
    read -r -p "  Choose [1]: " choice
    choice="${choice:-1}"
fi

INSTALLED_BIN="$REPO_DIR/build/bsod-surprise"
case "$choice" in
    1)
        make user-install
        INSTALLED_BIN="$HOME/.local/bin/bsod-surprise"
        ok "Installed to $INSTALLED_BIN"
        if [[ ":$PATH:" != *":$HOME/.local/bin:"* ]]; then
            warn "$HOME/.local/bin is not in your PATH. Add: export PATH=\"\$HOME/.local/bin:\$PATH\""
        fi
        ;;
    2)
        sudo make install
        INSTALLED_BIN="/usr/local/bin/bsod-surprise"
        ok "Installed to $INSTALLED_BIN"
        ;;
    3)
        ok "Skipped install; binary ready at $INSTALLED_BIN"
        ;;
    *)
        echo "Invalid selection."
        exit 1
        ;;
esac

echo ""
if [[ -t 0 ]]; then
    read -r -p "Run interactive preset & keybind setup wizard now? [Y/n]: " run_wiz
    run_wiz="${run_wiz:-Y}"
    if [[ "$run_wiz" =~ ^[Yy]$ ]]; then
        exec "$INSTALLED_BIN" setup
    fi
fi

echo "All set! Run \`bsod-surprise\` anytime for the interactive setup wizard, or \`bsod-surprise test\` for an instant preview."
