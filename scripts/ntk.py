#!/usr/bin/env python3
"""ntk - the developer command for NovaToolkit. Run `./ntk help`."""
from __future__ import annotations

import os
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BUILD = ROOT / "build"
INSTALL = BUILD / "install"
BIN = BUILD / "bin"


def _color(code: str, text: str, stream) -> str:
    return f"\033[{code}m{text}\033[0m" if stream.isatty() else text


def say(msg: str) -> None:
    print(f"{_color('1;35', 'ntk:', sys.stdout)} {msg}", flush=True)


def fail(msg: str):
    print(f"{_color('1;31', 'ntk: error:', sys.stderr)} {msg}", file=sys.stderr)
    sys.exit(1)


def run(cmd: list[str], **kw) -> None:
    subprocess.run(cmd, check=True, **kw)


def configure(build_type: str) -> None:
    run(["cmake", "-S", str(ROOT), "-B", str(BUILD), "-G", "Ninja",
         f"-DCMAKE_BUILD_TYPE={build_type}",
         f"-DCMAKE_INSTALL_PREFIX={INSTALL}",
         "-DCMAKE_EXPORT_COMPILE_COMMANDS=ON",
         "-DCMAKE_C_COMPILER_LAUNCHER=ccache",
         "-DCMAKE_CXX_COMPILER_LAUNCHER=ccache",
         "-DNTK_BUILD_EXAMPLES=ON",
         "-DNTK_BUILD_UNIT_TESTS=ON",
         "-DNTK_BUILD_HTML_DOCS=OFF",
         "-DNTK_BUILD_PDF_DOCS=OFF"])


def programs() -> dict[str, Path]:
    """Every runnable program: demos, examples and tools, by name."""
    found: dict[str, Path] = {}
    for sub in ("examples", "demos", ""):
        d = BIN / sub if sub else BIN
        if d.is_dir():
            for p in sorted(d.iterdir()):
                if p.is_file() and os.access(p, os.X_OK) and p.name not in found:
                    found[p.name] = p
    return found


# --------------------------------------------------------------------- commands

def cmd_build(args: list[str]) -> None:
    """Build NTK, its tools, demos and examples (--debug for a debug build)."""
    build_type = "Debug" if "--debug" in args else "RelWithDebInfo"
    cache = BUILD / "CMakeCache.txt"
    if not cache.exists() or f"CMAKE_BUILD_TYPE:STRING={build_type}" not in cache.read_text() \
            or "NTK_BUILD_UNIT_TESTS:BOOL=ON" not in cache.read_text():
        say(f"configuring ({build_type})")
        configure(build_type)
    jobs = os.environ.get("JOBS", str(os.cpu_count() or 4))
    run(["cmake", "--build", str(BUILD), "--parallel", jobs])
    run(["cmake", "--install", str(BUILD)], stdout=subprocess.DEVNULL)
    say(f"done. Installed into build/install. Try: ./ntk run welcome")


def cmd_run(args: list[str]) -> None:
    """Run a demo, example or tool: ./ntk run <name> [args]   (no name: list them)"""
    progs = programs()
    if not progs:
        fail("nothing built yet, run: ./ntk build")
    if not args:
        for group in ("examples", "demos"):
            names = [n for n, p in progs.items() if p.parent.name == group]
            print(f"{group} ({len(names)}):")
            print("  " + "  ".join(names))
        print("tools:\n  fluid  ntk-options")
        print("\nbackend: NTK_BACKEND=x11 or NTK_BACKEND=wayland ./ntk run <name>")
        return
    name = args[0]
    if name not in progs:
        fail(f"no program '{name}'. Run './ntk run' to list them.")
    exe = progs[name]
    # Demos load data files relative to their own folder.
    os.chdir(ROOT / "demos" if exe.parent.name == "demos" else ROOT)
    os.execv(exe, [str(exe), *args[1:]])


def test_on_x11(exe: Path, args: list[str]) -> int:
    if not shutil.which("xvfb-run"):
        fail("xvfb-run is missing (it is in the Nix dev shell)")
    env = {**os.environ, "NTK_BACKEND": "x11"}
    env.pop("WAYLAND_DISPLAY", None)
    return subprocess.run(["xvfb-run", "-a", "-s", "-screen 0 1280x900x24", str(exe), *args], env=env).returncode


def test_on_wayland(exe: Path, args: list[str], server: list[str], socket: str, extra_env: dict[str, str]) -> int:
    if not shutil.which(server[0]):
        fail(f"{server[0]} is missing (it is in the Nix dev shell)")
    with tempfile.TemporaryDirectory(prefix="ntk-test-") as run_dir:     # its own: no clash with the desktop
        env = {**os.environ, "XDG_RUNTIME_DIR": run_dir, "WAYLAND_DISPLAY": socket, "NTK_BACKEND": "wayland"}
        env.pop("DISPLAY", None)
        server_env = {k: v for k, v in env.items() if k != "WAYLAND_DISPLAY"}
        conf = Path(run_dir) / "conf"                # for sway: windows keep the size they ask for
        conf.write_text('for_window [title=".*"] floating enable\n')
        process = subprocess.Popen([a.replace("CONF", str(conf)) for a in server], env={**server_env, **extra_env},
                                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        try:
            for _ in range(200):
                if (Path(run_dir) / socket).exists():
                    break
                time.sleep(0.05)
            else:
                fail(f"{server[0]} didn't start")
            return subprocess.run([str(exe), *args], env=env).returncode
        finally:
            process.terminate()
            process.wait()


def test_on_weston(exe: Path, args: list[str]) -> int:
    return test_on_wayland(exe, args, ["weston", "--backend=headless", "--renderer=pixman", "--socket=ntk-test",
                                       "--width=1280", "--height=900", "--idle-time=0"], "ntk-test", {})


def test_on_sway(exe: Path, args: list[str]) -> int:
    return test_on_wayland(exe, args, ["sway", "-c", "CONF"], "wayland-1",
                           {"WLR_BACKENDS": "headless", "WLR_RENDERER": "pixman", "WLR_LIBINPUT_NO_DEVICES": "1"})


def check_names() -> None:
    """Windows and macOS see A.cxx and a.cxx as one file."""
    files = subprocess.run(["git", "ls-files"], cwd=ROOT, capture_output=True, text=True).stdout.split("\n")
    seen: dict[str, str] = {}
    for f in files:
        if f.lower() in seen:
            fail(f"{seen[f.lower()]} and {f} are one file on Windows and macOS")
        seen[f.lower()] = f


def cmd_test(args: list[str]) -> None:
    """Run the automated tests, without a screen: ./ntk test [--x11|--wayland|--sway] [name...]"""
    check_names()
    cmd_build([])
    exe = BIN / "ntk-tests"
    names = [a for a in args if not a.startswith("--")]
    # the tests must not depend on this desktop's settings
    os.environ.update(NTK_ICYUS_FOLLOW_SYSTEM="0", NTK_A11Y="0", NTK_REDUCED_MOTION="1")
    bad = []
    # two Wayland desktops: they send the same events in a different order
    for flag, what, run_tests in (("--x11", "X11", test_on_x11), ("--wayland", "Wayland (weston)", test_on_weston),
                                  ("--sway", "Wayland (sway)", test_on_sway)):
        if flag in args or not {"--x11", "--wayland", "--sway"} & set(args):
            say(f"testing on {what}")
            if run_tests(exe, names):
                bad.append(what)
    if bad:
        fail(f"tests failed on {' and '.join(bad)}")


def cmd_windows(args: list[str]) -> None:
    """Build for Windows with MinGW, into build/windows (--test: also run the tests in Wine)."""
    if not shutil.which("nix"):
        fail("this needs Nix: it brings the compiler for Windows")
    if not (BIN / "fluid").exists():
        cmd_build([])                               # fluid for Linux writes code during the build
    out = BUILD / "windows"
    jobs = os.environ.get("JOBS", str(os.cpu_count() or 4))
    shell = ["nix", "develop", f"{ROOT}#windows", "-c"]
    run([*shell, "cmake", "-S", str(ROOT), "-B", str(out), "-G", "Ninja",
         "-DCMAKE_SYSTEM_NAME=Windows",
         "-DCMAKE_C_COMPILER=x86_64-w64-mingw32-gcc",
         "-DCMAKE_CXX_COMPILER=x86_64-w64-mingw32-g++",
         "-DCMAKE_RC_COMPILER=x86_64-w64-mingw32-windres",
         "-DCMAKE_C_COMPILER_LAUNCHER=ccache",
         "-DCMAKE_CXX_COMPILER_LAUNCHER=ccache",
         "-DCMAKE_BUILD_TYPE=Release",
         f"-DNTK_FLUID_HOST={BIN / 'fluid'}",
         "-DCMAKE_EXE_LINKER_FLAGS=-static",         # programs that need no other DLLs
         "-DNTK_BUILD_EXAMPLES=ON", "-DNTK_BUILD_UNIT_TESTS=ON"])
    run([*shell, "cmake", "--build", str(out), "--parallel", jobs])
    say("done. The programs are in build/windows/bin")
    if "--test" not in args:
        return
    if not (shutil.which("wine") and shutil.which("xvfb-run")):
        fail("the tests need wine and xvfb-run")
    say("testing in Wine")
    with tempfile.TemporaryDirectory(prefix="ntk-wine-") as prefix:      # not the user's own Windows
        env = {**os.environ, "WINEPREFIX": prefix, "WINEDEBUG": "-all", "WINEDLLOVERRIDES": "mscoree,mshtml=",
               "NTK_ICYUS_FOLLOW_SYSTEM": "0", "NTK_REDUCED_MOTION": "1"}
        env.pop("WAYLAND_DISPLAY", None)
        code = subprocess.run(["xvfb-run", "-a", "-s", "-screen 0 1280x900x24", "wine",
                               str(out / "bin" / "ntk-tests.exe")], env=env).returncode
        subprocess.run(["wineserver", "-k"], env=env)    # this prefix's only
    if code:
        fail("tests failed in Wine")


def cmd_fluid(args: list[str]) -> None:
    """Open FLUID, NTK's visual UI designer."""
    cmd_run(["fluid", *args])


def cmd_theme(args: list[str]) -> None:
    """Write NTK's colours for GTK and Qt apps: ./ntk theme [--accent RRGGBB] [--mode dark] FOLDER"""
    if not (BIN / "ntk-theme").exists():
        cmd_build([])
    sys.exit(subprocess.run([str(BIN / "ntk-theme"), *args]).returncode)


def cmd_port(args: list[str]) -> None:
    """Turn a program for FLTK into one for NTK: ./ntk port FOLDER [--write]"""
    sys.exit(subprocess.run([sys.executable, str(ROOT / "scripts" / "ntk-port.py"), *args]).returncode)


def cmd_clean(args: list[str]) -> None:
    """Delete the build folder."""
    if BUILD.exists():
        shutil.rmtree(BUILD)
        say("deleted build/")


def cmd_help(args: list[str]) -> None:
    """Show this help."""
    print("usage: ./ntk <command> [options]\n")
    width = max(len(n) for n in COMMANDS)
    for name, fn in COMMANDS.items():
        print(f"  {name:<{width}}  {(fn.__doc__ or '').strip().splitlines()[0]}")
    print("\nFirst time:  ./ntk build && ./ntk run welcome")
    print("Docs:        docs/README.md")


COMMANDS = {
    "build": cmd_build,
    "run": cmd_run,
    "test": cmd_test,
    "windows": cmd_windows,
    "fluid": cmd_fluid,
    "theme": cmd_theme,
    "port": cmd_port,
    "clean": cmd_clean,
    "help": cmd_help,
}


def main() -> None:
    args = sys.argv[1:]
    name = args[0] if args else "help"
    if name in ("-h", "--help"):
        name = "help"
    if name not in COMMANDS:
        fail(f"unknown command '{name}', see ./ntk help")
    try:
        COMMANDS[name](args[1:])
    except subprocess.CalledProcessError as e:
        fail(f"command failed ({e.returncode}): {' '.join(map(str, e.cmd))}")
    except KeyboardInterrupt:
        sys.exit(130)


if __name__ == "__main__":
    main()
