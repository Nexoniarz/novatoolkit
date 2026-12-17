# iOS

An NTK program becomes an iPhone or iPad app without changes: the same `main()`,
the same widgets. iOS 15 and newer.

![NTK's app-library example on iOS, light and dark](images/ios.png)

You need a Mac with Xcode: Apple allows no other way.

## Try it in the simulator

```sh
cmake -S . -B build-ios -G Ninja -DCMAKE_SYSTEM_NAME=iOS \
    -DCMAKE_OSX_SYSROOT=iphonesimulator -DCMAKE_OSX_ARCHITECTURES=arm64 \
    -DCMAKE_OSX_DEPLOYMENT_TARGET=15.0 -DNTK_BUILD_EXAMPLES=ON -DNTK_BUILD_UNIT_TESTS=ON
cmake --build build-ios
scripts/test-ios.sh build-ios app-notes     # NTK's tests, then two pictures of app-notes
```

An example goes into a simulator that is open like this:

```sh
xcrun simctl install booted $(find build-ios -name app-notes.app)
xcrun simctl launch --console-pty booted org.novatoolkit.app-notes
```

## Your own app

```cmake
find_package(NTK REQUIRED CONFIG)
add_executable(myapp main.cxx)
target_link_libraries(myapp PRIVATE ntk::ntk)
if(IOS)
  ntk_ios_app(myapp NAME "My App" ID org.example.myapp VERSION 1.0)
endif()
```

`ntk_ios_app()` makes the bundle, with Mona Sans in it. For a real phone, and
for the App Store, let CMake write an Xcode project (`-G Xcode`, without
`CMAKE_OSX_SYSROOT`), choose your team there and press Run: an app for a phone
has to be signed. Icons and the texts for permissions are added there, too.

## What is different

- **Windows** with a title bar that can be resized fill the screen. Dialogs are
  centred over the window behind them. `n_mobile_fill_screen(false)` switches
  that off.
- **An app that is too wide** for the phone is drawn smaller until it fits. It
  is better to let it get narrow: `N_Split_View`, `N_Flex`, `size_range()`.
- **Touch:** a finger scrolls what can scroll; a long press opens the context
  menu. A mouse, a trackpad and a keyboard work as on the desktop.
- **There is no Back.** A window that fills the screen needs its own way out.
- **The keyboard** appears when a text field gets the focus. Suggestions,
  dictation and autocorrect work; fields of several lines have a Done button
  above it.
- **Shortcuts** use Command, as on macOS (`NTK_COMMAND`).
- **Files:** `N_Native_File_Chooser` opens the Files app's picker, and the app
  gets a copy. To save, NTK's own file chooser asks for a name in the app's
  Documents folder, which the Files app shows.
- **Settings** (`N_Preferences`) are in the app's private folder.
- **VoiceOver** reads every widget; see [accessibility](accessibility.md).
- **No OpenGL** (Apple is dropping it there), no printing.
- **Leaving:** when `main()` returns, the app ends. Apple doesn't want a Quit
  button in apps for its store.

## How it works

The code is in `src/drivers/UIKit/`; what it shares with Android is in
`src/drivers/Mobile/`, and the drawing is macOS's `Quartz/`. UIKit has the
program's first thread and `main()` gets another one, so that `Ntk::run()` and
modal dialogs may wait. Each NTK window is a layer of the app's one view.

`n_ios_controller()` in `<NTK/platform.H>` is the app's `UIViewController`, for
calling UIKit yourself, in UIKit's thread:

```objc
dispatch_async(dispatch_get_main_queue(), ^{
  UIViewController *c = (__bridge UIViewController *)n_ios_controller();
  // ...
});
```
