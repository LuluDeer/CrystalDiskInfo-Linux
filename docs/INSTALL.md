# 安装与使用

CrystalDiskInfo-Linux 通过 SMART 读取磁盘健康、温度和通电时间。Release 页面提供四类产物：

| 产物 | 文件名示例 | 说明 |
|---|---|---|
| deb 包 | `crystaldiskinfo_0.1.1_amd64.deb` | GUI；另有 `crystaldiskinfo-cli` 与 `crystaldiskinfo-common` |
| 静态 CLI | `crystaldiskinfo-cli-x86_64` | musl 静态 ELF，零 glibc 依赖 |
| AppImage | `crystaldiskinfo-x86_64-qt5.AppImage` | GUI，单文件，Qt5 兼容档或 Qt6 现代档 |
| tar.xz 兜底包 | `crystaldiskinfo-x86_64-qt5.tar.xz` | 无 FUSE 环境下解压即用，含 Qt 动态库与许可 |

## 权限

读取 SMART 通常需要 `CAP_SYS_RAWIO`（SG_IO）或 root：

- deb 安装时 `postinst` 会尝试执行 `setcap cap_sys_rawio+ep`；缺少 `setcap` 时不会中断安装。
- udev 规则把整块盘设备节点的属组设为 `disk`、权限设为 `0660`；普通用户使用前需加入该组并重新登录：

  ```bash
  sudo usermod -aG disk "$USER"
  ```

- 没有 capability、也不想加入 `disk` 组时，用 `sudo` 运行 CLI/GUI。
- 手动给静态 ELF 赋权：

  ```bash
  sudo setcap cap_sys_rawio+ep ./crystaldiskinfo-cli-x86_64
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
# 只装 CLI（单个文件即可）
sudo apt install ./crystaldiskinfo-cli_0.1.1_amd64.deb

# 只装 GUI（单个文件即可）
sudo apt install ./crystaldiskinfo_0.1.1_amd64.deb

# 可选：连同 common 一起装（文档 + udev 规则）
sudo apt install ./crystaldiskinfo-common_0.1.1_all.deb \
                 ./crystaldiskinfo-cli_0.1.1_amd64.deb \
                 ./crystaldiskinfo_0.1.1_amd64.deb

# 依赖缺失时补齐
sudo apt-get -f install -y
```

卸载：

```bash
sudo apt-get remove crystaldiskinfo crystaldiskinfo-cli crystaldiskinfo-common
```

## AppImage

```bash
chmod +x crystaldiskinfo-x86_64-qt5.AppImage
./crystaldiskinfo-x86_64-qt5.AppImage
```

系统没有 FUSE 或无法挂载 squashfs 时：

```bash
./crystaldiskinfo-x86_64-qt5.AppImage --appimage-extract-and-run
```

或者使用随发的 `.tar.xz` 兜底包：

```bash
tar -xJf crystaldiskinfo-x86_64-qt5.tar.xz
cd crystaldiskinfo-x86_64-qt5
export LD_LIBRARY_PATH="$PWD/usr/lib:$LD_LIBRARY_PATH"
./usr/bin/crystaldiskinfo
```

`qt5` 兼容档面向老机器，`qt6` 现代档面向当前发行版；两者功能一致。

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
