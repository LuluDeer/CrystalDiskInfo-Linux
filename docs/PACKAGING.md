# 打包与发布构建

所有产物由 `.github/workflows/release.yml` 在 tag `v*` 推送时构建。本文同时给出本地复现命令。

## 产物与目录

```
linux/cmake/Packaging.cmake             CPack DEB 配置
linux/cmake/Toolchain-musl.cmake        musl 交叉编译工具链
linux/packaging/deb/                    DEB 控制模板、postinst、udev 规则、许可
linux/packaging/static/build-static-cli.sh
linux/packaging/appimage/               AppImage 配置、容器构建脚本、Qt 许可
docs/                                   安装/兼容性文档与 copyright
```

## DEB

本机构建需要 CMake ≥ 3.16、C++17 编译器、`dpkg-dev`、`qtbase5-dev`（或 Qt6 开发包）；CI 在各架构容器中安装这些依赖。

```bash
cmake -S . -B build-deb -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCDI_BUILD_CLI=ON \
  -DCDI_BUILD_GUI=ON \
  -DCDI_BUILD_TESTS=OFF \
  -DCDI_BUILD_PACKAGING=ON
cmake --build build-deb --parallel 2
cpack --config build-deb/CPackConfig.cmake -G DEB
ls build-deb/*.deb
```

没有 Qt 的机器可以只构建 CLI 包：

```bash
cmake -S . -B build-deb -G Ninja \
  -DCDI_BUILD_CLI=ON -DCDI_BUILD_GUI=OFF \
  -DCDI_BUILD_TESTS=OFF -DCDI_BUILD_PACKAGING=ON
cmake --build build-deb
cpack --config build-deb/CPackConfig.cmake -G DEB
```

三个组件：

| 组件 | 包名 | Architecture | 内容 |
|---|---|---|---|
| common | `crystaldiskinfo-common` | all | `docs/copyright`、`/lib/udev/rules.d/99-crystaldiskinfo.rules` |
| cli | `crystaldiskinfo-cli` | 映射值 | `/usr/bin/crystaldiskinfo-cli` |
| gui | `crystaldiskinfo` | 映射值 | `/usr/bin/crystaldiskinfo` |

架构映射：`x86_64/amd64 → amd64`、`aarch64/arm64 → arm64`、`armv7l/armhf → armhf`、`i686/i386 → i386`、`riscv64 → riscv64`。

CLI 包不依赖 Qt；GUI 包接受 Qt5 Core/Gui/Widgets ≥ 5.15 或 Qt6 Core/Gui/Widgets ≥ 6.2。依赖写宽泛版本，不生成 tight 版本。

## 静态 CLI

CI 在 Alpine 容器中原生构建（QEMU 负责非 x86_64 架构），利用 Alpine 自带的 musl 工具链，避免依赖已经不可达的 musl.cc 交叉编译器下载：

| `<arch>` | 容器平台 |
|---|---|
| `x86_64` | `linux/amd64` |
| `aarch64` | `linux/arm64` |
| `armv7l` | `linux/arm/v7` |
| `i686` | `linux/386` |

容器里执行 `apk add build-base cmake`，然后用 `-DCMAKE_EXE_LINKER_FLAGS=-static` 构建 `cdi_cli`，`strip` 后输出 `out/crystaldiskinfo-cli-<arch>`。旧的手工交叉编译脚本 `linux/packaging/static/build-static-cli.sh` 和工具链文件仍保留，供自备 musl 交叉工具链时使用。

## AppImage

脚本完全在容器里安装 Qt 与构建工具，本机无需 Qt：

```bash
./linux/packaging/appimage/build-appimage.sh qt5-compat x86_64
./linux/packaging/appimage/build-appimage.sh qt5-compat arm64
./linux/packaging/appimage/build-appimage.sh qt6-modern x86_64
./linux/packaging/appimage/build-appimage.sh qt6-modern arm64
```

输出（默认在 `dist/`）：

```
crystaldiskinfo-x86_64-qt5.AppImage
crystaldiskinfo-x86_64-qt5.tar.xz
crystaldiskinfo-arm64-qt5.AppImage
crystaldiskinfo-arm64-qt5.tar.xz
crystaldiskinfo-x86_64-qt6.AppImage
crystaldiskinfo-x86_64-qt6.tar.xz
crystaldiskinfo-arm64-qt6.AppImage
crystaldiskinfo-arm64-qt6.tar.xz
```

Qt5 兼容档使用 glibc 2.17 容器和 Qt 5.15.2；Qt6 现代档使用 glibc 2.35 容器（Ubuntu 22.04）和 Qt 6.6.3。x86_64 通过 `aqtinstall` 安装官方 Qt 二进制；arm64 没有对应的官方 Qt 5.15.2 / 6.6.3 aqt 包，改用发行版 `qtbase5-dev` / `qt6-base-dev`，因此 arm64 AppImage 的 glibc 基线为 2.35。两者都用 `linuxdeploy` + `linuxdeploy-plugin-qt` 生成 AppImage，再从 AppDir 打包 `.tar.xz` 兜底包。容器镜像和 Qt 版本集中在 `linux/packaging/appimage/appimage.yml`。

## CI 发布流程

`release.yml` 包含四个构建 job 和一个发布 job：

- `deb-matrix`：amd64/arm64/armhf/i386/riscv64，QEMU + Buildx + 架构容器，输出 `deb-<arch>` artifact。
- `static-cli`：四个 Alpine 容器（musl 原生工具链），输出 `static-cli-<arch>` artifact。
- `appimage`：Qt5/Qt6 × x86_64/arm64，输出 `appimage-<profile>-<arch>` artifact。
- `release`：下载全部 artifact（`merge-multiple: true`），生成 `SHA256SUMS`，用 SHA 固定的 `softprops/action-gh-release` v3 挂到 Release。

artifact 名称互不冲突。所有 action 都按 AutoCodeFlow 的做法固定到 commit SHA。

## 本地快速校验

```bash
bash -n linux/packaging/static/build-static-cli.sh
bash -n linux/packaging/appimage/build-appimage.sh
python3 -c 'import yaml; yaml.safe_load(open(".github/workflows/release.yml"))'
python3 -c 'import yaml; yaml.safe_load(open("linux/packaging/appimage/appimage.yml"))'
git diff --check
```
