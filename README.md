# KNorton

[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)](LICENSE)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C.svg?logo=c%2B%2B)](https://isocpp.org/)
[![Qt6](https://img.shields.io/badge/Qt-6-41CD52.svg?logo=qt)](https://www.qt.io/)
[![KDE Frameworks 6](https://img.shields.io/badge/KDE%20Frameworks-6-1D99F3.svg?logo=kde)](https://kde.org/)

A lightweight, modern dual-pane file manager in classic Norton Commander style, built from the ground up for **KDE Plasma 6** using **Qt 6** and **KDE Frameworks 6 (KF6)**.

<!-- Uncomment the line below once you add a screenshot to the repository -->
| Main Dual-Pane View | SSH/SFTP & Dialogs |
| :---: | :---: |
| ![KNorton Dual-Pane](KNorton01.png) | ![KNorton Dialog](KNorton02.png) |

## Features

- **Native KDE Plasma 6 Integration:** Automatically adapts to your system Breeze theme, color scheme, icons, and global shortcut configuration via `KXmlGuiWindow` and `KColorScheme`.
- **Full KIO Support:** Browse local directories alongside `sftp://`, `fish://` (SSH), `smb://`, archives, and the trash seamlessly inside either pane.
- **Built-in SSH/SFTP Connection Manager (`Ctrl+F`):** Save and manage server bookmarks persistently using `KConfig`, while delegating credentials securely to KWallet and `ssh-agent`.
- **Remote Free Space Monitoring:** Displays available and total disk space in the active status bar for both local filesystems and remote KIO connections.
- **Classic Keyboard-Driven Workflow:** Designed for fast two-pane navigation and file operations without lifting your hands from the keyboard.



## Keyboard Shortcuts

| Shortcut | Action | Description |
| :--- | :--- | :--- |
| `Tab` | Switch Pane | Toggle focus between the left and right file panes |
| `Backspace` | Parent Directory | Navigate one level up in the active pane |
| `F3` | View | Open the selected file in the default viewer |
| `F4` | Edit | Open the selected file in your text editor |
| `F5` | Copy | Copy selected item(s) to the opposite pane |
| `F6` | Move | Move selected item(s) to the opposite pane |
| `F7` | New Folder | Create a new directory in the active pane |
| `F8` / `Delete` | Delete | Move local home items to the trash, or prompt for permanent deletion on remote/system locations |
| `Ctrl+F` | Connect to Server | Open the SSH/SFTP connection and bookmark manager |

*(All shortcuts can be customized inside the application via **Settings → Configure Shortcuts**).*

## Building & Installing

### Prerequisites (Fedora)

Install the required build tools and KDE Frameworks 6 development packages:

```bash
sudo dnf install cmake extra-cmake-modules gcc-c++ rpm-build \
    qt6-qtbase-devel \
    kf6-kcoreaddons-devel kf6-ki18n-devel kf6-kxmlgui-devel \
    kf6-kconfigwidgets-devel kf6-kio-devel kf6-kiconthemes-devel
```

### Option 1: Build and Install as an RPM Package (Recommended on Fedora)

```bash
git clone https://github.com/allankar/KNorton.git
cd KNorton
mkdir build && cd build
cmake ..
make -j$(nproc)
cpack -G RPM
sudo dnf install ./knorton-*.rpm
```

### Option 2: Standard CMake Install (Other Distributions)

```bash
git clone https://github.com/allankar/KNorton.git
cd KNorton
mkdir build && cd build
cmake -DCMAKE_INSTALL_PREFIX=/usr ..
make -j$(nproc)
sudo make install
```

## Contributing

Contributions, bug reports, and feature requests are welcome! Feel free to open an [issue](https://github.com/allankar/KNorton/issues) or submit a pull request.

## Credits

Built in **Google AI Studio** with the assistance of **Gemini 4 Neon**.

## License

This project is licensed under the **GNU General Public License v3.0** — see the [LICENSE](LICENSE) file for details
