# linux/cmake/Packaging.cmake
#
# Loaded by the top-level CMakeLists.txt with include(... OPTIONAL).
# Packaging is opt-in: no CPack variables are registered unless the user
# passes -DCDI_BUILD_PACKAGING=ON.

if(NOT CDI_BUILD_PACKAGING)
    return()
endif()

set(CPACK_GENERATOR "DEB")
set(CPACK_PACKAGE_NAME "crystaldiskinfo")
set(CPACK_PACKAGE_VENDOR "CrystalDiskInfo-Linux")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
string(REGEX REPLACE "^([0-9]+)\\.([0-9]+)\\.([0-9]+).*$" "\\1" CPACK_PACKAGE_VERSION_MAJOR "${PROJECT_VERSION}")
string(REGEX REPLACE "^([0-9]+)\\.([0-9]+)\\.([0-9]+).*$" "\\2" CPACK_PACKAGE_VERSION_MINOR "${PROJECT_VERSION}")
string(REGEX REPLACE "^([0-9]+)\\.([0-9]+)\\.([0-9]+).*$" "\\3" CPACK_PACKAGE_VERSION_PATCH "${PROJECT_VERSION}")
set(CPACK_PACKAGE_CONTACT "CrystalDiskInfo-Linux maintainers <maintainers@example.invalid>")
set(CPACK_PACKAGE_HOMEPAGE_URL "https://github.com/CrystalDiskInfo/CrystalDiskInfo-Linux")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Disk SMART health monitor for Linux")
set(CPACK_PACKAGE_DESCRIPTION
    "CrystalDiskInfo-Linux reads ATA/SAT and NVMe SMART data and reports\n disk health, temperature and power-on hours through a CLI and a Qt GUI.")
set(CPACK_PACKAGE_LICENSE "MIT")
set(CPACK_DEBIAN_PACKAGE_LICENSE "MIT")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_SOURCE_DIR}/docs/copyright")
set(CPACK_DEBIAN_PACKAGE_NAME "${CPACK_PACKAGE_NAME}")
set(CPACK_DEBIAN_PACKAGE_MAINTAINER "CrystalDiskInfo-Linux maintainers <maintainers@example.invalid>")
set(CPACK_DEBIAN_PACKAGE_SECTION "utils")
set(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")
set(CPACK_DEBIAN_PACKAGE_HOMEPAGE "${CPACK_PACKAGE_HOMEPAGE_URL}")
set(CPACK_DEBIAN_FILE_NAME "DEB-DEFAULT")

# One binary package per component: common / cli / gui.
set(CPACK_DEB_COMPONENT_INSTALL ON)
set(CPACK_COMPONENTS_GROUPING ONE_PER_GROUP)
set(CPACK_COMPONENTS_ALL common cli gui)
set(CPACK_DEBIAN_ENABLE_COMPONENT_DEPENDS OFF)

foreach(_cdi_component IN ITEMS common cli gui)
    string(TOUPPER "${_cdi_component}" _cdi_component_upper)
    set(CPACK_COMPONENT_${_cdi_component_upper}_GROUP "${_cdi_component}")
    set(CPACK_COMPONENT_${_cdi_component_upper}_DISPLAY_NAME
        "CrystalDiskInfo ${_cdi_component}")
endforeach()

# Map CMake's processor name to Debian architecture names. CI can override
# this when the build runs under QEMU (uname may report the host processor).
if(NOT CDI_DEB_ARCHITECTURE)
    string(TOLOWER "${CMAKE_SYSTEM_PROCESSOR}" _cdi_system_processor)
    if(_cdi_system_processor MATCHES "^(x86_64|amd64)$")
        set(CDI_DEB_ARCHITECTURE "amd64")
    elseif(_cdi_system_processor MATCHES "^(aarch64|arm64)$")
        set(CDI_DEB_ARCHITECTURE "arm64")
    elseif(_cdi_system_processor MATCHES "^(armv7l|armhf|armv7a|armv7)$")
        set(CDI_DEB_ARCHITECTURE "armhf")
    elseif(_cdi_system_processor MATCHES "^(i686|i386|x86)$")
        set(CDI_DEB_ARCHITECTURE "i386")
    elseif(_cdi_system_processor STREQUAL "riscv64")
        set(CDI_DEB_ARCHITECTURE "riscv64")
    else()
        set(CDI_DEB_ARCHITECTURE "${_cdi_system_processor}")
        message(WARNING
            "Unmapped CMAKE_SYSTEM_PROCESSOR '${CMAKE_SYSTEM_PROCESSOR}'; "
            "using '${CDI_DEB_ARCHITECTURE}' as the Debian architecture.")
    endif()
else()
    message(STATUS "Using explicit Debian architecture: ${CDI_DEB_ARCHITECTURE}")
endif()

# common is architecture-independent (docs, copyright and udev rules).
set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE "${CDI_DEB_ARCHITECTURE}")
set(CPACK_DEBIAN_COMMON_PACKAGE_NAME "crystaldiskinfo-common")
set(CPACK_DEBIAN_COMMON_PACKAGE_ARCHITECTURE "all")
set(CPACK_DEBIAN_COMMON_PACKAGE_DESCRIPTION
    "CrystalDiskInfo common files\n Shared documentation, license and udev rules.")
set(CPACK_DEBIAN_COMMON_PACKAGE_DEPENDS "udev")
set(CPACK_DEBIAN_COMMON_PACKAGE_SHLIBDEPS OFF)

# CLI is Qt-free and uses broad, hand-written dependency versions.
set(CPACK_DEBIAN_CLI_PACKAGE_NAME "crystaldiskinfo-cli")
set(CPACK_DEBIAN_CLI_PACKAGE_ARCHITECTURE "${CDI_DEB_ARCHITECTURE}")
set(CPACK_DEBIAN_CLI_PACKAGE_DESCRIPTION
    "CrystalDiskInfo command-line tool\n Print SMART health data as a table, CSV or JSON.")
set(CPACK_DEBIAN_CLI_PACKAGE_DEPENDS
    "libc6 (>= 2.17), libstdc++6 (>= 9)")
# Keep the common package optional so a single .deb installs standalone.
set(CPACK_DEBIAN_CLI_PACKAGE_RECOMMENDS "crystaldiskinfo-common (= ${CPACK_PACKAGE_VERSION})")
# Broad, hand-written versions keep old distributions usable; dpkg-shlibdeps
# would pin the builder's libc/libstdc++ versions.
set(CPACK_DEBIAN_CLI_PACKAGE_SHLIBDEPS OFF)

# GUI accepts either the Qt 5 compatibility stack or the Qt 6 modern stack.
set(CPACK_DEBIAN_GUI_PACKAGE_NAME "crystaldiskinfo")
set(CPACK_DEBIAN_GUI_PACKAGE_ARCHITECTURE "${CDI_DEB_ARCHITECTURE}")
set(CPACK_DEBIAN_GUI_PACKAGE_DESCRIPTION
    "CrystalDiskInfo Qt GUI\n Qt Widgets front-end for disk SMART health data.")
set(CPACK_DEBIAN_GUI_PACKAGE_DEPENDS
    "libc6 (>= 2.17), libstdc++6 (>= 9), libqt5core5a (>= 5.15) | libqt6core6 (>= 6.2), libqt5gui5 (>= 5.15) | libqt6gui6 (>= 6.2), libqt5widgets5 (>= 5.15) | libqt6widgets6 (>= 6.2)")
set(CPACK_DEBIAN_GUI_PACKAGE_RECOMMENDS "crystaldiskinfo-common (= ${CPACK_PACKAGE_VERSION})")
# Keep the hand-written, wide dependency alternatives; dpkg-shlibdeps would
# generate tight Qt versions that break the old-machine compatibility policy.
set(CPACK_DEBIAN_GUI_PACKAGE_SHLIBDEPS OFF)

# Debian maintainer scripts. The same script is safe for all three packages:
# it no-ops when its binaries are absent and always tolerates missing setcap.
set(_cdi_deb_dir "${CMAKE_SOURCE_DIR}/linux/packaging/deb")
set(CPACK_DEBIAN_PACKAGE_CONTROL_STRICT_PERMISSION ON)
foreach(_cdi_component IN ITEMS common cli gui)
    string(TOUPPER "${_cdi_component}" _cdi_component_upper)
    set(CPACK_DEBIAN_${_cdi_component_upper}_PACKAGE_CONTROL_EXTRA
        "${_cdi_deb_dir}/postinst")
endforeach()

# Architecture-independent files shipped in the common package.
install(
    FILES "${CMAKE_SOURCE_DIR}/docs/copyright"
    DESTINATION share/doc/crystaldiskinfo
    RENAME copyright
    COMPONENT common
)
install(
    FILES "${_cdi_deb_dir}/99-crystaldiskinfo.rules"
    DESTINATION /lib/udev/rules.d
    RENAME 99-crystaldiskinfo.rules
    COMPONENT common
)

# Desktop entry and icon for the GUI package.
install(
    FILES "${_cdi_deb_dir}/crystaldiskinfo.desktop"
    DESTINATION share/applications
    COMPONENT gui
)
install(
    FILES "${_cdi_deb_dir}/crystaldiskinfo.png"
    DESTINATION share/icons/hicolor/256x256/apps
    RENAME crystaldiskinfo.png
    COMPONENT gui
)

# control.in is the reviewed source template for the generated DEB control
# files. CPack renders equivalent fields from the variables above.
set(CDI_CONTROL_SUFFIX "-common")
set(CDI_CONTROL_ARCHITECTURE "${CPACK_DEBIAN_COMMON_PACKAGE_ARCHITECTURE}")
set(CDI_CONTROL_DEPENDS "${CPACK_DEBIAN_COMMON_PACKAGE_DEPENDS}")
configure_file(
    "${_cdi_deb_dir}/control.in"
    "${CMAKE_BINARY_DIR}/packaging/deb/control"
    @ONLY
)

include(CPack)
