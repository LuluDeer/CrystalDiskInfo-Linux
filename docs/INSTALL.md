# 安装与使用

CrystalDiskInfo-Linux 通过 SMART 读取磁盘健康、温度和通电时间。Release 页面提供四类产物：

| 产物 | 文件名示例 | 说明 |
|---|---|---|
| deb 包 | `crystaldiskinfo_<版本>_<架构>.deb` | GUI；另有 `crystaldiskinfo-cli` 与 `crystaldiskinfo-common` |
| 静态 CLI | `crystaldiskinfo-cli-<架构>` | musl 静态 ELF，零 glibc 依赖 |
| GUI 便携包 | `crystaldiskinfo-<架构>-<qt5-compat\|qt6-modern>.tar.xz` | 解压即用，含 Qt 动态库、rpath 与许可 |

## 权限

读取 SMART 通常需要 `CAP_SYS_RAWIO`（SG_IO）或 root：

- deb 安装时 `postinst` 会尝试执行 `setcap cap_sys_admin,cap_sys_rawio,cap_dac_read_search+ep`（v0.1.5 起）：`cap_sys_admin` 是 NVMe admin ioctl 的内核要求，`cap_sys_rawio` 用于 ATA/SG_IO，`cap_dac_read_search` 让不在 `disk` 组的用户也能打开块设备；缺少 `setcap` 时不会中断安装。
- udev 规则把整块盘设备节点的属组设为 `disk`、权限设为 `0660`；手动加入该组并重新登录也是可选方案：

  ```bash
  sudo usermod -aG disk "$USER"
  ```

- 没有 capability、也不想加入 `disk` 组时，用 `sudo` 运行 CLI/GUI。
- 手动给静态 ELF 赋权：

  ```bash
  sudo setcap cap_sys_admin,cap_sys_rawio,cap_dac_read_search+ep ./crystaldiskinfo-cli-x86_64
  ```

## CLI

```bash
# 全部磁盘，表格输出
crystaldiskinfo-cli --all

# JSON 输出
crystaldiskinfo-cli --all --json
crystaldiskinfo-cli --all --format=json

# 只看某块盘的健康状态
crystaldiskinfo-cli --disk /dev/sda --health-only

# 每 5 秒刷屏监控，不需要 ncurses
crystaldiskinfo-cli --watch=5

# 版本与帮助
crystaldiskinfo-cli --version
crystaldiskinfo-cli --help
```

权限不足时直接加 `sudo`：

```bash
sudo crystaldiskinfo-cli --all
```

## GUI

deb 安装后直接运行：

```bash
crystaldiskinfo
```

256 MB 及以下内存、没有 X11/Wayland 会话的机器建议使用 CLI `--watch`。

## deb 安装

从 Release 下载与机器架构一致的 deb 文件。**每个二进制包都可以单独安装**；`crystaldiskinfo-common` 是可选包，提供文档、许可和 udev 规则（apt 默认会推荐安装）。GUI 自动依赖 Qt5 或 Qt6 Widgets。

```bash
# 用通配符即可匹配当前 Release 的版本号
# 只装 CLI（单个文件即可）
sudo apt install ./crystaldiskinfo-cli_*.deb

# 只装 GUI（单个文件即可）
sudo apt install ./crystaldiskinfo_*_amd64.deb

# 可选：连同 common 一起装（文档 + udev 规则）
sudo apt install ./crystaldiskinfo-common_*.deb \
                 ./crystaldiskinfo-cli_*.deb \
                 ./crystaldiskinfo_*_amd64.deb

# 依赖缺失时补齐
sudo apt-get -f install -y
```

卸载：

```bash
sudo apt-get remove crystaldiskinfo crystaldiskinfo-cli crystaldiskinfo-common
```

## GUI 便携包

下载 `crystaldiskinfo-x86_64-qt5-compat.tar.xz` 或 `crystaldiskinfo-x86_64-qt6-modern.tar.xz`，并解压到当前目录：

```bash
tar -xJf crystaldiskinfo-x86_64-qt5-compat.tar.xz
cd usr/bin && ./crystaldiskinfo
```

包内已包含 Qt 动态库、rpath、桌面文件和许可，不依赖 AppImage/FUSE，也不需要设置 `LD_LIBRARY_PATH`。

`qt5-compat` 更保守，`qt6-modern` 面向当前发行版；两者功能一致。

## 静态 CLI ELF

按架构下载对应文件，例如：

```bash
chmod +x crystaldiskinfo-cli-x86_64
file crystaldiskinfo-cli-x86_64   # 应显示 statically linked
./crystaldiskinfo-cli-x86_64 --all
```

若没有设备访问权限：

```bash
sudo ./crystaldiskinfo-cli-x86_64 --all
```

架构对应关系：`x86_64`、`aarch64`、`armv7l`（ARMv7 hard-float）、`i686`。
