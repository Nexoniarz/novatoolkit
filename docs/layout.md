# Layout

Say what is beside and below what. NTK finds the sizes: from the texts, the font, the language,
the theme and the room on the screen, and again whenever one of them changes.

```cpp
N_Double_Window window(420, 0, _("Rename"));    // 420 wide, or more if a text needs it

N_Column *page = new N_Column;
  page->margin(16);
  new N_Text(_("The new name is used everywhere that this file is linked."));
  N_Input *name = new N_Input(0, 0, 0, 0);
  N_Row *keys = new N_Row;
    keys->space();                              // the keys go to the end
    new N_Button(0, 0, 0, 0, _("Cancel"));
    new N_Return_Button(0, 0, 0, 0, _("Rename"));
  keys->end();
page->end();

window.end();
window.content(page);                           // it fills the window
window.fit();                                   // which is as large as it needs
window.show();
```

Places and sizes given to widgets in a layout don't matter: use zeros.

## What there is

| | |
|---|---|
| `N_Row`, `N_Column` | children beside or below each other, with their natural sizes and the usual gap |
| `N_Grid` with `fit_all()` | names and fields in columns that line up |
| `N_Scroll` with `content()` | one child that may be higher than there is room for |
| `N_Text` | text that wraps, for a sentence or a paragraph |
| `N_Group::content()` | one child that fills a group, a page or a window |
| `N_Window::fit()` | a window as large as its content, at most as large as the screen |

In a row or column:

- `grow(child, weight)`: takes what is left. `space()`: an empty place that does.
- `fixed(child, pixels)`: always that long.
- `across(START, CENTER, END or FILL)`: where children are the other way, for all or for one.
- `wrap(true)`: a row goes on in the next line.
- `gap()`, `margin()`: between and around the children.

`N_Flex` is what both are made of. Its own children share the room evenly unless they `fit()`.

## Windows

`fit()` makes the window follow its content: a label that gets longer, or a part that is shown,
makes it larger. It never gets larger than the screen's work area. What is too much then has to be
in an `N_Scroll`, which gets as low as needed, so that the keys below it stay in reach:

```cpp
page->grow(scroll);
```

`fit(N_Window::FIT_FIRST)` is for main windows: they start with the size that they need, people
can resize them, and the least size is what the content can do with. An `N_Popover` with a
`content()` fits by itself.

## Widgets of your own

A layout asks four questions. All have an answer already, from the label and the box:

| Function | Question |
|---|---|
| `natural_size(w, h)` | how large do you want to be? |
| `height_for(w)` | how high, if you are this wide? |
| `least_width()` | how narrow can you get without losing something? |
| `least_height(w)` | and how low, at this width? |

Override what is different, and call `size_changed()` when an answer changes: `label()`,
`labelsize()`, `image()`, `show()` and `hide()` do that already. The layouts around the widget are
then done once, before the next drawing, however many changes there were.

A widget without a label, such as a picture that you draw, has the size that it was made with.
