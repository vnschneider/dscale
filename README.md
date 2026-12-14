<div align="center">
  <img src="resources/icons/io.github.vnschneider.dscale.svg" alt="DScale Logo" width="112" height="112" />
  <h1>DScale</h1>
  <p><strong>Your screens. Your scale.</strong></p>
  <p>Native, lightweight per-monitor XRandR scale manager for <strong>X11</strong> on <strong>Deepin 25</strong>, built with C++20, Qt 6, and DTK 6.</p>

  <p>
    <strong>English</strong> ·
    <a href="docs/README.zh-CN.md">简体中文</a> ·
    <a href="docs/README.pt-BR.md">Português (Brasil)</a>
  </p>

  <p>
    <a href="LICENSE"><img src="https://img.shields.io/badge/License-GPL--3.0--or--later-blue.svg" alt="License: GPL-3.0-or-later" /></a>
    <img src="https://img.shields.io/badge/Desktop-Deepin%2025%20(DDE)-2056dc.svg" alt="Deepin 25" />
    <img src="https://img.shields.io/badge/Display-X11%20%2F%20XRandR%201.6-00897b.svg" alt="X11 XRandR" />
    <img src="https://img.shields.io/badge/Toolkit-Qt%206%20%2B%20DTK%206-41cd52.svg" alt="Qt 6 + DTK 6" />
  </p>
</div>

---

## Overview

**DScale** gives mixed-DPI multi-monitor setups on **X11** independent per-display scaling (`80%` – `200%`, `1%` steps) while preserving each monitor's native physical resolution and refresh rate, wrapped in a native **Deepin Tool Kit (DTK 6)** desktop interface with an independent out-of-process rollback watchdog.

> [!IMPORTANT]
> **Technical Transparency & Independent Project Notice**
> - **Independent Project:** DScale is an independent community open-source project and is **not** affiliated with or officially endorsed by the Deepin project or UnionTech.
> - **How X11 Per-Output Scaling Works:** Unlike Wayland compositors, the X11 server does not render native independent vector DPI per monitor. DScale configures per-CRTC **XRandR 16.16 fixed-point framebuffer transformation matrices** while keeping your monitor's native physical mode and Hz intact:
>   - Scales **`< 100%`** enlarge the logical desktop area via supersampling (higher GPU memory/fill-rate usage).
>   - Scales **`> 100%`** enlarge UI elements by reducing the logical area with bilinear resampling (slight softness compared to native integer DPI).
> - **Wayland / XWayland Safety:** DScale automatically detects Wayland and XWayland sessions and blocks XRandR write operations to prevent broken geometry.

---

## Key Features

- **Native Deepin Look & Feel (`DTK 6` + `Qt 6`):** Follows Deepin light/dark themes, typography, window chrome, and system accent colors automatically. No Electron, no webviews, no heavy CSS hacks.
- **Direct `libX11` / `libXrandr` Discovery:** Reads live CRTC matrices, physical modes, exact refresh rates, physical dimensions/PPI, panning, and Deepin global scale directly from the X server—never relying on stale config files.
- **Zero-Polling Event Synchronization (`0.00%` Idle CPU):** Subscribes to `XRRSelectInput` via Qt's `QSocketNotifier` plus `systemd-logind` `PrepareForSleep` D-Bus signals to reconcile hotplug, external `xrandr` changes, and suspend/resume purely on OS events (`~57 MiB` VmRSS minimized in tray).
- **Persistent EDID Monitor Identity:** Decodes binary EDID (`0xFC` monitor name, `0xFE` panel descriptor fallback for laptop eDP screens, `0xFF` serial, and SHA-256 fingerprint), distinguishes identical dual monitors across ports, and refuses ambiguous auto-application.
- **Topology-Preserving 2D Layout Planner:** Preserves arbitrary 2D layouts (horizontal, vertical, L-shaped, 3+ displays, rotations, and custom alignment offsets), keeps user-disabled outputs untouched, and blocks incompatible independent scaling on shared-CRTC mirrored displays.
- **Out-of-Process Transactional Safety (`dscale-watchdog`):** Every scale change runs as a 3-stage XRandR envelope transaction guarded by a standalone non-GUI `dscale-watchdog` process using a 15-second monotonic timer. Timeout, user cancellation, partial CRTC errors, hotplug mid-confirmation, or even a `SIGKILL`/crash of the GUI triggers automatic rollback.
- **System Tray, Profiles & Full CLI:** Theme-adaptive monochrome StatusNotifierItem tray menu, opt-in suggested & custom profiles with strict JSON import/export schema validation, conservative XDG Autostart, single-instance IPC, and headless CLI commands.

---

## Architecture

```mermaid
flowchart LR
    UI["DTK6 MainWindow & Dialogs"] --> Core
    Tray["TrayManager (SNI)"] --> Core
    CLI["CLI & SingleInstanceIpc"] --> Core

    subgraph Core["dscale_core"]
        MM["MonitorManager & EdidParser"]
        LM["LayoutManager (2D Planner)"]
        EW["EventWatcher (QSocketNotifier)"]
        RM["RollbackManager"]
        PM["ProfileManager & ConfigManager"]
    end

    Core --> XR["XRandRBackend (libX11 / libXrandr)"]
    RM <-->|"Unix Socket + Snapshot"| WD["dscale-watchdog (Standalone Process)"]
    WD -->|"Emergency Rollback"| XR
```

---

## Installation on Deepin 25 (Solid Compatible)

DScale is designed for **Deepin 25 (`crimson`, `amd64`)** and works cleanly with **Deepin Solid** (`Immutable mode: true`) via Deepin's native `/usr/bin/apt` immutable adapter—**never disable Solid or remount `/usr`**.

### Option 1: Install from `.deb` Release Package

Na primeira instalação, frontends interativos do Debconf mostram o projeto, os créditos e os primeiros passos. Após instalar, abra **DScale** no menu. A instalação mantém as configurações de tela e os perfis existentes.

**Atualizações:** em **Preferências**, consulte a versão instalada, use **Procurar atualizações agora** ou desative a verificação automática. Por padrão, o aplicativo consulta a última release estável no GitHub ao iniciar e a cada 12 horas enquanto está aberto, inclusive na bandeja. Quando a consulta automática encontra uma versão mais recente, exibe um aviso na janela e solicita uma notificação do sistema uma vez por versão. **Ver changelog** abre as notas oficiais. **Atualizar agora** verifica o SHA-256 do `.deb` publicado e abre o instalador do Deepin para confirmação; sem instalador ou checksum disponível, encaminha ao GitHub. Para trocar um build de teste em `~/.local`, use o mesmo método de instalação local.

O workflow **Release DScale** compila e testa no Deepin 25 a cada push na `main`. Por padrão, incrementa a correção da última tag estável. Para lançar uma versão maior ou menor, eleve `VERSION` no `CMakeLists.txt` antes do merge. O workflow sincroniza essa versão com o pacote, publica a tag `vMAIOR.MENOR.CORREÇÃO` e anexa `dscale_MAIOR.MENOR.CORREÇÃO-1_amd64.deb`, que o atualizador consulta. A release também recebe as notas geradas pelo GitHub. O build distribuído usa as opções padrão do pacote; as extensões opcionais do dock e da Central continuam separadas.

Quando iniciado por **Atualizar agora** em uma instalação `.deb`, o DScale reinicia depois que o `dpkg` confirma a instalação. Se houver uma prévia, diálogo ou confirmação de tela em andamento, ele oferece **Reiniciar agora** para depois que você encerrar a tarefa.

Download `dscale_0.1.0-1_amd64.deb` from the [Releases](https://github.com/vnschneider/dscale/releases) page and install:

```bash
sudo apt install ./dscale_0.1.0-1_amd64.deb
```

To uninstall later:
```bash
sudo apt remove dscale   # Removes app & DScale autostart; preserves ~/.config/dscale profiles
sudo apt purge dscale    # Prompts explicitly (via Debconf) whether to keep or delete user profiles
```

### Option 2: Build from Source

Install official Deepin 25 build dependencies:

```bash
sudo apt update && sudo apt install -y \
  build-essential cmake ninja-build debhelper pkgconf \
  qt6-base-dev qt6-svg-dev qt6-tools-dev qt6-tools-dev-tools qt6-l10n-tools \
  libdtk6core-dev libdtk6gui-dev libdtk6widget-dev libdtk6log-dev \
  libx11-dev libxrandr-dev libxcb1-dev
```

Compile and run the automated test suite (`CTest`):

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build
ctest --test-dir build --output-on-failure
```

Run locally as a normal user (never run with `sudo`):

```bash
./build/dscale
```

Build a redistributable `.deb` package:

```bash
dpkg-buildpackage -us -uc -b
```

---

## Command-Line Interface (CLI)

```bash
dscale --help                         # Show full usage help
dscale --version                      # Print version
dscale --list                         # List connected monitors and available profiles
dscale --status                       # Show real live X11/XRandR state & Deepin global scale
dscale --status --json                # Output structured JSON state
dscale --diagnose                     # Sanitized technical diagnostics (redacts serials & raw EDID)
dscale --set eDP-1 115                # Apply scale with interactive 15s rollback confirmation
dscale --set HDMI-1 90 --set eDP-1 115
dscale --profile "Estação de trabalho"
dscale --reset                        # Emergency recovery: restore all active displays to 100%
dscale --tray                         # Launch minimized to the system tray
```

### Emergency Recovery Without GUI

If you ever need to restore all active screens to `100%` from a TTY or SSH session:

```bash
DISPLAY=:0 dscale --reset
```

Or directly via `xrandr` (replace output names with those listed by `DISPLAY=:0 xrandr --query`):

```bash
DISPLAY=:0 xrandr --output eDP-1 --scale 1x1
```

---

## Repository Environments (`main` & `dev`) & Contributing

- **`main` (Production):** Stable, verified releases and Debian packaging tags (`v0.1.0`, etc.).
- **`dev` (Development):** Active integration branch for new features, translations, and bug fixes.

Contributions are welcome! Please read **[CONTRIBUTING.md](CONTRIBUTING.md)** before opening an issue or pull request against `dev`.

---

## Documentation

- [Contribution Manual (`CONTRIBUTING.md`)](CONTRIBUTING.md)
- [Changelog (`CHANGELOG.md`)](CHANGELOG.md)
- [Technical Architecture & Specification (`docs/`)](docs/02-ARQUITETURA.md)
- [Engineering Decisions & Test Verification Report (`docs/11-DECISOES-E-RELATORIO-DE-TESTES.md`)](docs/11-DECISOES-E-RELATORIO-DE-TESTES.md)

## License

DScale is free and open-source software licensed under the **GNU General Public License v3.0 or later (`GPL-3.0-or-later`)**. See [LICENSE](LICENSE) for the full text.
### Applet opcional do dock (Deepin 25)

O botão **DScale** abre a janela mesmo com a bandeja recolhida. Se o aplicativo já estiver aberto, o clique traz a mesma instância à frente. Escala, resolução e confirmação continuam na janela.

O build padrão não requer o SDK do dock. Para compilar o applet com o SDK `libdde-shell-dev` correspondente ao `dde-shell` instalado:

```sh
cmake -S . -B build-dock -DDSCALE_BUILD_DOCK=ON -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build-dock
ctest --test-dir build-dock --output-on-failure
DESTDIR="$PWD/stage-dock" cmake --install build-dock
```

O último comando prepara uma árvore de instalação local. O módulo fica em `lib/<multiarch>/dde-shell` (conforme `CMAKE_INSTALL_LIBDIR`) e o pacote QML em `share/dde-shell/io.github.vnschneider.dscale.dock`, ambos sob o prefixo. O executável `dscale` deve estar no `PATH` da sessão.

### Página opcional da Central de Controle (Deepin 25)

**Sistema → DScale** mostra a saída de `dscale --status` ao abrir a página ou clicar em **Atualizar**. **Abrir DScale** leva à janela do aplicativo para editar e confirmar mudanças. A página requer `dscale` no `PATH` e funciona independentemente do applet do dock.

Com `dde-control-center-dev` correspondente à Central instalada (validado com 6.1.113):

```sh
cmake -S . -B build-dcc -DDSCALE_BUILD_CONTROL_CENTER=ON -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build-dcc
ctest --test-dir build-dcc --output-on-failure
DESTDIR="$PWD/stage-dcc" cmake --install build-dcc --component control-center
```

Esse componente contém somente o diretório `dscale/` dentro de `dde-control-center/plugins_v1.1/`. Sua remoção não exige remover o aplicativo, a bandeja nem o applet do dock.
