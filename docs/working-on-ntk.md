# Working on NTK

## Everyday commands

```sh
nix develop                             # the shell with all the tools

cmake --workflow --preset default       # configure, build, test
cmake --build build                     # only build
cmake --build build --target sketch     # only one program
build/bin/examples/<name>               # run it; also build/bin/demos/<name>
ctest --preset default                  # only test
```

There is no other build system or helper: `CMakePresets.json` lists the ready-made
builds, `cmake --list-presets` shows them.

| Preset | Builds | Its tests run |
|---|---|---|
| `default` | for this computer, in `build/` | without a screen, on X11 and three Wayland desktops |
| `debug` | the same for gdb, in `build/debug/` | the same |
| `windows` | with MinGW, in `build/windows/` | in Wine |
| `android` | for phones, in `build/android/arm64-v8a/` | on the phone that is plugged in |
| `android-emulator` | in `build/android/x86_64/` | in an emulator of its own |
| `ios-simulator` | on a Mac, in `build/ios-simulator/` | in the simulator |

`windows` and `android` need NUID for this computer: build `default` first.
`build/compile_commands.json` is for editors (clangd, VS Code, CLion).

## Automated tests

```sh
ctest --preset default                          # everything, on every desktop
ctest --preset default -R sway                  # one desktop: x11, weston, sway, scaled (sway at 1.25)
NTK_TESTS="view task" ctest --preset default    # only tests with "view" or "task" in their name
```

They need no screen: `tests/desktop.sh` starts a virtual X server, weston and sway of
its own. The tests are in `tests/`; `tests/test.h` has the checks and a pretend user
(`click()`, `key()`, `type()`, `drag()`). Every bug that is fixed gets a test that
failed before.

GitHub runs them on every push to `main` (`.github/workflows/tests.yml`): Linux, and
Windows in Wine. Started by hand (Actions, Tests, Run workflow), it also builds and
tests on a real Windows, on macOS, in an iPhone simulator and on FreeBSD; `systems`
says which. A Mac
costs ten times the minutes of Linux:

```sh
gh workflow run Tests --ref my-branch -f systems="windows macos"
```

Tests don't see ugliness: look at a screenshot, too (below). The `unittests`
demo is a separate, visual check of drawing.

## Windows

`cmake --workflow --preset windows` builds everything with MinGW into
`build/windows/bin` and runs the tests in Wine, in a temporary Wine folder.
Wine is not Windows: try important changes on a real machine, too. NTK draws with
Direct2D there; `NTK_D2D=off` draws with GDI, to compare.

## FreeBSD

The `default` preset, as on Linux. GitHub does it in a virtual machine.

## Android

```sh
cmake --preset android
cmake --build --preset android --target app-notes-run     # build, install and start one
cmake --workflow --preset android-emulator                # the tests, in an emulator
```

See [android.md](android.md).

## Touch and pens

`tests/test_touch.cxx` pretends to be fingers and pens. On a real device, draw in
`build/bin/examples/sketch`: it says what NTK hears.

## Testing on X11 and Wayland

Every change to drawing, windows or input should be checked on both:

```sh
NTK_BACKEND=x11     build/bin/demos/<demo>
NTK_BACKEND=wayland build/bin/demos/<demo>
```

Useful demos: `demo` (launcher), `unittests` (drawing and core tests),
`valuators`, `buttons`, `input`, `menubar`, `tree`, `table`, `editor`,
`keyboard`, `fonts`, `utf8`.

### Without a display (CI, scripts, screenshots)

```sh
# X11, virtual screen
nix shell nixpkgs#xvfb-run nixpkgs#imagemagick -c \
  xvfb-run -a bash -c 'NTK_BACKEND=x11 build/bin/examples/welcome & sleep 2; import -window root shot.png'

# Wayland, headless compositor
nix shell nixpkgs#weston -c bash -c '
  weston --backend=headless --renderer=pixman --socket=ntk-test --debug &
  sleep 2
  WAYLAND_DISPLAY=ntk-test NTK_BACKEND=wayland build/bin/examples/welcome &
  sleep 2
  WAYLAND_DISPLAY=ntk-test weston-screenshooter'
```

## Debugging

```sh
cmake --preset debug && cmake --build --preset debug
gdb --args build/debug/bin/demos/<name>
WAYLAND_DEBUG=1 NTK_BACKEND=wayland build/bin/demos/<name>   # Wayland protocol log
```

## Code style

- Follow the style of the file you are in (2-space indent, `N_` / `n_` /
  `NTK_` names, see [Names](names.md)).
- One class per file: `include/NTK/N_Thing.H` + `src/N_Thing.cxx`.
- New widgets also get a demo in `demos/` or an example in `examples/`.
- Keep existing copyright notices. New files get
  `Copyright <year> by the NovaToolkit authors.` and the same license line.

## Commits

- One topic per commit, with a message that says what and why.
- `ctest --preset default` must pass and the change must be tried on X11 and Wayland.
- User-visible changes go in `CHANGELOG.md`.
- Decisions that shape NTK go in [Decisions](decisions.md).
