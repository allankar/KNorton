# KNorton

A lightweight, modern dual-pane file manager in classic Norton Commander style, built from the ground up for **KDE Plasma 6** using **Qt 6** and **KDE Frameworks 6 (KF6)**.

## Features
- **Native KDE Plasma 6 Integration:** Automatically follows your system Breeze theme, color scheme, icons, and global shortcuts via `KXmlGuiWindow` and `KColorScheme`.
- **Full KIO Support:** Browse local directories as well as `sftp://`, `fish://` (SSH), `smb://`, archives, and the trash directly inside either pane.
- **Built-in SSH/SFTP Connection Manager (`Ctrl+F`):** Save server bookmarks persistently via `KConfig` while letting KWallet and `ssh-agent` handle credentials securely.
- **Classic Function Key Bar:** `Tab` to switch panes, `F3` View, `F4` Edit, `F5` Copy, `F6` Move, `F7` New Folder, and `F8` Delete.

## Building & Installing on Fedora (RPM)

Install the required development packages:
```bash
sudo dnf install cmake extra-cmake-modules gcc-c++ rpm-build \
    qt6-qtbase-devel \
    kf6-kcoreaddons-devel kf6-ki18n-devel kf6-kxmlgui-devel \
    kf6-kconfigwidgets-devel kf6-kio-devel kf6-kiconthemes-devel
