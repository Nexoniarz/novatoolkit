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
cmake --workflow --preset default                             # once: tools for this computer
cmake --preset android
cmake --build --preset android --target app-notes-run        # build, install, start
cmake --build --preset android --target app-notes-apk        # only build/android/arm64-v8a/app-notes.apk
cmake --workflow --preset android-emulator                    # NTK's tests, in an emulator
```

What the program prints is in `adb logcat -s ntk`.

## Your own app

On Android a program is a shared library that Java loads:

```cmake
find_package(NTK REQUIRED CONFIG)
if(ANDROID)
  add_library(myapp SHARED main.cxx)
  ntk_android_app(myapp NAME "My App" ID org.example.myapp ICON icon.png VERSION 1.0)
else()
  add_executable(myapp main.cxx)
endif()
target_link_libraries(myapp PRIVATE ntk::ntk)
```

Configure it with the NDK's toolchain file and an NTK that was built for Android
and installed. Then there are three more targets: `myapp-apk` makes `myapp.apk`,
`myapp-install` puts it on the phone, `myapp-run` starts it, too.

`ntk_android_app()` takes more: `PERMISSIONS`, `ASSETS` (files to bring along),
`LIBS` (the same program for other processors, to go into one app), and `RELEASE`
with `KEYSTORE` for a store. All of it is explained in `cmake/ntk-android.cmake`.
Without a key the app is signed with the debug key, which is fine for your own
phone only.

## What is different

- **Windows** with a title bar that can be resized fill the screen. Dialogs are
  centred over the window behind them, and shrink if they can.
  `n_mobile_fill_screen(false)` switches that off.
- **An app that is too wide** for the phone is drawn smaller until it fits. It
  is better to let it get narrow: `N_Split_View`, `N_Flex`, `size_range()`.
- **Touch:** a finger scrolls what can scroll; a long press opens the context
  menu; two fingers zoom. A stylus tells how hard it presses and how it leans. A
  mouse and a keyboard work as on the desktop.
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
  be on top of it (example: `gl-cube`). The old functions such
  as `glBegin()` don't exist there, nor do `gl_draw()` and GLUT. Link `ntk::gl`.
- **Vulkan:** `N_Vulkan_Window`, the same code as on the desktop. It is built for
  Android, but not tried on a phone yet.
- **No PDF or printing** yet.

## How it works

The code is in `src/drivers/Android/`. `main()` runs in a thread of its own.
Each NTK window draws on a bitmap with Android's `Canvas`; the app's one view
puts them together. Touches and keys come as a queue from Android's thread.
`n_android_env()` and `n_android_activity()` in `<NTK/platform.H>` are for
calling Java yourself.
