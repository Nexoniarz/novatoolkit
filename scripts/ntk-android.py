#!/usr/bin/env python3
"""Makes an Android app (an .apk) from a program built with NTK. No Gradle.

    ntk-android.py --lib arm64-v8a=build/libmyapp.so --id org.example.myapp --name "My App" -o myapp.apk

It needs the Android SDK (platforms, build-tools) and a JDK. `./ntk android`
does all of it for NTK's own programs. See docs/android.md.
"""
from __future__ import annotations

import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path
from xml.sax.saxutils import quoteattr

ROOT = Path(__file__).resolve().parent.parent
MIN_SDK = 26


def fail(msg: str):
    print(f"ntk-android: {msg}", file=sys.stderr)
    sys.exit(1)


def sdk() -> Path:
    for d in (os.environ.get("ANDROID_HOME"), os.environ.get("ANDROID_SDK_ROOT"), Path.home() / "Android/Sdk",
              Path.home() / "Library/Android/sdk"):
        if d and Path(d).is_dir():
            return Path(d)
    fail("no Android SDK found: set ANDROID_HOME")


def newest(folder: Path, what: str) -> Path:
    def version(p: Path):
        return [int(n) for n in re.findall(r"\d+", p.name)]
    found = sorted((p for p in folder.glob("*") if p.is_dir() and version(p)), key=version) if folder.is_dir() else []
    if not found:
        fail(f"the Android SDK has no {what} (sdkmanager or Android Studio installs it)")
    return found[-1]


def ndk() -> Path:
    if os.environ.get("ANDROID_NDK_HOME"):
        return Path(os.environ["ANDROID_NDK_HOME"])
    return newest(sdk() / "ndk", "NDK")


def manifest(a, target: int) -> str:
    icon = ' android:icon="@mipmap/icon"' if a.icon else ""
    permissions = "".join(f'  <uses-permission android:name="{p}"/>\n' for p in ["android.permission.POST_NOTIFICATIONS", *a.permission])
    return f'''<?xml version="1.0" encoding="utf-8"?>
<manifest xmlns:android="http://schemas.android.com/apk/res/android" package={quoteattr(a.id)}
    android:versionCode="{a.version_code}" android:versionName={quoteattr(a.version)}>
  <uses-sdk android:minSdkVersion="{MIN_SDK}" android:targetSdkVersion="{target}"/>
  <uses-feature android:name="android.hardware.touchscreen" android:required="false"/>
{permissions}  <application android:label={quoteattr(a.name)}{icon} android:hasCode="true" android:supportsRtl="true"
      android:extractNativeLibs="false" android:enableOnBackInvokedCallback="true"
      android:debuggable="{'false' if a.release else 'true'}" android:theme="@android:style/Theme.DeviceDefault.DayNight">
    <activity android:name="org.novatoolkit.ntk.NtkActivity" android:exported="true" android:launchMode="singleTop"
        android:resizeableActivity="true" android:windowSoftInputMode="adjustResize"
        android:configChanges="orientation|screenSize|smallestScreenSize|screenLayout|density|fontScale|uiMode|keyboard|keyboardHidden|navigation|layoutDirection|locale|colorMode|touchscreen">
      <meta-data android:name="org.novatoolkit.lib" android:value={quoteattr(a.library)}/>
      <intent-filter>
        <action android:name="android.intent.action.MAIN"/>
        <category android:name="android.intent.category.LAUNCHER"/>
      </intent-filter>
    </activity>
  </application>
</manifest>
'''


def package(a) -> None:
    tools, platform = newest(sdk() / "build-tools", "build-tools"), newest(sdk() / "platforms", "platform")
    target = int(re.findall(r"\d+", platform.name)[0])
    jar = platform / "android.jar"
    for t in ("javac", "java", "keytool"):
        if not shutil.which(t):
            fail(f"{t} is missing: install a JDK (17 or newer)")
    libs = {}
    for l in a.lib:
        abi, _, path = l.partition("=")
        if not path or not Path(path).is_file():
            fail(f"--lib needs ABI=FILE.so, got {l}")
        libs[abi] = Path(path)
    names = {re.sub(r"^lib|\.so$", "", p.name) for p in libs.values()}
    if len(names) != 1:
        fail("the libraries for all processors need the same name")
    a.library = names.pop()

    with tempfile.TemporaryDirectory(prefix="ntk-apk-") as t:
        tmp = Path(t)

        def run(*cmd) -> None:
            r = subprocess.run([str(c) for c in cmd], cwd=tmp, capture_output=True, text=True)
            if r.returncode:
                fail(f"{Path(str(cmd[0])).name} failed:\n{r.stdout}{r.stderr}")

        (tmp / "AndroidManifest.xml").write_text(manifest(a, target))
        sources = sorted((ROOT / "src/drivers/Android/java").rglob("*.java"))
        (tmp / "classes").mkdir()
        run("javac", "-nowarn", "-Xlint:-options", "--release", "11", "-cp", jar, "-d", "classes", *sources)
        run("java", "-cp", tools / "lib/d8.jar", "com.android.tools.r8.D8", "--release", "--lib", jar, "--min-api", MIN_SDK, "--output", tmp, *sorted((tmp / "classes").rglob("*.class")))

        assets = tmp / "assets"
        (assets / "fonts").mkdir(parents=True)
        shutil.copy(ROOT / "third_party/fonts/ibm-plex-sans/IBMPlexSans.ttf", assets / "fonts")
        for extra in a.assets:
            shutil.copytree(extra, assets, dirs_exist_ok=True)
        more = []
        if a.icon:
            (tmp / "res/mipmap-xxxhdpi").mkdir(parents=True)
            shutil.copy(a.icon, tmp / "res/mipmap-xxxhdpi/icon.png")
            run(tools / "aapt2", "compile", "--dir", "res", "-o", "res.zip")
            more = ["res.zip"]
        run(tools / "aapt2", "link", "-I", jar, "--manifest", "AndroidManifest.xml", "-A", "assets", "-o", "app.apk", *more)

        strip = next(iter((ndk() / "toolchains/llvm/prebuilt").glob("*/bin/llvm-strip")), None)
        import zipfile
        with zipfile.ZipFile(tmp / "app.apk", "a") as z:
            z.write(tmp / "classes.dex", "classes.dex", zipfile.ZIP_DEFLATED)
            for abi, path in libs.items():
                so = tmp / f"{abi}.so"
                if strip:
                    run(strip, "--strip-unneeded", "-o", so, path.resolve())
                else:
                    shutil.copy(path, so)
                z.write(so, f"lib/{abi}/lib{a.library}.so", zipfile.ZIP_STORED)      # Android maps it from the .apk
        run(tools / "zipalign", "-f", "-P", "16", "4", "app.apk", "aligned.apk")

        key = Path(a.keystore) if a.keystore else Path.home() / ".android/debug.keystore"
        if not a.keystore and not key.exists():       # as Android Studio makes it
            key.parent.mkdir(exist_ok=True)
            run("keytool", "-genkeypair", "-keystore", key, "-storepass", "android", "-keypass", "android", "-alias", "androiddebugkey",
                "-keyalg", "RSA", "-keysize", "2048", "-validity", "10000", "-dname", "CN=Android Debug,O=Android,C=US")
        password = ["--ks-pass", f"env:{a.password_env}"] if a.keystore else ["--ks-pass", "pass:android"]
        out = Path(a.output).resolve()
        out.parent.mkdir(parents=True, exist_ok=True)
        run("java", "-jar", tools / "lib/apksigner.jar", "sign", "--ks", key.resolve(), *password, "--out", out, "aligned.apk")
        Path(str(out) + ".idsig").unlink(missing_ok=True)


def main(argv: list[str] | None = None) -> None:
    p = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    p.add_argument("--lib", action="append", required=True, metavar="ABI=FILE", help="the program, for arm64-v8a, x86_64, ...")
    p.add_argument("--id", required=True, help="org.example.myapp")
    p.add_argument("--name", required=True, help="what stands under the icon")
    p.add_argument("--icon", help="a PNG, 192x192 or larger")
    p.add_argument("--version", default="1.0")
    p.add_argument("--version-code", type=int, default=1, help="a number that grows with every release")
    p.add_argument("--assets", action="append", default=[], help="a folder; locale/ in it has the translations")
    p.add_argument("--permission", action="append", default=[], help="android.permission.INTERNET, ...")
    p.add_argument("--release", action="store_true", help="can't be debugged")
    p.add_argument("--keystore", help="your key, for a store (default: the debug key)")
    p.add_argument("--password-env", default="NTK_KEY_PASSWORD", help="the variable with its password")
    p.add_argument("-o", "--output", required=True)
    a = p.parse_args(argv)
    if not re.fullmatch(r"[A-Za-z]\w*(\.[A-Za-z]\w*)+", a.id):
        fail(f"'{a.id}' isn't an app id like org.example.myapp")
    package(a)


if __name__ == "__main__":
    main()
