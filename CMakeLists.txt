cmake_minimum_required(VERSION 3.20)
project(knorton VERSION 0.1.3 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTORCC ON)

find_package(ECM 6.0.0 REQUIRED NO_MODULE)
set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH})

include(KDEInstallDirs)
include(KDECMakeSettings)
include(KDECompilerSettings NO_POLICY_SCOPE)
include(ECMSetupVersion)
include(FeatureSummary)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)
find_package(KF6 REQUIRED COMPONENTS
    CoreAddons
    Config
    I18n
    XmlGui
    ConfigWidgets
    KIO
    IconThemes
)

add_executable(knorton
    src/main.cpp
    src/mainwindow.cpp
    src/mainwindow.h
    src/filepane.cpp
    src/filepane.h
    src/quickviewdialog.cpp
    src/quickviewdialog.h
    src/connectdialog.cpp
    src/connectdialog.h
    knorton.qrc
)

target_link_libraries(knorton PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    KF6::CoreAddons
    KF6::ConfigCore
    KF6::I18n
    KF6::XmlGui
    KF6::ConfigWidgets
    KF6::KIOCore
    KF6::KIOGui
    KF6::KIOFileWidgets
    KF6::KIOWidgets
    KF6::IconThemes
)

install(TARGETS knorton ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})
install(FILES org.kde.knorton.desktop DESTINATION ${KDE_INSTALL_APPDIR})

feature_summary(WHAT ALL FATAL_ON_MISSING_REQUIRED_PACKAGES)

# --- CPack RPM-pakning til Fedora ---
set(CPACK_GENERATOR "RPM")
set(CPACK_PACKAGE_NAME "knorton")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_VERSION_MAJOR "${PROJECT_VERSION_MAJOR}")
set(CPACK_PACKAGE_VERSION_MINOR "${PROJECT_VERSION_MINOR}")
set(CPACK_PACKAGE_VERSION_PATCH "${PROJECT_VERSION_PATCH}")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Klassisk dual-pane filhåndtering til KDE Plasma 6")
set(CPACK_PACKAGE_DESCRIPTION "KNorton er en klassisk Norton Commander-inspireret dual-pane filhåndtering til KDE Plasma 6 med KIO-understøttelse, hurtigvisning, indbygget kommandolinje og SSH/SFTP-forbindelsesmanager.")
set(CPACK_PACKAGE_VENDOR "KNorton")
set(CPACK_PACKAGING_INSTALL_PREFIX "/usr")

set(CPACK_RPM_PACKAGE_NAME "knorton")
set(CPACK_RPM_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_RPM_PACKAGE_RELEASE "1")
set(CPACK_RPM_PACKAGE_RELEASE_DIST ON)
set(CPACK_RPM_PACKAGE_LICENSE "GPL-3.0")
set(CPACK_RPM_PACKAGE_GROUP "Applications/System")
set(CPACK_RPM_PACKAGE_ARCHITECTURE "${CMAKE_SYSTEM_PROCESSOR}")
set(CPACK_RPM_FILE_NAME "RPM-DEFAULT")
set(CPACK_RPM_PACKAGE_REQUIRES
    "qt6-qtbase, kf6-kcoreaddons, kf6-kconfig, kf6-ki18n, kf6-kxmlgui, kf6-kconfigwidgets, kf6-kio, kf6-kiconthemes"
)
set(CPACK_RPM_EXCLUDE_FROM_AUTO_FILELIST_ADDITION
    "/usr/share/applications"
)

include(CPack)
