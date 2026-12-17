# Android

An NTK program becomes an Android app without changes: the same `main()`, the
same widgets. Android 8 and newer, phones, tablets and Chromebooks.

![NTK's app-library example on Android, light and dark](images/android.png)

## Try it

You need the Android SDK (platform, build-tools, NDK; Android Studio or
`sdkmanager` installs them) and a JDK. NTK looks in `ANDROID_HOME`, then in
`~/Android/Sdk`. It downloads nothing.

Switch on *USB debugging* on the phone (Settings > Developer options), plug it
in, and:

```sh
./ntk android app-notes --run      # build, install, start
./ntk android app-notes            # only build: build/android/app-notes.apk
./ntk android --test               # NTK's tests, there or in an emulator
```

What the program prints is in `adb logcat -s ntk`.

## Your own app

On Android a program is a shared library that Java loads:

```cmake
if(ANDROID)
  add_library(myapp SHARED main.cxx)
else()
  add_executable(myapp main.cxx)
endif()
target_link_libraries(myapp PRIVATE ntk::ntk)
```

Build it with the NDK's CMake toolchain file once per processor, then make the
app:

```sh
scripts/ntk-android.py --id org.example.myapp --name "My App" --icon icon.png \
    --lib arm64-v8a=build-arm64/libmyapp.so --lib x86_64=build-x86_64/libmyapp.so \
    -o myapp.apk
```

`--help` lists the rest: version, permissions, files to bring along, and
`--release --keystore` for a store. Without a key the app is signed with the
debug key, which is fine for your own phone only.

## What is different

- **Windows** with a title bar that can be resized fill the screen. Dialogs are
  centred over the window behind them, and shrink if they can.
  `n_android_fill_screen(false)` switches that off.
- **An app that is too wide** for the phone is drawn smaller until it fits. It
  is better to let it get narrow: `N_Split_View`, `N_Flex`, `size_range()`.
- **Touch:** a finger scrolls what can scroll; a long press opens the context
  menu. A mouse and a keyboard work as on the desktop.
- **Back** closes the open menu, then the window (`NTK_CLOSE`, the window's
  callback).
- **The keyboard** appears when a text field gets the focus, with digits only
  for number fields. The window makes room for it.
- **Files:** `N_Native_File_Chooser` opens Android's picker. The app gets a copy
  of the document; a saved one is passed on to where the user wanted it.
  Folders are chosen with NTK's own file chooser, among the app's files.
- **Settings** (`N_Preferences`) are in the app's private folder.
- **Pictures on the clipboard** stay within the app.
- **Tried on** Android 16, on a phone and in the emulator, not yet on older versions.
- **OpenGL** is OpenGL ES 3: `N_Gl_Window` works with shaders, and NTK widgets can
  be on top of it (example: `./ntk android gl-cube --run`). The old functions such
  as `glBegin()` don't exist there, nor do `gl_draw()` and GLUT. Link `ntk::gl`.
- **No PDF or printing** yet.

## How it works

The code is in `src/drivers/Android/`. `main()` runs in a thread of its own.
Each NTK window draws on a bitmap with Android's `Canvas`; the app's one view
puts them together. Touches and keys come as a queue from Android's thread.
`n_android_env()` and `n_android_activity()` in `<NTK/platform.H>` are for
calling Java yourself.
