# Decisions

Why NTK is the way it is. Newest decisions go at the bottom.

## Base NTK on FLTK

*2026-12-15*

NTK should be a toolkit that is **really its own**: small enough to own fully,
not tied to a company's direction, no GObject, X11 kept, C++.

What was considered:

| Base | Result |
|---|---|
| **Qt** (qtbase) | Tried first (branch `qt-attempt`). Complete, but ~1.2M lines that can only be followed with patches, not owned; NTK would always be "Qt with another name", and Qt's direction is set by The Qt Group. |
| **GTK 4** | Built on GObject (~80% of files). Removing it is a rewrite. Upstream is phasing out X11. |
| **iced / Rust toolkits** | Rust isn't the project's language. |
| **FLTK** ✅ | ~200k lines, few dependencies, X11 + Wayland + Windows + macOS, LGPL with static linking exceptions, community-run. Missing: modern look, accessibility, mobile, so those become NTK's work. |

## Hard fork

*2026-12-15*

NTK does not track FLTK. The code was converted once (`scripts/import-fltk.py`)
and is NTK's own code from then on. FLTK fixes can still be ported by hand
when useful.

## Names: `N_`, `Ntk::`, `n_`, `NTK_`

*2026-12-15*

Short prefixes, like FLTK's, but NTK's own. `N_` for classes was chosen for
brevity. The main class is `Ntk` (not `N`) because one-letter names
collide with template parameters and macros. See [Names](names.md).

## Keep upstream copyright notices and license

*2026-12-15*

FLTK's copyright lines stay in every file, and NTK keeps FLTK's license
(LGPL 2 with static linking exceptions). Both are required, and the license
is good for apps: any app license is allowed.

## Source layout

*2026-12-15*

`include/ src/ tools/ demos/ examples/ third_party/ cmake/ docs/ scripts/`
instead of FLTK's flat top level. Bundled libraries are separated from NTK's
own code, and generated files all go to `build/`.

## Accessibility and modernization are core goals

*2026-12-15*

They are milestones 0.2 and 0.3 of the [roadmap](roadmap.md), before new
widgets: a toolkit that looks dated or can't be used with a screen reader
is not finished.

## NTK's look is Icyus
NTK's default look is [Icyus](https://github.com/Nexoniarz/Icyus), the
project owner's own design system, not a new style made up for NTK. Icyus
already has a tested colour system (one accent, OKLCH tonal palettes, light,
dark, contrast and black modes, contrast checks) and clear rules for shape,
motion and type. NTK apps and Icyus web pages then look like one family.

- **Icyus is the source of truth.** Its tokens are read by
  `scripts/icyus-sync.py` into generated files; they are never edited by hand.
  The colour maths in `src/N_Icyus.cxx` is a direct port of Icyus's and must
  give the same colours (checked: all 210 palette colours match).
- **Classic schemes stay.** `none`, `gtk+`, `gleam`, `oxy`, `plastic` still work.
- **Licences.** Icyus is Apache-2.0 and belongs to the NTK project owner, who
  chose to use it here. Mona Sans is SIL OFL 1.1 and ships unchanged with its
  licence in `third_party/fonts/mona-sans/`.
