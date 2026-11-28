#!/usr/bin/env bash
# Build a Qt Widgets AppImage and a .tar.xz fallback entirely inside a
# container. No locally installed Qt, cmake toolchain or musl is required.
# x86_64 produces both formats; arm64 produces the tar.xz fallback only
# because QEMU cannot execute the aarch64 AppImage runtime.
set -euo pipefail

usage() {
    cat <<'EOF'
Usage: build-appimage.sh <qt5-compat|qt6-modern> <x86_64|arm64> [output-dir]

  output-dir  relative to the repository root (default: dist)

The script:
  1. starts a glibc-baseline container (2.17 for Qt5, 2.35 for Qt6),
  2. installs a C++ toolchain, CMake and Qt via aqtinstall,
  3. builds cdi_gui with only QtCore/QtGui/QtWidgets,
  4. runs linuxdeploy + linuxdeploy-plugin-qt,
  5. writes crystaldiskinfo-<arch>-<profile>.AppImage and .tar.xz.

Environment:
  DOCKER                 docker executable (default: docker)
  QT5_IMAGE              override the Qt5 compatibility container
  QT6_IMAGE              override the Qt6 modern container
  LINUXDEPLOY_BASE_URL   override the linuxdeploy release base URL
  QT_PLUGIN_BASE_URL     override the linuxdeploy-plugin-qt release base URL
EOF
}

if [[ $# -lt 2 || $# -gt 3 ]]; then
    usage >&2
    exit 2
fi

flavor="$1"
arch="$2"
output_rel="${3:-dist}"

case "${flavor}" in
    qt5-compat)
        qt_version="5.15.3"
        base_image="${QT5_IMAGE:-quay.io/pypa/manylinux2014_x86_64}"
        ;;
    qt6-modern)
        qt_version="6.6.3"
        base_image="${QT6_IMAGE:-ubuntu:22.04}"
        ;;
    *)
        echo "error: unsupported flavor '${flavor}'" >&2
        usage >&2
        exit 2
        ;;
esac

case "${arch}" in
    x86_64)
        platform="linux/amd64"
        linuxdeploy_arch="x86_64"
        aqt_arch=""
        use_system_qt=1
        base_image="${QT5_IMAGE:-ubuntu:22.04}"
        if [[ "${flavor}" == "qt6-modern" ]]; then
            base_image="${QT6_IMAGE:-ubuntu:22.04}"
        fi
        ;;
    arm64)
        # Qt 5.15.2 / 6.6.3 have no official aqt gcc_arm64 binaries, so use
        # the distribution's Qt packages on arm64.
        platform="linux/arm64"
        linuxdeploy_arch="aarch64"
        aqt_arch=""
        use_system_qt=1
        base_image="${QT5_IMAGE:-arm64v8/ubuntu:22.04}"
        if [[ "${flavor}" == "qt6-modern" ]]; then
            base_image="${QT6_IMAGE:-arm64v8/ubuntu:22.04}"
        fi
        ;;
    *)
        echo "error: unsupported arch '${arch}'" >&2
        usage >&2
        exit 2
        ;;
esac

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
repo_root="$(cd "${script_dir}/../../.." && pwd)"
mkdir -p "${repo_root}/${output_rel}"

docker_bin="${DOCKER:-docker}"
linuxdeploy_base="${LINUXDEPLOY_BASE_URL:-https://github.com/linuxdeploy/linuxdeploy/releases/download/continuous}"
qt_plugin_base="${QT_PLUGIN_BASE_URL:-https://github.com/linuxdeploy/linuxdeploy-plugin-qt/releases/download/continuous}"

"${docker_bin}" run --rm --platform "${platform}" \
    -v "${repo_root}:/work" \
    -w /work \
    -e FLAVOR="${flavor}" \
    -e ARCH="${arch}" \
    -e QT_VERSION="${qt_version}" \
    -e AQT_ARCH="${aqt_arch}" \
    -e USE_SYSTEM_QT="${use_system_qt}" \
    -e LINUXDEPLOY_ARCH="${linuxdeploy_arch}" \
    -e OUTPUT_DIR="/work/${output_rel}" \
    -e LINUXDEPLOY_BASE="${linuxdeploy_base}" \
    -e QT_PLUGIN_BASE="${qt_plugin_base}" \
    "${base_image}" \
    bash -lc '
set -euxo pipefail

export DEBIAN_FRONTEND=noninteractive

if command -v yum >/dev/null 2>&1; then
    yum install -y gcc-c++ glibc-devel mesa-libGL-devel file xz
    # devtoolset enable scripts reference these under `set -u`.
    export MANPATH="${MANPATH:-}"
    export INFOPATH="${INFOPATH:-}"
    export LD_LIBRARY_PATH="${LD_LIBRARY_PATH:-}"
    for enable in /opt/rh/devtoolset-*/enable /opt/rh/llvm-toolset-*/enable; do
        if [ -f "${enable}" ]; then
            . "${enable}"
        fi
    done
    PYTHON_BIN="$(command -v python3 || true)"
    if [ -x /opt/python/cp311-cp311/bin/python ]; then
        PYTHON_BIN=/opt/python/cp311-cp311/bin/python
    fi
else
    apt-get update
    QT_APT_PKG=""
    if [ "${USE_SYSTEM_QT}" = "1" ]; then
        if [ "${FLAVOR}" = "qt5-compat" ]; then
            QT_APT_PKG="qtbase5-dev"
        else
            QT_APT_PKG="qt6-base-dev"
        fi
    fi
    apt-get install -y --no-install-recommends \
        build-essential python3 python3-pip curl ca-certificates \
        file xz-utils libgl1-mesa-dev patchelf ${QT_APT_PKG:-}
    PYTHON_BIN="$(command -v python3)"
fi
export PATH="$(dirname "${PYTHON_BIN}"):${PATH}"

"${PYTHON_BIN}" -m pip install --upgrade pip setuptools wheel
"${PYTHON_BIN}" -m pip install --upgrade cmake ninja aqtinstall

QT_ROOT=""
if [ "${USE_SYSTEM_QT}" = "1" ]; then
    echo "Using distribution Qt packages (${QT_APT_PKG:-})"
else
    rm -rf /opt/qt
    "${PYTHON_BIN}" -m aqt install-qt linux desktop "${QT_VERSION}" "${AQT_ARCH}" -O /opt/qt
    QT_ROOT="/opt/qt/${QT_VERSION}/${AQT_ARCH}"
    test -x "${QT_ROOT}/bin/qmake"
    export PATH="${QT_ROOT}/bin:${PATH}"
    export CMAKE_PREFIX_PATH="${QT_ROOT}"
fi
export QT_QPA_PLATFORM=offscreen
# Use qtchooser for Qt5; Qt6 ships its own qmake outside qtchooser.
if [ "${FLAVOR}" = "qt6-modern" ]; then
    export PATH="/usr/lib/qt6/bin:${PATH}"
else
    export QT_SELECT=qt5
fi
export APPIMAGE_EXTRACT_AND_RUN=1

cmake -S . -B build-appimage -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_PREFIX_PATH="${QT_ROOT}" \
    -DCDI_BUILD_CLI=OFF \
    -DCDI_BUILD_GUI=ON \
    -DCDI_BUILD_TESTS=OFF \
    -DCDI_BUILD_PACKAGING=OFF
cmake --build build-appimage --target cdi_gui --parallel 2

APPDIR="${PWD}/AppDir"
rm -rf "${APPDIR}"
mkdir -p "${APPDIR}/usr/share/applications" \
         "${APPDIR}/usr/share/icons/hicolor/256x256/apps" \
         "${APPDIR}/usr/share/doc/crystaldiskinfo" \
         "${APPDIR}/usr/lib" \
         "${APPDIR}/usr/bin"

cat > "${APPDIR}/usr/share/applications/crystaldiskinfo.desktop" <<DESKTOP
[Desktop Entry]
Type=Application
Name=CrystalDiskInfo
GenericName=Disk SMART Monitor
Exec=crystaldiskinfo
Icon=crystaldiskinfo
Categories=System;Monitor;
Terminal=false
DESKTOP

printf "%s" "iVBORw0KGgoAAAANSUhEUgAAAQAAAAEACAYAAABccqhmAAACYUlEQVR42u3UMQEAAAQAQcGEkUtZCmjghivww0dWD/BTiAAGABgAYACAAQAGABgAYACAAQAGABgAYACAAQAGABgAYACAAQAGABgAYACAAYABiAAGABgAYACAAQAGABgAYACAAQAGABgAYACAAQAGABgAYACAAQAGABgAYACAAYABiAAGABgAYACAAQAGABgAYACAAQAGABgAYACAAQAGABgAYACAAQAGABgAYACAAQAGABgAYACAAYABCAEGABgAYACAAQAGABgAYACAAQAGABgAYACAAQAGABgAYACAAQAGABgAYACAAQAGABgAYACAAQAGABgAYACAAYABAAYAGABgAIABAAYAGABgAIABAAYAGABgAIABAAYAGABgAIABAAYAGABgAIABAAYAGABgAIABAAYAGABgAIABAAYAGABgAIABAAYAGABgAIABgAEABgAYAGAAgAEABgAYAGAAgAEABgAYAGAAgAEABgAYAGAAgAEABgAYAGAAgAEABgAYAGAAgAEABgAYAGAAgAEABgAYAGAAgAEABgAYAGAAgAGAAQAGABgAYACAAQAGABgAYACAAQAGABgAYACAAQAGABgAYACAAQAGABgAYACAAQCXBd40IRw26cI8AAAAAElFTkSuQmCC" \
    | base64 -d > "${APPDIR}/usr/share/icons/hicolor/256x256/apps/crystaldiskinfo.png"

cp docs/copyright "${APPDIR}/usr/share/doc/crystaldiskinfo/copyright"
cp linux/packaging/appimage/QtLicense.txt "${APPDIR}/usr/share/doc/crystaldiskinfo/QtLicense.txt"

mkdir -p "${OUTPUT_DIR}"

# Both branches need the binary inside the AppDir.
cp "${PWD}/build-appimage/linux/gui/crystaldiskinfo" "${APPDIR}/usr/bin/"

if [ "${ARCH}" = "x86_64" ]; then
    curl -fsSL --retry 3 \
        -o "linuxdeploy-${LINUXDEPLOY_ARCH}.AppImage" \
        "${LINUXDEPLOY_BASE}/linuxdeploy-${LINUXDEPLOY_ARCH}.AppImage"
    curl -fsSL --retry 3 \
        -o "linuxdeploy-plugin-qt-${LINUXDEPLOY_ARCH}.AppImage" \
        "${QT_PLUGIN_BASE}/linuxdeploy-plugin-qt-${LINUXDEPLOY_ARCH}.AppImage"
    chmod +x linuxdeploy-*.AppImage

    export PATH="${PWD}:${PATH}"
    export LINUXDEPLOY_OUTPUT_DIR="${OUTPUT_DIR}"

    ./linuxdeploy-${LINUXDEPLOY_ARCH}.AppImage \
        --appdir "${APPDIR}" \
        --executable "${APPDIR}/usr/bin/crystaldiskinfo" \
        --desktop-file "${APPDIR}/usr/share/applications/crystaldiskinfo.desktop" \
        --icon-file "${APPDIR}/usr/share/icons/hicolor/256x256/apps/crystaldiskinfo.png" \
        --plugin qt \
        --output appimage

    generated_appimage="$(find "${OUTPUT_DIR}" -maxdepth 1 -type f -name "*.AppImage" | head -n 1)"
    if [ -z "${generated_appimage}" ]; then
        echo "error: linuxdeploy did not produce an AppImage" >&2
        exit 1
    fi
    mv "${generated_appimage}" "${OUTPUT_DIR}/crystaldiskinfo-${ARCH}-${FLAVOR}.AppImage"
else
    # QEMU cannot execute the aarch64 AppImage runtime, so ship the portable
    # tar.xz fallback with the distribution Qt libraries bundled instead.
    if [ "${FLAVOR}" = "qt5-compat" ]; then
        find /usr/lib/aarch64-linux-gnu -maxdepth 1 -name 'libQt5*.so*' \
            -exec cp -P {} "${APPDIR}/usr/lib/" \;
    else
        find /usr/lib/aarch64-linux-gnu -maxdepth 1 -name 'libQt6*.so*' \
            -exec cp -P {} "${APPDIR}/usr/lib/" \;
    fi
    patchelf --set-rpath "$(printf "\\x24ORIGIN/../lib")" "${APPDIR}/usr/bin/crystaldiskinfo"
fi

tar -cJf "${OUTPUT_DIR}/crystaldiskinfo-${ARCH}-${FLAVOR}.tar.xz" \
    -C "${APPDIR}" \
    usr/bin usr/lib usr/share/applications usr/share/icons usr/share/doc

file "${OUTPUT_DIR}/crystaldiskinfo-${ARCH}-${FLAVOR}.tar.xz"
if [ -f "${OUTPUT_DIR}/crystaldiskinfo-${ARCH}-${FLAVOR}.AppImage" ]; then
    file "${OUTPUT_DIR}/crystaldiskinfo-${ARCH}-${FLAVOR}.AppImage"
fi
'

echo "AppImage artifacts written to ${repo_root}/${output_rel}"
