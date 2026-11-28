[English](./README.md) | [日本語](./README.ja.md) | [简体中文](./README.sc.md)

# CrystalDiskInfo — Linux native build

> **Official release repository:** [LuluDeer/CrystalDiskInfo-Linux-Native](https://github.com/LuluDeer/CrystalDiskInfo-Linux-Native) — this is the standalone project page for the Linux implementation, with releases and packages. Search for `CrystalDiskInfo Linux` on GitHub to find it.

> **Fork notice.** The upstream-sync fork lives at [LuluDeer/CrystalDiskInfo-Linux](https://github.com/LuluDeer/CrystalDiskInfo-Linux), a fork of [hiyohiyo/CrystalDiskInfo](https://github.com/hiyohiyo/CrystalDiskInfo) by hiyohiyo, distributed under the MIT License. The original Windows/MFC source is kept **unchanged** so upstream updates can still be merged; the git remote `upstream` already points to the original repository. This fork adds a native Linux implementation and multi-architecture packages.

## What this fork adds

- `linux/core` — portable C++17 core: ATA/SAT SMART, NVMe SMART, health assessment
- `linux/cli` — `crystaldiskinfo-cli` with table / CSV / JSON / live `--watch` output
- `linux/gui` — `crystaldiskinfo`, Qt Widgets GUI with a Qt 5.15 compatibility build and a Qt 6 modern build
- Packages: `.deb` (amd64 / arm64 / armhf / i386 / riscv64), static musl CLI executables, AppImage + `.tar.xz` fallback
- Design, API contract and roadmap: [PLAN.md](./PLAN.md); user docs: [docs/](./docs/)

## Quick start on Linux

### Download prebuilt packages

Grab the latest `.deb`, static CLI ELF, or Qt5/Qt6 GUI tarball from the [Releases page](https://github.com/LuluDeer/CrystalDiskInfo-Linux-Native/releases/latest). Verify downloads with `SHA256SUMS` in the same release.

### Build

```sh
cmake -S . -B build -DCDI_BUILD_TESTS=ON
cmake --build build -j
ctest --test-dir build --output-on-failure
```

The CLI and tests need no Qt. To build the GUI, install Qt 5.15+ or Qt 6 (Core / Gui / Widgets) and use:

```sh
cmake -S . -B build-gui -DCDI_BUILD_GUI=ON -DCDI_BUILD_CLI=OFF
cmake --build build-gui -j
```

### CLI

```sh
./build/linux/cli/crystaldiskinfo-cli --all
./build/linux/cli/crystaldiskinfo-cli --disk /dev/sda --json
./build/linux/cli/crystaldiskinfo-cli --watch=5
```

`--json` always emits the fixed schema `{"schema_version":1,"disks":[...]}`. `--health-only` trims table/CSV columns only. Reading SMART needs `CAP_SYS_RAWIO`: `.deb` installs set `setcap`, otherwise run with `sudo`. On systems without a GUI or with very little RAM, use `--watch` instead of the GUI.

### Packages and compatibility

| Artifact | Architectures | Baseline |
|---|---|---|
| Static CLI ELF | x86_64 / aarch64 / armv7 / i686 | musl, kernel ≥ 2.6.39 |
| `.deb` | amd64 / arm64 / armhf / i386 / riscv64 | see [docs/COMPATIBILITY.md](./docs/COMPATIBILITY.md) |
| GUI portable tar.xz (Qt 5 / Qt 6) | x86_64 / arm64 | glibc ≥ 2.35 |

Installation and packaging details: [docs/INSTALL.md](./docs/INSTALL.md), [docs/PACKAGING.md](./docs/PACKAGING.md).

## Upstream Windows project (original README)

### Overview

CrystalDiskInfo is a disk information tool.

CrystalDiskInfo supports:
- PATA drives
- SATA drives

Partially supports:
- USB drives
- RAID controllers (IRST)
- NVMe drives
- RAID controllers (Intel(R) VROC)
- RAID controllers (AMD-RAIDXpert2 *Requires AMD_RC2t7*)
- USB RAID controllers (JMicron JMS56X,JMB39X)

### Notification

The upstream repository does not include resource files, so please download them from below.
- [Download for resource files](https://crystalmark.info/redirect.php?product=CrystalDiskInfo)

### Building the Windows version

Open *DiskInfo.sln* and build.

#### Note

Copy *CdiResource* folder in the [Download CdiResource](https://crystalmark.info/redirect.php?product=CrystalDiskInfo) to *../Rugenia* folder created in the build. If the *CdiResource* folder does not exist at runtime, the app displays "*Not Found 'Graph.html'*".

[AMD_RC2t7](https://thilmera.com/project/AMD_RC2t7/) is a library that provides functionality to acquire SMART information (SATA/NVMe) of AMD RAID. It is developed by [Gakuto Matsumura](https://twitter.com/thilmera7).

### Project Page

- [Crystal Dew World](https://crystalmark.info/)

### License

The MIT License (both upstream Windows code and this fork's Linux code).
- [Japanese version](https://crystalmark.info/ja/software/crystaldiskinfo/crystaldiskinfo-license/)
- [English version](https://crystalmark.info/en/software/crystaldiskinfo/crystaldiskinfo-license/)
