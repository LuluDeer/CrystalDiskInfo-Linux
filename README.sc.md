[英语](./README.md) | [日语](./README.ja.md) | 简体中文

# CrystalDiskInfo — Linux 原生版

> **正式发布仓库**：[LuluDeer/CrystalDiskInfo-Linux-Native](https://github.com/LuluDeer/CrystalDiskInfo-Linux-Native) —— Linux 实现的独立项目主页，包含 Release 与安装包。在 GitHub 搜索 `CrystalDiskInfo Linux` 即可找到。

> **分支说明**：用于同步上游的 fork 位于 [LuluDeer/CrystalDiskInfo-Linux](https://github.com/LuluDeer/CrystalDiskInfo-Linux)，它 fork 自 [hiyohiyo/CrystalDiskInfo](https://github.com/hiyohiyo/CrystalDiskInfo)，原作者 hiyohiyo，MIT 协议。上游 Windows/MFC 源码**保持原样**，方便以后合并上游更新；git remote `upstream` 已指向原仓库。本分支新增了原生 Linux 实现与多架构安装包。

## 本分支新增内容

- `linux/core` — 跨平台 C++17 核心库：ATA/SAT SMART、NVMe SMART、健康判定
- `linux/cli` — `crystaldiskinfo-cli`，支持表格 / CSV / JSON / `--watch` 实时监控
- `linux/gui` — `crystaldiskinfo`，Qt Widgets 界面，提供 Qt 5.15 兼容档与 Qt 6 现代档
- 安装包：`.deb`（amd64 / arm64 / armhf / i386 / riscv64）、musl 静态 CLI 可执行文件、AppImage + `.tar.xz` 兜底包
- 设计、API 契约与路线图见 [PLAN.md](./PLAN.md)；使用文档见 [docs/](./docs/)

## Linux 快速开始

### 下载预编译包

从 [Release 页面](https://github.com/LuluDeer/CrystalDiskInfo-Linux-Native/releases/latest) 下载最新 `.deb`、静态 CLI ELF 或 Qt5/Qt6 GUI 压缩包，并用同一 Release 中的 `SHA256SUMS` 校验。

### 编译

```sh
cmake -S . -B build -DCDI_BUILD_TESTS=ON
cmake --build build -j
ctest --test-dir build --output-on-failure
```

CLI 和测试不需要 Qt。编译 GUI 需安装 Qt 5.15+ 或 Qt 6（Core / Gui / Widgets）：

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

`--json` 永远输出固定 schema `{"schema_version":1,"disks":[...]}`；`--health-only` 只裁剪表格/CSV 列。读取 SMART 需要 `CAP_SYS_RAWIO`：`.deb` 安装时会设置 `setcap`，否则用 `sudo` 运行。没有 GUI 或内存很小的机器请用 `--watch`，不要启动图形界面。

### 安装包与兼容性

| 产物 | 架构 | 基线 |
|---|---|---|
| 静态 CLI ELF | x86_64 / aarch64 / armv7 / i686 | musl，内核 ≥ 2.6.39 |
| `.deb` | amd64 / arm64 / armhf / i386 / riscv64 | 见 [docs/COMPATIBILITY.md](./docs/COMPATIBILITY.md) |
| GUI 便携 tar.xz（Qt 5 / Qt 6） | x86_64 / arm64 | glibc ≥ 2.35 |

安装与打包细节：[docs/INSTALL.md](./docs/INSTALL.md)、[docs/PACKAGING.md](./docs/PACKAGING.md)。

## 上游 Windows 项目（原 README）

### 简介

CrystalDiskInfo 是一款查看硬盘信息状况的工具。

支持：
- PATA 设备
- SATA 设备

部分支持：
- USB 驱动器
- RAID 控制器（IRST）
- NVMe 驱动器
- RAID 控制器（Intel(R) VROC）
- RAID 控制器（AMD-RAIDXpert2 *需要 AMD_RC2t7*）
- USB RAID 控制器（JMicron JMS56X、JMB39X）

### 小贴士

上游仓库不包括资源文件，请从下方链接下载：
- [下载资源文件](https://crystalmark.info/redirect.php?product=CrystalDiskInfo)

### 编译 Windows 版

打开 *DiskInfo.sln* 文件并编译。

#### 注意

将 [下载 CdiResource](https://crystalmark.info/redirect.php?product=CrystalDiskInfo) 中的 *CdiResource* 文件夹复制到编译时创建的 *../Rugenia* 文件夹中。如果运行时不存在 *CdiResource* 文件夹，程序会显示 "*Not Found 'Graph.html'*"。

[AMD_RC2t7](https://thilmera.com/project/AMD_RC2t7/) 是一个提供获取 AMD RAID 的 SMART 信息（SATA/NVMe）功能的库，由 [佐佐木玄策](https://twitter.com/thilmera7) 开发。

### 本项目的网站

- [Crystal Dew World](https://crystalmark.info/)

### 开源协议

MIT 协议（上游 Windows 代码与本分支 Linux 代码相同）。
- [日语版本](https://crystalmark.info/ja/software/crystaldiskinfo/crystaldiskinfo-license/)
- [英语版本](https://crystalmark.info/en/software/crystaldiskinfo/crystaldiskinfo-license/)
