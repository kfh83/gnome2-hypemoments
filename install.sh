#!/bin/sh
# One-command build and install script for GNOME 2.10 on modern Linux systems.
set -eu

REPO_ROOT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
cd "$REPO_ROOT"

PREFIX=""
BUILD_DIR=""
PRESET=""
DISTRO=""
INIT_SYSTEM=""
JOBS=""
ENABLE_GDM=0
OPEN_MENU=0
NO_DEPS=0
BUILD_ONLY=0
INSTALL_ONLY=0
NON_SYSTEMD=0
ASSUME_YES=0
ONLY_CHANGED=0
SKIP_MOZILLA=0
DRY_RUN=0

usage() {
    cat <<'EOF'
Usage: ./install.sh [OPTIONS]

Build and install the GNOME 2.10 desktop in one command.

Options:
  --enable-gdm          Create the gdm user, install PAM config, and enable GDM
  --preset NAME         Configure from a named preset (see --list-presets)
  --list-presets        List available presets and exit
  --menu                Open the interactive component menu before building
  --prefix DIR          Install prefix (default: /usr/local)
  -C, --build-dir DIR   Meson build directory (default: build)
  -j, --jobs N          Number of parallel Ninja jobs
  --distro NAME         Override distribution detection (debian, devuan, fedora,
                        arch, void, alpine)
  --init NAME           Override init system (auto, systemd, sysvinit, runit,
                        openrc, none)
  --non-systemd         Skip systemd packages on non-systemd Arch derivatives
  -y, --yes             Pass non-interactive confirmation to the package manager
  --no-deps             Skip installing distribution packages / bootstrap libs
  --build-only          Install deps, configure, and compile without installing
  --install-only        Only install from an existing build directory
  --only-changed        Only install files changed since the last install
  --skip-mozilla        Skip installing Mozilla during meson install
  --dry-run             Print what would be run without modifying the system
  -h, --help            Show this help message and exit

Examples:
  ./install.sh
  ./install.sh --enable-gdm
  ./install.sh --preset minimal
  ./install.sh --menu --enable-gdm
  ./install.sh --prefix /opt/gnome-2.10 --build-only
EOF
}

die() {
    printf 'Error: %s\n' "$*" >&2
    exit 1
}

need_arg() {
    if [ "$#" -lt 2 ] || [ -z "$2" ]; then
        die "Option $1 requires an argument."
    fi
}

step() {
    printf '\n==> %s\n' "$*"
}

while [ "$#" -gt 0 ]; do
    case "$1" in
        --enable-gdm)
            ENABLE_GDM=1
            shift
            ;;
        --preset)
            need_arg "$@"
            PRESET=$2
            shift 2
            ;;
        --preset=*)
            PRESET=${1#*=}
            shift
            ;;
        --list-presets)
            exec python3 "$REPO_ROOT/tools/menuconfig.py" --list-presets
            ;;
        --menu|--configure)
            OPEN_MENU=1
            shift
            ;;
        --prefix)
            need_arg "$@"
            PREFIX=$2
            shift 2
            ;;
        --prefix=*)
            PREFIX=${1#*=}
            shift
            ;;
        -C|--build-dir)
            need_arg "$@"
            BUILD_DIR=$2
            shift 2
            ;;
        --build-dir=*)
            BUILD_DIR=${1#*=}
            shift
            ;;
        -j|--jobs)
            need_arg "$@"
            JOBS=$2
            shift 2
            ;;
        -j*)
            JOBS=${1#-j}
            shift
            ;;
        --jobs=*)
            JOBS=${1#*=}
            shift
            ;;
        --distro)
            need_arg "$@"
            DISTRO=$2
            shift 2
            ;;
        --distro=*)
            DISTRO=${1#*=}
            shift
            ;;
        --init)
            need_arg "$@"
            INIT_SYSTEM=$2
            shift 2
            ;;
        --init=*)
            INIT_SYSTEM=${1#*=}
            shift
            ;;
        --non-systemd)
            NON_SYSTEMD=1
            shift
            ;;
        -y|--yes)
            ASSUME_YES=1
            shift
            ;;
        --no-deps)
            NO_DEPS=1
            shift
            ;;
        --build-only)
            BUILD_ONLY=1
            shift
            ;;
        --install-only)
            INSTALL_ONLY=1
            shift
            ;;
        --only-changed)
            ONLY_CHANGED=1
            shift
            ;;
        --skip-mozilla)
            SKIP_MOZILLA=1
            shift
            ;;
        --dry-run)
            DRY_RUN=1
            shift
            ;;
        -h|--help)
            usage
            exit 0
            ;;
        *)
            die "Unknown option: $1 (try --help)"
            ;;
    esac
done

if [ "$BUILD_ONLY" -eq 1 ] && [ "$INSTALL_ONLY" -eq 1 ]; then
    die "--build-only and --install-only cannot be used together."
fi

if ! command -v python3 >/dev/null 2>&1; then
    die "python3 is required to run the installer."
fi

# Determine privilege escalation command when not already root.
SUDO_CMD=""
if [ "$(id -u)" -ne 0 ]; then
    if command -v sudo >/dev/null 2>&1; then
        SUDO_CMD="sudo"
    elif command -v doas >/dev/null 2>&1; then
        SUDO_CMD="doas"
    fi
fi

# Read CONFIG_BUILD_DIR / CONFIG_PREFIX from .config if not overridden on CLI.
read_config_var() {
    key=$1
    if [ -f "$REPO_ROOT/.config" ]; then
        sed -n "s/^${key}=\"\(.*\)\"$/\1/p" "$REPO_ROOT/.config" | tail -n 1
    fi
}

# Step 1: Install distribution dependencies and bootstrap missing legacy libs.
if [ "$INSTALL_ONLY" -eq 0 ] && [ "$NO_DEPS" -eq 0 ]; then
    step "Installing dependencies"
    EFF_PREFIX=$PREFIX
    if [ -z "$EFF_PREFIX" ]; then
        EFF_PREFIX=$(read_config_var CONFIG_PREFIX)
        [ -n "$EFF_PREFIX" ] || EFF_PREFIX="/usr/local"
    fi

    set -- python3 "$REPO_ROOT/tools/install_deps.py" --prefix "$EFF_PREFIX"
    [ -n "$DISTRO" ] && set -- "$@" --distro "$DISTRO"
    [ "$NON_SYSTEMD" -eq 1 ] && set -- "$@" --non-systemd
    [ "$ASSUME_YES" -eq 1 ] && set -- "$@" --yes
    [ "$DRY_RUN" -eq 1 ] && set -- "$@" --dry-run

    if [ "$DRY_RUN" -eq 0 ] && [ "$(id -u)" -ne 0 ] && [ "$SUDO_CMD" = "doas" ]; then
        set -- doas "$@" --no-sudo
    fi

    "$@"
fi

# Step 2: Configure the Meson build.
if [ "$INSTALL_ONLY" -eq 0 ]; then
    if [ "$OPEN_MENU" -eq 1 ] && [ "$DRY_RUN" -eq 0 ]; then
        step "Opening interactive configuration menu"
        set -- python3 "$REPO_ROOT/tools/menuconfig.py"
        [ -n "$PRESET" ] && set -- "$@" --preset "$PRESET"
        [ -n "$PREFIX" ] && set -- "$@" --prefix "$PREFIX"
        [ -n "$BUILD_DIR" ] && set -- "$@" --build-dir "$BUILD_DIR"
        "$@"
    fi

    step "Configuring build"
    set -- python3 "$REPO_ROOT/tools/menuconfig.py"
    if [ "$OPEN_MENU" -eq 0 ] || [ "$DRY_RUN" -eq 1 ]; then
        [ -n "$PRESET" ] && set -- "$@" --preset "$PRESET"
        [ -n "$PREFIX" ] && set -- "$@" --prefix "$PREFIX"
        [ -n "$BUILD_DIR" ] && set -- "$@" --build-dir "$BUILD_DIR"
    fi
    if [ "$DRY_RUN" -eq 1 ]; then
        set -- "$@" --dry-run
    else
        set -- "$@" --setup
    fi
    "$@"
fi

# Resolve final build directory (after configure may have updated .config).
if [ -z "$BUILD_DIR" ]; then
    BUILD_DIR=$(read_config_var CONFIG_BUILD_DIR)
    [ -n "$BUILD_DIR" ] || BUILD_DIR="build"
fi

# Step 3: Compile with Ninja.
if [ "$INSTALL_ONLY" -eq 0 ]; then
    step "Building GNOME 2.10 in $BUILD_DIR"
    set -- ninja -C "$BUILD_DIR"
    [ -n "$JOBS" ] && set -- "$@" -j "$JOBS"

    if [ "$DRY_RUN" -eq 1 ]; then
        printf '  %s\n' "$*"
    else
        if ! command -v ninja >/dev/null 2>&1; then
            die "ninja was not found in PATH."
        fi
        "$@"
    fi
fi

# Step 4: Install and integrate the desktop.
if [ "$BUILD_ONLY" -eq 0 ]; then
    step "Installing GNOME 2.10 desktop"
    set -- python3 "$REPO_ROOT/tools/install_desktop.py" -C "$BUILD_DIR"
    [ -n "$INIT_SYSTEM" ] && set -- "$@" --init "$INIT_SYSTEM"
    [ "$ENABLE_GDM" -eq 1 ] && set -- "$@" --enable-gdm
    [ "$ONLY_CHANGED" -eq 1 ] && set -- "$@" --only-changed
    [ "$SKIP_MOZILLA" -eq 1 ] && set -- "$@" --skip-mozilla

    if [ "$DRY_RUN" -eq 1 ]; then
        if [ -f "$BUILD_DIR/build.ninja" ]; then
            "$@" --dry-run
        else
            if [ -n "$SUDO_CMD" ]; then
                printf '  %s %s\n' "$SUDO_CMD" "$*"
            else
                printf '  %s\n' "$*"
            fi
        fi
    else
        if [ "$(id -u)" -ne 0 ]; then
            [ -n "$SUDO_CMD" ] || die "Root privileges are required to install (install sudo/doas or run as root)."
            set -- "$SUDO_CMD" "$@"
        fi
        "$@"
    fi
fi

if [ "$DRY_RUN" -eq 1 ]; then
    printf '\nDry run complete. No changes were made.\n'
elif [ "$BUILD_ONLY" -eq 1 ]; then
    printf '\nBuild complete. Run "./install.sh --install-only" to install.\n'
else
    printf '\nGNOME 2.10 installation complete.\n'
fi
