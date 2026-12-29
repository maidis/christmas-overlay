# 🎄 Christmas Tree Overlay

A festive, interactive Christmas tree overlay for your desktop. Built with C++ and Qt6, this cross-platform application brings holiday cheer to your Windows, macOS, or Linux desktop with procedural trees, falling gifts, and dynamic snow.

![Release](https://img.shields.io/github/v/release/maidis/christmas-overlay?color=gold)
![License](https://img.shields.io/badge/license-MIT-green)
![Platforms](https://img.shields.io/badge/platforms-Windows%20|%20macOS%20|%20Linux-blue)

## ✨ Features

- **🌲 8 Conifer Tree Varieties**: Choose from 7 handcrafted layered styles (*Klasik Köknar*, *Karlı Çam*, *Mavi Ladin*, *Gece Çamı*, *Altın Selvi*, *Buzul Ladini*, *Kızıl Sedir*) or generate a natural, botanically proportioned conifer with **Prosedürel**.
- **🎁 Falling Gift Boxes**: Choose from 9 combinations of colors (Red, Blue, Gold) and sizes (Small, Medium, Large). Watch them fall gracefully from your cursor to the floor, or drag them to reposition.
- **🎨 Interactive Decoration**: Click to place ornaments, stars, or hanging cardboard text messages on your tree, and drag any item to rearrange.
- **❄️ Dynamic Parallax Snow**: Two-layer depth snow synced to your active monitor, with right-click options to "Karı Artır" (Increase Snow) or "Karı Azalt" (Decrease Snow).
- **🚀 Ultra-Lightweight**: Frameless, transparent, zero external assets, and designed to sit subtly on your desktop.

## 📥 Installation

You can download the latest pre-compiled binaries for your operating system from the [Releases](https://github.com/maidis/christmas-overlay/releases) page.

- **Windows**: Download the `.zip`, extract, and run `ChristmasOverlay.exe`.
- **macOS**: Download the `.dmg`, open it, and move the app to your Applications folder.
- **Linux**: Download the `.AppImage`, make it executable (`chmod +x ...`), and run it.

## 🛠️ Build from Source

### Prerequisites
- Qt 6.5 or newer
- CMake 3.16 or newer
- A C++17 compatible compiler

### Steps
```bash
# Clone the repository
git clone https://github.com/maidis/christmas-overlay.git
cd christmas-overlay

# Configure and build (pass -DCMAKE_PREFIX_PATH=<path-to-qt> if Qt6 is not in PATH)
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

## 🖱️ Controls
- **Left Click (on tree)**: Place the currently selected ornament or message (or drop a gift while in gift placement mode).
- **Left Click & Drag**: Move the tree (with synced snow layers), placed ornaments, messages, or gift boxes.
- **Right Click (on tree area / items)**: Open the context menu to switch tree or ornament types, add gift boxes, remove a clicked item, control snow intensity, or exit.
- **Esc**: Cancel gift placement mode.

## 📄 License
This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

---
*Developed with ❤️ for the holiday season.*
