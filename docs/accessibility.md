# Accessibility

NTK apps work with screen readers, braille displays, voice control and
accessibility test tools. Every widget is shown to them with:

- a **role**: button, check box, switch, slider, text field, list…
- a **name**: what is read out ("Save", "Volume")
- its **state**: checked, focused, disabled, selected, busy…
- its **value** for sliders, spinners and progress bars, with min and max
- its **text** for fields and combo boxes (password fields read as dots)
- **actions**: press a button, toggle a switch, pick a list item or a tab

Focus, checking, value and text changes are announced as they happen.

## You mostly do nothing

NTK works all of this out from the widgets themselves:

| Widget | Read as | Name from |
|---|---|---|
| `N_Button`, `N_Return_Button` | push button (default) | label |
| `N_Toggle_Button`, `N_Chip` | toggle button | label |
| `N_Check_Button` | check box | label |
| `N_Round_Button`, radio buttons | radio button | label |
| `N_Switch`, `N_Light_Button` | switch | label |
| `N_Input`, `N_Search_Input` | text field | label, else placeholder |
| `N_Secret_Input` | password text | label |
| `N_Text_Editor`, multiline input | text | label |
| `N_Slider`, `N_Scrollbar`, `N_Dial` | slider, scroll bar, dial | label |
| `N_Counter`, `N_Spinner`, `N_Value_Input` | spin button | label |
| `N_Progress` | progress bar (busy when indeterminate) | label |
| `N_Choice` | combo box | label |
| `N_Browser`, `N_Nav` | list, with list items | label |
| `N_Data_View` | list; tree; table if it has more than one column | label |
| `N_Table` | table, with its cells | label |
| `N_Tree` | tree, with levels, open or closed | label |
| Menus | menu bar, menus and their items while they are open | the items |
| `N_Tabs` | page tab list, page tabs | each page's label |
| `N_Card` | grouping | label |
| `N_Avatar` | image | the person's name |
| A box with text | label; heading when the text is 20px or bigger | its text |

Labels are read without their `&` shortcut marks. A field, list or bar
without a label of its own is named by the text right before it, the way
people read it. Tooltips become descriptions.

## When you need to say more

A button that only shows an icon has nothing to read out. Name it:

```cpp
#include <NTK/N_Accessible.H>

N_Accessible::name(back, "Back");
N_Accessible::description(search, "Searches all mail");
N_Accessible::role(title, N_ROLE_HEADING);
N_Accessible::role(decoration, N_ROLE_NONE);     // hide it
```

A table you draw yourself is read too: NTK notes the text that `draw_cell()`
draws. If a cell shows a picture, or draws only a part, override
`N_Table::cell_text()`.

Own widgets: set the role that matches what it does, and call
`N_Accessible::changed(w)` when its name changes in a way NTK can't see.
The full API (roles, states, values, text, items) is in
`include/NTK/N_Accessible.H`.

## Keyboard, contrast and text size

- **Tab** goes through the widgets, **F10** or Alt and a letter open the menu bar.
  The ring shows only after keyboard use. In an `N_Scroll` the widget with the
  focus comes into view.
- **High contrast** is followed from the desktop, or `NTK_RELIEF_CONTRAST=1`.
- **Larger text**: the desktop's setting makes the whole interface larger, so
  that text still fits. Ctrl and + or - do the same in one app.

## Checklist for new widgets

- It has a role, and a name when it is something you use.
- Everything it does can be done with the keyboard, and focus shows (use
  `N_Relief::focus_visible()` to draw the ring).
- It uses ReliefUI role colours, so high contrast and dark mode work.
- Its motion goes through `N_Motion`, so reduced motion turns it off.
- It reads correctly in the AT-SPI test below.

## Platforms

| Platform | Status |
|---|---|
| Linux, BSD | **AT-SPI2** (Orca, Accerciser, dogtail, …) |
| Windows | **UI Automation** (Narrator, NVDA). Tested on a real Windows, heard with Narrator |
| macOS | **NSAccessibility** (VoiceOver). Tested on a real Mac with a test client |
| Android | Accessibility nodes. Heard with **TalkBack** on a phone with Android 16 |
| iOS | **UIAccessibility** (VoiceOver). Tested in the simulator with a test client |

To hear it yourself, start the example `screen-reader-check`: one window with the
usual widgets, and a box that says what the screen reader should read. It runs
everywhere (`build/bin/examples/`; on a phone, the target `screen-reader-check-run`).

On Linux NTK switches accessibility on by itself when assistive technology
runs (also when it starts after the app), and costs nothing otherwise.
`NTK_A11Y=1` forces it on (handy for test tools), `NTK_A11Y=0` keeps it off.
It needs D-Bus at build time (`dbus` in the dev shell).

On Windows it starts when a screen reader asks a window; `NTK_A11Y=0` keeps it
off there, too. Lines are read up to their newline, not as they are wrapped.

## Trying it

With Orca: start Orca (Super+Alt+S on GNOME), then any NTK app. Or look at
the tree with Accerciser:

```sh
NTK_A11Y=1 build/bin/examples/relief-widgets &
nix run nixpkgs#accerciser
```
