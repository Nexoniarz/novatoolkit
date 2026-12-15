# Changelog

## 0.1: Foundation (unreleased)

**NTK is created as a hard fork of FLTK 1.4.5.**

- Every name changed: `Fl_Window` → `N_Window`, `Fl::run()` → `Ntk::run()`,
  `fl_draw()` → `n_draw()`, `FL_RED` → `NTK_RED`, `<FL/...>` → `<NTK/...>`,
  `libfltk` → `libntk`, CMake package `NTK` with target `ntk::ntk`.
  See [docs/names.md](docs/names.md).
- New source layout: `include/`, `src/`, `tools/`, `demos/`, `examples/`,
  `third_party/`, `cmake/`, `docs/`, `scripts/`.
- Removed the autoconf/make build (CMake only) and old packaging files.
- FLUID still loads design files that use the old `FL_` names.
- **Fixed:** crash on Wayland when the compositor announces the clipboard
  interface before the seat (e.g. weston). Also present in FLTK 1.4.5.
- `./ntk` developer command: `build`, `run`, `fluid`, `clean`.
- Nix dev shell (`flake.nix`) with ccache.
- New example: `welcome`.
- Verified: builds cleanly; runs on X11 and Wayland.
