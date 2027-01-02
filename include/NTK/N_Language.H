//
// N_Language: translations and writing direction.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

/** \file N_Language.H
  Translations from GNU gettext catalogs (.mo files), without needing the
  gettext library.

  \code
  int main() {
    N_Language::load("/usr/share/locale", "myapp");   // .../pl/LC_MESSAGES/myapp.mo
    N_Button save(10, 10, 90, 36, n_tr("Save"));
    status->copy_label(n_trf(n_trn("%d song", "%d songs", n), n).c_str());
  \endcode

  Mark every text with n_tr(), n_trn() or n_trc(). Then make the catalogs
  with the usual gettext tools:
  \code
  xgettext -k -kn_tr -kn_trn:1,2 -kn_trc:1c,2 --from-code=UTF-8 -o myapp.pot *.cxx
  msginit -l pl -i myapp.pot -o pl.po         # translate pl.po, then
  msgfmt pl.po -o pl/LC_MESSAGES/myapp.mo
  \endcode

  The language is the desktop's (LANGUAGE, LC_ALL, LC_MESSAGES, LANG), unless
  you choose one with use(). In a right-to-left language, rtl() turns on and
  widgets mirror themselves: see rtl().
*/

#ifndef N_Language_H
#define N_Language_H

#include "N_Signal.H"
#include <string>

class N_Group;

class NTK_EXPORT N_Language {
public:
  /** Reads \p dir/LANG/LC_MESSAGES/\p domain.mo for the current language. For
    "pt_BR" it tries pt_BR, then pt. Several domains may be loaded; the last
    one that has a text wins. Remembers the place, so use() can change the
    language later. Returns false if there is no catalog (the texts then
    stay as they are in the program). */
  static bool load(const char *dir, const char *domain);

  /** Switches to a language ("pl", "pt_BR"); 0: the desktop's. Reads the
    catalogs again and emits \ref changed. Texts that widgets already show
    stay, so set them again in a listener. */
  static void use(const char *code);
  /** The current language, like "pl" or "pt_BR"; "en" if none is set. */
  static const char *code();

  /** The translation of \p text, or \p text itself. The result stays valid
    until the program ends: widgets may keep the pointer. */
  static const char *find(const char *context, const char *text);
  /** The translation for \p n things; \p one and \p many are the English forms. */
  static const char *find_plural(const char *one, const char *many, unsigned long n);

  /** True if the interface runs from right to left (Arabic, Hebrew, Persian...).
    Then N_Flex rows, N_Grid, N_Split_View, N_Nav, N_Data_View, N_Tabs, menus,
    menu bars, choices, check boxes, sliders, progress bars, search fields and
    labels are mirrored. Text fields and editors put right-to-left text at the
    right in any language, and the arrow keys move as it looks (Linux/BSD, with
    Pango). Widgets that you place by
    hand stay where they are: use mirror(). */
  static bool rtl();
  /** Sets the direction: 1 right to left, 0 left to right, -1 (default)
    as the language needs. */
  static void rtl(int on);
  /** Swaps left and right for the children of \p g, all the way down, except
    in containers that mirror themselves. Call it once, after building a
    window with fixed positions, if rtl() is on. */
  static void mirror(N_Group *g);

  /** The language or the direction changed. */
  static N_Signal<> &changed();

  /** Reads a catalog from memory, as load() does from a file. */
  static bool load_data(const void *mo, size_t size);
};

/** The translation of a text. */
inline const char *n_tr(const char *text) { return N_Language::find(0, text); }
/** The translation of a text that needs a context: n_trc("menu", "Open") and
  n_trc("door", "Open") may differ. */
inline const char *n_trc(const char *context, const char *text) { return N_Language::find(context, text); }
/** The translation for a number of things: n_trn("%d file", "%d files", n). */
inline const char *n_trn(const char *one, const char *many, unsigned long n) { return N_Language::find_plural(one, many, n); }
/** printf() into a std::string, for translated formats. */
NTK_EXPORT std::string n_trf(const char *format, ...);

#endif // N_Language_H
