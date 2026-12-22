# NUID, the studio

NUID draws interfaces and writes the C++ for them: apps for computers, phones and
tablets, and parts of a desktop such as panels and launchers. It grew out of FLTK's
FLUID and opens its `.fl` files.

```sh
build/bin/nuid                 # the studio
build/bin/nuid app.fl          # open a design
build/bin/nuid -c app.fl       # only write app.cxx and app.h
```

![NUID: widgets at the left, the design in the middle, properties at the right](images/nuid.png)

## The window

- **Start page:** choose what it will be. Every starting point is a finished layout to
  change. `File > New` comes back to it.
- **Widgets** (top left): click one to add it where there is room, or drag it to its
  place. Alt+B finds one by name.
- **Outline** (bottom left): everything in the design. Drag to move things into other
  groups; Enter edits functions and code.
- **Design** (middle): the real widgets. Drag them and their handles; Escape selects the
  group around. Drag a window's right or lower edge, or right-click its title for the
  sizes of phones, tablets and computers.
- **Properties** (right): of what is selected. *Look* on the Style tab makes a button
  the main action, quiet, or dangerous, in colours that follow the theme.
- **Code** (Alt+C): the C++ as it will be written, at the line of the selected widget.
- **Preview** (F5): the design at work, as a phone, tablet and laptop side by side, turned,
  light or dark. Drag its edge to see every size between.
- **Write code** (top right) writes the `.cxx` and `.h`. CMake can do that during the
  build:

```cmake
ntk_run_nuid(GENERATED "app.fl")               # app.cxx goes into GENERATED
add_executable(app main.cxx ${GENERATED})
target_include_directories(app PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(app PRIVATE ntk::ntk)
```

## One design for every size

A design only follows its window if something in it is *Resizable*. Put rows and columns
in **Flex**, and tables of fields in **Grid**. **Split view** shows a sidebar beside a page, and
one of them at a time when there is no room for both: its first child is the sidebar, its
second one the page. `Layout > Presets > Touch` makes what you add big enough for fingers.

NUID designs; the packages for phones are made by CMake: see [Android](android.md) and
[iOS](ios.md).

## Parts of a desktop

**Shell window** is a window of the desktop itself: a panel, dock, launcher, notification,
wallpaper or lock screen. The *Desktop* tab says at which edges it is, how much room other
windows leave for it, and whether it gets the keyboard. In code it is `N_Shell_Window`, see
[Fitting into the desktop](desktop.md#panels-docks-launchers).

A *lock screen* made this way covers everything and takes the keys, but it is no security:
if the program crashes, the screen is open. Real ones need the compositor's lock protocol.
