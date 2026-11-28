#!/usr/bin/env bash
# Build a static musl CLI ELF and copy it to crystaldiskinfo-cli-<arch>.
set -euo pipefail

usage() {
    cat <<'EOF'
Usage: build-static-cli.sh <arch> <toolchain-prefix> [build-dir]

  arch:              x86_64 | aarch64 | armv7l | i686
  toolchain-prefix:  compiler prefix, with or without the trailing '-',
                     e.g. /opt/cross/x86_64-linux-musl/bin/x86_64-linux-musl
  build-dir:         optional CMake build directory (default: build-static-<arch>)

Environment:
  CMAKE   CMake executable (default: cmake)
  JOBS    parallel build jobs (default: 2)
EOF
}

if [[ $# -lt 2 || $# -gt 3 ]]; then
    usage >&2
    exit 2
fi

arch="$1"
toolchain_prefix="$2"
build_dir="${3:-build-static-${arch}}"

case "${arch}" in
    x86_64) cdi_musl_arch="x86_64-linux-musl" ;;
    aarch64) cdi_musl_arch="aarch64-linux-musl" ;;
    armv7l) cdi_musl_arch="armv7l-linux-musleabihf" ;;
    i686) cdi_musl_arch="i686-linux-musl" ;;
    *)
        echo "error: unsupported arch '${arch}'" >&2
        usage >&2
        exit 2
        ;;
esac

if [[ "${toolchain_prefix}" != *- ]]; then
    toolchain_prefix="${toolchain_prefix}-"
fi

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
repo_root="$(cd "${script_dir}/../../.." && pwd)"
toolchain_file="${repo_root}/linux/cmake/Toolchain-musl.cmake"
cmake_bin="${CMAKE:-cmake}"

if [[ ! -x "${toolchain_prefix}g++" ]]; then
    echo "error: C++ compiler not found: ${toolchain_prefix}g++" >&2
    exit 1
fi

if [[ "${build_dir}" != /* ]]; then
    build_dir="${PWD}/${build_dir}"
fi

"${cmake_bin}" -S "${repo_root}" -B "${build_dir}" \
    -DCMAKE_TOOLCHAIN_FILE="${toolchain_file}" \
    -DCDI_MUSL_ARCH="${cdi_musl_arch}" \
    -DCDI_MUSL_TOOLCHAIN_PREFIX="${toolchain_prefix}" \
    -DCDI_BUILD_CLI=ON \
    -DCDI_BUILD_GUI=OFF \
    -DCDI_BUILD_TESTS=OFF \
    -DCDI_BUILD_PACKAGING=OFF \
    -DCMAKE_BUILD_TYPE=MinSizeRel

"${cmake_bin}" --build "${build_dir}" --target cdi_cli --parallel "${JOBS:-2}"

built_binary="${build_dir}/linux/cli/crystaldiskinfo-cli"
if [[ ! -f "${built_binary}" ]]; then
    echo "error: expected CLI binary not found: ${built_binary}" >&2
    exit 1
fi

strip_tool="${toolchain_prefix}strip"
if [[ -x "${strip_tool}" ]]; then
    "${strip_tool}" "${built_binary}"
elif command -v strip >/dev/null 2>&1; then
    strip "${built_binary}"
else
    echo "warning: strip tool not found; copying unstripped binary" >&2
fi

output="${repo_root}/crystaldiskinfo-cli-${arch}"
install -m 0755 "${built_binary}" "${output}"

if command -v file >/dev/null 2>&1; then
    file "${output}"
fi
echo "static CLI written to ${output}"
