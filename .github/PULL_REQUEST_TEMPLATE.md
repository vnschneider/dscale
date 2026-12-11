## Summary

<!-- Briefly describe what this PR changes and why. Target the `dev` branch for feature/bugfix PRs. -->

## Type of Change

- [ ] Bug fix (`fix`)
- [ ] New feature (`feat`)
- [ ] Translation / Localization (`i18n`)
- [ ] Documentation (`docs`)
- [ ] Build / Debian packaging (`build` / `ci`)

## Verification & Safety Checklist

- [ ] Targets **`dev`** (or is a release promotion `dev` → `main`).
- [ ] Builds cleanly with zero compiler warnings (`-Wall -Wextra -Wpedantic`).
- [ ] `ctest --test-dir build --output-on-failure` passes (`100%`).
- [ ] Preserves `dscale-watchdog` 15-second rollback invariant and Wayland/XWayland write protection.
- [ ] Contains no personal monitor serial numbers or private file paths.
