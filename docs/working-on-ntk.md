# Working on NTK

## Everyday commands

```sh
./ntk build            # build everything (RelWithDebInfo)
./ntk build --debug    # debug build
./ntk run <name>       # run a demo, example or tool
./ntk run              # list them
./ntk test             # run the automated tests on X11 and Wayland
./ntk fluid            # open FLUID
./ntk clean            # delete build/
```

`./ntk build` also writes `build/compile_commands.json` for editors
(clangd, VS Code, CLion).

Inside the dev shell (`nix develop`) you can use CMake directly:
`cmake --build build`, `cmake --install build`, etc.

## Automated tests

```sh
./ntk test                    # everything, on X11 and on two Wayland desktops
./ntk test --x11 view task    # only X11, only tests with "view" or "task" in their name
```

They need no screen: `./ntk test` starts a virtual X server, weston and sway
of its own (`--x11`, `--wayland`, `--sway`, `--scaled` (sway at 1.25): only that one). The tests are in `tests/`; `tests/test.h` has
the checks and a pretend user (`click()`, `key()`, `type()`, `drag()`).
Every bug that is fixed gets a test that failed before.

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

`./ntk windows` builds everything with MinGW into `build/windows/bin`;
`./ntk windows --test` also runs the tests in Wine, in a temporary Wine folder.
Wine is not Windows: try important changes on a real machine, too.

## FreeBSD

Build with CMake, then `scripts/test-bsd.sh build/bin/ntk-tests` runs the tests
without a screen. GitHub does both in a virtual machine.

## Android

`./ntk android <name> --run` builds a demo and starts it on the phone that is
plugged in; `./ntk android --test` runs the tests there, or in an emulator of
its own if there is none (its files are in `build/android`). See
[android.md](android.md).

## Testing on X11 and Wayland

Every change to drawing, windows or input should be checked on both:

```sh
NTK_BACKEND=x11     ./ntk run <demo>
NTK_BACKEND=wayland ./ntk run <demo>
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
./ntk build --debug
gdb --args build/bin/demos/<name>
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
- `./ntk test` must pass and the change must be tried on X11 and Wayland.
- User-visible changes go in `CHANGELOG.md`.
- Decisions that shape NTK go in [Decisions](decisions.md).
