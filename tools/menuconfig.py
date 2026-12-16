#!/usr/bin/env python3
"""Interactive Linux-kernel-style build configuration tool for GNOME 2.10.

Supports a curses menuconfig TUI, presets, automatic dependency resolution,
Kconfig-style .config persistence, and Meson build directory setup.
"""

from __future__ import annotations

import argparse
import curses
import dataclasses
import glob
import os
import pathlib
import re
import shlex
import shutil
import subprocess
import sys
from typing import Dict, Iterable, List, Optional, Sequence, Set, Tuple

REPO_ROOT = pathlib.Path(__file__).resolve().parent.parent
DEFAULT_CONFIG_PATH = REPO_ROOT / ".config"


@dataclasses.dataclass(frozen=True)
class Component:
    name: str
    label: str
    category: str
    description: str
    deps: Tuple[str, ...] = ()
    optional_deps: Tuple[str, ...] = ()


CATEGORIES: Tuple[Tuple[str, str], ...] = (
    ("platform", "Platform Libraries"),
    ("themes", "Themes, Icons, and Documentation Tools"),
    ("core", "Core Desktop Shell"),
    ("libs", "Printing and UI Libraries"),
    ("web", "Web Browser and Help"),
    ("pim", "Evolution PIM Suite"),
    ("apps", "Desktop Accessories and Document Viewers"),
    ("media", "Multimedia and Games"),
    ("system", "System, Network, and Administration"),
    ("a11y", "Accessibility"),
)

# Exact build order matching top-level meson.build.
COMPONENTS: Tuple[Component, ...] = (
    # Platform Libraries
    Component(
        "gnome-compat",
        "GNOME 2.10 Compatibility Library",
        "platform",
        "Static compatibility helpers bridging 2.10 components to modern librsvg and GTK bookmark APIs.",
        (),
    ),
    Component(
        "ORBit2",
        "ORBit2 CORBA ORB",
        "platform",
        "High-performance CORBA 2.4 object request broker used by GConf, Bonobo, and GNOME IPC.",
        (),
    ),
    Component(
        "GConf",
        "GConf Configuration System",
        "platform",
        "Configuration database daemon and client library storing GNOME 2.10 desktop preferences.",
        ("ORBit2",),
    ),
    Component(
        "libbonobo",
        "Bonobo Component Architecture",
        "platform",
        "CORBA-based component and activation framework used by applets, Nautilus, and Evolution.",
        ("ORBit2",),
    ),
    Component(
        "gnome-mime-data",
        "GNOME MIME Database",
        "platform",
        "Base MIME type and application registry definitions used by gnome-vfs.",
        (),
    ),
    Component(
        "gnome-vfs",
        "GNOME Virtual File System",
        "platform",
        "Virtual filesystem library integrated with UDisks2, Avahi, and GFileMonitor.",
        ("GConf", "ORBit2", "gnome-mime-data", "libbonobo"),
    ),
    Component(
        "libglade",
        "libglade UI Loader",
        "platform",
        "Runtime loader for Glade XML user interface files.",
        (),
    ),
    Component(
        "libgnome",
        "libgnome Core Library",
        "platform",
        "Non-GUI GNOME core library with libcanberra sound support and default desktop schemas.",
        ("GConf", "ORBit2", "gnome-vfs", "libbonobo"),
    ),
    Component(
        "libbonoboui",
        "Bonobo UI Library",
        "platform",
        "User interface component library for Bonobo controls, menus, and toolbars.",
        ("GConf", "ORBit2", "libbonobo", "libglade", "libgnome"),
    ),
    Component(
        "gnome-keyring",
        "GNOME Keyring Compatibility Library",
        "platform",
        "GNOME 2.10 keyring API backed by the modern system secret service through libsecret.",
        (),
    ),
    Component(
        "libgnomeui",
        "libgnomeui GUI Library",
        "platform",
        "Core GNOME 2.10 GTK user interface library.",
        ("GConf", "gnome-keyring", "gnome-vfs", "libbonobo", "libbonoboui", "libglade", "libgnome"),
    ),
    # Evolution Data Server sits early in build order so gnome-panel can link it optionally.
    Component(
        "libsoup",
        "libsoup 2.2 HTTP Library",
        "pim",
        "HTTP client and server library required by Evolution Data Server and Evolution.",
        (),
    ),
    Component(
        "evolution-data-server",
        "Evolution Data Server",
        "pim",
        "Address book, calendar, and mail storage backend used by Evolution and the Panel clock.",
        ("GConf", "ORBit2", "gnome-vfs", "libbonobo", "libbonoboui", "libglade", "libgnome", "libgnomeui", "libsoup"),
    ),
    # Themes, Icons, and Documentation Tools
    Component(
        "gnome-icon-theme",
        "GNOME Icon Theme",
        "themes",
        "Default GNOME 2.10 icon theme, icon name mapping, and bridge tool for modern icon themes.",
        (),
    ),
    Component(
        "gtk-engines",
        "GTK 2 Theme Engines",
        "themes",
        "Classic GTK 2 theme engines including Clearlooks, Crux, Industrial, Metal, Mist, and Redmond.",
        (),
    ),
    Component(
        "gnome-themes",
        "GNOME Desktop Themes",
        "themes",
        "Standard GNOME 2.10 desktop and accessibility themes.",
        ("gnome-icon-theme", "gtk-engines"),
    ),
    Component(
        "gnome-themes-extras",
        "GNOME Extra Themes",
        "themes",
        "Extra classic GTK 2, Metacity, and SVG icon themes (Amaranth, Gorilla, Lush, Nuvola, Wasp).",
        ("gnome-icon-theme", "gtk-engines"),
    ),
    Component(
        "scrollkeeper",
        "ScrollKeeper Documentation Catalog",
        "themes",
        "OMF documentation metadata catalog and preinstall tools used by GNOME manuals.",
        (),
    ),
    # Core Desktop Shell
    Component(
        "gnome-desktop",
        "libgnome-desktop and About GNOME",
        "core",
        "Shared desktop item library, screen utilities, and the About GNOME dialog.",
        ("GConf", "gnome-vfs", "libbonoboui", "libgnomeui", "scrollkeeper"),
    ),
    Component(
        "libwnck",
        "Window Navigator Construction Kit",
        "core",
        "Window list, workspace switcher, and EWMH window management toolkit.",
        (),
    ),
    Component(
        "gnome-backgrounds",
        "GNOME Desktop Backgrounds",
        "themes",
        "Default GNOME 2.10 wallpaper collection.",
        (),
    ),
    Component(
        "gnome-audio",
        "GNOME Audio",
        "themes",
        "Default GNOME 2 system and GTK event sound effects (startup, shutdown, alerts).",
        (),
    ),
    Component(
        "gnome-menus",
        "GNOME Desktop Menus",
        "core",
        "Freedesktop.org application menu layout library and Applications/Desktop menu files.",
        ("gnome-vfs",),
    ),
    Component(
        "gnome-panel",
        "GNOME Panel",
        "core",
        "Top and bottom desktop panels, application menus, clock, window list, and notification area.",
        (
            "GConf",
            "ORBit2",
            "gnome-compat",
            "gnome-desktop",
            "gnome-menus",
            "gnome-vfs",
            "libbonobo",
            "libbonoboui",
            "libglade",
            "libgnomeui",
            "libwnck",
            "scrollkeeper",
        ),
        optional_deps=("evolution-data-server",),
    ),
    Component(
        "gnome-session",
        "GNOME Session Manager",
        "core",
        "Session startup, splash screen, environment setup, and logout manager.",
        ("GConf", "gnome-vfs", "libbonobo", "libgnome", "libgnomeui"),
    ),
    Component(
        "vte",
        "VTE (vte-gnome2)",
        "core",
        "Modernized GTK 2 terminal emulator widget with 24-bit truecolor, Sixel/Kitty/iTerm2 images, OSC 52, and legacy fake transparency.",
        (),
    ),
    Component(
        "gnome-terminal",
        "GNOME Terminal",
        "core",
        "Tabbed terminal emulator using the bundled modernized vte-gnome2 widget and GConf profiles.",
        ("GConf", "gnome-vfs", "libbonobo", "libbonoboui", "libglade", "libgnomeui", "scrollkeeper", "vte"),
    ),
    Component(
        "gnome-applets",
        "GNOME Panel Applets",
        "core",
        "Panel applets including PulseAudio volume control, UPower battery monitor, weather, and drive mount.",
        ("gnome-panel", "gnome-vfs", "libglade", "libgnomeui", "libwnck", "scrollkeeper"),
    ),
    Component(
        "eel",
        "Eazel Extensions Library (EEL)",
        "core",
        "Widget and background extensions library used by Nautilus, gedit, and nautilus-cd-burner.",
        ("GConf", "gnome-desktop", "gnome-menus", "gnome-vfs", "libglade", "libgnome", "libgnomeui"),
    ),
    Component(
        "nautilus",
        "Nautilus File Manager",
        "core",
        "Spatial and browser file manager, desktop icon handler, and GStreamer sound previews.",
        ("GConf", "ORBit2", "eel", "gnome-compat", "gnome-desktop", "gnome-vfs", "libbonobo", "libglade", "libgnome", "libgnomeui"),
    ),
    Component(
        "nautilus-open-terminal",
        "Nautilus Open in Terminal",
        "core",
        "Nautilus extension adding 'Open in Terminal' to folder, desktop, and SFTP context menus.",
        ("GConf", "gnome-desktop", "gnome-vfs", "nautilus"),
    ),
    Component(
        "metacity",
        "Metacity Window Manager",
        "core",
        "GNOME 2.10 window manager and theme renderer.",
        ("GConf",),
    ),
    Component(
        "gnome-doc-utils",
        "GNOME Documentation Utilities",
        "themes",
        "XSLT stylesheets, xml2po, and manual build helper for GNOME DocBook help.",
        (),
    ),
    # Web Browser and Help
    Component(
        "mozilla",
        "Mozilla 1.7.13 Gecko Engine",
        "web",
        "Embedded Gecko 1.7.13 rendering engine used by Yelp and Epiphany. Large build.",
        (),
    ),
    Component(
        "yelp",
        "Yelp Help Browser",
        "web",
        "GNOME 2.10 DocBook, info, and man page help browser rendered with Gecko.",
        ("GConf", "ORBit2", "gnome-doc-utils", "gnome-vfs", "libbonobo", "libbonoboui", "libglade", "libgnome", "libgnomeui", "mozilla"),
    ),
    Component(
        "control-center",
        "GNOME Control Center",
        "core",
        "Desktop preference capplets and gnome-settings-daemon.",
        (
            "GConf",
            "ORBit2",
            "gnome-desktop",
            "gnome-menus",
            "gnome-vfs",
            "libbonobo",
            "libbonoboui",
            "libglade",
            "libgnome",
            "libgnomeui",
            "metacity",
            "nautilus",
        ),
    ),
    Component(
        "gnome2-user-docs",
        "GNOME 2 User Guide",
        "web",
        "Desktop User Guide, Accessibility Guide, and System Administration Guide manuals.",
        ("scrollkeeper",),
        optional_deps=("gnome-doc-utils",),
    ),
    # Printing and UI Libraries
    Component(
        "libgnomeprint",
        "GNOME Print Engine",
        "libs",
        "Printing architecture with CUPS 2 support.",
        (),
    ),
    Component(
        "libgnomeprintui",
        "GNOME Print Dialogs",
        "libs",
        "GTK print setup, preview, and page dialog widgets.",
        ("libglade", "libgnomeprint"),
    ),
    Component(
        "gal",
        "GNOME Application Libs (GAL)",
        "libs",
        "Table, tree, and widget toolkit used by Evolution.",
        ("libglade", "libgnome", "libgnomeprint", "libgnomeprintui", "libgnomeui"),
    ),
    Component(
        "gtkhtml",
        "GtkHTML 3.6 Widget",
        "libs",
        "Lightweight HTML renderer and composer widget used by Evolution.",
        ("ORBit2", "libbonobo", "libbonoboui", "libglade", "libgnomeprint", "libgnomeprintui", "libgnomeui"),
    ),
    Component(
        "gtksourceview",
        "GtkSourceView 1.2",
        "libs",
        "Syntax-highlighting text widget used by gedit.",
        ("gnome-vfs", "libgnomeprint", "libgnomeprintui"),
    ),
    # Accessibility infrastructure
    Component(
        "at-spi",
        "AT-SPI Accessibility Framework",
        "a11y",
        "Assistive Technology Service Provider Interface registry and client library.",
        ("ORBit2", "libbonobo"),
    ),
    Component(
        "libgail-gnome",
        "GAIL GNOME Accessibility Module",
        "a11y",
        "Accessibility implementation for Bonobo and GNOME Panel widgets.",
        ("at-spi", "gnome-panel", "libbonobo", "libbonoboui", "libgnomeui"),
    ),
    # Display Manager
    Component(
        "gdm",
        "GDM Display Manager",
        "core",
        "GNOME Display Manager 2.8 login greeter, setup tool, and systemd unit.",
        ("gnome-compat", "libbonoboui", "libglade", "libgnome", "libgnomeui", "scrollkeeper"),
    ),
    # Desktop Accessories and Document Viewers
    Component(
        "eog",
        "Eye of GNOME Image Viewer",
        "apps",
        "Image viewer and collection browser.",
        ("gnome-vfs", "libbonoboui", "libglade", "libgnomeui", "scrollkeeper"),
    ),
    Component(
        "gthumb",
        "gThumb Image Viewer",
        "apps",
        "Image viewer, browser, EXIF inspector, and photo organizer.",
        ("GConf", "gnome-vfs", "libglade", "libgnome", "libgnomeprint", "libgnomeprintui", "libgnomeui", "scrollkeeper"),
    ),
    Component(
        "gedit",
        "gedit Text Editor",
        "apps",
        "Tabbed text editor with syntax highlighting and printing.",
        ("ORBit2", "eel", "gtksourceview", "libbonobo", "libbonoboui", "libglade", "libgnomeprintui", "libgnomeui", "scrollkeeper"),
    ),
    Component(
        "file-roller",
        "File Roller Archive Manager",
        "apps",
        "Archive manager and Nautilus context-menu extension.",
        ("gnome-vfs", "libbonobo", "libbonoboui", "libglade", "libgnome", "libgnomeui", "nautilus", "scrollkeeper"),
    ),
    Component(
        "gconf-editor",
        "Configuration Editor",
        "apps",
        "Graphical editor for inspecting and modifying GConf keys.",
        ("GConf", "libgnome", "libgnomeui", "scrollkeeper"),
    ),
    Component(
        "gcalctool",
        "Calculator (gcalctool)",
        "apps",
        "Basic, financial, and scientific desktop calculator.",
        ("GConf", "libgnome", "libgnomeui", "scrollkeeper"),
    ),
    Component(
        "gucharmap",
        "Character Map (gucharmap)",
        "apps",
        "Unicode character browser and font inspection tool.",
        ("gnome-doc-utils", "libgnome", "libgnomeui", "scrollkeeper"),
    ),
    Component(
        "zenity",
        "Zenity Dialog Tool",
        "apps",
        "Command-line tool to display GTK dialogs from shell scripts.",
        ("libglade", "scrollkeeper"),
    ),
    Component(
        "bug-buddy",
        "Bug Buddy Crash Reporter",
        "apps",
        "Graphical crash reporting assistant.",
        ("gnome-desktop", "gnome-doc-utils", "gnome-menus", "gnome-vfs", "libbonobo", "libglade", "libgnome", "libgnomeui"),
    ),
    # System, Network, and Administration
    Component(
        "gnome-system-monitor",
        "System Monitor",
        "system",
        "Process viewer, resource graphs, and filesystem usage monitor.",
        ("GConf", "gnome-vfs", "libgnome", "libgnomeui", "libwnck", "scrollkeeper"),
    ),
    Component(
        "gnome-netstatus",
        "Network Monitor Applet",
        "system",
        "Panel applet showing network interface activity and statistics.",
        ("gnome-panel", "libglade", "libgnomeui", "scrollkeeper"),
    ),
    Component(
        "gnome-nettool",
        "Network Tools",
        "system",
        "Graphical front-end for ping, traceroute, netstat, lookup, and finger.",
        ("GConf", "libglade", "libgnome", "libgnomeui"),
    ),
    Component(
        "vino",
        "Vino Remote Desktop Server",
        "system",
        "Built-in VNC desktop sharing server and preferences dialog.",
        ("GConf", "ORBit2", "libbonobo", "libglade", "libgnomeui"),
    ),
    # Multimedia and Document Viewers
    Component(
        "nautilus-cd-burner",
        "CD/DVD Creator",
        "media",
        "Optical disc burning library and Nautilus burn:// extension.",
        ("eel", "gnome-vfs", "libglade", "libgnome", "libgnomeui", "nautilus"),
    ),
    Component(
        "ggv",
        "GNOME Ghostview (PostScript Viewer)",
        "apps",
        "PostScript and EPS document viewer.",
        ("ORBit2", "libbonobo", "libgnomeui", "scrollkeeper"),
    ),
    Component(
        "gnome-utils",
        "GNOME Utilities",
        "apps",
        "Dictionary, Search Tool, Screenshot, Log Viewer, and Floppy Formatter.",
        ("gnome-desktop", "gnome-panel", "gnome-vfs", "libglade", "libgnome", "libgnomeprint", "libgnomeprintui", "libgnomeui", "scrollkeeper"),
    ),
    Component(
        "gpdf",
        "GPDF Document Viewer",
        "apps",
        "PDF viewer with Bonobo embedding and printing.",
        ("GConf", "gnome-vfs", "libbonobo", "libbonoboui", "libglade", "libgnomeprint", "libgnomeprintui", "libgnomeui", "scrollkeeper"),
    ),
    Component(
        "gnome-media",
        "GNOME Media Tools",
        "media",
        "Volume control, sound recorder, CD player, and GStreamer properties.",
        ("GConf", "ORBit2", "gnome-vfs", "libbonobo", "libglade", "libgnome", "libgnomeui", "nautilus-cd-burner", "scrollkeeper"),
    ),
    Component(
        "totem",
        "Totem Movie Player",
        "media",
        "GStreamer 1.0 video and audio player with Nautilus properties page.",
        ("GConf", "gnome-desktop", "gnome-vfs", "libglade", "libgnome", "libgnomeui", "nautilus", "nautilus-cd-burner", "scrollkeeper"),
    ),
    Component(
        "rhythmbox",
        "Rhythmbox Music Player",
        "media",
        "Music library organizer, internet radio, and audio player using GStreamer 1.0.",
        ("GConf", "ORBit2", "gnome-vfs", "libbonobo", "libbonoboui", "libglade", "libgnome", "libgnomeui", "scrollkeeper"),
    ),
    Component(
        "sound-juicer",
        "Sound Juicer CD Ripper",
        "media",
        "Audio CD extractor using GStreamer 1.0 and GNOME audio profiles.",
        ("GConf", "gnome-media", "gnome-vfs", "libglade", "libgnome", "libgnomeui", "nautilus-cd-burner", "scrollkeeper"),
    ),
    Component(
        "gnome-games",
        "GNOME Games",
        "media",
        "Classic GNOME 2.10 game suite including AisleRiot, Mines, Nibbles, Mahjongg, and Tetravex.",
        ("GConf", "gnome-compat", "gnome-vfs", "libglade", "libgnome", "libgnomeui", "scrollkeeper"),
    ),
    Component(
        "evolution-webcal",
        "Evolution Webcal Handler",
        "pim",
        "URL handler for subscribing to webcal:// calendars in Evolution Data Server.",
        ("evolution-data-server", "libgnomeui", "libsoup"),
    ),
    Component(
        "gnome-volume-manager",
        "GNOME Volume Manager",
        "system",
        "Removable media automount and policy daemon integrated with GIO/UDisks2.",
        ("GConf", "libglade", "libgnome", "libgnomeui"),
    ),
    Component(
        "system-tools-backends",
        "System Tools Backends",
        "system",
        "Configuration helper scripts used by gnome-system-tools.",
        (),
    ),
    # Accessibility tools
    Component(
        "gnome-speech",
        "GNOME Speech Drivers",
        "a11y",
        "Text-to-speech Bonobo service layer.",
        ("ORBit2", "libbonobo"),
    ),
    Component(
        "gnome-mag",
        "GNOME Magnifier",
        "a11y",
        "Screen magnification service for assistive technologies.",
        ("ORBit2", "at-spi", "libbonobo"),
    ),
    Component(
        "dasher",
        "Dasher Predictive Text Entry",
        "a11y",
        "Information-efficient zooming text entry interface.",
        ("GConf", "ORBit2", "at-spi", "gnome-speech", "gnome-vfs", "libbonobo", "libglade", "libgnome", "libgnomeui", "libwnck", "scrollkeeper"),
    ),
    Component(
        "gok",
        "GNOME On-Screen Keyboard (GOK)",
        "a11y",
        "Dynamic on-screen keyboard and switch-access tool.",
        ("GConf", "at-spi", "gnome-speech", "libbonobo", "libglade", "libgnome", "libgnomeui", "libwnck", "scrollkeeper"),
    ),
    Component(
        "gnopernicus",
        "Gnopernicus Screen Reader",
        "a11y",
        "Screen reader, braille display, and magnifier controller.",
        ("GConf", "ORBit2", "at-spi", "gnome-mag", "gnome-speech", "libbonobo", "libglade", "libgnome", "libgnomeui", "scrollkeeper"),
    ),
    Component(
        "gnome-system-tools",
        "GNOME System Tools",
        "system",
        "Users, network, time, services, shared folders, and boot administration tools.",
        ("GConf", "libglade", "libgnomeui", "nautilus", "scrollkeeper", "system-tools-backends"),
    ),
    Component(
        "evolution",
        "Evolution Mail and Calendar",
        "pim",
        "Full email, calendar, tasks, and contacts groupware suite.",
        (
            "GConf",
            "ORBit2",
            "evolution-data-server",
            "gal",
            "gnome-vfs",
            "gtkhtml",
            "libbonobo",
            "libbonoboui",
            "libglade",
            "libgnome",
            "libgnomeprint",
            "libgnomeprintui",
            "libgnomeui",
            "libsoup",
            "scrollkeeper",
        ),
    ),
    Component(
        "ximian-connector",
        "Evolution Exchange Connector",
        "pim",
        "Microsoft Exchange plugin for Evolution.",
        (
            "GConf",
            "ORBit2",
            "evolution",
            "evolution-data-server",
            "gal",
            "libbonobo",
            "libbonoboui",
            "libglade",
            "libgnome",
            "libgnomeui",
            "libsoup",
        ),
    ),
    Component(
        "epiphany",
        "Epiphany Web Browser",
        "web",
        "GNOME 2.10 Gecko web browser built on Mozilla 1.7.13.",
        ("GConf", "ORBit2", "gnome-desktop", "gnome-vfs", "libbonobo", "libglade", "libgnome", "libgnomeui", "mozilla", "scrollkeeper"),
    ),
    Component(
        "epiphany-extensions",
        "Epiphany Extensions",
        "web",
        "Official extension pack for Epiphany 1.6 (actions, adblock, gestures, page-info, sidebar, smart-bookmarks, tab-groups, and more).",
        ("epiphany", "mozilla"),
    ),
)

COMPONENT_MAP: Dict[str, Component] = {c.name: c for c in COMPONENTS}
COMPONENT_ORDER: Tuple[str, ...] = tuple(c.name for c in COMPONENTS)
CATEGORY_MAP: Dict[str, str] = dict(CATEGORIES)

BUILDTYPES: Tuple[str, ...] = ("debugoptimized", "release", "debug", "plain")
SANITIZE_MODES: Tuple[str, ...] = ("none", "address,undefined")


@dataclasses.dataclass(frozen=True)
class Preset:
    name: str
    title: str
    description: str
    components: Tuple[str, ...]


_PLATFORM_SET: Tuple[str, ...] = (
    "gnome-compat",
    "ORBit2",
    "GConf",
    "libbonobo",
    "gnome-mime-data",
    "gnome-vfs",
    "libglade",
    "libgnome",
    "libbonoboui",
    "gnome-keyring",
    "libgnomeui",
)

_MINIMAL_DESKTOP: Tuple[str, ...] = (
    "gnome-themes",
    "gnome-backgrounds",
    "gnome-audio",
    "gnome-panel",
    "gnome-session",
    "gnome-terminal",
    "nautilus",
    "nautilus-open-terminal",
    "metacity",
    "control-center",
)

_STANDARD_DESKTOP: Tuple[str, ...] = _MINIMAL_DESKTOP + (
    "gdm",
    "gnome-applets",
    "eog",
    "gedit",
    "file-roller",
    "gconf-editor",
    "gcalctool",
    "gucharmap",
    "zenity",
    "gnome-utils",
    "gpdf",
    "ggv",
    "gnome-media",
    "totem",
    "gnome-system-monitor",
    "gnome-netstatus",
    "gnome-nettool",
    "vino",
    "gnome-volume-manager",
    "gnome-system-tools",
)

PRESETS: Tuple[Preset, ...] = (
    Preset(
        "minimal",
        "Minimal Desktop",
        "Lean bootable GNOME 2.10 desktop: platform, themes, Metacity, Panel, Session, Nautilus, Terminal, Control Center.",
        _MINIMAL_DESKTOP,
    ),
    Preset(
        "desktop",
        "Standard Desktop (no Mozilla / Evolution / A11y)",
        "Everyday GNOME 2.10 desktop with GDM, applets, gedit, eog, file-roller, Totem, media, PDF/PS viewers, and system tools.",
        _STANDARD_DESKTOP,
    ),
    Preset(
        "desktop-web",
        "Standard Desktop + Web & Help (Mozilla / Epiphany / Yelp)",
        "Standard Desktop plus Mozilla 1.7.13 Gecko, Epiphany web browser, Yelp help viewer, and GNOME2 User Docs.",
        _STANDARD_DESKTOP + ("epiphany", "yelp", "gnome2-user-docs"),
    ),
    Preset(
        "desktop-pim",
        "Standard Desktop + Evolution PIM",
        "Standard Desktop plus Evolution Data Server, Evolution groupware, Webcal handler, and Exchange Connector.",
        _STANDARD_DESKTOP + ("evolution", "evolution-webcal", "ximian-connector"),
    ),
    Preset(
        "accessibility",
        "Standard Desktop + Accessibility",
        "Standard Desktop plus AT-SPI, libgail-gnome, gnome-speech, gnome-mag, Dasher, GOK, and Gnopernicus.",
        _STANDARD_DESKTOP + ("libgail-gnome", "dasher", "gok", "gnopernicus"),
    ),
    Preset(
        "full",
        "Full GNOME 2.10 (all components)",
        "Every ported component in the repository, matching default meson setup.",
        COMPONENT_ORDER,
    ),
    Preset(
        "platform",
        "Platform Libraries Only",
        "Core GNOME 2.10 platform libraries without desktop shell or applications.",
        _PLATFORM_SET,
    ),
)

PRESET_MAP: Dict[str, Preset] = {p.name: p for p in PRESETS}


def symbol_name(component_name: str) -> str:
    return "CONFIG_" + re.sub(r"[^A-Za-z0-9]", "_", component_name).upper()


SYMBOL_TO_COMPONENT: Dict[str, str] = {symbol_name(c.name): c.name for c in COMPONENTS}


def default_native_file(lib_dir: str = "/lib") -> str:
    if glob.glob(os.path.join(lib_dir, "ld-musl-*.so.1")):
        return "meson/clang-musl.ini"
    return "meson/clang.ini"


class BuildConfig:
    def __init__(self) -> None:
        self.prefix: str = "/usr/local"
        self.build_dir: str = "build"
        self.buildtype: str = "debugoptimized"
        self.native_file: str = default_native_file()
        self.sanitize: str = "none"
        self.werror: bool = True
        self.explicit: Set[str] = set(COMPONENT_ORDER)
        self.dirty: bool = False

    def apply_preset(self, preset_name: str) -> None:
        if preset_name not in PRESET_MAP:
            raise ValueError(f"Unknown preset: {preset_name}")
        self.explicit = set(PRESET_MAP[preset_name].components)
        self.dirty = True

    def transitive_deps(self, comp_name: str) -> Set[str]:
        seen: Set[str] = set()
        stack = list(COMPONENT_MAP[comp_name].deps)
        while stack:
            cur = stack.pop()
            if cur not in seen:
                seen.add(cur)
                stack.extend(COMPONENT_MAP[cur].deps)
        return seen

    def resolved_set(self) -> Set[str]:
        enabled: Set[str] = set(self.explicit)
        for name in list(self.explicit):
            enabled.update(self.transitive_deps(name))
        return enabled

    def resolved_list(self) -> List[str]:
        enabled = self.resolved_set()
        return [name for name in COMPONENT_ORDER if name in enabled]

    def auto_selected_set(self) -> Set[str]:
        return self.resolved_set() - self.explicit

    def direct_dependents(self, comp_name: str, enabled: Optional[Set[str]] = None) -> List[str]:
        if enabled is None:
            enabled = self.resolved_set()
        return [
            c.name
            for c in COMPONENTS
            if c.name in enabled and comp_name in c.deps
        ]

    def transitive_dependents(self, comp_name: str, enabled: Optional[Set[str]] = None) -> List[str]:
        if enabled is None:
            enabled = self.resolved_set()
        found: Set[str] = set()
        stack = [comp_name]
        while stack:
            cur = stack.pop()
            for dep_of in self.direct_dependents(cur, enabled):
                if dep_of not in found:
                    found.add(dep_of)
                    stack.append(dep_of)
        return [name for name in COMPONENT_ORDER if name in found]

    def enable(self, comp_name: str) -> None:
        if comp_name not in COMPONENT_MAP:
            raise ValueError(f"Unknown component: {comp_name}")
        if comp_name not in self.explicit:
            self.explicit.add(comp_name)
            self.dirty = True

    def disable(self, comp_name: str, cascade: bool = False) -> Tuple[bool, List[str]]:
        """Disable a component.

        Returns (success, blocking_dependents). If cascade is True, disables
        the component and all enabled components that depend on it.
        """
        if comp_name not in COMPONENT_MAP:
            raise ValueError(f"Unknown component: {comp_name}")
        enabled = self.resolved_set()
        if comp_name not in enabled:
            return True, []
        dependents = self.transitive_dependents(comp_name, enabled)
        if dependents and not cascade:
            return False, dependents
        for dep in dependents:
            self.explicit.discard(dep)
        self.explicit.discard(comp_name)
        self.dirty = True
        return True, dependents

    def state_symbol(self, comp_name: str) -> str:
        if comp_name in self.explicit:
            return "[*]"
        if comp_name in self.auto_selected_set():
            return "-*-"
        return "[ ]"

    def to_kconfig_text(self) -> str:
        enabled = self.resolved_set()
        explicit_sorted = [n for n in COMPONENT_ORDER if n in self.explicit]
        lines: List[str] = [
            "#",
            "# Automatically generated file; DO NOT EDIT.",
            "# GNOME 2.10 Build Configuration",
            "#",
            f"# EXPLICIT_COMPONENTS={','.join(explicit_sorted)}",
            "",
            "#",
            "# Build Options",
            "#",
            f'CONFIG_PREFIX="{self.prefix}"',
            f'CONFIG_BUILD_DIR="{self.build_dir}"',
            f'CONFIG_BUILDTYPE="{self.buildtype}"',
            f'CONFIG_NATIVE_FILE="{self.native_file}"',
            f'CONFIG_SANITIZE="{self.sanitize}"',
            "CONFIG_WERROR=y" if self.werror else "# CONFIG_WERROR is not set",
        ]
        for cat_id, cat_title in CATEGORIES:
            lines.extend(["", "#", f"# {cat_title}", "#"])
            for comp in COMPONENTS:
                if comp.category != cat_id:
                    continue
                sym = symbol_name(comp.name)
                if comp.name in enabled:
                    lines.append(f"{sym}=y")
                else:
                    lines.append(f"# {sym} is not set")
        lines.append("")
        return "\n".join(lines)

    def save(self, path: pathlib.Path = DEFAULT_CONFIG_PATH) -> None:
        if path.exists():
            backup = path.with_name(path.name + ".old")
            shutil.copy2(path, backup)
        path.write_text(self.to_kconfig_text(), encoding="utf-8")
        self.dirty = False

    def load(self, path: pathlib.Path = DEFAULT_CONFIG_PATH) -> bool:
        if not path.exists():
            return False
        text = path.read_text(encoding="utf-8")
        enabled_from_syms: Set[str] = set()
        explicit_header: Optional[Set[str]] = None

        for raw_line in text.splitlines():
            line = raw_line.strip()
            if line.startswith("# EXPLICIT_COMPONENTS="):
                val = line.split("=", 1)[1].strip()
                explicit_header = {x for x in val.split(",") if x in COMPONENT_MAP}
                continue
            if line == "# CONFIG_WERROR is not set":
                self.werror = False
                continue
            if not line or line.startswith("#"):
                continue
            if "=" not in line:
                continue
            key, val = line.split("=", 1)
            key = key.strip()
            val = val.strip()
            if len(val) >= 2 and val[0] == '"' and val[-1] == '"':
                unquoted = val[1:-1]
            else:
                unquoted = val

            if key == "CONFIG_PREFIX":
                self.prefix = unquoted
            elif key == "CONFIG_BUILD_DIR":
                self.build_dir = unquoted
            elif key == "CONFIG_BUILDTYPE" and unquoted in BUILDTYPES:
                self.buildtype = unquoted
            elif key == "CONFIG_NATIVE_FILE":
                self.native_file = unquoted
            elif key == "CONFIG_SANITIZE" and unquoted in SANITIZE_MODES:
                self.sanitize = unquoted
            elif key == "CONFIG_WERROR":
                self.werror = unquoted.lower() in ("y", "yes", "true", "1")
            elif key in SYMBOL_TO_COMPONENT and val == "y":
                enabled_from_syms.add(SYMBOL_TO_COMPONENT[key])

        if explicit_header is not None:
            # Honor manual edits to CONFIG_*=y lines as well as the explicit header.
            self.explicit = explicit_header & enabled_from_syms
            for name in enabled_from_syms:
                if name not in self.resolved_set():
                    self.explicit.add(name)
        else:
            # Infer minimal explicit roots when .config was hand-edited without header.
            self.explicit = set(enabled_from_syms)
        self.dirty = False
        return True

    def build_meson_command(self, repo_root: pathlib.Path = REPO_ROOT) -> List[str]:
        build_path = pathlib.Path(self.build_dir)
        if not build_path.is_absolute():
            build_path = repo_root / build_path
        coredata = build_path / "meson-private" / "coredata.dat"
        reconfigure = coredata.exists()

        cmd: List[str] = ["meson", "setup"]
        if reconfigure:
            cmd.append("--reconfigure")
        cmd.append(self.build_dir)
        if self.native_file and not reconfigure:
            cmd.extend(["--native-file", self.native_file])
        cmd.extend([
            f"--prefix={self.prefix}",
            f"--buildtype={self.buildtype}",
        ])

        prefix_pc = [
            str(pathlib.Path(self.prefix) / "lib" / "pkgconfig"),
            str(pathlib.Path(self.prefix) / "lib64" / "pkgconfig"),
        ]
        existing_prefix_pc = [d for d in prefix_pc if pathlib.Path(d).is_dir()]
        if existing_prefix_pc:
            cmd.append("--pkg-config-path=" + ":".join(existing_prefix_pc))

        enabled = self.resolved_list()
        if len(enabled) == len(COMPONENTS):
            cmd.append("-Dcomponents=all")
        else:
            cmd.append("-Dcomponents=" + ",".join(enabled))

        if self.sanitize != "none":
            cmd.extend([
                f"-Db_sanitize={self.sanitize}",
                "-Db_lundef=false",
                "-Dc_args=-fno-sanitize=function",
            ])
            if "mozilla" in enabled:
                cmd.append("-Dmozilla:b_sanitize=none")
        else:
            if reconfigure:
                cmd.extend(["-Db_sanitize=none", "-Db_lundef=true", "-Dc_args="])

        if not self.werror:
            for name in enabled:
                cmd.append(f"-D{name}:werror=false")

        return cmd


def check_repo_sync(repo_root: pathlib.Path = REPO_ROOT) -> List[str]:
    """Verify COMPONENTS matches meson.build, meson.options, and subprojects."""
    errors: List[str] = []

    top_meson = (repo_root / "meson.build").read_text(encoding="utf-8")
    m = re.search(r"all_components\s*=\s*\[(.*?)\]", top_meson, re.S)
    if not m:
        errors.append("Could not find all_components list in meson.build")
        meson_comps: List[str] = []
    else:
        meson_comps = re.findall(r"'([^']+)'", m.group(1))
        if tuple(meson_comps) != COMPONENT_ORDER:
            missing = set(meson_comps) - set(COMPONENT_ORDER)
            extra = set(COMPONENT_ORDER) - set(meson_comps)
            if missing:
                errors.append(f"Components in meson.build missing from menuconfig: {sorted(missing)}")
            if extra:
                errors.append(f"Components in menuconfig missing from meson.build: {sorted(extra)}")
            if not missing and not extra:
                errors.append("Component order in menuconfig does not match meson.build")

    options_path = repo_root / "meson.options"
    if not options_path.exists():
        errors.append("meson.options does not exist")
    else:
        opt_text = options_path.read_text(encoding="utf-8")
        cm = re.search(r"choices:\s*\[(.*?)\]", opt_text, re.S)
        if not cm:
            errors.append("Could not find choices list in meson.options")
        else:
            opt_choices = [c for c in re.findall(r"'([^']+)'", cm.group(1)) if c != "all"]
            if tuple(opt_choices) != COMPONENT_ORDER:
                errors.append("choices in meson.options does not match COMPONENT_ORDER")

    # Verify topological ordering of declared deps.
    order_idx = {name: i for i, name in enumerate(COMPONENT_ORDER)}
    for comp in COMPONENTS:
        if not (repo_root / "subprojects" / comp.name).exists():
            errors.append(f"Missing subproject directory: subprojects/{comp.name}")
        for dep in comp.deps:
            if dep not in COMPONENT_MAP:
                errors.append(f"{comp.name} depends on unknown component {dep}")
            elif order_idx[dep] >= order_idx[comp.name]:
                errors.append(f"Topological order error: {comp.name} depends on later component {dep}")

    return errors


# ---------------------------------------------------------------------------
# Curses TUI (Linux kernel menuconfig style)
# ---------------------------------------------------------------------------


class MenuconfigUI:
    def __init__(self, stdscr: "curses._CursesWindow", config: BuildConfig, config_path: pathlib.Path) -> None:
        self.stdscr = stdscr
        self.config = config
        self.config_path = config_path
        self.run_setup_after_exit = False
        self.status_message = "Space/Enter: toggle or open  |  p: presets  |  /: search  |  ?: help  |  s: save"
        self.menu_stack: List[str] = ["root"]
        self.cursor_stack: List[int] = [0]
        self.scroll_stack: List[int] = [0]

        curses.curs_set(0)
        self.stdscr.keypad(True)
        self._init_colors()

    def _init_colors(self) -> None:
        if curses.has_colors():
            curses.start_color()
            curses.use_default_colors()
            curses.init_pair(1, curses.COLOR_WHITE, curses.COLOR_BLUE)   # backdrop & title
            curses.init_pair(2, curses.COLOR_BLACK, curses.COLOR_WHITE)  # dialog body
            curses.init_pair(3, curses.COLOR_WHITE, curses.COLOR_BLUE)   # selected row
            curses.init_pair(4, curses.COLOR_BLUE, curses.COLOR_WHITE)   # dialog title / border accent
            curses.init_pair(5, curses.COLOR_RED, curses.COLOR_WHITE)    # warning / dirty indicator
            curses.init_pair(6, curses.COLOR_BLACK, curses.COLOR_CYAN)   # active button
            self.attr_bg = curses.color_pair(1)
            self.attr_box = curses.color_pair(2)
            self.attr_sel = curses.color_pair(3) | curses.A_BOLD
            self.attr_title = curses.color_pair(4) | curses.A_BOLD
            self.attr_warn = curses.color_pair(5) | curses.A_BOLD
            self.attr_btn = curses.color_pair(6) | curses.A_BOLD
        else:
            self.attr_bg = curses.A_NORMAL
            self.attr_box = curses.A_NORMAL
            self.attr_sel = curses.A_REVERSE
            self.attr_title = curses.A_BOLD
            self.attr_warn = curses.A_BOLD
            self.attr_btn = curses.A_REVERSE

    def _safe_addstr(self, win: "curses._CursesWindow", y: int, x: int, text: str, attr: int = 0) -> None:
        h, w = win.getmaxyx()
        if y < 0 or y >= h or x >= w:
            return
        avail = w - x - 1
        if avail <= 0:
            return
        try:
            win.addnstr(y, x, text, avail, attr)
        except curses.error:
            pass

    def _build_menu_items(self, menu_id: str) -> Tuple[str, List[Tuple[str, str, str]]]:
        """Return (title, [(kind, key, label), ...])."""
        if menu_id == "root":
            items: List[Tuple[str, str, str]] = [
                ("action", "presets", "Load a Preset Configuration  --->"),
                ("submenu", "options", "Build Options  --->"),
                ("sep", "", "--- GNOME 2.10 Component Subsystems ---"),
            ]
            enabled = self.config.resolved_set()
            for cat_id, cat_title in CATEGORIES:
                cat_comps = [c for c in COMPONENTS if c.category == cat_id]
                count = sum(1 for c in cat_comps if c.name in enabled)
                items.append(("submenu", f"cat:{cat_id}", f"{cat_title} ({count}/{len(cat_comps)})  --->"))
            items.extend([
                ("sep", "", "--- Actions ---"),
                ("action", "save", "Save Configuration (.config)"),
                ("action", "setup", "Save Configuration and Run Meson Setup"),
            ])
            return "GNOME 2.10 Build Configuration", items

        if menu_id == "options":
            items = [
                ("opt", "prefix", f"Install prefix: ({self.config.prefix})"),
                ("opt", "build_dir", f"Build directory: ({self.config.build_dir})"),
                ("opt", "buildtype", f"Build type: ({self.config.buildtype})"),
                ("opt", "native_file", f"Meson native file: ({self.config.native_file or '<default compiler>'})"),
                ("opt", "sanitize", f"Sanitizers: ({self.config.sanitize})"),
                ("opt", "werror", f"[{'*' if self.config.werror else ' '}] Treat compiler warnings as errors (werror)"),
            ]
            return "Build Options", items

        if menu_id.startswith("cat:"):
            cat_id = menu_id.split(":", 1)[1]
            items = []
            for comp in COMPONENTS:
                if comp.category != cat_id:
                    continue
                sym = self.config.state_symbol(comp.name)
                items.append(("comp", comp.name, f"{sym} {comp.name:24s} {comp.label}"))
            return CATEGORY_MAP[cat_id], items

        return "Configuration", []

    def _draw_main(self) -> Tuple[str, List[Tuple[str, str, str]]]:
        h, w = self.stdscr.getmaxyx()
        self.stdscr.bkgd(" ", self.attr_bg)
        self.stdscr.erase()

        enabled_count = len(self.config.resolved_set())
        dirty_tag = " [modified]" if self.config.dirty else ""
        header = f" GNOME 2.10 Build Configuration ({enabled_count}/{len(COMPONENTS)} components){dirty_tag}"
        self._safe_addstr(self.stdscr, 0, 0, header.ljust(max(0, w - 1)), self.attr_bg | curses.A_BOLD)
        if h > 1 and w > 2:
            try:
                self.stdscr.hline(1, 0, curses.ACS_HLINE, w - 1, self.attr_bg)
            except curses.error:
                pass

        menu_id = self.menu_stack[-1]
        title, items = self._build_menu_items(menu_id)

        box_h = max(10, h - 4)
        box_w = max(40, w - 4)
        box_y = 2
        box_x = 2
        if box_y + box_h > h - 1:
            box_h = max(6, h - box_y - 1)
        if box_x + box_w > w:
            box_w = max(20, w - box_x)

        win = curses.newwin(box_h, box_w, box_y, box_x)
        win.bkgd(" ", self.attr_box)
        win.box()
        self._safe_addstr(win, 0, 2, f" {title} ", self.attr_title)

        help_line = "Arrow keys navigate. <Enter> selects submenus. <Space>/y/n toggles. <?> help. </> search."
        self._safe_addstr(win, 1, 2, help_line, self.attr_box)
        legend = "Legend: [*] user-selected  -*- required dependency  [ ] disabled"
        self._safe_addstr(win, 2, 2, legend, self.attr_box)

        list_top = 4
        list_h = max(1, box_h - 7)
        cursor = self.cursor_stack[-1]
        scroll = self.scroll_stack[-1]

        if items:
            cursor = max(0, min(cursor, len(items) - 1))
            if items[cursor][0] == "sep":
                cursor = self._next_selectable(items, cursor, 1)
            self.cursor_stack[-1] = cursor
            if cursor < scroll:
                scroll = cursor
            elif cursor >= scroll + list_h:
                scroll = cursor - list_h + 1
            self.scroll_stack[-1] = max(0, scroll)

        for idx in range(list_h):
            item_idx = scroll + idx
            if item_idx >= len(items):
                break
            kind, _key, label = items[item_idx]
            y = list_top + idx
            if kind == "sep":
                self._safe_addstr(win, y, 3, label, self.attr_title)
            elif item_idx == cursor:
                self._safe_addstr(win, y, 2, (" " + label).ljust(max(1, box_w - 5)), self.attr_sel)
            else:
                self._safe_addstr(win, y, 3, label, self.attr_box)

        if box_h > 6:
            try:
                win.hline(box_h - 3, 1, curses.ACS_HLINE, box_w - 2, self.attr_box)
            except curses.error:
                pass
        nav_hint = "<Select>  <Presets:p>  <Search:/>  <Help:?>  <Save:s>  <Setup:x>  <Back/Exit:Esc>"
        self._safe_addstr(win, box_h - 2, 2, nav_hint, self.attr_btn)

        self._safe_addstr(self.stdscr, h - 1, 1, self.status_message, self.attr_bg)

        self.stdscr.noutrefresh()
        win.noutrefresh()
        curses.doupdate()
        return title, items

    def _next_selectable(self, items: Sequence[Tuple[str, str, str]], start: int, step: int) -> int:
        n = len(items)
        if n == 0:
            return 0
        pos = start
        for _ in range(n):
            if 0 <= pos < n and items[pos][0] != "sep":
                return pos
            pos += step
        return max(0, min(start, n - 1))

    def _show_message_box(self, title: str, lines: Sequence[str]) -> None:
        h, w = self.stdscr.getmaxyx()
        bw = min(w - 4, max(44, max((len(x) for x in lines), default=20) + 6))
        bh = min(h - 4, len(lines) + 6)
        by = max(1, (h - bh) // 2)
        bx = max(1, (w - bw) // 2)
        win = curses.newwin(bh, bw, by, bx)
        win.bkgd(" ", self.attr_box)
        win.keypad(True)
        scroll = 0
        body_h = max(1, bh - 5)

        while True:
            win.erase()
            win.box()
            self._safe_addstr(win, 0, 2, f" {title} ", self.attr_title)
            for i in range(body_h):
                idx = scroll + i
                if idx >= len(lines):
                    break
                self._safe_addstr(win, 2 + i, 2, lines[idx], self.attr_box)
            self._safe_addstr(win, bh - 2, max(2, (bw - 10) // 2), " < OK > ", self.attr_btn)
            win.refresh()
            ch = win.getch()
            if ch in (curses.KEY_UP, ord("k")):
                scroll = max(0, scroll - 1)
            elif ch in (curses.KEY_DOWN, ord("j")):
                scroll = min(max(0, len(lines) - body_h), scroll + 1)
            elif ch in (10, 13, 27, ord(" "), ord("q")):
                break

    def _confirm_box(self, title: str, lines: Sequence[str], yes_label: str = "Yes", no_label: str = "No") -> bool:
        h, w = self.stdscr.getmaxyx()
        bw = min(w - 4, max(46, max((len(x) for x in lines), default=20) + 6))
        bh = min(h - 4, len(lines) + 6)
        by = max(1, (h - bh) // 2)
        bx = max(1, (w - bw) // 2)
        win = curses.newwin(bh, bw, by, bx)
        win.bkgd(" ", self.attr_box)
        win.keypad(True)
        choice = True

        while True:
            win.erase()
            win.box()
            self._safe_addstr(win, 0, 2, f" {title} ", self.attr_title)
            for i, line in enumerate(lines[: max(1, bh - 5)]):
                self._safe_addstr(win, 2 + i, 2, line, self.attr_box)
            yes_txt = f" < {yes_label} > "
            no_txt = f" < {no_label} > "
            mid = bw // 2
            self._safe_addstr(win, bh - 2, max(2, mid - len(yes_txt) - 2), yes_txt, self.attr_btn if choice else self.attr_box)
            self._safe_addstr(win, bh - 2, min(bw - len(no_txt) - 2, mid + 2), no_txt, self.attr_btn if not choice else self.attr_box)
            win.refresh()
            ch = win.getch()
            if ch in (curses.KEY_LEFT, curses.KEY_RIGHT, 9, ord("h"), ord("l")):
                choice = not choice
            elif ch in (ord("y"), ord("Y")):
                return True
            elif ch in (ord("n"), ord("N"), 27):
                return False
            elif ch in (10, 13, ord(" ")):
                return choice

    def _input_box(self, title: str, prompt: str, initial: str) -> Optional[str]:
        h, w = self.stdscr.getmaxyx()
        bw = min(w - 4, max(54, len(prompt) + 6))
        bh = 8
        by = max(1, (h - bh) // 2)
        bx = max(1, (w - bw) // 2)
        win = curses.newwin(bh, bw, by, bx)
        win.bkgd(" ", self.attr_box)
        win.keypad(True)
        buf = list(initial)
        curses.curs_set(1)
        try:
            while True:
                win.erase()
                win.box()
                self._safe_addstr(win, 0, 2, f" {title} ", self.attr_title)
                self._safe_addstr(win, 2, 2, prompt, self.attr_box)
                field_w = max(10, bw - 6)
                text = "".join(buf)
                shown = text[-field_w:] if len(text) > field_w else text
                self._safe_addstr(win, 4, 2, shown.ljust(field_w), self.attr_sel)
                self._safe_addstr(win, 6, 2, "Enter: accept  |  Esc: cancel", self.attr_box)
                try:
                    win.move(4, 2 + min(len(shown), field_w - 1))
                except curses.error:
                    pass
                win.refresh()
                ch = win.getch()
                if ch in (10, 13):
                    return "".join(buf).strip()
                if ch == 27:
                    return None
                if ch in (curses.KEY_BACKSPACE, 127, 8):
                    if buf:
                        buf.pop()
                elif ch == 21:  # Ctrl+U
                    buf.clear()
                elif 32 <= ch <= 126:
                    buf.append(chr(ch))
        finally:
            curses.curs_set(0)

    def _preset_dialog(self) -> None:
        h, w = self.stdscr.getmaxyx()
        bw = min(w - 4, 76)
        bh = min(h - 4, len(PRESETS) + 9)
        by = max(1, (h - bh) // 2)
        bx = max(1, (w - bw) // 2)
        win = curses.newwin(bh, bw, by, bx)
        win.bkgd(" ", self.attr_box)
        win.keypad(True)
        idx = 0

        while True:
            win.erase()
            win.box()
            self._safe_addstr(win, 0, 2, " Load a Preset Configuration ", self.attr_title)
            self._safe_addstr(win, 1, 2, "Select a preset to replace the active component selection:", self.attr_box)
            for i, preset in enumerate(PRESETS):
                tmp = BuildConfig()
                tmp.apply_preset(preset.name)
                count = len(tmp.resolved_set())
                row = f"{preset.name:15s} {preset.title} ({count} pkgs)"
                attr = self.attr_sel if i == idx else self.attr_box
                self._safe_addstr(win, 3 + i, 2, (" " + row).ljust(max(1, bw - 5)), attr)
            desc = PRESETS[idx].description
            self._safe_addstr(win, bh - 4, 2, desc[: bw - 5], self.attr_title)
            self._safe_addstr(win, bh - 2, 2, "Enter: load preset  |  Esc: cancel", self.attr_btn)
            win.refresh()
            ch = win.getch()
            if ch in (curses.KEY_UP, ord("k")):
                idx = (idx - 1) % len(PRESETS)
            elif ch in (curses.KEY_DOWN, ord("j")):
                idx = (idx + 1) % len(PRESETS)
            elif ch in (27, ord("q")):
                return
            elif ch in (10, 13, ord(" ")):
                chosen = PRESETS[idx]
                self.config.apply_preset(chosen.name)
                self.status_message = f"Loaded preset '{chosen.name}' ({len(self.config.resolved_set())}/{len(COMPONENTS)} components)."
                return

    def _search_dialog(self) -> None:
        query = self._input_box("Search Configuration", "Enter component or keyword:", "")
        if not query:
            return
        q = query.lower()
        def _rank(comp: Component) -> Optional[int]:
            nl = comp.name.lower()
            if nl == q:
                return 0
            if q in nl:
                return 1
            if q in comp.label.lower():
                return 2
            if q in comp.description.lower():
                return 3
            return None

        ranked = [(_rank(c), c) for c in COMPONENTS]
        matches = [c for r, c in sorted((x for x in ranked if x[0] is not None), key=lambda x: x[0])]
        if not matches:
            self._show_message_box("Search Results", [f"No components matched '{query}'."])
            return

        h, w = self.stdscr.getmaxyx()
        bw = min(w - 4, 76)
        bh = min(h - 4, min(len(matches), 14) + 6)
        by = max(1, (h - bh) // 2)
        bx = max(1, (w - bw) // 2)
        win = curses.newwin(bh, bw, by, bx)
        win.bkgd(" ", self.attr_box)
        win.keypad(True)
        idx = 0
        scroll = 0
        list_h = max(1, bh - 5)

        while True:
            if idx < scroll:
                scroll = idx
            elif idx >= scroll + list_h:
                scroll = idx - list_h + 1
            win.erase()
            win.box()
            self._safe_addstr(win, 0, 2, f" Search: '{query}' ({len(matches)} matches) ", self.attr_title)
            for i in range(list_h):
                mi = scroll + i
                if mi >= len(matches):
                    break
                comp = matches[mi]
                sym = self.config.state_symbol(comp.name)
                line = f"{sym} {comp.name:22s} [{CATEGORY_MAP[comp.category]}]"
                attr = self.attr_sel if mi == idx else self.attr_box
                self._safe_addstr(win, 2 + i, 2, (" " + line).ljust(max(1, bw - 5)), attr)
            self._safe_addstr(win, bh - 2, 2, "Enter: jump to component  |  Space: toggle  |  Esc: close", self.attr_btn)
            win.refresh()
            ch = win.getch()
            if ch in (curses.KEY_UP, ord("k")):
                idx = max(0, idx - 1)
            elif ch in (curses.KEY_DOWN, ord("j")):
                idx = min(len(matches) - 1, idx + 1)
            elif ch == ord(" "):
                self._toggle_component(matches[idx].name)
            elif ch in (10, 13):
                target = matches[idx]
                cat_menu = f"cat:{target.category}"
                cat_comps = [c.name for c in COMPONENTS if c.category == target.category]
                self.menu_stack = ["root", cat_menu]
                self.cursor_stack = [0, cat_comps.index(target.name)]
                self.scroll_stack = [0, 0]
                return
            elif ch in (27, ord("q")):
                return

    def _show_help(self, kind: str, key: str) -> None:
        if kind == "comp":
            comp = COMPONENT_MAP[key]
            enabled = self.config.resolved_set()
            req_by = self.config.direct_dependents(comp.name, enabled)
            all_deps = sorted(self.config.transitive_deps(comp.name))
            lines = [
                f"Component: {comp.name}",
                f"Symbol:    {symbol_name(comp.name)}",
                f"Category:  {CATEGORY_MAP[comp.category]}",
                f"State:     {self.config.state_symbol(comp.name)}",
                "",
                comp.description,
                "",
                "Direct dependencies: " + (", ".join(comp.deps) if comp.deps else "none"),
                "Optional dependencies: " + (", ".join(comp.optional_deps) if comp.optional_deps else "none"),
                f"Total transitive dependencies: {len(all_deps)}",
                "Currently required by: " + (", ".join(req_by) if req_by else "none"),
            ]
            self._show_message_box(f"Help: {comp.name}", lines)
        elif kind == "opt":
            opt_help = {
                "prefix": "Installation prefix passed to Meson (--prefix). Default is /usr/local; /opt/gnome-2.10 is also supported.",
                "build_dir": "Build directory passed to meson setup (for example, build).",
                "buildtype": "Meson buildtype: debugoptimized, release, debug, or plain.",
                "native_file": "Meson native file defining the compiler (default meson/clang.ini). Leave empty to use the system default compiler.",
                "sanitize": "Enable Clang AddressSanitizer and UndefinedBehaviorSanitizer (none or address,undefined).",
                "werror": "Treat compiler warnings as errors (recommended y for development builds).",
            }
            self._show_message_box(f"Help: {key}", [opt_help.get(key, "Build configuration option.")])
        elif kind == "submenu" and key.startswith("cat:"):
            cat_id = key.split(":", 1)[1]
            names = [c.name for c in COMPONENTS if c.category == cat_id]
            self._show_message_box(
                f"Help: {CATEGORY_MAP[cat_id]}",
                [
                    f"Subsystem containing {len(names)} components:",
                    "",
                    ", ".join(names),
                    "",
                    "Press Enter to open this submenu, y to enable all, or n to disable all.",
                ],
            )
        else:
            self._show_message_box(
                "GNOME 2.10 Menuconfig Help",
                [
                    "Use Up/Down or j/k to navigate, Enter to open a submenu, and Space/y/n to toggle.",
                    "Symbols marked [*] were explicitly chosen; -*- are pulled in automatically as dependencies.",
                    "Press p to load a preset, / to search components, s to save .config, and x to save and run meson setup.",
                ],
            )

    def _toggle_component(self, comp_name: str, force: Optional[bool] = None) -> None:
        enabled = self.config.resolved_set()
        if force is True or (force is None and comp_name not in self.config.explicit):
            self.config.enable(comp_name)
            deps = self.config.transitive_deps(comp_name)
            self.status_message = f"Enabled {comp_name} (+{len(deps)} dependencies)."
            return

        ok, blocking = self.config.disable(comp_name, cascade=False)
        if ok:
            self.status_message = f"Disabled {comp_name}."
            return

        shown = ", ".join(blocking[:10])
        if len(blocking) > 10:
            shown += f", ... (+{len(blocking) - 10} more)"
        if self._confirm_box(
            "Dependent Components Enabled",
            [
                f"Cannot disable '{comp_name}' alone because it is required by:",
                f"  {shown}",
                "",
                f"Disable '{comp_name}' and all {len(blocking)} dependent component(s)?",
            ],
            yes_label="Disable All",
            no_label="Cancel",
        ):
            self.config.disable(comp_name, cascade=True)
            self.status_message = f"Disabled {comp_name} and {len(blocking)} dependent component(s)."

    def _edit_option(self, opt_key: str) -> None:
        if opt_key == "werror":
            self.config.werror = not self.config.werror
            self.config.dirty = True
            self.status_message = f"Set werror = {'y' if self.config.werror else 'n'}."
        elif opt_key == "buildtype":
            idx = (BUILDTYPES.index(self.config.buildtype) + 1) % len(BUILDTYPES)
            self.config.buildtype = BUILDTYPES[idx]
            self.config.dirty = True
            self.status_message = f"Set buildtype = {self.config.buildtype}."
        elif opt_key == "sanitize":
            idx = (SANITIZE_MODES.index(self.config.sanitize) + 1) % len(SANITIZE_MODES)
            self.config.sanitize = SANITIZE_MODES[idx]
            self.config.dirty = True
            self.status_message = f"Set sanitizers = {self.config.sanitize}."
        elif opt_key == "prefix":
            val = self._input_box("Install Prefix", "Enter install prefix (e.g. /usr/local or /opt/gnome-2.10):", self.config.prefix)
            if val:
                self.config.prefix = val
                self.config.dirty = True
                self.status_message = f"Set prefix = {self.config.prefix}."
        elif opt_key == "build_dir":
            val = self._input_box("Build Directory", "Enter Meson build directory:", self.config.build_dir)
            if val:
                self.config.build_dir = val
                self.config.dirty = True
                self.status_message = f"Set build directory = {self.config.build_dir}."
        elif opt_key == "native_file":
            val = self._input_box("Meson Native File", "Enter native file path (blank for default compiler):", self.config.native_file)
            if val is not None:
                self.config.native_file = val
                self.config.dirty = True
                self.status_message = f"Set native file = {self.config.native_file or '<default>'}."

    def _toggle_category(self, cat_id: str, enable: bool) -> None:
        names = [c.name for c in COMPONENTS if c.category == cat_id]
        if enable:
            for name in names:
                self.config.enable(name)
            self.status_message = f"Enabled all {len(names)} components in {CATEGORY_MAP[cat_id]}."
        else:
            enabled = self.config.resolved_set()
            external_deps: Set[str] = set()
            for name in names:
                for dep in self.config.transitive_dependents(name, enabled):
                    if dep not in names:
                        external_deps.add(dep)
            if external_deps:
                ext_list = sorted(external_deps)
                shown = ", ".join(ext_list[:8])
                if len(ext_list) > 8:
                    shown += f", ... (+{len(ext_list) - 8} more)"
                if not self._confirm_box(
                    "External Dependents",
                    [
                        f"Disabling {CATEGORY_MAP[cat_id]} will also disable:",
                        f"  {shown}",
                        "",
                        "Proceed?",
                    ],
                ):
                    return
            for name in names:
                self.config.disable(name, cascade=True)
            self.status_message = f"Disabled {CATEGORY_MAP[cat_id]}."

    def _handle_exit(self) -> bool:
        if len(self.menu_stack) > 1:
            self.menu_stack.pop()
            self.cursor_stack.pop()
            self.scroll_stack.pop()
            return False
        if self.config.dirty:
            if self._confirm_box(
                "Save Configuration",
                [
                    "Do you wish to save your new GNOME 2.10 configuration?",
                    f"Target file: {self.config_path}",
                ],
                yes_label="Save",
                no_label="Discard",
            ):
                self.config.save(self.config_path)
        return True

    def run(self) -> bool:
        while True:
            _title, items = self._draw_main()
            ch = self.stdscr.getch()
            if ch == curses.KEY_RESIZE:
                continue

            cursor = self.cursor_stack[-1] if items else 0
            kind, key, _label = items[cursor] if items else ("", "", "")

            if ch in (curses.KEY_UP, ord("k")):
                if cursor > 0:
                    self.cursor_stack[-1] = self._next_selectable(items, cursor - 1, -1)
            elif ch in (curses.KEY_DOWN, ord("j")):
                if cursor < len(items) - 1:
                    self.cursor_stack[-1] = self._next_selectable(items, cursor + 1, 1)
            elif ch == curses.KEY_PPAGE:
                self.cursor_stack[-1] = self._next_selectable(items, max(0, cursor - 10), 1)
            elif ch == curses.KEY_NPAGE:
                self.cursor_stack[-1] = self._next_selectable(items, min(len(items) - 1, cursor + 10), -1)
            elif ch == curses.KEY_HOME:
                self.cursor_stack[-1] = self._next_selectable(items, 0, 1)
            elif ch == curses.KEY_END:
                self.cursor_stack[-1] = self._next_selectable(items, len(items) - 1, -1)
            elif ch in (10, 13, curses.KEY_RIGHT):
                if kind == "submenu":
                    self.menu_stack.append(key)
                    self.cursor_stack.append(0)
                    self.scroll_stack.append(0)
                elif kind == "comp":
                    self._toggle_component(key)
                elif kind == "opt":
                    self._edit_option(key)
                elif kind == "action":
                    if key == "presets":
                        self._preset_dialog()
                    elif key == "save":
                        self.config.save(self.config_path)
                        self.status_message = f"Saved configuration to {self.config_path}."
                    elif key == "setup":
                        self.config.save(self.config_path)
                        self.run_setup_after_exit = True
                        return True
            elif ch == ord(" "):
                if kind == "comp":
                    self._toggle_component(key)
                elif kind == "opt":
                    self._edit_option(key)
                elif kind == "submenu":
                    self.menu_stack.append(key)
                    self.cursor_stack.append(0)
                    self.scroll_stack.append(0)
                elif kind == "action" and key == "presets":
                    self._preset_dialog()
            elif ch in (ord("y"), ord("Y")):
                if kind == "comp":
                    self._toggle_component(key, force=True)
                elif kind == "submenu" and key.startswith("cat:"):
                    self._toggle_category(key.split(":", 1)[1], enable=True)
                elif kind == "opt" and key == "werror":
                    self.config.werror = True
                    self.config.dirty = True
            elif ch in (ord("n"), ord("N")):
                if kind == "comp":
                    self._toggle_component(key, force=False)
                elif kind == "submenu" and key.startswith("cat:"):
                    self._toggle_category(key.split(":", 1)[1], enable=False)
                elif kind == "opt" and key == "werror":
                    self.config.werror = False
                    self.config.dirty = True
            elif ch in (ord("p"), ord("P")):
                self._preset_dialog()
            elif ch == ord("/"):
                self._search_dialog()
            elif ch in (ord("?"), ord("h"), ord("H")):
                self._show_help(kind, key)
            elif ch in (ord("s"), ord("S")):
                self.config.save(self.config_path)
                self.status_message = f"Saved configuration to {self.config_path}."
            elif ch in (ord("x"), ord("X")):
                self.config.save(self.config_path)
                self.run_setup_after_exit = True
                return True
            elif ch in (27, curses.KEY_LEFT, ord("b"), ord("q")):
                if self._handle_exit():
                    return False


# ---------------------------------------------------------------------------
# CLI Entrypoint
# ---------------------------------------------------------------------------


def print_presets() -> None:
    print("Available presets:")
    for preset in PRESETS:
        cfg = BuildConfig()
        cfg.apply_preset(preset.name)
        count = len(cfg.resolved_set())
        print(f"  {preset.name:15s} ({count:2d}/{len(COMPONENTS)} components)  {preset.title}")
        print(f"                  {preset.description}")


def print_summary(config: BuildConfig, config_path: pathlib.Path) -> None:
    enabled = config.resolved_list()
    auto = config.auto_selected_set()
    print(f"Configuration file: {config_path}")
    print(f"Prefix:             {config.prefix}")
    print(f"Build directory:    {config.build_dir}")
    print(f"Build type:         {config.buildtype}")
    print(f"Native file:        {config.native_file or '<default>'}")
    print(f"Sanitizers:         {config.sanitize}")
    print(f"Werror:             {'yes' if config.werror else 'no'}")
    print(f"Components:         {len(enabled)} / {len(COMPONENTS)} ({len(config.explicit)} explicit, {len(auto)} auto-selected)")
    print("")
    for cat_id, cat_title in CATEGORIES:
        cat_enabled = [c.name for c in COMPONENTS if c.category == cat_id and c.name in enabled]
        if cat_enabled:
            tags = [f"{n}*" if n in config.explicit else n for n in cat_enabled]
            print(f"  {cat_title}:")
            print(f"    {', '.join(tags)}")
    print("")
    print("Meson command:")
    print("  " + shlex.join(config.build_meson_command()))


def parse_args(argv: Sequence[str]) -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        prog="./configure",
        description="Linux-kernel-style build configuration tool for GNOME 2.10.",
    )
    parser.add_argument(
        "mode",
        nargs="?",
        choices=("menuconfig",),
        help="Optional mode (default launches menuconfig when no CLI action flags are given).",
    )
    parser.add_argument(
        "--config",
        type=pathlib.Path,
        default=DEFAULT_CONFIG_PATH,
        help="Path to .config file (default: .config in repository root).",
    )
    parser.add_argument("--list-presets", action="store_true", help="List available presets and exit.")
    parser.add_argument("--preset", choices=tuple(PRESET_MAP.keys()), help="Load a named preset.")
    parser.add_argument(
        "--enable",
        action="append",
        default=[],
        metavar="COMP",
        help="Enable component(s) (comma-separated or repeated); dependencies are selected automatically.",
    )
    parser.add_argument(
        "--disable",
        action="append",
        default=[],
        metavar="COMP",
        help="Disable component(s) (comma-separated or repeated).",
    )
    parser.add_argument(
        "--cascade",
        action="store_true",
        help="When used with --disable, also disable components that depend on the disabled ones.",
    )
    parser.add_argument("--prefix", help="Set install prefix (e.g. /usr/local or /opt/gnome-2.10).")
    parser.add_argument("--build-dir", help="Set Meson build directory.")
    parser.add_argument("--buildtype", choices=BUILDTYPES, help="Set Meson buildtype.")
    parser.add_argument("--native-file", help="Set Meson native file (empty string for default compiler).")
    parser.add_argument("--sanitize", choices=SANITIZE_MODES, help="Set sanitizer mode.")
    parser.add_argument("--werror", choices=("yes", "no"), help="Enable or disable compiler werror.")
    parser.add_argument("--show", action="store_true", help="Print the active configuration summary.")
    parser.add_argument("--dry-run", action="store_true", help="Print the meson setup command without running it.")
    parser.add_argument("--setup", action="store_true", help="Save .config and run meson setup.")
    parser.add_argument("--check-deps", action="store_true", help="Verify metadata against meson.build and meson.options.")
    return parser.parse_args(argv)


def split_csv_args(values: Iterable[str]) -> List[str]:
    result: List[str] = []
    for item in values:
        for part in item.split(","):
            part = part.strip()
            if part:
                result.append(part)
    return result


def run_meson_setup(config: BuildConfig, repo_root: pathlib.Path = REPO_ROOT) -> int:
    bootstrap_script = repo_root / "tools" / "bootstrap_deps.py"
    if bootstrap_script.is_file():
        enabled = config.resolved_list()
        comp_arg = "all" if len(enabled) == len(COMPONENTS) else ",".join(enabled)
        bcmd = [
            sys.executable,
            str(bootstrap_script),
            "--prefix",
            config.prefix,
            "--components",
            comp_arg,
        ]
        bres = subprocess.run(bcmd, cwd=repo_root)
        if bres.returncode != 0:
            return bres.returncode

    cmd = config.build_meson_command(repo_root)
    print("Running:", shlex.join(cmd))
    res = subprocess.run(cmd, cwd=repo_root)
    if res.returncode == 0:
        print("")
        print("Next step to build under the recommended 3 GiB memory cap:")
        print(f"  systemd-run --user --scope -p MemoryMax=3G -p MemorySwapMax=0 ninja -j4 -C {shlex.quote(config.build_dir)}")
    return res.returncode


def main(argv: Optional[Sequence[str]] = None) -> int:
    args = parse_args(sys.argv[1:] if argv is None else argv)

    if args.check_deps:
        errors = check_repo_sync(REPO_ROOT)
        if errors:
            for err in errors:
                print(f"ERROR: {err}", file=sys.stderr)
            return 1
        print(f"OK: all {len(COMPONENTS)} components and dependency edges are consistent.")
        return 0

    if args.list_presets:
        print_presets()
        return 0

    config = BuildConfig()
    config.load(args.config)

    modified = False
    if args.preset:
        config.apply_preset(args.preset)
        modified = True

    if args.prefix is not None:
        config.prefix = args.prefix
        modified = True
    if args.build_dir is not None:
        config.build_dir = args.build_dir
        modified = True
    if args.buildtype is not None:
        config.buildtype = args.buildtype
        modified = True
    if args.native_file is not None:
        config.native_file = args.native_file
        modified = True
    if args.sanitize is not None:
        config.sanitize = args.sanitize
        modified = True
    if args.werror is not None:
        config.werror = args.werror == "yes"
        modified = True

    for name in split_csv_args(args.enable):
        if name not in COMPONENT_MAP:
            print(f"ERROR: Unknown component '{name}'.", file=sys.stderr)
            return 2
        config.enable(name)
        modified = True

    for name in split_csv_args(args.disable):
        if name not in COMPONENT_MAP:
            print(f"ERROR: Unknown component '{name}'.", file=sys.stderr)
            return 2
        ok, blocking = config.disable(name, cascade=args.cascade)
        if not ok:
            print(
                f"ERROR: Cannot disable '{name}'; required by: {', '.join(blocking)}. "
                "Re-run with --cascade to disable dependents too.",
                file=sys.stderr,
            )
            return 2
        modified = True

    non_interactive = (
        modified or args.show or args.dry_run or args.setup
    ) and args.mode != "menuconfig"

    if non_interactive:
        if modified or not args.config.exists():
            config.save(args.config)
        if args.dry_run:
            print(shlex.join(config.build_meson_command(REPO_ROOT)))
            return 0
        if args.show or not args.setup:
            print_summary(config, args.config)
        if args.setup:
            return run_meson_setup(config, REPO_ROOT)
        return 0

    if not sys.stdin.isatty() or not sys.stdout.isatty():
        print("ERROR: menuconfig requires an interactive terminal (use --preset / --show for CLI mode).", file=sys.stderr)
        return 1

    def _run_tui(stdscr: "curses._CursesWindow") -> bool:
        ui = MenuconfigUI(stdscr, config, args.config)
        return ui.run()

    should_setup = curses.wrapper(_run_tui)
    if should_setup:
        return run_meson_setup(config, REPO_ROOT)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
