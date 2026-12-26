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
        conf.write_text('for_window [title=".*"] floating enable\n' + extra_env.pop("CONF", ""))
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


def test_on_scaled_sway(exe: Path, args: list[str]) -> int:
    os.environ["NTK_TEST_SCALE"] = "1.25"            # test_wayland.cxx looks if NTK has noticed
    try:
        return test_on_wayland(exe, args, ["sway", "-c", "CONF"], "wayland-1",
                               {"WLR_BACKENDS": "headless", "WLR_RENDERER": "pixman", "WLR_LIBINPUT_NO_DEVICES": "1",
                                "CONF": "output * resolution 1600x1125 scale 1.25\n"})
    finally:
        del os.environ["NTK_TEST_SCALE"]


def check_names() -> None:
    """Windows and macOS see A.cxx and a.cxx as one file."""
    files = subprocess.run(["git", "ls-files"], cwd=ROOT, capture_output=True, text=True).stdout.split("\n")
    seen: dict[str, str] = {}
    for f in files:
        if f.lower() in seen:
            fail(f"{seen[f.lower()]} and {f} are one file on Windows and macOS")
        seen[f.lower()] = f


def cmd_test(args: list[str]) -> None:
    """Run the automated tests, without a screen: ./ntk test [--x11|--wayland|--sway|--scaled] [name...]"""
    check_names()
    cmd_build([])
    exe = BIN / "ntk-tests"
    names = [a for a in args if not a.startswith("--")]
    # the tests must not depend on this desktop's settings
    os.environ.update(NTK_RELIEF_FOLLOW_SYSTEM="0", NTK_A11Y="0", NTK_REDUCED_MOTION="1")
    bad = []
    # two Wayland desktops: they send the same events in a different order
    for flag, what, run_tests in (("--x11", "X11", test_on_x11), ("--wayland", "Wayland (weston)", test_on_weston),
                                  ("--sway", "Wayland (sway)", test_on_sway),
                                  ("--scaled", "Wayland (sway, scale 1.25)", test_on_scaled_sway)):
        if flag in args or not {"--x11", "--wayland", "--sway", "--scaled"} & set(args):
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
               "NTK_RELIEF_FOLLOW_SYSTEM": "0", "NTK_REDUCED_MOTION": "1"}
        env.pop("WAYLAND_DISPLAY", None)
        code = subprocess.run(["xvfb-run", "-a", "-s", "-screen 0 1280x900x24", "wine",
                               str(out / "bin" / "ntk-tests.exe")], env=env).returncode
        subprocess.run(["wineserver", "-k"], env=env)    # this prefix's only
    if code:
        fail("tests failed in Wine")


def android_tools():
    import importlib.util
    spec = importlib.util.spec_from_file_location("ntk_android", ROOT / "scripts" / "ntk-android.py")
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    return m


def android_build(tools, abi: str) -> Path:
    out = BUILD / "android" / abi
    if not (BIN / "fluid").exists():
        cmd_build([])                               # fluid for this computer writes code during the build
    run(["cmake", "-S", str(ROOT), "-B", str(out), "-G", "Ninja",
         f"-DCMAKE_TOOLCHAIN_FILE={tools.ndk()}/build/cmake/android.toolchain.cmake",
         f"-DANDROID_ABI={abi}", f"-DANDROID_PLATFORM={tools.MIN_SDK}", "-DANDROID_STL=c++_static",
         "-DCMAKE_C_COMPILER_LAUNCHER=ccache", "-DCMAKE_CXX_COMPILER_LAUNCHER=ccache",
         "-DCMAKE_BUILD_TYPE=RelWithDebInfo", f"-DNTK_FLUID_HOST={BIN / 'fluid'}",
         "-DNTK_BUILD_EXAMPLES=ON", "-DNTK_BUILD_UNIT_TESTS=ON"], stdout=subprocess.DEVNULL)
    run(["cmake", "--build", str(out), "--parallel", os.environ.get("JOBS", str(os.cpu_count() or 4))])
    return out


def android_emulator(tools) -> tuple[str, subprocess.Popen]:
    """One of our own, without a window; its files are in build/android/avd."""
    sdk = tools.sdk()
    images = sorted((sdk / "system-images").glob("*/*/x86_64"))
    if not images or not (sdk / "emulator/emulator").exists():
        fail("no device, and the Android SDK has no emulator or no system image for x86_64")
    home = BUILD / "android" / "avd"
    avd = home / "ntk.avd"
    avd.mkdir(parents=True, exist_ok=True)
    (home / "ntk.ini").write_text(f"avd.ini.encoding=UTF-8\npath={avd}\ntarget={images[-1].parent.parent.name}\n")
    (avd / "config.ini").write_text("\n".join([
        "AvdId=ntk", "PlayStore.enabled=false", "abi.type=x86_64", "hw.cpu.arch=x86_64", "hw.cpu.ncore=4", "hw.ramSize=3072",
        "hw.lcd.width=1280", "hw.lcd.height=900", "hw.lcd.density=160", "hw.keyboard=yes", "hw.gpu.enabled=yes",
        "hw.gpu.mode=swiftshader", "disk.dataPartition.size=2G", "hw.initialOrientation=landscape",
        f"image.sysdir.1={images[-1].relative_to(sdk)}/", "tag.id=default", ""]))
    cmd = [str(sdk / "emulator/emulator"), "-avd", "ntk", "-no-window", "-no-audio", "-no-boot-anim", "-no-snapshot", "-no-metrics", "-gpu", "swiftshader",
           "-port", "5580"]
    if shutil.which("steam-run"):                   # NixOS: the libraries it expects
        cmd.insert(0, "steam-run")
    log = open(BUILD / "android" / "emulator.log", "w")
    process = subprocess.Popen(cmd, env={**os.environ, "ANDROID_AVD_HOME": str(home), "ANDROID_HOME": str(sdk), "ANDROID_SDK_ROOT": str(sdk)},
                               stdout=log, stderr=log, start_new_session=True)
    return "emulator-5580", process


def cmd_android(args: list[str]) -> None:
    """Build an app for Android: ./ntk android <name> [--install|--run] [--device ID]   (--test: run the tests there)"""
    tools = android_tools()
    adb = str(tools.sdk() / "platform-tools" / "adb")
    test = "--test" in args
    device = args[args.index("--device") + 1] if "--device" in args else None
    names = [a for i, a in enumerate(args) if not a.startswith("--") and (not i or args[i - 1] != "--device")]
    name = "ntk-tests" if test else names[0] if names else fail("which program? ./ntk run lists them")

    def out(*cmd: str) -> str:
        return subprocess.run([adb, "-s", device or "", *cmd], capture_output=True, text=True).stdout

    emulator = None
    if test or "--install" in args or "--run" in args:
        listed = subprocess.run([adb, "devices"], capture_output=True, text=True).stdout.splitlines()[1:]
        ready = [l.split()[0] for l in listed if l.endswith("\tdevice")]
        if not device and len(ready) > 1:
            fail(f"more than one device, choose with --device: {' '.join(ready)}")
        if not device and ready:
            device = ready[0]
        if not device:
            if not test:
                fail("no device. Plug one in, with USB debugging on (Settings > Developer options)")
            say("no device: starting an emulator")
            device, emulator = android_emulator(tools)
    try:
        if emulator:
            for _ in range(300):
                if emulator.poll() is not None:
                    fail(f"the emulator stopped, see {BUILD / 'android' / 'emulator.log'}")
                if out("shell", "getprop", "sys.boot_completed").strip() == "1":
                    break
                time.sleep(1)
            else:
                fail("the emulator didn't start")
        abis = [out("shell", "getprop", "ro.product.cpu.abi").strip()] if device else ["arm64-v8a", "x86_64"]
        libs = []
        for abi in abis:
            say(f"building for {abi}")
            d = android_build(tools, abi)
            so = next(iter(sorted(d.rglob(f"lib{name}.so"))), None)
            if not so:
                fail(f"no program '{name}' for Android")
            libs += ["--lib", f"{abi}={so}"]
        app = "org.novatoolkit." + "".join(c if c.isalnum() else "_" for c in name)
        apk = BUILD / "android" / f"{name}.apk"
        tools.main([*libs, "--id", app, "--name", name, "-o", str(apk)])
        say(f"made {apk.relative_to(ROOT)}")
        if not device:
            return
        run([adb, "-s", device, "install", "-r", "-g", str(apk)], stdout=subprocess.DEVNULL)
        if not test:
            if "--run" in args:
                run([adb, "-s", device, "shell", "am", "start", "-S", "-n", f"{app}/org.novatoolkit.ntk.NtkActivity"], stdout=subprocess.DEVNULL)
            return
        out("logcat", "-c")
        extra = ["--es", "env", "'NTK_RELIEF_FOLLOW_SYSTEM=0 NTK_REDUCED_MOTION=1 NTK_A11Y=0'"]
        if names:
            extra += ["--es", "args", "'" + " ".join(names) + "'"]
        log = subprocess.Popen([adb, "-s", device, "logcat", "-v", "raw", "-s", "ntk:V", "AndroidRuntime:E", "DEBUG:F", "libc:F"],
                               stdout=subprocess.PIPE, text=True, errors="replace")
        import threading
        watch = threading.Timer(900, log.kill)      # a test that hangs
        watch.start()
        out("shell", "am", "start", "-S", "-n", f"{app}/org.novatoolkit.ntk.NtkActivity", *extra)
        result = None
        for line in log.stdout:
            print(line, end="", flush=True)
            if " tests, " in line and line.rstrip().endswith("failed"):
                result = line.split(" tests, ")[1].split()[0]
                break
            if "backtrace:" in line or "FATAL EXCEPTION" in line:
                time.sleep(2)
                result = "crash"
                for rest in out("logcat", "-d", "-v", "raw", "-s", "DEBUG:F", "AndroidRuntime:E").splitlines()[-60:]:
                    print(rest)
                break
        watch.cancel()
        log.kill()
        if result != "0":
            fail("tests failed on Android")
    finally:
        if emulator and "--keep" not in args:
            out("emu", "kill")
            try:
                emulator.wait(20)
            except subprocess.TimeoutExpired:
                emulator.terminate()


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
    "android": cmd_android,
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
