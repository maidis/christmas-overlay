# 🎄 Christmas Tree Overlay

A lightweight, interactive Christmas tree desktop overlay built with C++17 and Qt6 for Windows, macOS, and Linux.

![Release](https://img.shields.io/github/v/release/maidis/christmas-overlay?color=gold)
![License](https://img.shields.io/badge/license-MIT-green)
![Platforms](https://img.shields.io/badge/platforms-Windows%20|%20macOS%20|%20Linux-blue)

![Christmas Tree Overlay](assets/screenshot.png)

## Features

- **8 Conifer Varieties**: Switch between 7 layered styles (*Klasik Köknar*, *Karlı Çam*, *Mavi Ladin*, *Gece Çamı*, *Altın Selvi*, *Buzul Ladini*, *Kızıl Sedir*) or generate natural procedural conifers.
- **Interactive Decoration**: Place glowing ornaments, stars, hanging cardboard text messages, and stackable gift boxes with 2D gravity and tipping physics, and drag any item to rearrange.
- **Customizable Snow**: Toggle snow on or off, enable or disable foreground snow in front of the tree, expand snow across the full screen, toggle wind, and adjust intensity.
- **Mischievous Critters**: A squirrel, fox, cat, or raccoon occasionally sneaks in (from the far screen edge when full-screen snow is enabled) to steal a gift box. Click to pet them and rescue your gift (toggleable in the menu).
- **Auto-Save and Reset**: Your tree, decorations, gifts, snow intensity, and screen position are restored automatically on launch, with a confirmation-guarded reset option.

## Installation

Download the latest release for your platform from the [Releases](https://github.com/maidis/christmas-overlay/releases) page:

- **Windows**: Extract the `.zip` archive and run `ChristmasOverlay.exe`.
- **macOS**: Open the `.dmg` image and drag `ChristmasOverlay.app` to Applications.
- **Linux**: Make the `.AppImage` executable (`chmod +x ...`) and run it.

## Build from Source

Requires Qt 6.5+, CMake 3.16+, and a C++17 compiler.

```bash
git clone https://github.com/maidis/christmas-overlay.git
cd christmas-overlay
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

## Controls

- **Left Click (on tree)**: Place the selected ornament or drop a gift box.
- **Left Click & Drag**: Move the tree, ornaments, messages, or gift boxes.
- **Left Click (on critter)**: Pet the animal and rescue your gift.
- **Right Click**: Open the context menu (tree types, ornaments, gifts, snow, critters, reset, exit).
- **Esc**: Cancel gift placement mode.

## License

Licensed under the MIT License. See [LICENSE](LICENSE) for details.
