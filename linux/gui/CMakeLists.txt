# linux/gui/CMakeLists.txt
# Qt Widgets front-end for CrystalDiskInfo-Linux.
#
# Dual-track build: prefer Qt 6, fall back to Qt 5.15.  Only Core / Gui /
# Widgets are used.  No QML, QtQuick, animations, shadows, GPU acceleration
# or ICU dependence; the compatibility Qt is expected to be built -no-icu.

find_package(QT NAMES Qt6 Qt5 COMPONENTS Core Gui Widgets QUIET)

if(QT_VERSION_MAJOR)
    find_package(Qt${QT_VERSION_MAJOR} COMPONENTS Core Gui Widgets REQUIRED)
else()
    # Very old Qt5 without the version-less "QT" package.
    find_package(Qt5 COMPONENTS Core Gui Widgets REQUIRED)
    set(QT_VERSION_MAJOR 5)
endif()

set(QT_LIBS
    Qt${QT_VERSION_MAJOR}::Core
    Qt${QT_VERSION_MAJOR}::Gui
    Qt${QT_VERSION_MAJOR}::Widgets
)

set(CMAKE_AUTOMOC ON)

add_executable(cdi_gui
    main.cpp
    MainWindow.cpp
    MainWindow.hpp
    DetailDialog.cpp
    DetailDialog.hpp
    SettingsDialog.cpp
    SettingsDialog.hpp
    i18n.hpp
    qt_compat.hpp
)

set_target_properties(cdi_gui PROPERTIES OUTPUT_NAME crystaldiskinfo)

target_link_libraries(cdi_gui PRIVATE cdi_core ${QT_LIBS})

install(TARGETS cdi_gui RUNTIME DESTINATION bin COMPONENT gui)
