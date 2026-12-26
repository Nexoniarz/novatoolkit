# Building apps

The parts that hold an app together, beyond single widgets. They are all
used in one small program: `examples/app-library.cxx`
(`build/bin/examples/app-library`). `app-notes` shows trees, rich text, dates and popovers.

![The example app](images/app-library.png)

## Callbacks: `on()` and `N_Signal`

```cpp
button->on([=] { counter->value(0); });
```

`on()` takes any lambda, in place of `callback()` and `user_data()`. The
widget owns it. The lambda may delete the widget.

A widget has one callback. Where several parts of an app must hear about
something, use an `N_Signal`:

```cpp
N_Signal<int> volume_changed;
volume_changed.connect(label, [=](int v) { show(label, v); });   // ends when label is deleted
volume_changed.emit(11);
```

## Panels: `N_Dock`

![A window with docked panels](images/dock.png)

```cpp
N_Dock *dock = new N_Dock(0, 0, 1200, 800);
dock->center(view);
N_Dock_Panel *objects = new N_Dock_Panel(260, 300, "Objects");
objects->content(tree);
dock->add(objects, NTK_DOCK_RIGHT);
std::string kept = dock->layout();              // the arrangement as text, for next time
```

People drag panels by their titles: to another side, or out into windows of their
own. Example: `relief-dock`.

## Rows that fit: `N_Flex::fit()`

```cpp
row->fit(button);                               // as wide as its label needs, in any language
```

See [Themes](themes.md#sizes-and-layouts).

## Data: `N_Model` and `N_Data_View`

The data is in a model, the view shows it. The view asks only for the rows
on screen, so a million rows open as fast as ten.

```cpp
N_Text_Model files(2);                          // two columns of text
files.add({ "Report.pdf", "12 KB" });

N_Sort_Filter_Model shown(&files);              // sorted and filtered

N_Data_View *view = new N_Data_View(0, 0, 500, 300);
view->column("Name");                           // takes the free width
view->column("Size", 90, NTK_ALIGN_RIGHT);
view->select_mode(N_SELECT_MULTI);
view->model(&shown);

search->on([=, &shown] { shown.search(search->value()); });
view->on([=] { show_details(view->value()); });
view->activated.connect([=](int row) { open(row); });     // double click, Enter
```

- **Your own data:** derive from `N_Model` and answer `rows()` and `text()`.
  After a change call `inserted()`, `removed()`, `updated()` or `reset()`.
- **Sorting:** click a header. Text sorts as people do ("file 9" before
  "file 10"); override `compare()` for dates or sizes.
- **The selection stays with its rows** when rows are added, removed or
  sorted. When selected rows disappear, the callback is called.
- **Rows as the view counts them** are not the source's: use
  `shown.source_row(row)`.
- **Your own cells:** override `N_Data_View::draw_cell()`.
- `N_Browser`, `N_Table` and `N_Tree` still work. Use `N_Tree` for trees and
  `N_Table` for cells that hold widgets or are edited; `N_Data_View` has
  neither yet.

- **Dragging rows:** `files.allow_drag()`. Alt+Up and Alt+Down do the same from
  the keyboard. In a tree rows can go into others. `rearranged` tells when.

### Editing and trees

`allow_edit(column)` on `N_Text_Model` or `N_Tree_Model` lets the user change
cells: double-click or F2, Enter keeps, Escape cancels, Tab goes on. In your own
model, override `editable()` and `set_text()`.

```cpp
N_Tree_Model files;
auto *src = files.add(0, "src");        // 0: at the top
files.add(src, "main.cxx");
files.expand(src, true);
view->model(&files);                    // the same N_Data_View
```

Set `files.load` to add children only when an item is opened.

## Small windows: `N_Popover`, and dates

```cpp
N_Popover *options = new N_Popover(220, 60);
  N_Check_Button *wrap = new N_Check_Button(12, 12, 196, 34, "Wrap lines");
options->end();
button->on([=] { options->popup(button); });   // a click outside or Escape closes it

N_Date_Input *due = new N_Date_Input(10, 10, 160, 40);
due->value(N_Date::today().plus(7));
due->on([=] { save(due->value().text()); });   // "2026-12-22"
```

`N_Calendar` is the month by itself.

## Rich text: `N_Rich_Editor`

```cpp
editor->markdown("# Plan\n\nSome **bold** text.");
bold->on([=] { editor->toggle(N_Rich_Editor::BOLD); });
editor->format_changed.connect([=] { bold->value(editor->has(N_Rich_Editor::BOLD)); });
save(editor->markdown());                      // or html()
```

`editor->table(3, 2)` adds a table (Tab goes from cell to cell, Enter adds a
row), `editor->picture("photo.png", "The harbour")` a picture. Call
`n_register_images()` first, or set `load_image` to get pictures from anywhere
else. Formats are kept when text is copied to other programs and back;
Ctrl+Shift+V pastes plain text. Long text wraps inside its cell.

## Undo: `N_Undo_Stack`

```cpp
N_Undo_Stack history;
history.push("Rename", [=, &files] { files.set(row, 0, name); },    // done now, and by redo
                       [=, &files] { files.set(row, 0, old); });
history.undo_action().add_to(menubar, "&Edit");                      // "Undo Rename", Ctrl+Z
history.changed.connect([&] { save.enabled(!history.clean()); });
```

Call `history.set_clean()` after saving. Text editors have their own undo.

## Languages: `N_Language`

```cpp
N_Language::load("/usr/share/locale", "myapp");   // .../pl/LC_MESSAGES/myapp.mo
button->label(n_tr("Save"));
n_trf(n_trn("%d song", "%d songs", n), n);
```

Make the catalogs with GNU gettext, as for any other program; how is in
`N_Language.H`. Arabic, Hebrew and the like turn the layout around
(`N_Flex`, `N_Grid`, `N_Split_View`, menus, tabs, sliders, data views); for windows with fixed
positions call `N_Language::mirror(window)`. Try it: `LANGUAGE=ar build/bin/examples/app-notes`.
In text the cursor and selection follow mixed left and right writing (Linux/BSD,
with Pango; not on Windows and macOS yet).

## Transparency and blur

```cpp
window.opacity(0.9);                           // all of it
window.background_opacity(0.8);                // only the window's colour (not on Wine)
window.blur_behind(true);                      // where the desktop can
N_Glass *bar = new N_Glass(20, 320, 560, 60);  // blurs the widgets under it, everywhere
```

The example `see-through` shows them. `window.translucent()` tells whether it
works: without a compositor windows stay solid. Desktops that blur are KDE and
Wayland compositors with `ext-background-effect-v1`; Xfce and GNOME don't.

## Touchscreens and pens

Nothing to do for most apps: a finger presses, scrolls what can scroll, and opens
the context menu when it stays. Those who draw, or zoom, can ask for more:

```cpp
int Canvas::handle(int event) {
  switch (event) {
    case NTK_PUSH: case NTK_DRAG:
      if (Ntk::event_pointer() == NTK_POINTER_ERASER) rub_out(Ntk::event_x(), Ntk::event_y());
      else add_point(Ntk::event_x(), Ntk::event_y(), 8 * Ntk::event_pressure());
      return 1;
    case NTK_ZOOM_GESTURE:                       // two fingers; goes to the window first
      zoom *= 1 + Ntk::event_dy() / 1000.;
      return 1;
  }
  return N_Widget::handle(event);
}
```

`event_pointer()` is the mouse, a finger, a pen or its eraser. `event_pressure()` is
0 to 1 (always 1 for a mouse or a finger), `event_tilt_x()` and `event_tilt_y()` are
degrees. Example: `sketch`. It works on Wayland (tablet protocol v2), X11 (XInput 2),
Windows 8 and newer, macOS (pens), Android and iOS.

## 3D: OpenGL, Vulkan, Metal

A window to draw in with the graphics card is a widget like any other, and NTK's
widgets can be on top of it, see-through ones too.

| Class | Link | Where |
|---|---|---|
| `N_Gl_Window` | `ntk::gl` | everywhere but iOS |
| `N_Vulkan_Window` | `ntk::vulkan` | Linux, BSD, Windows, Android |
| `N_Metal_Window` | `ntk::metal` | macOS, iOS |

```cpp
class Scene : public N_Vulkan_Window {
  void setup() override { /* make the pipeline, for render_pass() and samples() */ }
  void cleanup() override { /* destroy it */ }
  void draw() override {
    vkCmdBindPipeline(commands(), VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
    vkCmdDraw(commands(), 3, 1, 0, 0);
    N_Vulkan_Window::draw();                      // the widgets in it
  }
};
```

NTK makes the instance, the device and the pictures, and copes with resizing.
Programs find Vulkan when they start: `N_Vulkan_Window::available()` says whether it
is there. Examples: `gl-cube`, `vulkan-cube`, `metal-cube`.

## Commands: `N_Action`

One command, one object: name, shortcut, state, and what it does.

```cpp
N_Action save("Save", NTK_COMMAND + 's', [&] { save_file(); });
save.bind(save_button);
save.add_to(menubar, "&File");
save.enabled(false);       // button and menu item turn grey, Ctrl+S does nothing
```

`checkable(true)` makes it an on/off command. Every enabled action can also
be found by typing a few letters of its name:

```cpp
N_Action find("Find action", NTK_COMMAND + NTK_SHIFT + 'p', [&] { N_Command_Palette::show(&window); });
```

## Slow work: `N_Task`

Anything that may take longer than a blink goes to another thread; the
result comes back to the main one.

```cpp
N_Task::run([path] { return read_file(path); },              // no widgets here
            [=](std::string text) { editor->insert(text.c_str()); },
            editor);                                          // dropped if the editor is gone
```

Progress: `N_Task::post([=] { bar->value(50); })` from the first function.
`cancel()` drops the result; long work can look at `N_Task::cancelled()`.

## Narrow windows: `N_Split_View`

A sidebar and a page side by side; in a narrow window one at a time, with
Alt+Left or Escape to go back. See `include/NTK/N_Split_View.H`. For rows and
columns that stretch, use `N_Flex` and `N_Grid`.

## Testing an app

NTK's own tests (`tests/`) click and type through `Ntk::handle()` without a
screen. `tests/test.h` is small enough to copy into your project.
