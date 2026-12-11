<div align="center">
  <img src="../resources/icons/io.github.vnschneider.dscale.svg" alt="DScale 图标" width="112" height="112" />
  <h1>DScale</h1>
  <p><strong>你的屏幕，你的缩放。</strong></p>
  <p>面向 <strong>Deepin 25（深度操作系统）X11 会话</strong> 的原生轻量级多显示器独立缩放管理工具，基于 C++20、Qt 6 与 DTK 6 构建。</p>

  <p>
    <a href="../README.md">English</a> ·
    <strong>简体中文</strong> ·
    <a href="README.pt-BR.md">Português (Brasil)</a>
  </p>

  <p>
    <a href="../LICENSE"><img src="https://img.shields.io/badge/License-GPL--3.0--or--later-blue.svg" alt="License: GPL-3.0-or-later" /></a>
    <img src="https://img.shields.io/badge/Desktop-Deepin%2025%20(DDE)-2056dc.svg" alt="Deepin 25" />
    <img src="https://img.shields.io/badge/Display-X11%20%2F%20XRandR%201.6-00897b.svg" alt="X11 XRandR" />
    <img src="https://img.shields.io/badge/Toolkit-Qt%206%20%2B%20DTK%206-41cd52.svg" alt="Qt 6 + DTK 6" />
  </p>
</div>

---

## 项目简介

**DScale** 为 **X11** 会话下的不同分辨率/DPI 多显示器组合提供逐屏独立缩放（`80%` – `200%`，步进 `1%`），在保持每块屏幕**原生物理分辨率与刷新率（Hz）**的同时，提供原汁原味的 **DTK 6（Deepin Tool Kit）** 桌面体验与跨进程独立回滚守护机制。

> [!IMPORTANT]
> **技术透明说明与独立开源声明**
> - **独立社区项目：** DScale 是独立的社区开源项目，**并非**深度操作系统（Deepin）或统信软件（UnionTech）的官方项目。
> - **X11 逐输出缩放原理：** 与 Wayland 合成器不同，X11 服务器不支持各显示器原生独立的矢量渲染 DPI。DScale 通过设置每个 CRTC 的 **XRandR 16.16 定点帧缓冲变换矩阵（Framebuffer Transform）** 实现独立缩放，同时保留显示器的物理分辨率与刷新率：
>   - 缩放 **`< 100%`** 会通过超采样扩大逻辑桌面面积（会略微增加显卡显存与填充率开销）。
>   - 缩放 **`> 100%`** 会缩小逻辑面积并通过双线性插值放大界面元素（与原生整数 DPI 相比可能存在轻微柔化）。
> - **Wayland / XWayland 安全保护：** 自动检测当前图形会话类型；在 Wayland 或 XWayland 下会主动拒绝写入 XRandR 配置，防止画面异常。

---

## 核心特性

- **原生 Deepin 视觉融合（`DTK 6` + `Qt 6`）：** 自动跟随系统浅色/深色主题、字体层级与系统强调色，无 Electron、无 WebView，轻量顺滑。
- **直接调用 `libX11` / `libXrandr` 读取真实状态：** 实时读取 CRTC 变换矩阵、物理模式、精确刷新率、物理尺寸/PPI、Panning 以及 DDE 全局缩放倍率，无需依赖本地缓存文件。
- **零轮询事件驱动（空闲 CPU `0.00%`）：** 基于 `XRRSelectInput` + `QSocketNotifier` 监听热插拔与外部 `xrandr` 变更，并监听 `PrepareForSleep` D-Bus 信号处理休眠唤醒，托盘驻留内存仅约 `57 MiB`。
- **基于 EDID 的持久化显示器识别：** 二进制解析 EDID（支持外接显示器 `0xFC` 名称、笔记本 eDP 面板 `0xFE` 描述符回退、`0xFF` 序列号与 SHA-256 指纹），可区分连接在不同接口上的同型号双屏，避免误套用不确定配置。
- **保持二维拓扑的几何布局规划器：** 完整保留水平、垂直、L 型、三屏及以上布局以及自定义对齐偏移；不会自动唤醒用户手动关闭的屏幕；检测到镜像/共享 CRTC 时会明确提示并阻止不兼容的独立缩放。
- **独立守护回滚进程（`dscale-watchdog`）：** 每次修改前都会保存完整快照并启动无 GUI 依赖的 `dscale-watchdog` 进程（15 秒单调时钟倒计时 + 三阶段帧缓冲包络事务）。超时、取消、部分失败、确认期间发生热插拔、甚至主界面崩溃或被 `SIGKILL` 终止，均会自动恢复到安全画面。
- **系统托盘、情景配置文件与完整 CLI：** 自适应深浅色单色托盘图标（StatusNotifierItem）、内置与自定义多屏配置方案（支持严格 JSON Schema 校验的导入/导出）、保守安全的 XDG 自启动管理、单实例 IPC 与命令行工具。

---

## 在 Deepin 25 上安装（兼容磐石系统 Solid）

DScale 针对 **Deepin 25 (`crimson`, `amd64`)** 构建，完全兼容 **Deepin Solid（磐石只读保护系统）** —— 直接通过系统自带的 `/usr/bin/apt` 适配器即可安装，**无需关闭磐石保护或重新挂载 `/usr`**。

### 方式一：安装 `.deb` 软件包

从 [Releases](https://github.com/vnschneider/dscale/releases) 下载 `dscale_0.1.0-1_amd64.deb` 并执行：

```bash
sudo apt install ./dscale_0.1.0-1_amd64.deb
```

卸载说明：
```bash
sudo apt remove dscale   # 卸载程序并清理 DScale 创建的自启动项，保留 ~/.config/dscale 用户配置
sudo apt purge dscale    # 通过 Debconf 明确询问是否保留或删除用户保存的显示器配置文件
```

### 方式二：从源码编译

安装 Deepin 25 官方仓库中的编译依赖：

```bash
sudo apt update && sudo apt install -y \
  build-essential cmake ninja-build debhelper pkgconf \
  qt6-base-dev qt6-svg-dev qt6-tools-dev qt6-tools-dev-tools qt6-l10n-tools \
  libdtk6core-dev libdtk6gui-dev libdtk6widget-dev libdtk6log-dev \
  libx11-dev libxrandr-dev
```

编译并运行自动化测试（`CTest`）：

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build
ctest --test-dir build --output-on-failure
```

以普通用户身份直接运行（请勿使用 `sudo` 运行程序）：

```bash
./build/dscale
```

构建 `.deb` 安装包：

```bash
dpkg-buildpackage -us -uc -b
```

---

## 命令行（CLI）与无界面紧急恢复

```bash
dscale --help                         # 查看帮助
dscale --version                      # 查看版本号
dscale --list                         # 列出已连接显示器与可用配置文件
dscale --status                       # 查看 X11/XRandR 实时状态与 DDE 全局缩放
dscale --status --json                # 输出 JSON 格式状态
dscale --diagnose                     # 输出脱敏诊断信息（默认隐藏序列号与原始 EDID）
dscale --set eDP-1 115                # 设置缩放（带 15 秒交互确认与自动回滚）
dscale --set HDMI-1 90 --set eDP-1 115
dscale --profile "Estação de trabalho"
dscale --reset                        # 紧急恢复：将所有活动屏幕重置为 100%
dscale --tray                         # 启动并最小化到系统托盘
```

如果需要在 TTY 终端或 SSH 会话中无界面一键恢复 `100%` 缩放：

```bash
DISPLAY=:0 dscale --reset
```

---

## 分支环境（`main` 与 `dev`）与参与贡献

- **`main`（生产稳定分支）：** 经过验证的稳定发布版本与 `.deb` 打包标签（如 `v0.1.0`）。
- **`dev`（开发集成分支）：** 新功能、界面翻译与问题修复的目标分支。

欢迎提交 Issue 与 Pull Request！参与开发前请阅读 **[CONTRIBUTING.md](../CONTRIBUTING.md)**。

## 开源许可

本项目采用 **GNU 通用公共许可证 v3.0 或更高版本（`GPL-3.0-or-later`）** 开源发布，详见 [LICENSE](../LICENSE)。
