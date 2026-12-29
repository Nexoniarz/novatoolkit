# NTK documentation

**Using NTK**
- [Getting started](getting-started.md): build NTK and write the first app
- [Building apps](building-apps.md): lambdas, data views, trees, rich text, dates, languages, actions, background work, touch and pens, 3D
- [Layout](layout.md): rows, columns, forms, and windows that fit their content
- [NUID](nuid.md): the studio for apps, phone layouts and parts of a desktop
- [ReliefUI](relief.md): NTK's look; themes, accents, colour roles, motion, modern widgets
- [Themes](themes.md): a look of your own, from a file or from code
- [Accessibility](accessibility.md): screen readers; names, roles, checklist for new widgets
- [Fitting into the desktop](desktop.md): portal, file dialogs, environment variables
- [Android](android.md): build an app for phones and tablets
- [iOS](ios.md): build an app for iPhones and iPads
- [Names](names.md): how NTK names things, and the FLTK → NTK name map
- [Manual](manual/): full API manual (inherited from FLTK, see note below)

**Working on NTK**
- [Working on NTK](working-on-ntk.md): build, debug, test on X11 and Wayland, commit
- [Project layout](project-layout.md): what lives where

**Direction**
- [Roadmap](roadmap.md): what is done, and ideas for later
- [Decisions](decisions.md): why things are the way they are

**History**
- [upstream-fltk/](upstream-fltk/): FLTK's licence and credits, unchanged

## About the manual

`docs/manual/` is FLTK's API manual with all names converted to NTK names.
The API is the same, so it's accurate for what exists today. Its prose
still describes FLTK in places and some pictures show old names; it's being
rewritten as NTK changes. Build it with `-DNTK_BUILD_HTML_DOCS=ON` (needs Doxygen).

The header files in `include/NTK/` carry the same documentation as comments
and are always current.
