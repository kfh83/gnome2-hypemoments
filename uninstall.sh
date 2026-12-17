#!/bin/sh
# One-command uninstall script for GNOME 2.10 on modern Linux systems.
# Supports both freshly built trees and already-installed environments without a build directory.
set -eu

REPO_ROOT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
cd "$REPO_ROOT"

DRY_RUN=0
for arg in "$@"; do
    case "$arg" in
        --dry-run|-h|--help)
            DRY_RUN=1
            ;;
    esac
done

if ! command -v python3 >/dev/null 2>&1; then
    printf 'Error: python3 is required to run the uninstaller.\n' >&2
    exit 1
fi

SUDO_CMD=""
if [ "$DRY_RUN" -eq 0 ] && [ "$(id -u)" -ne 0 ]; then
    if command -v sudo >/dev/null 2>&1; then
        SUDO_CMD="sudo"
    elif command -v doas >/dev/null 2>&1; then
        SUDO_CMD="doas"
    else
        printf 'Error: root privileges are required to uninstall (install sudo/doas, run as root, or pass --dry-run).\n' >&2
        exit 1
    fi
fi

if [ -n "$SUDO_CMD" ]; then
    exec "$SUDO_CMD" python3 "$REPO_ROOT/tools/uninstall_desktop.py" "$@"
else
    exec python3 "$REPO_ROOT/tools/uninstall_desktop.py" "$@"
fi
