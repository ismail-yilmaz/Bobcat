
![bobcat-icon](resources/bobcat-icon.png)

# Bobcat

[![Fast Make Status](https://github.com/ismail-yilmaz/Bobcat/actions/workflows/fast-make.yml/badge.svg)](https://github.com/ismail-yilmaz/Bobcat/actions/workflows/fast-make.yml) [![Linux Build Status](https://github.com/ismail-yilmaz/Bobcat/actions/workflows/linux-make.yml/badge.svg)](https://github.com/ismail-yilmaz/Bobcat/actions/workflows/linux-make.yml) [![MacOS Build Status](https://github.com/ismail-yilmaz/Bobcat/actions/workflows/macos-make.yml/badge.svg)](https://github.com/ismail-yilmaz/Bobcat/actions/workflows/macos-make.yml) [![Windows Build Status](https://github.com/ismail-yilmaz/Bobcat/actions/workflows/windows-make.yml/badge.svg)](https://github.com/ismail-yilmaz/Bobcat/actions/workflows/windows-make.yml) [![License](https://img.shields.io/badge/License-GPL_3-orange.svg)](https://opensource.org/licenses/GPL-3)

Bobcat is a powerful yet user-friendly cross-platform terminal emulator built with C++ on the [U++](https://www.ultimatepp.org/index.html) framework and the [TerminalCtrl](https://github.com/ismail-yilmaz/Terminal) widget. Designed for both everyday users and terminal power users, it combines high-compatibility VT/xterm emulation, a stack-based multi-workspace UI with a vertical tab sidebar, real-time OSC 7501 program status tracking, inline graphics, and multi-pane split layouts across desktop, headless, and web environments.

[Features](#features) | [Installation](#installation) | [Building from Source](#building-from-source) | [Screenshots](#screenshots) | [Videos](#videos) | [Roadmap](#roadmap) | [License](#license)

---

## Features

*For full virtual terminal protocol details, see TerminalCtrl's [feature list](https://github.com/ismail-yilmaz/Terminal#features) and [technical specifications](https://github.com/ismail-yilmaz/Terminal/blob/master/Terminal/Specs.md).*

### Terminal Emulation & Protocols

- **VT & xterm Compatibility:** High-fidelity DEC/ANSI and xterm emulation across Linux, macOS, Windows, and BSD.
- **OSC 7501 Program Status:** Tracks real-time process states (working, blocked, error, and privilege escalation) via the OSC 7501 protocol, surfacing prioritized status indicators and progress animations directly in the vertical tab sidebar.
- **Inline Graphics:** Renders Sixel as well as PNG, JPG, BMP, and TIFF images via the iTerm2, Kitty, and Jexer protocols, with drag-and-drop extraction of full-resolution images directly from the terminal buffer.
- **Clipboard, Hyperlinks & Annotations:** Supports OSC-based clipboard integration, clickable hyperlinks, and extended rich-text annotations.
- **Shell Directory Tracking:** Monitors active working directories and opens them in the system file manager via shortcuts or context menus.

### Workspace & Interface

- **Stack-Based Workspace UI:** Organizes sessions into a stack of independent screens, where each screen serves as a workspace hosting one or more terminal panes.
- **Vertical Tab Sidebar:** Navigate, switch, and reorder workspaces using a toggleable vertical tab sidebar aligned to either the left or right side of the window, complete with integrated status and privilege alerts.
- **Multi-Pane Split Layouts:** Split any workspace horizontally or vertically into up to 16 independent terminal panes.
- **Minimal & Full UI Modes:** Toggle between a distraction-free borderless interface and a full window layout.
- **Profiles & Live Configuration:** Manage per-profile color schemes and terminal settings through a GUI settings panel or JSON configuration files with real-time updates.

### Search, Selection & Productivity

- **Finder & Harvester Mode:** Search scrollback buffers with case-sensitive, case-insensitive, or regex matching, and extract structured matches (such as URLs) into CSV files via Harvester Mode.
- **Linkifier:** Automatically turns matching text into clickable links using custom per-profile regex rules.
- **Selector Mode:** Keyboard-driven text selection supporting character, word, line, rectangular, and custom regex patterns.
- **QuickText:** Store frequently used commands and snippets for instant insertion via keyboard shortcuts.
- **Input Customization:** Full mouse protocol support and customizable key bindings.

### Platform & Deployment Backends

- **Linux Root Access Detection:** Monitors active PTY sessions on Linux and reports when a terminal escalates to root privileges with visual alerts in the UI.
- **Windows Pty Backends:** Supports both ConPty and WinPty with runtime switching, running standalone or alongside MSYS2 and Cygwin.
- **Headless Mode (SDL2-GL):** Runs on desktop-free systems via an SDL2-GL virtual GUI backend, suited for servers and minimal setups.
- **Web Terminal Access (Experimental):** Serves a remote terminal session over WebSockets and HTML5 Canvas using U++'s Turtle wire protocol, accessible from any modern web browser.

---

## Installation

### Arch Linux (AUR)

Install the desktop or headless package using your preferred AUR helper:

```bash
# Desktop build
yay -S bobcat-terminal-git

# Headless build (SDL2-GL backend, no desktop environment required)
yay -S bobcat-terminal-headless-git
```

### Ubuntu / Debian

Download the latest compiled archive from the [Releases](https://github.com/ismail-yilmaz/Bobcat/releases) page, unpack it, and install the `.deb` package with your package manager.

### Windows

Download the latest compiled binary archive from the [Releases](https://github.com/ismail-yilmaz/Bobcat/releases) page, unpack it, and run `bobcat.exe`.

### UppHub (U++ Package Manager)

Bobcat is available through [UppHub](https://www.ultimatepp.org/app$ide$UppHub_en-us.html) inside TheIDE (included in the Windows U++ installer and available on Linux via [Flathub](https://flathub.org/apps/org.ultimatepp.TheIDE) or source build).

---

## Building from Source

### Build Requirements

- Clang or GCC with C++17 support or later
- [U++](https://www.ultimatepp.org) framework
- [TerminalCtrl](https://github.com/ismail-yilmaz/Terminal)
- [MessageCtrl](https://github.com/ismail-yilmaz/MessageCtrl)

### Build with Make (Linux)

Uses pre-compiled `umk` (U++ make) for fast builds:

```bash
make download
make build          # Standard desktop build (or make build-web / make build-headless)
make run
```

### Manual U++ Assembly Setup

Clone the repository and configure it as a U++ assembly/nest. Refer to the U++ [Packages, Assemblies, and Nests](https://www.ultimatepp.org/app$ide$PackagesAssembliesAndNests$en-us.html) documentation for setup details.

---

## Screenshots


**Bobcat on Linux**
![bobcat-linux](resources/bobcat-about-linux.png)

**Bobcat on Windows**
![bobcat-windows](resources/bobcat-about-windows.png)

**Bobcat on macOS**
![bobcat-windows](resources/bobcat-about-macos.png)


<details>
<summary><strong>More Screenshots (Desktop, Tools, Headless & Web Backends)</strong></summary>

<br>

### Inline Image Preview with Yazi (Windows)
![bobcat-yazi2](resources/bobcat-yazi-imagepreview-windows.png)

### Finder & CSV Harvester Mode (Linux)
![bobcat-finder-harvester](resources/bobcat-finder-harvester-linux.png)

### Vertical Tab Sidebar & Status Notifications (Linux)
![bobcat-tabs](resources/bobcat-tabs-linux.png)

**Zellij with Custom Background Image (Linux)**
![bobcat-zellij](resources/bobcat-zellij-background-linux.png)

**Yazi in Borderless Mode (Linux)**
![bobcat-yazi](resources/bobcat-yazi-borderless-linux.png)

**Neovim (Windows)**
![bobcat-nvim](resources/bobcat-neovim-windows.png)

**Rich-Text Annotations (Linux)**
![bobcat-annotations](resources/bobcat-rich-annotations-linux.png)

**Multiple Terminal Profiles (Linux)**
![bobcat-profiles](resources/bobcat-profiles-linux.png)

**Inline Sixel Graphics in Jexer (Linux)**
![bobcat-sixel](resources/bobcat-jexer-sixel-linux.png)

**Navigator (Linux)**
![bobcat-navigator](resources/bobcat-navigator-linux.png)

**Finder in Regex Search Mode (Linux)**
![bobcat-finder](resources/bobcat-finder-linux.png)

**Settings Panel (Linux)**
![bobcat-settings](resources/bobcat-settings-linux.png)

**Far Manager (Windows 10)**
![bobcat-far-manager](resources/bobcat-far-manager-windows.png)

**Web Terminal Backend (Linux)**
![bobcat-webgui1](resources/bobcat-webgui-linux.png)

**Web Terminal Backend (Windows)**
![bobcat-webgui2](resources/bobcat-webgui-windows.png)

**Headless SDL2-GL Backend (Linux)**
![bobcat-headless](resources/bobcat-sdlgui-linux.png)

**DOOM via [mochadoom](https://github.com/AutumnMeowMeow/mochadoom) (Linux)**
![bobcat-mochadoom](resources/bobcat-mochadoom.jpg)

</details>

---
## Videos

**Drag-and-Drop Inline Image Extraction:** Grab any inline image directly from the terminal and drop it into an external application. Even if the image is clipped or partially overwritten in the viewport, the full undamaged image is exported.

https://github.com/user-attachments/assets/df99ac55-b89a-4c67-baca-73c6f3677373

---

**Application Status Protocol (OSC 7501) and Vertical Tabs in Action:** Monitor running applications directly in the vertical tab bar with live progress indicators, spinners, and status icons. Alerts for errors, input prompts, completion, and privilege escalation flash immediately, even on background tabs.

https://github.com/user-attachments/assets/60afeaf6-6003-431a-9c13-d915f93cf16e

---

**Headless SDL2-GL Backend:** Runs without a desktop environment using a self-contained virtual GUI, bringing full Bobcat features to servers and minimal systems.

https://github.com/user-attachments/assets/86ebc3db-7c35-455f-a9f3-ece0f269f1c9

---

**Experimental Web GUI Backend:** Access a remote Bobcat session from any modern browser over WebSockets and HTML5 Canvas using U++'s Turtle wire protocol.

https://github.com/user-attachments/assets/62b4551a-7138-4071-9f79-474f3547c7e6

---

**Running KDE Neon via [term.everything](https://github.com/mmulet/term.everything):** [@mmulet](https://github.com/mmulet)'s `term.everything` running a full Linux desktop inside `gnome-boxes` within Bobcat.

https://github.com/user-attachments/assets/374395f1-5089-4433-a12a-4fb051c0a6e1

---

**Additional Demonstrations:**
- [Running DOOM in Bobcat](https://vimeo.com/999236026)
- [Finder, Harvester, and Unicode Input](https://vimeo.com/1003353669?share=copy)

---

## Roadmap

- Macro infrastructure powered by the `Upp::Esc` scripting language.
- Lightweight plugin framework.

---

## License

Copyright (c) 2023-2026, İsmail Yılmaz

Bobcat is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

Bobcat is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for details. You should have received a copy of the GNU General Public License along with Bobcat. If not, see [gnu.org/licenses](http://www.gnu.org/licenses/).
