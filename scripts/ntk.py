#!/usr/bin/env python3
"""ntk - the developer command for NovaToolkit. Run `./ntk help`."""
from __future__ import annotations

import os
import shutil
import subprocess
import sys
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
    if not cache.exists() or f"CMAKE_BUILD_TYPE:STRING={build_type}" not in cache.read_text():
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


def cmd_fluid(args: list[str]) -> None:
    """Open FLUID, NTK's visual UI designer."""
    cmd_run(["fluid", *args])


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
    "fluid": cmd_fluid,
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
