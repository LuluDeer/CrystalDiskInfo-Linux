# CrystalDiskInfo-Linux 技术选型与实施计划

> 目标：在 fork 的仓库里新增 **CLI 版本** 与 **Linux 桌面版本**；Linux 版本交付两种形态——**单文件可执行程序** 与 **deb 安装包**，并覆盖多种 CPU 架构。
> 状态：讨论稿 / 待确认。本文只定义选型与路线，不含代码实现。
>
> **实施更新（2026-11-28）**：CI 实测发现 manylinux2014 缺少 Qt 插件所需的 X11 运行库、aqt 无 gcc_arm64 的 Qt 5.15/6.6 二进制、QEMU 无法执行 aarch64 AppImage runtime。最终 GUI 产物统一在 Ubuntu 22.04（glibc 2.35）容器内用发行版 Qt 包构建，产出带 Qt 动态库与 rpath 的 `.tar.xz` 便携包（x86_64 + arm64）；x86_64 的 GUI deb 也在同样环境生成。linuxdeploy/AppImage 在容器与 QEMU 下反复失败，已放弃；老系统与低配机器由静态 CLI（`--watch`）覆盖。下文 1.4/1.5/1.9 中的 2.17 与 AppImage 描述为最初目标，实际交付以本节为准。

---

## 0. 结论先行

**可以做到。** 仓库当前是纯 Windows/MFC 工程（`DiskInfo.sln`、`AtaSmart.cpp` 430KB、MFC 对话框、Win32 ioctl/WMI），Linux 侧没有任何现成代码，所以 Linux 版本实际上是**重新实现一套跨平台核心 + Linux 前端**，而不是给现有 MFC 程序加个编译开关。

策略是：**上游 Windows 代码原样保留，所有新代码放进独立目录**，保证以后还能从 `upstream/master` 合并更新。

---

## 1. 技术选型讨论

### 1.1 核心实现语言

| 方案 | 优点 | 缺点 | 结论 |
|---|---|---|---|
| **C++17 + CMake** | 贴近上游；`ioctl`/`sg_io_hdr`/NVMe ioctl 原生；静态链接与 musl 交叉编译成熟；可直接搬运 `AtaSmart.cpp` 里的属性名表、厂商判定、寿命算法（纯数据，不依赖 MFC） | 手写内存管理，代码量大 | **推荐** |
| Rust | 内存安全；`cross`/zig 交叉编译体验好 | 上游 400+KB vendor quirk 表要全部重写，难以持续同步 | 备选 |
| Go | 交叉编译最省事，天然静态二进制 | 底层 ioctl 需 `syscall`/cgo；GUI 生态弱 | 仅适合做 CLI 包装 |
| Python | 开发快 | 多架构打包、单文件可执行文件、系统依赖都麻烦 | 不采用 |
| 调用 `smartctl` | 最快出原型 | 外部依赖、输出解析脆弱、GPL 与上游 MIT 混用风险 | 不采用 |

**选定：C++17 核心库 `cdi_core`，CMake 3.25+ 构建。**

### 1.2 功能取证方式（Linux 后端）

| 设备类型 | Linux 接口 | 对应上游能力 |
|---|---|---|
| SATA/AHCI | `open(/dev/sdX)` + `ioctl(HDIO_GET_IDENTITY)` + `ioctl(SG_IO)` 走 SAT ATA PASS-THROUGH (0x85/0xA1) | `CMD_TYPE_PHYSICAL_DRIVE` / `CMD_TYPE_SAT` |
| NVMe | `ioctl(NVME_IOCTL_ADMIN_CMD)`，取 Identify Controller/Namespace、SMART/Health Log Page 0x02、Error Log | `CMD_TYPE_NVME_*` |
| USB 硬盘盒 | `SG_IO` SAT 透传 + VPD 0x80/0x83 | `CMD_TYPE_PROLIFIC/JMICRON/...` 的标准子集 |
| SAS/RAID | `SG_IO` + VPD；HBA 卡走标准路径 | 厂商私有 RAID 路径延后 |

**原则：先用标准协议覆盖主流场景，厂商私有命令（JMicron/ASM/Realtek/RST/VROC 等）按里程碑逐步补。**

### 1.3 CLI 版本

- 程序名：`crystaldiskinfo-cli`
- 参数：`--all`、`--disk /dev/sda`、`--json`、`--format table|csv|json`、`--health-only`、`--version`
- 默认输出表格，`--json` 输出稳定 schema（脚本友好），`schema_version` 字段便于演进
- CLI 与 GUI **共用同一个 `cdi_core`**，避免两套逻辑

### 1.4 Linux 桌面 GUI

| 方案 | 优点 | 缺点 | 结论 |
|---|---|---|---|
| **Qt 5.15 LTS（兼容档）+ Qt 6.x（现代档），共用一套 Widgets 代码** | 一套代码两个产物；Qt5 覆盖老系统（Debian 8+ / Ubuntu 16.04+），Qt6 给新系统 | 少量 `QT_VERSION` 条件编译；CI 多一套构建 | **推荐** |
| 仅 Qt 6 | 新特性多、维护期长 | glibc 基线较高（≥2.35），老系统直接起不来 | 不单独采用 |
| GTK 3 | 老系统覆盖好、内存占用低 | 表格/详情控件开发效率低于 Qt；AppImage 工具链弱 | 备选 |
| wxWidgets | 概念可复用 | Linux 端仍需重写 UI，生态弱 | 备选 |

**选定：一套 Qt Widgets 代码，只依赖 QtCore + QtGui + QtWidgets；禁用 QML/QtQuick、动画、阴影、硬件加速、ICU、WebEngine。**
- 兼容档：Qt 5.15，在 CentOS 7（glibc 2.17）容器里构建 → AppImage
- 现代档：Qt 6.x，在 Ubuntu 22.04（glibc 2.35）容器里构建 → deb + AppImage

### 1.5 "单文件可执行程序"的交付形态

| 产物 | 方案 | 说明 |
|---|---|---|
| 静态 CLI 单文件 | Alpine 容器原生 musl 构建（x86_64 / aarch64 / armv7 / i686） | 真正单个 ELF，`file` 显示 `statically linked`，零 glibc 依赖；musl.cc 交叉包在 CI 环境不可达，改用 QEMU + Alpine 原生工具链 |
| GUI 单文件 | **AppImage**（linuxdeploy + linuxdeploy-plugin-qt），兼容档基于 Qt 5.15 / glibc 2.17 | 一个文件双击即跑；老系统无 FUSE 时用 `--appimage-extract-and-run` 或随发的 `.tar.xz` 兜底包 |
| GUI 兜底包 | `.tar.xz`（Qt 动态库随包） | 给不能挂载 squashfs 的老机器，解压即用 |

> AppImage 内部是 squashfs + runtime，对外仍是"一个可执行文件"，符合交付要求。
> 如果后续要求"GUI 也必须是纯静态 ELF"，再评估 Qt 静态构建 + LGPL 目标文件提供方案，不作为首选。

### 1.6 deb 包与架构矩阵

- 生成方式：**CPack DEB 生成器 + 自定义 control 模板**（轻量、CI 友好）； Debian 原生 `debian/rules` 流程作为后续可选升级。
- 拆分：
  - `crystaldiskinfo-common` — Architecture: all，文档/许可/udev 规则
  - `crystaldiskinfo-cli` — 静态或动态 CLI，无 Qt 依赖
  - `crystaldiskinfo` — GUI，依赖 `libqt6core6` / `libqt6widgets6`
- 架构：

| 产物 | amd64 | arm64 | armhf | i386 | riscv64 |
|---|:---:|:---:|:---:|:---:|:---:|
| deb（CLI） | ✅ | ✅ | ✅ | ✅ | ✅ |
| deb（GUI） | ✅ | ✅ | ✅ | ✅ | ✅ |
| 静态 CLI ELF | ✅ | ✅ | ✅ | ✅ | 可选 |
| AppImage | ✅ | ✅ | 可选 | ❌ | ❌ |

- CI：GitHub Actions；amd64 原生 runner，arm64 用 `ubuntu-24.04-arm`，armhf/i386/riscv64 用 QEMU + docker buildx 容器化构建。
- 发布：tag `v*` 触发 Release，上传全部产物 + `SHA256SUMS`。

### 1.7 权限模型（关键设计点）

读取 SMART 需要 `CAP_SYS_RAWIO`（SG_IO）或 root（HDIO）。方案：

1. deb `postinst` 用 `setcap cap_sys_rawio+ep` 给 CLI/GUI 二进制赋权；
2. 安装 udev 规则，让 `disk` 组用户可访问目标设备节点；
3. 提供 `crystaldiskinfo-helper`（polkit）供 GUI 在无 capability 环境提权；
4. CLI 文档说明 `sudo crystaldiskinfo-cli` 兜底用法。

### 1.8 许可

上游 MIT 保持不变。Qt 按 LGPL v3 动态链接；AppImage 随包附带 Qt 源码获取说明与许可文本。核心库自研代码沿用 MIT。

### 1.9 兼容性基线（老机器优先）

兼容性按这条优先级设计产物：**CLI 兜底 → GUI 分档 → 架构基线锁死**。

**CLI 是兼容性底座**（老机器/低配机器至少保证这个能用）
- 零动态依赖：musl 静态，不碰 glibc / NSS / dlopen
- CPU 基线：x86_64 用 `-march=x86-64`（不开 SSE4/AVX），i686 用 `-march=i686 -msse2`，armv7 用 `-march=armv7-a`（不强制 NEON）
- 体积/占用：二进制约 2–4 MB，常驻内存 < 10 MB；`-Os` 优化
- 无 GUI 也能持续监控：CLI 提供 `--watch=SECONDS`（ANSI 刷屏，不引入 ncurses）
- 内核 2.6.32 这类超老内核：SATA SMART 正常；NVMe 需 3.x+，自动降级并提示

**GUI 分两档**（共用代码，不维护两套 UI）
- 兼容档：Qt 5.15 + glibc 2.17，只链接 `QtCore/QtGui/QtWidgets`；`-no-icu`，无 QML/QtQuick/动画/阴影/GPU 依赖，纯软件渲染；512 MB 内存可用
- 现代档：Qt 6.x + glibc 2.35 基线，deb + AppImage
- 256 MB 及以下 / 无 X11：直接用 CLI `--watch`，不启动 GUI

**打包兼容性**
- deb `Depends` 写宽泛版本（`libqt5widgets5 (>= 5.15)`），不用 tight version / 复杂 `Multi-Arch` 字段
- `postinst` 用 `command -v setcap && setcap ... || true`，缺 setcap 时文档给 sudo 兜底
- AppImage 同时发 `.tar.xz`，绕开老系统缺 FUSE 的问题

**架构补充**
- 老 ARM（Raspberry Pi 1 / ARMv6）：可选 `armel` 静态 CLI，GUI 不覆盖
- i386 与 armhf 保留；ppc64le / s390x 只在明确需求时加（服务器场景，桌面 GUI 意义不大）

---

## 2. 目录结构（新增部分）

```
/
├── CMakeLists.txt                  # 顶层：只构建 linux/ 目标，不碰 Windows 工程
├── PLAN.md                         # 本文
├── linux/
│   ├── cmake/
│   │   ├── Toolchain-musl.cmake
│   │   └── Packaging.cmake
│   ├── core/
│   │   ├── include/cdi/
│   │   │   ├── device.hpp          # 设备抽象
│   │   │   ├── enumerate.hpp       # /dev 枚举
│   │   │   ├── ata.hpp             # IDENTIFY + SMART
│   │   │   ├── sat.hpp             # SG_IO / ATA pass-through
│   │   │   ├── nvme.hpp            # Admin cmd + log page
│   │   │   ├── smart_data.hpp      # 数据模型
│   │   │   ├── interpret.hpp       # 厂商属性表 / SSD 寿命（移植自 AtaSmart.cpp）
│   │   │   └── health.hpp          # 健康判定 GOOD/CAUTION/BAD/UNKNOWN
│   │   └── src/*.cpp
│   ├── cli/
│   │   ├── main.cpp
│   │   └── formatters.{hpp,cpp}    # table / csv / json
│   ├── gui/
│   │   ├── main.cpp
│   │   ├── MainWindow.{hpp,cpp,ui}
│   │   ├── DetailView.{hpp,cpp}
│   │   └── HealthView.{hpp,cpp}
│   └── packaging/
│       ├── deb/{control.in,copyright,postinst,triggers,cdi.udev}
│       └── appimage/{appimage.yml,QtLicense.txt}
├── tests/
│   ├── unit/                       # 合成 SMART 字节流 → 解析/判定
│   └── fixtures/                   # mock 设备后端，不依赖真实硬件
└── .github/workflows/
    ├── ci.yml                      # 编译 + 单测
    └── release.yml                 # 多架构产物 + Release
```

**上游 `*.cpp`、`*.h`、`*.vcxproj`、`res*`、`Language/` 等全部不动。**

---

## 3. 实施路线（里程碑）

### M0 — 基础设施
- [ ] 顶层 `CMakeLists.txt`、presets、目录骨架
- [ ] `.gitignore` 增加 `build/`、`*.deb`、`*.AppImage`
- [ ] CI 骨架：单架构编译 + 单测跑通
- **验收**：`cmake --preset default && cmake --build build && ctest` 成功

### M1 — 核心库 + CLI（可用版本）
- [ ] 设备枚举；ATA IDENTIFY；SAT/SG_IO SMART 读取；NVMe 标准 log page
- [ ] 数据模型与 JSON/表格/CSV 输出
- [ ] 基础健康判定（阈值 + 关键属性）
- **验收**：`crystaldiskinfo-cli --all --json` 在测试机输出合法 JSON；单测覆盖解析与判定

### M2 — CLI 多架构交付
- [ ] musl 交叉工具链编译 4 架构静态 CLI
- [ ] CPack DEB：amd64/arm64/armhf/i386/riscv64
- [ ] udev 规则 + setcap 权限方案
- **验收**：CI 产出 5 个 `.deb` 与 4 个静态 ELF；`dpkg -I` 架构字段正确

### M3 — Qt GUI
- [ ] 主窗口：设备列表、健康状态、温度、通电时间
- [ ] 详情页：SMART 属性表、厂商信息、图表
- [ ] 设置页：刷新间隔、语言、主题
- **验收**：GUI 可枚举并显示与 CLI 一致的数据

### M4 — GUI 多架构交付
- [ ] AppImage：兼容档（Qt 5.15 / glibc 2.17，x86_64 / arm64）+ 现代档（Qt 6.x / glibc 2.35）
- [ ] `.tar.xz` 兜底包（无 FUSE 老系统）
- [ ] GUI deb 包接入 CPack，依赖与许可文本齐备
- [ ] polkit helper（可选）
- **验收**：兼容档 AppImage 在 CentOS 7 / Debian 8 运行；现代档在 Ubuntu 22.04 运行；deb 安装后菜单可见

### M5 — 兼容性与发布
- [ ] 从 `AtaSmart.cpp` 移植高频厂商属性表（Samsung / Intel / WD / Seagate / Micron / KIOXIA 等）
- [ ] USB/RAID 私有命令按设备可用性逐步补齐
- [ ] Release 工作流、CHANGELOG、使用文档
- **验收**：`v*` tag 自动生成 GitHub Release，产物校验和齐全

---

## 4. 风险与对策

| 风险 | 对策 |
|---|---|
| 上游 430KB 私有命令逻辑工作量巨大 | 分阶段：标准协议优先；属性表按数据移植；厂商私有命令按需补齐 |
| MFC/CString/TCHAR 无法直接复用 | 只搬算法与数据表，重写为 STL/C++17 类型 |
| Qt LGPL 与静态单文件冲突 | GUI 用 AppImage + 动态 Qt，CLI 用 musl 静态 |
| 老系统 glibc 太低跑不动 Qt 6 | GUI 兼容档降到 Qt 5.15 + glibc 2.17；再老就用 CLI |
| 老系统没有 FUSE，AppImage 挂载失败 | 同发 `.tar.xz` 兜底包，支持 `--appimage-extract-and-run` |
| 低配机器 GUI 卡顿 | CLI `--watch` 轻量监控；GUI 禁用动画/QML/硬件加速 |
| 不同发行版 glibc 版本差异 | CLI 全静态；GUI 用 AppImage 锁定依赖 |
| SMART 权限导致运行失败 | setcap + udev + sudo 兜底三层方案 |
| 多架构 CI 构建时间过长 | 矩阵并行 + 产物缓存；QEMU 仅用于长尾架构 |
| 上游后续合并冲突 | 新代码全部隔离在 `linux/`、顶层 CMake 与 workflows，不改原文件 |

---

## 5. 待你拍板的选择（默认已按推荐值写入计划）

1. GUI 框架：**Qt5 兼容档 + Qt6 现代档，共用一套 Widgets 代码**（备选 GTK 3）
2. 单文件 GUI：**AppImage + .tar.xz 兜底**（备选 Qt 静态链接）
3. deb 架构范围：**amd64 / arm64 / armhf / i386 / riscv64**（可增减）
4. 包拆分：**common + cli + gui 三个包**（备选单包）
5. 语言：**C++17 核心**（备选 Rust / Go）

确认后即可从 M0 开始落地；要调整哪一项直接指出，我改这份 plan 再开工。

---

## 6. 核心 API 契约（所有模块必须严格遵守）

为避免 CLI / GUI / 测试 / 打包各自为政，核心库对外接口在此固定。任何改动必须先通知 lead 并同步本文。

```cpp
// linux/core/include/cdi/*.hpp
namespace cdi {

enum class Bus { Sata, Nvme, Usb, Sas, Unknown };

struct DeviceInfo {
    std::string path;
    std::string model;
    std::string serial;
    std::string firmware;
    Bus bus = Bus::Unknown;
};

enum class Health { Good, Caution, Bad, Unknown };

struct SmartAttribute {
    std::uint8_t id = 0;
    std::string name;
    int normalized = -1;
    std::uint64_t raw = 0;
    Health status = Health::Unknown;
};

// v0.1.7 起新增：Windows 版已有、但旧 core 未暴露的字段。
// 所有字段都有默认值；未知时用空串或 0，GUI 显示 N/A。
struct SmartData {
    DeviceInfo device;
    Health health = Health::Unknown;
    int temperature_c = -273;          // 摄氏度；-273 表示无数据
    int health_percent = -1;           // 剩余寿命百分比（NVMe 100-percent_used）
    std::uint64_t power_on_hours = 0;
    std::uint64_t power_on_count = 0;  // NVMe Power Cycles
    std::uint64_t host_reads_bytes = 0;
    std::uint64_t host_writes_bytes = 0;
    std::uint64_t capacity_bytes = 0;  // 从 sysfs size * 512 读取
    int rotation_rate = -1;            // 0=SSD；-1=未知；>0=RPM
    std::string interface_name;        // "NVMe Express" / "Serial ATA"
    std::string transfer_mode;         // 如 "PCIe 3.0 x4"；未知为空
    std::string standard;              // 如 "NVMe Express 1.4"；未知为空
    std::string features;              // 如 "S.M.A.R.T., TRIM"
    std::string drive_letter;          // Linux 上对应挂载点，如 "/"
    std::string transport;             // "ATA/SAT" | "NVMe" | "SAT(USB)" ...
    std::vector<SmartAttribute> attributes;
};

std::vector<DeviceInfo> enumerateDevices();
std::optional<SmartData> readAtaSmart(const DeviceInfo& dev);
std::optional<SmartData> readNvmeSmart(const DeviceInfo& dev);
std::vector<SmartData> collectAll();
const char* healthToString(Health h);
const char* busToString(Bus b);

// 纯函数（便于无硬件单测，追加于实现阶段）
std::vector<SmartAttribute> parseAtaSmartValues(const std::uint8_t* sector512);
SmartData parseNvmeSmartLog(const std::uint8_t* log512);
Health assessHealth(const SmartData& data);

} // namespace cdi
```

- 统一包含头：`#include <cdi/cdi.hpp>`（umbrella，包含上述全部头文件）。

- CMake target：`cdi_core`（STATIC 或 OBJECT），`PUBLIC` 头文件目录 `linux/core/include`。
- CLI target：`cdi_cli`，可执行文件 `crystaldiskinfo-cli`；GUI target：`cdi_gui`，可执行文件 `crystaldiskinfo`。
- CLI 参数：`--all`、`--disk PATH`、`--json`、`--format=table|csv|json`、`--health-only`、`--watch=SECONDS`、`--version`、`--help`。
- JSON 输出固定为：`{"schema_version":1,"disks":[{"path","model","serial","firmware","bus","transport","health","temperature_c","power_on_hours","power_on_count","host_reads_bytes","host_writes_bytes","capacity_bytes","rotation_rate","interface_name","transfer_mode","standard","features","drive_letter","attributes":[{"id","name","normalized","raw","status"}]}]}`。

### 6.1 NVMe SMART 属性映射（对齐官方 Windows 版）

NVMe 不使用 ATA 的 170/172/202 编号语义，v0.1.7 起 `parseNvmeSmartLog()` 改用官方 Windows 版同一套编号：

| ID | 名称 | 来源 |
|---|---|---|
| 0x01 | Critical Warning | log[0] |
| 0x02 | Composite Temperature | log[1..2] Kelvin |
| 0x03 | Available Spare | log[3] |
| 0x04 | Available Spare Threshold | log[4] |
| 0x05 | Percentage Used | log[5] |
| 0x06 | Data Units Read | log[32..39]，16 字节步长低 64 位 |
| 0x07 | Data Units Written | log[48..55]，16 字节步长低 64 位 |
| 0x08 | Host Read Commands | log[64..71]，16 字节步长低 64 位 |
| 0x09 | Host Write Commands | log[80..87]，16 字节步长低 64 位 |
| 0x0A | Controller Busy Time | log[96..103]（分钟），16 字节步长低 64 位 |
| 0x0B | Power Cycles | log[112..119]，16 字节步长低 64 位 |
| 0x0C | Power-On Hours | log[128..135]，16 字节步长低 64 位 |
| 0x0D | Unsafe Shutdowns | log[144..151]，16 字节步长低 64 位 |
| 0x0E | Media and Data Integrity Errors | log[160..167]，16 字节步长低 64 位 |
| 0x0F | Error Information Log Entries | log[176..183]，16 字节步长低 64 位 |

> 实测：NVMe 1.2+ 的这些计数器是 128-bit 字段（两个 64-bit 字），步长 16 字节；nvme-cli 2.16 在本机输出 `power_cycles=3554`、`power_on_hours=11003`、`media_errors=0`，与上述偏移一致。旧版 8 字节步长会把 Host Write Commands 误读成 Power-On Hours。

`SmartData` 顶层字段：`host_reads_bytes = data_units_read × 512000`、`host_writes_bytes = data_units_written × 512000`、`power_on_count = power_cycles`、`health_percent = 100 - percentage_used`、`rotation_rate = 0`（SSD）。
