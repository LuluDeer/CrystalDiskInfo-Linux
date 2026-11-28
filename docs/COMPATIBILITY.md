# 兼容性基线

CrystalDiskInfo-Linux 优先保证 CLI 可用，再为 GUI 提供 Qt5/Qt6 两档产物。

## 产物矩阵

| 产物 | amd64 | arm64 | armhf | i386 | riscv64 |
|---|:---:|:---:|:---:|:---:|:---:|
| deb（CLI） | ✅ | ✅ | ✅ | ✅ | ✅ |
| deb（GUI） | ✅ | ✅ | ✅ | ✅ | ✅ |
| 静态 CLI ELF | ✅ | ✅ | ✅ | ✅ | — |
| AppImage（Qt5 兼容档） | ✅ | ✅ | — | — | — |
| AppImage（Qt6 现代档） | ✅ | ✅ | — | — | — |
| tar.xz GUI 兜底包 | ✅ | ✅ | — | — | — |

老 ARM（Raspberry Pi 1 / ARMv6 / armel）不在当前 GUI 产物范围内；CLI 可按需增加 armel 静态构建。ppc64le/s390x 仅在有明确需求时补充。

## CLI：兼容性底座

- 形态：musl 静态单文件 ELF，`file` 显示 `statically linked`。
- 动态依赖：不依赖 glibc、NSS 或 `dlopen`。
- CPU 基线：
  - `x86_64`：`-march=x86-64`，不要求 SSE4/AVX。
  - `i686`：`-march=i686 -msse2`，不要求 SSE3 及以上。
  - `armv7l`：`-march=armv7-a`，hard-float，不强制 NEON。
  - `aarch64`：`-march=armv8-a`。
- 内核：
  - Linux ≥ 2.6.39 为推荐基线；CentOS 6 的 2.6.32 可尝试，SATA SMART 通常可用。
  - NVMe 需要 Linux 3.x+；老内核上自动降级并给出提示。
- 资源：二进制约 2–4 MB，常驻内存目标 < 10 MB，`-Os` 编译。
- 无图形环境：使用 `crystaldiskinfo-cli --watch=SECONDS` 持续监控，不引入 ncurses。

## GUI：两档

| 档位 | Qt | glibc 基线 | 链接模块 | 适用场景 |
|---|---|---|---|---|
| 兼容档 | Qt 5.15.3 | 2.35（x86_64 / arm64） | QtCore / QtGui / QtWidgets | 主流发行版、512 MB 内存、软件渲染 |
| 现代档 | Qt 6.6.3 | 2.35 | QtCore / QtGui / QtWidgets | 当前主流发行版 |

两档共用同一套源码和 UI，不维护两套界面。GUI 不使用 QML/QtQuick、动画、阴影、GPU 加速或硬件特效。256 MB 及以下内存、没有 X11/Wayland 的机器请直接使用 CLI。

## 打包兼容性

- deb `Depends` 写宽泛版本：Qt5 Core/Gui/Widgets ≥ 5.15 或 Qt6 Core/Gui/Widgets ≥ 6.2；不写 tight 版本和复杂 `Multi-Arch` 字段。
- `crystaldiskinfo-common` 为 `Architecture: all`，包含文档、许可和 udev 规则。
- `postinst` 使用 `command -v setcap && setcap ... || true` 模式；缺少 `setcap` 时用 `sudo` 兜底。
- udev 规则只针对整块 `sd*`、`hd*`、`vd*`、`nvme*` 设备，排除分区、loop、RAM、光驱和软件 RAID 节点。
- GUI 便携包使用 `.tar.xz`，随包携带 Qt 动态库并设置 rpath，解压即用，不依赖 AppImage/FUSE。
- Qt 动态库随 AppImage/tar.xz 分发，许可与源码获取说明见 `docs/copyright` 和 `linux/packaging/appimage/QtLicense.txt`。

## 权限前提

SMART 读取需要 `CAP_SYS_RAWIO` 或 root。deb 安装会尝试 `setcap cap_sys_admin,cap_sys_rawio,cap_dac_read_search+ep`，udev 规则把整块盘设备节点交给 `disk` 组；普通用户加入该组后重新登录即可免 `sudo`。没有这些条件时，所有 CLI 命令都可以前面加 `sudo`。

v0.1.7 起 CLI/GUI 显示与 Windows 版对齐的字段：容量、主机总读/写量、通电次数、转速、接口/传输模式/标准/特性、挂载点和寿命百分比；NVMe SMART 属性使用 Windows 版 ID 01–0F。Unsafe Shutdowns 与 Error Information Log Entries 仅作信息项，不再影响总健康；真正影响健康的是 Critical Warning、Percentage Used、Available Spare 与 Media/Data Integrity Errors。

v0.1.10 起 GUI 对 NVMe 的 ATA 风格 Current/Worst/Threshold 列显示 `—` 并注明“NVMe SMART 没有这些字段”；`N/A` 只用于设备确实未上报的数据。顶部健康值显示剩余寿命，SMART 表 ID 05 的当前值显示已用百分比。Help 菜单新增 GitHub 仓库与使用说明入口。

v0.1.11 起 GUI 内置 10 种界面语言：English、简体中文、日本語、한국어、Deutsch、Français、Español、Русский、Português、繁體中文；在 Language 菜单或 Settings 中切换后立即刷新当前窗口。
