# Contributing to DScale

Thank you for your interest in contributing to **DScale**!  
*Para ler o resumo em Português, veja [docs/README.pt-BR.md](docs/README.pt-BR.md). 中文文档请参阅 [docs/README.zh-CN.md](docs/README.zh-CN.md).*

DScale focuses on **stability, display safety, native Deepin visual integration, and zero-polling efficiency** on X11. Please follow the guidelines below when developing, testing, and submitting contributions.

---

## 1. Repository Environments & Branch Model (`main` vs `dev`)

We maintain two primary branches to separate stable end-user releases from active integration:

| Branch | Environment | Purpose & Rules |
|---|---|---|
| **`main`** | **Production** | Always buildable, passes `100%` of `CTest` suites, and corresponds to tagged releases (`v0.1.0`, `v0.2.0`, …) and `.deb` packages. Direct pushes of untested code are prohibited. |
| **`dev`** | **Development** | Active integration branch. **Target all feature, bug-fix, translation, and refactor Pull Requests against `dev`.** |

### Standard Contribution Workflow
1. Fork the repository and clone it locally.
2. Check out the **`dev`** branch:
   ```bash
   git checkout dev
   git pull origin dev
   ```
3. Create a topic branch from `dev`:
   - `feat/<topic>` — new capability (e.g., `feat/drag-and-drop-layout`)
   - `fix/<topic>` — bug fix (e.g., `fix/edid-fallback-descriptor`)
   - `i18n/<locale>` — translation addition or update (e.g., `i18n/zh-cn-complete`)
   - `docs/<topic>` — documentation update
   - `build/<topic>` — CMake or Debian packaging change
4. Implement your change, add or update automated tests in `tests/`, verify `ctest` and `.deb` build, and open a Pull Request targeting **`dev`**.
5. Once validated on real hardware in `dev`, maintainers merge `dev` → `main` and tag the next Semantic Version release.

---

## 2. Core Engineering & Safety Invariants

Every contribution **must** preserve these architectural invariants:

1. **Out-of-Process Watchdog Protection (`dscale-watchdog`):**
   - Never apply XRandR display mutations without first arming `dscale-watchdog` with a valid pre-transaction snapshot and a monotonic confirmation deadline (default `15s`).
   - Do not add `QtWidgets` or `DTK` GUI dependencies to `dscale_core` or `dscale-watchdog`; the watchdog must remain completely independent of the GUI event loop.
   - Persist scale preferences **only after** explicit user confirmation.
2. **Safe 3-Stage XRandR Envelope Transactions:**
   - Never assume a multi-call XRandR sequence is atomic. Always expand the framebuffer to the union envelope `max(currentFb, targetFb)` before moving/transforming CRTCs, trap Xlib errors via `ScopedXErrorTrap`, shrink to `targetFb`, and read back live state to verify convergence.
3. **Never Harm User Hardware or System Integrity:**
   - Always run as a normal user (never require `root`/`sudo` at runtime).
   - On Deepin 25, preserve **Deepin Solid** (`Immutable mode: true`); never add scripts that disable Solid or remount `/usr`.
   - Refuse XRandR writes when running under **Wayland** or **XWayland**.
   - Never automatically re-enable connected outputs that the user turned off, and never turn off all active displays during rollback.
4. **Zero Background Polling:**
   - Use `XRRSelectInput` + `QSocketNotifier` and D-Bus signals (`PrepareForSleep`) with debounce (`EventWatcher`). Idle CPU usage must remain `0.00%`.
5. **Privacy in Diagnostics & Tests:**
   - `dscale --diagnose` and default logs must redact monitor serial numbers (`0xFF` / numeric serial) and full raw EDID payloads. Never commit real personal hardware serial numbers into test fixtures.

---

## 3. Setting Up the Build Environment (Deepin 25)

Install official development packages from Deepin 25 repositories:

```bash
sudo apt update && sudo apt install -y \
  build-essential cmake ninja-build debhelper pkgconf \
  qt6-base-dev qt6-svg-dev qt6-tools-dev qt6-tools-dev-tools qt6-l10n-tools \
  libdtk6core-dev libdtk6gui-dev libdtk6widget-dev libdtk6log-dev \
  libx11-dev libxrandr-dev
```

### Build & Run Automated Tests

All unit and UI integration tests run safely against `MockDisplayBackend` and `QT_QPA_PLATFORM=offscreen` **without modifying your live X11 monitors**:

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build
ctest --test-dir build --output-on-failure -V
```

### Verify Debian Package Build

Before submitting changes that affect `CMakeLists.txt`, installed assets, or `packaging/debian/*`:

```bash
dpkg-buildpackage -us -uc -b
```

---

## 4. Coding Style & Localization (i18n)

- **C++ Standard:** C++20 (`-Wall -Wextra -Wpedantic`), zero compiler warnings.
- **Xlib Header Isolation:** Keep `<X11/Xlib.h>` and `<X11/extensions/Xrandr.h>` strictly inside `.cpp` implementation files (such as `XRandRBackend.cpp`) so X11 preprocessor macros (`None`, `Bool`, `Status`) never pollute Qt/DTK headers.
- **DTK 6 Native Theme Compliance:** Use `DApplication`, `DMainWindow`, `DFrame`, `DPaletteHelper`, `DGuiApplicationHelper`, and `DFontSizeManager` instead of hardcoded colors so both Light and Dark themes and system accent colors work automatically.
- **Translations (`translations/`):**
  - Wrap user-facing UI strings in `tr(...)` or `QCoreApplication::translate(...)`.
  - Update `.ts` files (`dscale_en_US.ts`, `dscale_zh_CN.ts`, `dscale_pt_BR.ts`) using `lupdate` and verify `.qm` compilation during the CMake build.

---

## 5. Commit Message Convention

We follow **[Conventional Commits](https://www.conventionalcommits.org/)**:

- `feat(core): ...` / `feat(ui): ...` / `feat(tray): ...` / `feat(cli): ...`
- `fix(xrandr): ...` / `fix(watchdog): ...`
- `test: ...`
- `docs: ...`
- `i18n: ...`
- `build(deb): ...` / `ci: ...`

---

## 6. Pull Request Checklist

- [ ] PR targets the **`dev`** branch.
- [ ] Builds cleanly with zero warnings under `-Wall -Wextra -Wpedantic`.
- [ ] All `ctest` suites pass (`100%`), and new logic includes unit/integration test coverage.
- [ ] No real monitor serial numbers or private paths are included in code, tests, or logs.
- [ ] Honest X11 XRandR transformation limitations remain documented if UI/docs were modified.
- [ ] Licensed compatibly under **`GPL-3.0-or-later`**.
