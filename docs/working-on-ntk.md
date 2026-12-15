# Working on NTK

## Everyday commands

```sh
./ntk build            # build everything (RelWithDebInfo)
./ntk build --debug    # debug build
./ntk run <name>       # run a demo, example or tool
./ntk run              # list them
./ntk fluid            # open FLUID
./ntk clean            # delete build/
```

`./ntk build` also writes `build/compile_commands.json` for editors
(clangd, VS Code, CLion).

Inside the dev shell (`nix develop`) you can use CMake directly:
`cmake --build build`, `cmake --install build`, etc. (There is no automated test suite yet: the `unittests` demo is a GUI test runner. An automated suite is on the roadmap.)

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
- `./ntk build` must pass and the change must be tried on X11 and Wayland.
- User-visible changes go in `CHANGELOG.md`.
- Decisions that shape NTK go in [Decisions](decisions.md).
