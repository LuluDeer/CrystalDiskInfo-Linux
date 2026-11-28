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

需要 musl 交叉工具链。脚本接收短架构名和编译器前缀：

```bash
./linux/packaging/static/build-static-cli.sh \
  x86_64 \
  /opt/cross/x86_64-linux-musl/bin/x86_64-linux-musl
```

支持的组合：

| `<arch>` | 工具链 triplet |
|---|---|
| `x86_64` | `x86_64-linux-musl` |
| `aarch64` | `aarch64-linux-musl` |
| `armv7l` | `armv7l-linux-musleabihf` |
| `i686` | `i686-linux-musl` |

输出位于仓库根目录：`crystaldiskinfo-cli-<arch>`。工具链文件关闭共享库、NSS/dlopen 路径，使用 `-static`，CPU 基线锁在 x86-64 / i686+SSE2 / ARMv7-A，不强制 NEON。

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

Qt5 兼容档使用 glibc 2.17 容器和 Qt 5.15.2；Qt6 现代档使用 glibc 2.28 容器和 Qt 6.6.3。两者都通过 `aqtinstall` 安装 Qt，用 `linuxdeploy` + `linuxdeploy-plugin-qt` 生成 AppImage，再从 AppDir 打包 `.tar.xz` 兜底包。容器镜像和 Qt 版本集中在 `linux/packaging/appimage/appimage.yml`。

## CI 发布流程

`release.yml` 包含四个构建 job 和一个发布 job：

- `deb-matrix`：amd64/arm64/armhf/i386/riscv64，QEMU + Buildx + 架构容器，输出 `deb-<arch>` artifact。
- `static-cli`：四个 musl triplet，输出 `static-cli-<arch>` artifact。
- `appimage`：Qt5/Qt6 × x86_64/arm64，输出 `appimage-<profile>-<arch>` artifact。
- `release`：下载全部 artifact（`merge-multiple: true`），生成 `SHA256SUMS`，用 `softprops/action-gh-release@v2` 挂到 Release。

artifact 名称互不冲突。上传使用 `actions/upload-artifact@v4`，下载使用 `actions/download-artifact@v4`。

## 本地快速校验

```bash
bash -n linux/packaging/static/build-static-cli.sh
bash -n linux/packaging/appimage/build-appimage.sh
python3 -c 'import yaml; yaml.safe_load(open(".github/workflows/release.yml"))'
python3 -c 'import yaml; yaml.safe_load(open("linux/packaging/appimage/appimage.yml"))'
git diff --check
```
