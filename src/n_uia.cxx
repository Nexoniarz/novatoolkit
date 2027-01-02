//
// Accessibility on Windows: a UI Automation provider.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// Narrator, NVDA and test tools ask a window for its objects with
// WM_GETOBJECT. Each widget (and each item of a list) is answered for by a
// Provider; what a widget is comes from N_Accessible, like on Linux.
// Lines of text end at newlines here, not where the widget wraps them.
//
// uiautomationcore.dll is loaded when it is needed. NTK_A11Y=0 keeps all of
// this off.
//

#include <config.h>

#ifdef _WIN32

#ifndef _WIN32_WINNT
#  define _WIN32_WINNT 0x0601
#endif
#include <windows.h>
#include <ole2.h>
#include <uiautomationcore.h>

#include "n_a11y.h"
#include <NTK/N_Accessible.H>
#include <NTK/Ntk.H>
#include <NTK/N_Group.H>
#include <NTK/N_Input_.H>
#include <NTK/N_Text_Display.H>
#include <NTK/N_Window.H>
#include <NTK/n_utf8.h>
#include <NTK/platform.H>
#include <map>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <vector>

// UI Automation's numbers (uiautomationclient.h). Not all SDKs have all of them.
enum {
  P_Invoke = 10000, P_Selection = 10001, P_Value = 10002, P_RangeValue = 10003, P_SelectionItem = 10010,
  P_Text = 10014, P_Toggle = 10015, P_ExpandCollapse = 10005, P_Grid = 10006, P_GridItem = 10007
};
enum {
  E_TextSelectionChanged = 20014, E_TextChanged = 20015, E_FocusChanged = 20005, E_ElementSelected = 20012,
  E_StructureChanged = 20002, E_MenuOpened = 20003, E_MenuClosed = 20007, E_LiveRegionChanged = 20024
};
enum {
  PR_ControlType = 30003, PR_LocalizedControlType = 30004, PR_Name = 30005, PR_HasKeyboardFocus = 30008,
  PR_IsKeyboardFocusable = 30009, PR_IsEnabled = 30010, PR_AutomationId = 30011, PR_ClassName = 30012,
  PR_HelpText = 30013, PR_IsControlElement = 30016, PR_IsContentElement = 30017, PR_IsPassword = 30019,
  PR_IsOffscreen = 30022, PR_Orientation = 30023, PR_FrameworkId = 30024, PR_ValueValue = 30045,
  PR_RangeValueValue = 30047, PR_IsSelected = 30079, PR_ToggleState = 30086, PR_LiveSetting = 30135,
  PR_HeadingLevel = 30173, PR_Level = 30154, PR_ExpandState = 30070, PR_IsDialog = 30174
};
enum {
  C_Button = 50000, C_CheckBox = 50002, C_ComboBox = 50003, C_Edit = 50004, C_Image = 50006, C_ListItem = 50007,
  C_List = 50008, C_Menu = 50009, C_MenuBar = 50010, C_MenuItem = 50011, C_ProgressBar = 50012, C_RadioButton = 50013,
  C_ScrollBar = 50014, C_Slider = 50015, C_Spinner = 50016, C_StatusBar = 50017, C_Tab = 50018, C_TabItem = 50019,
  C_Text = 50020, C_ToolBar = 50021, C_ToolTip = 50022, C_Tree = 50023, C_Custom = 50025, C_Group = 50026,
  C_Document = 50030, C_Window = 50032, C_Pane = 50033, C_Table = 50036, C_Separator = 50038, C_TreeItem = 50024, C_DataItem = 50029
};
static const int HEADING_LEVEL_1 = 80051;
static const HRESULT GONE = (HRESULT)0x80040201L;           // UIA_E_ELEMENTNOTAVAILABLE
static const HRESULT DISABLED = (HRESULT)0x80040200L;       // UIA_E_ELEMENTNOTENABLED
static const HRESULT NOT_NOW = (HRESULT)0x80131509L;        // UIA_E_INVALIDOPERATION

// ------------------------------------------------------------------ the system's part

static struct {
  LRESULT (WINAPI *ReturnProvider)(HWND, WPARAM, LPARAM, IRawElementProviderSimple *);
  HRESULT (WINAPI *HostProvider)(HWND, IRawElementProviderSimple **);
  HRESULT (WINAPI *RaiseEvent)(IRawElementProviderSimple *, int);
  HRESULT (WINAPI *RaiseChanged)(IRawElementProviderSimple *, int, VARIANT, VARIANT);
  BOOL (WINAPI *Listening)();
  HRESULT (WINAPI *NotSupported)(IUnknown **);
  HRESULT (WINAPI *Notify)(IRawElementProviderSimple *, int kind, int processing, BSTR text, BSTR id);   // Windows 10
} uia;

static bool load() {
  static int state = 0;
  if (state) return state > 0;
  state = -1;
  HMODULE m = LoadLibraryW(L"uiautomationcore.dll");
  if (!m) return false;
  #define GET(field, name) (*(void **)&uia.field = (void *)GetProcAddress(m, name))
  if (!GET(ReturnProvider, "UiaReturnRawElementProvider") || !GET(HostProvider, "UiaHostProviderFromHwnd") ||
      !GET(RaiseEvent, "UiaRaiseAutomationEvent") || !GET(RaiseChanged, "UiaRaiseAutomationPropertyChangedEvent") ||
      !GET(Listening, "UiaClientsAreListening")) return false;
  GET(NotSupported, "UiaGetReservedNotSupportedValue");     // may be missing
  GET(Notify, "UiaRaiseNotificationEvent");
  #undef GET
  state = 1;
  return true;
}

static bool switched_off() {
  const char *e = getenv("NTK_A11Y");
  return e && !strcmp(e, "0");
}

// ------------------------------------------------------------------ helpers

static std::wstring wide(const char *s) {
  unsigned n = (unsigned)strlen(s);
  std::wstring w(n + 1, 0);                     // never more units than bytes
  w.resize(n_utf8toUtf16(s, n, (unsigned short *)&w[0], n + 1));
  return w;
}

static std::string narrow(const wchar_t *s, size_t n) {
  std::string t(n * 4 + 1, 0);
  t.resize(n_utf8fromwc(&t[0], (unsigned)t.size(), s, (unsigned)n));
  return t;
}

static void put(VARIANT *v, const char *s) { v->vt = VT_BSTR; v->bstrVal = SysAllocString(wide(s).c_str()); }
static void put(VARIANT *v, int i) { v->vt = VT_I4; v->lVal = i; }
static void put(VARIANT *v, bool b) { v->vt = VT_BOOL; v->boolVal = b ? VARIANT_TRUE : VARIANT_FALSE; }
static void put(VARIANT *v, double d) { v->vt = VT_R8; v->dblVal = d; }

static bool is_item_role(N_Role r) { return r == N_ROLE_TAB || r == N_ROLE_RADIO_BUTTON; }

static N_Window *window_of(N_Widget *w) { return w->as_window() ? w->as_window() : w->window(); }

// On the screen, in its pixels. False if it isn't there.
static bool screen_box(N_Widget *w, int item, UiaRect &r) {
  r.left = r.top = r.width = r.height = 0;
  N_Window *win = window_of(w);
  if (!win || !win->shown() || !w->visible_r()) return false;
  int X = 0, Y = 0, W = w->w(), H = w->h();
  if (item >= 0) { if (!N_Accessible::item_box(w, item, X, Y, W, H)) return false; }
  else if (!w->as_window()) { X = w->x(); Y = w->y(); }
  POINT p = { 0, 0 };
  ClientToScreen(n_xid(win), &p);
  double s = Ntk::screen_scale(win->top_window()->screen_num());
  r.left = p.x + X * s;
  r.top = p.y + Y * s;
  r.width = W * s;
  r.height = H * s;
  return true;
}

static SAFEARRAY *array_of(IUnknown *one) {     // takes the reference; 0: an empty array
  SAFEARRAY *a = SafeArrayCreateVector(VT_UNKNOWN, 0, one ? 1 : 0);
  LONG i = 0;
  if (one) { if (a) SafeArrayPutElement(a, &i, one); one->Release(); }
  return a;
}

// ------------------------------------------------------------------ text

// What a range needs to know about a text: UTF-16 for the outside, as it is now.
static std::wstring text_of(N_Widget *w) {
  char *t = N_Accessible::text(w);
  std::wstring s = wide(t);
  free(t);
  return s;
}

static int units(const std::wstring &s, int chars) {        // characters to UTF-16 units
  int i = 0;
  while (chars-- > 0 && i < (int)s.size()) i += (s[i] >= 0xd800 && s[i] < 0xdc00 && i + 1 < (int)s.size()) ? 2 : 1;
  return i;
}

static int bytes(const std::wstring &s, int at) { return (int)narrow(s.c_str(), at).size(); }
static int units_at_byte(const char *utf8, int byte) { return (int)wide(std::string(utf8, byte).c_str()).size(); }

static void selection_of(N_Widget *w, const std::wstring &s, int &from, int &to) {
  from = to = units(s, N_Accessible::caret(w));
  if (N_Input_ *in = dynamic_cast<N_Input_ *>(w)) {
    int a = in->insert_position(), b = in->mark();
    if (a > b) { int t = a; a = b; b = t; }
    std::string v(in->value() ? in->value() : "");
    if (a != b && b <= (int)v.size()) { from = units_at_byte(v.c_str(), a); to = units_at_byte(v.c_str(), b); }
  } else if (N_Text_Display *d = dynamic_cast<N_Text_Display *>(w)) {
    int a, b;
    if (d->buffer() && d->buffer()->selection_position(&a, &b) && a != b) {
      char *t = d->buffer()->text();
      from = units_at_byte(t, a);
      to = units_at_byte(t, b);
      free(t);
    }
  }
}

static bool can_read(N_Widget *w) {             // has a text pattern
  return N_Accessible::has_text(w) && (dynamic_cast<N_Input_ *>(w) || dynamic_cast<N_Text_Display *>(w)) &&
         N_Accessible::role(w) != N_ROLE_PASSWORD_FIELD;
}

static bool word_char(wchar_t c) { return c == '_' || c > 127 || iswalnum(c); }

// Whether a unit starts at i.
static bool starts(const std::wstring &s, int i, TextUnit u) {
  int n = (int)s.size();
  if (i <= 0 || i >= n) return true;
  switch (u) {
    case TextUnit_Character: return !(s[i] >= 0xdc00 && s[i] < 0xe000);
    case TextUnit_Word:                         // a word has the spaces after it
      return s[i] == '\n' || s[i - 1] == '\n' || (s[i] != ' ' && s[i] != '\t' && (word_char(s[i]) != word_char(s[i - 1]) || !word_char(s[i])));
    case TextUnit_Line: case TextUnit_Paragraph: return s[i - 1] == '\n';
    default: return false;                      // the whole text
  }
}
static int next_start(const std::wstring &s, int i, TextUnit u) {
  if (i < (int)s.size()) do i++; while (!starts(s, i, u));
  return i;
}
static int prev_start(const std::wstring &s, int i, TextUnit u) {
  if (i > 0) do i--; while (!starts(s, i, u));
  return i;
}

// ------------------------------------------------------------------ providers

static std::map<N_Widget *, int> &ids = *new std::map<N_Widget *, int>; // a number for each widget that was asked about; never destroyed, as widgets kept in statics are deleted after it
static int next_id = 1;

static int id_of(N_Widget *w) {
  int &id = ids[w];
  if (!id) id = next_id++;
  return id;
}

class Provider : public IRawElementProviderSimple, public IRawElementProviderFragment,
                 public IRawElementProviderFragmentRoot, public IInvokeProvider, public IToggleProvider,
                 public IValueProvider, public IRangeValueProvider, public ISelectionProvider,
                 public ISelectionItemProvider, public IExpandCollapseProvider, public IGridProvider,
                 public IGridItemProvider {
  LONG refs;
public:
  N_Widget *w;                                  // 0: it was deleted
  const int item, id;                           // item: -1 is the widget itself
  Provider *next;                               // all there are
  static Provider *first;

  Provider(N_Widget *widget, int i) : refs(1), w(widget), item(i), id(id_of(widget)), next(first) { first = this; }
  virtual ~Provider() {
    for (Provider **p = &first; *p; p = &(*p)->next) if (*p == this) { *p = next; break; }
  }
  bool ok() const { return w && (item < 0 || item < N_Accessible::items(w)); }
  bool is_root() const { return w && item < 0 && w->as_window() && !w->parent(); }
  N_Role role() const { return item >= 0 ? N_Accessible::item_role(w, item) : N_Accessible::role(w); }
  unsigned state() const { return item >= 0 ? N_Accessible::item_state(w, item) : N_Accessible::state(w); }

  // IUnknown
  HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void **out) override {
    if (!out) return E_POINTER;
    *out = 0;
    if (iid == __uuidof(IUnknown) || iid == __uuidof(IRawElementProviderSimple)) *out = static_cast<IRawElementProviderSimple *>(this);
    else if (iid == __uuidof(IRawElementProviderFragment)) *out = static_cast<IRawElementProviderFragment *>(this);
    else if (iid == __uuidof(IRawElementProviderFragmentRoot)) { if (is_root()) *out = static_cast<IRawElementProviderFragmentRoot *>(this); }
    else if (iid == __uuidof(IInvokeProvider)) *out = static_cast<IInvokeProvider *>(this);
    else if (iid == __uuidof(IToggleProvider)) *out = static_cast<IToggleProvider *>(this);
    else if (iid == __uuidof(IValueProvider)) *out = static_cast<IValueProvider *>(this);
    else if (iid == __uuidof(IRangeValueProvider)) *out = static_cast<IRangeValueProvider *>(this);
    else if (iid == __uuidof(ISelectionProvider)) *out = static_cast<ISelectionProvider *>(this);
    else if (iid == __uuidof(ISelectionItemProvider)) *out = static_cast<ISelectionItemProvider *>(this);
    else if (iid == __uuidof(IExpandCollapseProvider)) *out = static_cast<IExpandCollapseProvider *>(this);
    else if (iid == __uuidof(IGridProvider)) *out = static_cast<IGridProvider *>(this);
    else if (iid == __uuidof(IGridItemProvider)) *out = static_cast<IGridItemProvider *>(this);
    if (!*out) return E_NOINTERFACE;
    AddRef();
    return S_OK;
  }
  ULONG STDMETHODCALLTYPE AddRef() override { return InterlockedIncrement(&refs); }
  ULONG STDMETHODCALLTYPE Release() override {
    LONG n = InterlockedDecrement(&refs);
    if (!n) delete this;
    return n;
  }

  // IRawElementProviderSimple. COM threading: all calls come in the main thread.
  HRESULT STDMETHODCALLTYPE get_ProviderOptions(ProviderOptions *out) override {
    *out = (ProviderOptions)(ProviderOptions_ServerSideProvider | 0x20 /* UseComThreading */);
    return S_OK;
  }
  bool supports(int pattern) const {
    N_Role r = role();
    if (item >= 0) {
      bool menu = r == N_ROLE_MENU_ITEM || r == N_ROLE_MENU;
      switch (pattern) {
        case P_SelectionItem: return !menu;
        case P_Invoke: return r == N_ROLE_MENU_ITEM;
        case P_Toggle: return menu && (state() & N_A11Y_CHECKABLE);
        case P_ExpandCollapse: return r == N_ROLE_MENU || (state() & N_A11Y_EXPANDABLE);
        case P_GridItem: return r == N_ROLE_TABLE_CELL;
      }
      return false;
    }
    bool toggles = r == N_ROLE_CHECK_BOX || r == N_ROLE_SWITCH || r == N_ROLE_TOGGLE_BUTTON;
    switch (pattern) {
      case P_Invoke: return r == N_ROLE_BUTTON && N_Accessible::action_name(w, 0)[0];
      case P_Toggle: return toggles;
      case P_Value: return N_Accessible::has_text(w);
      case P_RangeValue: return N_Accessible::has_value(w) && !(N_Accessible::state(w) & N_A11Y_BUSY);
      case P_Selection: return (N_Accessible::items(w) > 0 && r != N_ROLE_MENU && r != N_ROLE_MENU_BAR) || r == N_ROLE_TAB_LIST;
      case P_Grid: return N_Accessible::columns(w) > 0;
      case P_SelectionItem: return is_item_role(r);
      case P_Text: return can_read(w);
    }
    return false;
  }
  HRESULT STDMETHODCALLTYPE GetPatternProvider(PATTERNID pattern, IUnknown **out) override;
  HRESULT STDMETHODCALLTYPE GetPropertyValue(PROPERTYID p, VARIANT *v) override;
  HRESULT STDMETHODCALLTYPE get_HostRawElementProvider(IRawElementProviderSimple **out) override {
    *out = 0;
    return is_root() && w->as_window()->shown() ? uia.HostProvider(n_xid(w->as_window()), out) : S_OK;
  }

  // IRawElementProviderFragment
  HRESULT STDMETHODCALLTYPE Navigate(NavigateDirection d, IRawElementProviderFragment **out) override;
  HRESULT STDMETHODCALLTYPE GetRuntimeId(SAFEARRAY **out) override {
    *out = 0;
    if (is_root()) return S_OK;                 // the window's own
    int n[3] = { 3 /* UiaAppendRuntimeId */, id, item };
    *out = SafeArrayCreateVector(VT_I4, 0, 3);
    for (LONG i = 0; *out && i < 3; i++) SafeArrayPutElement(*out, &i, &n[i]);
    return S_OK;
  }
  HRESULT STDMETHODCALLTYPE get_BoundingRectangle(UiaRect *out) override {
    if (!ok()) return GONE;
    screen_box(w, item, *out);
    return S_OK;
  }
  HRESULT STDMETHODCALLTYPE GetEmbeddedFragmentRoots(SAFEARRAY **out) override { *out = 0; return S_OK; }
  HRESULT STDMETHODCALLTYPE SetFocus() override {
    if (!ok()) return GONE;
    if (item < 0) { w->take_focus(); return S_OK; }
    w->take_focus();
    return Select();
  }
  HRESULT STDMETHODCALLTYPE get_FragmentRoot(IRawElementProviderFragmentRoot **out) override;

  // IRawElementProviderFragmentRoot
  HRESULT STDMETHODCALLTYPE ElementProviderFromPoint(double x, double y, IRawElementProviderFragment **out) override;
  HRESULT STDMETHODCALLTYPE GetFocus(IRawElementProviderFragment **out) override;

  // IInvokeProvider, IToggleProvider. A callback may open a dialog, and the caller
  // must not wait for that: it is done from the event loop.
  HRESULT act() {
    if (!ok()) return GONE;
    if (item >= 0) return Select();
    if (!N_Accessible::actions(w)) return DISABLED;
    AddRef();
    Ntk::add_timeout(0, [](void *v) {
      Provider *p = (Provider *)v;
      if (p->ok()) N_Accessible::do_action(p->w, 0);
      p->Release();
    }, this);
    return S_OK;
  }
  HRESULT STDMETHODCALLTYPE Invoke() override { return act(); }
  HRESULT STDMETHODCALLTYPE Toggle() override { return act(); }
  HRESULT STDMETHODCALLTYPE get_ToggleState(enum ToggleState *out) override {
    if (!ok()) return GONE;
    *out = state() & N_A11Y_CHECKED ? ToggleState_On : ToggleState_Off;
    return S_OK;
  }

  // IValueProvider
  HRESULT STDMETHODCALLTYPE SetValue(LPCWSTR val) override {
    if (!ok()) return GONE;
    if (!w->active_r()) return DISABLED;
    std::string t = val ? narrow(val, wcslen(val)) : "";
    if (N_Input_ *in = dynamic_cast<N_Input_ *>(w)) {
      if (in->readonly()) return NOT_NOW;
      in->value(t.c_str());
      in->set_changed();
      in->do_callback(NTK_REASON_CHANGED);
      return S_OK;
    }
    if (N_Text_Display *d = dynamic_cast<N_Text_Display *>(w)) {
      if (!(N_Accessible::state(w) & N_A11Y_EDITABLE) || !d->buffer()) return NOT_NOW;
      d->buffer()->text(t.c_str());
      d->set_changed();
      d->do_callback(NTK_REASON_CHANGED);
      return S_OK;
    }
    return NOT_NOW;
  }
  HRESULT STDMETHODCALLTYPE get_Value(BSTR *out) override {
    *out = 0;
    if (!ok()) return GONE;
    *out = SysAllocString(text_of(w).c_str());
    return S_OK;
  }
  HRESULT STDMETHODCALLTYPE get_IsReadOnly(BOOL *out) override {       // IRangeValueProvider's, too
    if (!ok()) return GONE;
    if (N_Accessible::has_text(w)) *out = !(N_Accessible::state(w) & N_A11Y_EDITABLE);
    else *out = role() == N_ROLE_PROGRESS_BAR;
    if (!w->active_r()) *out = TRUE;
    return S_OK;
  }

  // IRangeValueProvider
  HRESULT STDMETHODCALLTYPE SetValue(double v) override {
    if (!ok()) return GONE;
    if (!w->active_r()) return DISABLED;
    if (v < N_Accessible::value_minimum(w) || v > N_Accessible::value_maximum(w)) return E_INVALIDARG;
    return N_Accessible::value(w, v) ? S_OK : NOT_NOW;
  }
  HRESULT STDMETHODCALLTYPE get_Value(double *out) override { if (!ok()) return GONE; *out = N_Accessible::value(w); return S_OK; }
  HRESULT STDMETHODCALLTYPE get_Maximum(double *out) override { if (!ok()) return GONE; *out = N_Accessible::value_maximum(w); return S_OK; }
  HRESULT STDMETHODCALLTYPE get_Minimum(double *out) override { if (!ok()) return GONE; *out = N_Accessible::value_minimum(w); return S_OK; }
  HRESULT STDMETHODCALLTYPE get_SmallChange(double *out) override { if (!ok()) return GONE; *out = N_Accessible::value_step(w); return S_OK; }
  HRESULT STDMETHODCALLTYPE get_LargeChange(double *out) override { if (!ok()) return GONE; *out = N_Accessible::value_step(w) * 10; return S_OK; }

  // ISelectionProvider
  HRESULT STDMETHODCALLTYPE GetSelection(SAFEARRAY **out) override;
  HRESULT STDMETHODCALLTYPE get_CanSelectMultiple(BOOL *out) override { *out = FALSE; return S_OK; }
  HRESULT STDMETHODCALLTYPE get_IsSelectionRequired(BOOL *out) override {
    if (!ok()) return GONE;
    *out = role() == N_ROLE_TAB_LIST;
    return S_OK;
  }

  // ISelectionItemProvider: list items, tabs, radio buttons
  HRESULT STDMETHODCALLTYPE Select() override {
    if (!ok()) return GONE;
    if (!w->active_r()) return DISABLED;
    if (item < 0) return selected() ? S_OK : act();
    if (!(state() & N_A11Y_ENABLED)) return DISABLED;
    AddRef();
    Ntk::add_timeout(0, [](void *v) {
      Provider *p = (Provider *)v;
      if (p->ok()) N_Accessible::select_item(p->w, p->item);
      p->Release();
    }, this);
    return S_OK;
  }
  HRESULT STDMETHODCALLTYPE AddToSelection() override { return selected() ? S_OK : NOT_NOW; }
  HRESULT STDMETHODCALLTYPE RemoveFromSelection() override { return selected() ? NOT_NOW : S_OK; }
  bool selected() const {
    if (!ok()) return false;
    if (item >= 0) return N_Accessible::item_selected(w, item);
    return (N_Accessible::state(w) & (N_A11Y_SELECTED | N_A11Y_CHECKED)) != 0;
  }
  HRESULT STDMETHODCALLTYPE get_IsSelected(BOOL *out) override { if (!ok()) return GONE; *out = selected(); return S_OK; }
  HRESULT STDMETHODCALLTYPE get_SelectionContainer(IRawElementProviderSimple **out) override;

  // IExpandCollapseProvider: tree items, menus in menus
  HRESULT expand(bool open) {
    if (!ok()) return GONE;
    if (role() == N_ROLE_MENU) return open ? Select() : NOT_NOW;
    if (!(state() & N_A11Y_EXPANDABLE)) return NOT_NOW;
    N_Accessible::expand_item(w, item, open);
    return S_OK;
  }
  HRESULT STDMETHODCALLTYPE Expand() override { return expand(true); }
  HRESULT STDMETHODCALLTYPE Collapse() override { return expand(false); }
  ExpandCollapseState expand_state() const {
    if (role() == N_ROLE_MENU) return ExpandCollapseState_Collapsed;
    return state() & N_A11Y_EXPANDED ? ExpandCollapseState_Expanded : ExpandCollapseState_Collapsed;
  }
  HRESULT STDMETHODCALLTYPE get_ExpandCollapseState(enum ExpandCollapseState *out) override {
    if (!ok()) return GONE;
    *out = expand_state();
    return S_OK;
  }

  // IGridProvider: tables. IGridItemProvider: their cells
  HRESULT STDMETHODCALLTYPE GetItem(int row, int column, IRawElementProviderSimple **out) override;
  HRESULT STDMETHODCALLTYPE get_RowCount(int *out) override { if (!ok()) return GONE; *out = N_Accessible::rows(w); return S_OK; }
  HRESULT STDMETHODCALLTYPE get_ColumnCount(int *out) override { if (!ok()) return GONE; *out = N_Accessible::columns(w); return S_OK; }
  HRESULT cell(int *row, int *column) const {
    int c = ok() && item >= 0 ? N_Accessible::columns(w) : 0;
    if (!c) return GONE;
    if (row) *row = item / c;
    if (column) *column = item % c;
    return S_OK;
  }
  HRESULT STDMETHODCALLTYPE get_Row(int *out) override { return cell(out, 0); }
  HRESULT STDMETHODCALLTYPE get_Column(int *out) override { return cell(0, out); }
  HRESULT STDMETHODCALLTYPE get_RowSpan(int *out) override { *out = 1; return S_OK; }
  HRESULT STDMETHODCALLTYPE get_ColumnSpan(int *out) override { *out = 1; return S_OK; }
  HRESULT STDMETHODCALLTYPE get_ContainingGrid(IRawElementProviderSimple **out) override;
};
Provider *Provider::first = 0;

// One for this widget or item, with a reference.
static Provider *provider(N_Widget *w, int item = -1) {
  for (Provider *p = Provider::first; p; p = p->next)
    if (p->w == w && p->item == item) { p->AddRef(); return p; }
  return new Provider(w, item);
}
HRESULT Provider::GetItem(int row, int column, IRawElementProviderSimple **out) {
  *out = 0;
  if (!ok()) return GONE;
  int c = N_Accessible::columns(w);
  if (row < 0 || column < 0 || column >= c || row >= N_Accessible::rows(w)) return E_INVALIDARG;
  *out = provider(w, row * c + column);
  return S_OK;
}
HRESULT Provider::get_ContainingGrid(IRawElementProviderSimple **out) {
  *out = 0;
  if (!ok()) return GONE;
  *out = provider(w);
  return S_OK;
}
static IRawElementProviderFragment *fragment(N_Widget *w, int item = -1) { return w ? provider(w, item) : 0; }

// ------------------------------------------------------------------ text ranges

class Range : public ITextRangeProvider {
  LONG refs;
public:
  Provider *of;
  int a, b;                                     // UTF-16 units; the text may have changed since
  Range(Provider *p, int from, int to) : refs(1), of(p), a(from), b(to) { p->AddRef(); }
  virtual ~Range() { of->Release(); }

  HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void **out) override {
    if (!out) return E_POINTER;
    *out = 0;
    if (iid != __uuidof(IUnknown) && iid != __uuidof(ITextRangeProvider)) return E_NOINTERFACE;
    *out = static_cast<ITextRangeProvider *>(this);
    AddRef();
    return S_OK;
  }
  ULONG STDMETHODCALLTYPE AddRef() override { return InterlockedIncrement(&refs); }
  ULONG STDMETHODCALLTYPE Release() override { LONG n = InterlockedDecrement(&refs); if (!n) delete this; return n; }

  bool get(std::wstring &s) {                   // the text, and a and b in it
    if (!of->ok()) return false;
    s = text_of(of->w);
    int n = (int)s.size();
    if (a > n) a = n;
    if (b > n) b = n;
    if (b < a) b = a;
    return true;
  }
  int &end(TextPatternRangeEndpoint e) { return e == TextPatternRangeEndpoint_Start ? a : b; }

  HRESULT STDMETHODCALLTYPE Clone(ITextRangeProvider **out) override { *out = new Range(of, a, b); return S_OK; }
  HRESULT STDMETHODCALLTYPE Compare(ITextRangeProvider *r, BOOL *out) override {
    Range *o = static_cast<Range *>(r);         // only ours are given back to us
    *out = o && o->of == of && o->a == a && o->b == b;
    return S_OK;
  }
  HRESULT STDMETHODCALLTYPE CompareEndpoints(TextPatternRangeEndpoint e, ITextRangeProvider *r, TextPatternRangeEndpoint e2, int *out) override {
    if (!r) return E_INVALIDARG;
    *out = end(e) - static_cast<Range *>(r)->end(e2);
    return S_OK;
  }
  HRESULT STDMETHODCALLTYPE ExpandToEnclosingUnit(TextUnit u) override {
    std::wstring s;
    if (!get(s)) return GONE;
    if (a == (int)s.size() && a && !(s[a - 1] == '\n' && (u == TextUnit_Line || u == TextUnit_Paragraph))) a = prev_start(s, a, u);
    else if (!starts(s, a, u)) a = prev_start(s, a, u);
    b = next_start(s, a, u);
    return S_OK;
  }
  HRESULT STDMETHODCALLTYPE FindAttribute(TEXTATTRIBUTEID, VARIANT, BOOL, ITextRangeProvider **out) override { *out = 0; return S_OK; }
  HRESULT STDMETHODCALLTYPE FindText(BSTR text, BOOL backward, BOOL ignore_case, ITextRangeProvider **out) override {
    *out = 0;
    std::wstring s, t(text ? text : L"");
    if (!get(s)) return GONE;
    if (t.empty()) return E_INVALIDARG;
    s = s.substr(a, b - a);
    if (ignore_case) { CharLowerBuffW(&s[0], (DWORD)s.size()); CharLowerBuffW(&t[0], (DWORD)t.size()); }
    size_t i = backward ? s.rfind(t) : s.find(t);
    if (i != std::wstring::npos) *out = new Range(of, a + (int)i, a + (int)(i + t.size()));
    return S_OK;
  }
  HRESULT STDMETHODCALLTYPE GetAttributeValue(TEXTATTRIBUTEID, VARIANT *out) override {
    out->vt = VT_EMPTY;
    if (uia.NotSupported && SUCCEEDED(uia.NotSupported(&out->punkVal))) out->vt = VT_UNKNOWN;
    return S_OK;
  }
  HRESULT STDMETHODCALLTYPE GetBoundingRectangles(SAFEARRAY **out) override {
    std::vector<double> d;
    std::wstring s;
    if (!get(s)) return GONE;
    N_Text_Display *t = dynamic_cast<N_Text_Display *>(of->w);
    UiaRect box;
    if (t && screen_box(t, -1, box)) {          // a box for each line of it that can be seen
      double k = Ntk::screen_scale(t->top_window()->screen_num());
      for (int i = a; i < b || (i == a && a == b);) {
        size_t n = s.find('\n', i);
        int e = n == std::wstring::npos || (int)n > b ? b : (int)n, x, y, x2, y2;
        if (t->position_to_xy(bytes(s, i), &x, &y)) {
          if (!t->position_to_xy(bytes(s, e), &x2, &y2) || y2 != y) x2 = t->x() + t->w();   // it is wrapped
          double r[4] = { box.left + (x - t->x()) * k, box.top + (y - t->y()) * k, (x2 - x) * k, (t->textsize() * 1.3) * k };
          d.insert(d.end(), r, r + 4);
        }
        if (e >= b) break;
        i = e + 1;
      }
    }
    *out = SafeArrayCreateVector(VT_R8, 0, (ULONG)d.size());
    for (LONG i = 0; *out && i < (LONG)d.size(); i++) SafeArrayPutElement(*out, &i, &d[i]);
    return S_OK;
  }
  HRESULT STDMETHODCALLTYPE GetEnclosingElement(IRawElementProviderSimple **out) override {
    *out = of;
    of->AddRef();
    return S_OK;
  }
  HRESULT STDMETHODCALLTYPE GetText(int most, BSTR *out) override {
    *out = 0;
    std::wstring s;
    if (!get(s)) return GONE;
    s = s.substr(a, most >= 0 && most < b - a ? most : b - a);
    *out = SysAllocStringLen(s.c_str(), (UINT)s.size());
    return S_OK;
  }
  static int walk(const std::wstring &s, int &p, TextUnit u, int count) {   // how far it got
    int n = 0;
    while (n < count) { int q = next_start(s, p, u); if (q == p) break; p = q; n++; }
    while (n > count) { int q = prev_start(s, p, u); if (q == p) break; p = q; n--; }
    return n;
  }
  HRESULT STDMETHODCALLTYPE Move(TextUnit u, int count, int *out) override {
    std::wstring s;
    *out = 0;
    if (!get(s)) return GONE;
    bool empty = a == b;
    if (!starts(s, a, u)) a = prev_start(s, a, u);
    int was = a;
    *out = walk(s, a, u, count);
    if (!empty && a == (int)s.size() && *out > 0) {          // nothing starts at the end
      a = prev_start(s, a, u);
      if (a <= was) { a = was; *out = 0; } else --*out;
    }
    b = empty ? a : next_start(s, a, u);
    return S_OK;
  }
  HRESULT STDMETHODCALLTYPE MoveEndpointByUnit(TextPatternRangeEndpoint e, TextUnit u, int count, int *out) override {
    std::wstring s;
    *out = 0;
    if (!get(s)) return GONE;
    *out = walk(s, end(e), u, count);
    if (a > b) { if (e == TextPatternRangeEndpoint_Start) b = a; else a = b; }
    return S_OK;
  }
  HRESULT STDMETHODCALLTYPE MoveEndpointByRange(TextPatternRangeEndpoint e, ITextRangeProvider *r, TextPatternRangeEndpoint e2) override {
    if (!r) return E_INVALIDARG;
    end(e) = static_cast<Range *>(r)->end(e2);
    if (a > b) { if (e == TextPatternRangeEndpoint_Start) b = a; else a = b; }
    return S_OK;
  }
  HRESULT STDMETHODCALLTYPE Select() override {
    std::wstring s;
    if (!get(s)) return GONE;
    int from = bytes(s, a), to = bytes(s, b);
    if (N_Input_ *in = dynamic_cast<N_Input_ *>(of->w)) in->insert_position(to, from);
    else if (N_Text_Display *d = dynamic_cast<N_Text_Display *>(of->w)) {
      if (!d->buffer()) return GONE;
      if (from == to) d->buffer()->unselect(); else d->buffer()->select(from, to);
      d->insert_position(to);
      d->show_insert_position();
    }
    return S_OK;
  }
  HRESULT STDMETHODCALLTYPE AddToSelection() override { return NOT_NOW; }
  HRESULT STDMETHODCALLTYPE RemoveFromSelection() override { return NOT_NOW; }
  HRESULT STDMETHODCALLTYPE ScrollIntoView(BOOL) override {
    std::wstring s;
    if (!get(s)) return GONE;
    if (N_Text_Display *d = dynamic_cast<N_Text_Display *>(of->w))
      if (d->buffer()) d->scroll(d->count_lines(0, bytes(s, a), true) + 1, 0);
    return S_OK;
  }
  HRESULT STDMETHODCALLTYPE GetChildren(SAFEARRAY **out) override { *out = array_of(0); return S_OK; }
};

// Apart from Provider: both have a GetSelection().
class Text : public ITextProvider {
  LONG refs;
  Provider *of;
public:
  Text(Provider *p) : refs(1), of(p) { p->AddRef(); }
  virtual ~Text() { of->Release(); }
  HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void **out) override {
    if (!out) return E_POINTER;
    *out = 0;
    if (iid != __uuidof(IUnknown) && iid != __uuidof(ITextProvider)) return E_NOINTERFACE;
    *out = static_cast<ITextProvider *>(this);
    AddRef();
    return S_OK;
  }
  ULONG STDMETHODCALLTYPE AddRef() override { return InterlockedIncrement(&refs); }
  ULONG STDMETHODCALLTYPE Release() override { LONG n = InterlockedDecrement(&refs); if (!n) delete this; return n; }

  HRESULT STDMETHODCALLTYPE GetSelection(SAFEARRAY **out) override {
    *out = 0;
    if (!of->ok()) return GONE;
    int a, b;
    selection_of(of->w, text_of(of->w), a, b);
    *out = array_of(new Range(of, a, b));
    return S_OK;
  }
  HRESULT STDMETHODCALLTYPE GetVisibleRanges(SAFEARRAY **out) override {
    *out = 0;
    if (!of->ok()) return GONE;
    *out = array_of(new Range(of, 0, (int)text_of(of->w).size()));
    return S_OK;
  }
  HRESULT STDMETHODCALLTYPE RangeFromChild(IRawElementProviderSimple *, ITextRangeProvider **out) override { *out = 0; return E_INVALIDARG; }
  HRESULT STDMETHODCALLTYPE RangeFromPoint(UiaPoint, ITextRangeProvider **out) override {
    *out = 0;
    if (!of->ok()) return GONE;
    int a, b;
    selection_of(of->w, text_of(of->w), a, b);   // we don't know better
    *out = new Range(of, a, a);
    return S_OK;
  }
  HRESULT STDMETHODCALLTYPE get_DocumentRange(ITextRangeProvider **out) override {
    *out = 0;
    if (!of->ok()) return GONE;
    *out = new Range(of, 0, (int)text_of(of->w).size());
    return S_OK;
  }
  HRESULT STDMETHODCALLTYPE get_SupportedTextSelection(SupportedTextSelection *out) override {
    *out = SupportedTextSelection_Single;
    return S_OK;
  }
};

// ------------------------------------------------------------------ Provider, continued

HRESULT Provider::GetPatternProvider(PATTERNID pattern, IUnknown **out) {
  *out = 0;
  if (!ok()) return GONE;
  if (!supports(pattern)) return S_OK;
  switch (pattern) {
    case P_Invoke: *out = static_cast<IInvokeProvider *>(this); break;
    case P_Toggle: *out = static_cast<IToggleProvider *>(this); break;
    case P_Value: *out = static_cast<IValueProvider *>(this); break;
    case P_RangeValue: *out = static_cast<IRangeValueProvider *>(this); break;
    case P_Selection: *out = static_cast<ISelectionProvider *>(this); break;
    case P_SelectionItem: *out = static_cast<ISelectionItemProvider *>(this); break;
    case P_ExpandCollapse: *out = static_cast<IExpandCollapseProvider *>(this); break;
    case P_Grid: *out = static_cast<IGridProvider *>(this); break;
    case P_GridItem: *out = static_cast<IGridItemProvider *>(this); break;
    case P_Text: *out = new Text(this); return S_OK;
  }
  AddRef();
  return S_OK;
}

static int control_type(N_Role r) {
  switch (r) {
    case N_ROLE_WINDOW: case N_ROLE_DIALOG: return C_Window;
    case N_ROLE_PANEL: return C_Pane;
    case N_ROLE_GROUPING: return C_Group;
    case N_ROLE_LABEL: case N_ROLE_HEADING: case N_ROLE_NOTIFICATION: return C_Text;
    case N_ROLE_IMAGE: return C_Image;
    case N_ROLE_BUTTON: case N_ROLE_TOGGLE_BUTTON: case N_ROLE_SWITCH: return C_Button;
    case N_ROLE_CHECK_BOX: return C_CheckBox;
    case N_ROLE_RADIO_BUTTON: return C_RadioButton;
    case N_ROLE_TEXT_FIELD: case N_ROLE_PASSWORD_FIELD: case N_ROLE_TEXT_AREA: return C_Edit;
    case N_ROLE_TERMINAL: return C_Document;
    case N_ROLE_SLIDER: case N_ROLE_DIAL: return C_Slider;
    case N_ROLE_SCROLL_BAR: return C_ScrollBar;
    case N_ROLE_PROGRESS_BAR: return C_ProgressBar;
    case N_ROLE_SPIN_BUTTON: return C_Spinner;
    case N_ROLE_COMBO_BOX: return C_ComboBox;
    case N_ROLE_MENU_BAR: return C_MenuBar;
    case N_ROLE_MENU: return C_Menu;
    case N_ROLE_MENU_ITEM: return C_MenuItem;
    case N_ROLE_LIST: return C_List;
    case N_ROLE_LIST_ITEM: return C_ListItem;
    case N_ROLE_TREE: return C_Tree;
    case N_ROLE_TREE_ITEM: return C_TreeItem;
    case N_ROLE_TABLE_CELL: return C_DataItem;
    case N_ROLE_TABLE: return C_Table;
    case N_ROLE_TAB_LIST: return C_Tab;
    case N_ROLE_TAB: return C_TabItem;
    case N_ROLE_TOOL_BAR: return C_ToolBar;
    case N_ROLE_STATUS_BAR: return C_StatusBar;
    case N_ROLE_SEPARATOR: return C_Separator;
    case N_ROLE_TOOLTIP: return C_ToolTip;
    default: return C_Custom;
  }
}

HRESULT Provider::GetPropertyValue(PROPERTYID p, VARIANT *v) {
  v->vt = VT_EMPTY;                             // "ask the window", or: not known
  if (!ok()) return GONE;
  N_Role r = role();
  unsigned s = state();
  switch (p) {
    case PR_ControlType: put(v, control_type(r)); break;
    case PR_LocalizedControlType:               // where the type says too little
      if (r == N_ROLE_SWITCH || r == N_ROLE_DIAL || r == N_ROLE_TOGGLE_BUTTON || r == N_ROLE_HEADING || r == N_ROLE_NOTIFICATION)
        put(v, N_Accessible::role_name(r));
      break;
    case PR_Name: put(v, item >= 0 ? N_Accessible::item_name(w, item) : N_Accessible::name(w)); break;
    case PR_HelpText: if (item < 0) put(v, N_Accessible::description(w)); break;
    case PR_AutomationId: {
      char b[40];
      if (item >= 0) snprintf(b, sizeof(b), "%d_%d", id, item); else snprintf(b, sizeof(b), "%d", id);
      if (!is_root()) put(v, b);
      break;
    }
    case PR_FrameworkId: put(v, "NTK"); break;
    case PR_IsEnabled: put(v, (s & N_A11Y_ENABLED) != 0); break;
    case PR_IsKeyboardFocusable: put(v, (s & N_A11Y_FOCUSABLE) != 0); break;
    case PR_HasKeyboardFocus:                   // of a list with a current item, that has it
      put(v, (s & N_A11Y_FOCUSED) && !(item < 0 && N_Accessible::items(w) && N_Accessible::current_item(w) >= 0));
      break;
    case PR_IsControlElement: case PR_IsContentElement: put(v, true); break;
    case PR_IsPassword: put(v, r == N_ROLE_PASSWORD_FIELD); break;
    case PR_IsOffscreen: {
      UiaRect box;
      put(v, !(s & N_A11Y_SHOWING) || (item >= 0 && !screen_box(w, item, box)));
      break;
    }
    case PR_Orientation:
      if (s & N_A11Y_HORIZONTAL) put(v, (int)OrientationType_Horizontal);
      else if (s & N_A11Y_VERTICAL) put(v, (int)OrientationType_Vertical);
      break;
    case PR_LiveSetting: if (r == N_ROLE_NOTIFICATION) put(v, 1); break;       // read when it's quiet
    case PR_HeadingLevel: if (r == N_ROLE_HEADING) put(v, HEADING_LEVEL_1); break;
    case PR_Level: if (item >= 0 && N_Accessible::item_level(w, item)) put(v, N_Accessible::item_level(w, item)); break;
    case PR_ExpandState: if (supports(P_ExpandCollapse)) put(v, (int)expand_state()); break;
    case PR_IsDialog: if (r == N_ROLE_DIALOG) put(v, true); break;
  }
  return S_OK;
}

static std::vector<N_Widget *> children(N_Widget *w) {
  std::vector<N_Widget *> c(n_a11y_children(w, 0, 0));
  if (!c.empty()) n_a11y_children(w, &c[0], (int)c.size());
  return c;
}

HRESULT Provider::Navigate(NavigateDirection d, IRawElementProviderFragment **out) {
  *out = 0;
  if (!ok()) return GONE;
  int n = N_Accessible::items(w);
  if (item >= 0) {
    if (d == NavigateDirection_Parent) *out = fragment(w);
    else if (d == NavigateDirection_NextSibling && item + 1 < n) *out = fragment(w, item + 1);
    else if (d == NavigateDirection_PreviousSibling && item > 0) *out = fragment(w, item - 1);
    return S_OK;
  }
  if (d == NavigateDirection_FirstChild || d == NavigateDirection_LastChild) {
    bool first_one = d == NavigateDirection_FirstChild;
    if (n > 0) { *out = fragment(w, first_one ? 0 : n - 1); return S_OK; }
    std::vector<N_Widget *> c = children(w);
    if (!c.empty()) *out = fragment(first_one ? c.front() : c.back());
    return S_OK;
  }
  if (is_root()) return S_OK;                   // beyond it, the system knows
  N_Widget *up = n_a11y_parent(w);
  if (d == NavigateDirection_Parent) { *out = fragment(up); return S_OK; }
  std::vector<N_Widget *> c = children(up);
  for (size_t i = 0; i < c.size(); i++)
    if (c[i] == w) {
      if (d == NavigateDirection_NextSibling && i + 1 < c.size()) *out = fragment(c[i + 1]);
      if (d == NavigateDirection_PreviousSibling && i > 0) *out = fragment(c[i - 1]);
      break;
    }
  return S_OK;
}

HRESULT Provider::get_FragmentRoot(IRawElementProviderFragmentRoot **out) {
  *out = 0;
  if (!ok()) return GONE;
  if (N_Window *top = w->as_window() && !w->parent() ? w->as_window() : w->top_window()) *out = provider(top);
  return S_OK;
}

HRESULT Provider::ElementProviderFromPoint(double x, double y, IRawElementProviderFragment **out) {
  *out = 0;
  if (!ok()) return GONE;
  N_Widget *at = w;
  UiaRect r;
  for (bool deeper = true; deeper;) {
    deeper = false;
    std::vector<N_Widget *> c = children(at);
    for (size_t i = c.size(); i-- && !deeper;)  // the last one is on top
      if (screen_box(c[i], -1, r) && x >= r.left && y >= r.top && x < r.left + r.width && y < r.top + r.height) {
        at = c[i];
        deeper = true;
      }
  }
  int item_there = -1;
  for (int i = 0, n = N_Accessible::items(at); i < n && item_there < 0; i++)
    if (screen_box(at, i, r) && x >= r.left && y >= r.top && x < r.left + r.width && y < r.top + r.height) item_there = i;
  *out = fragment(at, item_there);
  return S_OK;
}

static Provider *focused() {                    // with a reference, or 0
  N_Widget *menu = n_menu_open(), *f = menu ? menu : Ntk::focus();
  while (f && !f->as_window() && N_Accessible::role(f) == N_ROLE_NONE) f = f->parent();
  if (!f) return 0;
  return provider(f, N_Accessible::items(f) ? N_Accessible::current_item(f) : -1);
}

HRESULT Provider::GetFocus(IRawElementProviderFragment **out) {
  *out = 0;
  if (!ok()) return GONE;
  Provider *f = focused();
  if (f && (f->item >= 0 || f->w != w) && (f->w == w || f->w->top_window() == w)) *out = f;
  else if (f) f->Release();
  return S_OK;
}

HRESULT Provider::GetSelection(SAFEARRAY **out) {
  *out = 0;
  if (!ok()) return GONE;
  IRawElementProviderSimple *one = 0;
  if (N_Accessible::items(w)) {
    int i = N_Accessible::current_item(w);
    if (i >= 0 && N_Accessible::item_selected(w, i)) one = provider(w, i);
  } else {
    std::vector<N_Widget *> c = children(w);
    for (size_t i = 0; i < c.size() && !one; i++) if (N_Accessible::state(c[i]) & N_A11Y_SELECTED) one = provider(c[i]);
  }
  *out = array_of(one);
  return S_OK;
}

HRESULT Provider::get_SelectionContainer(IRawElementProviderSimple **out) {
  *out = 0;
  if (!ok()) return GONE;
  if (item >= 0) *out = provider(w);
  else if (N_Widget *up = role() == N_ROLE_TAB ? n_a11y_parent(w) : 0) *out = provider(up);
  return S_OK;
}

// ------------------------------------------------------------------ events

static N_Widget *last_focus = 0;
static int last_item = -1, last_from = 0, last_to = 0;
static unsigned last_state = 0, last_item_state = 0;
static double last_value = 0;
static std::wstring last_text;

static void changed(Provider *p, int property, VARIANT *now) {
  VARIANT was;
  was.vt = VT_EMPTY;
  uia.RaiseChanged(p, property, was, *now);
  VariantClear(now);
}

// After every round of events: tell what changed about the widget with the keyboard.
static void check_cb(void *) {
  static N_Widget *menu_was = 0;
  if (!uia.Listening()) { last_focus = menu_was = 0; return; }
  if (N_Widget *menu = n_menu_open()) {
    if (!menu_was) {
      Provider *m = provider(menu);
      uia.RaiseEvent(m, E_MenuOpened);
      m->Release();
    }
    menu_was = menu;
  } else if (menu_was) {                          // it doesn't exist any more: the window it was in tells
    menu_was = 0;
    if (N_Window *win = Ntk::first_window()) {
      Provider *m = provider(win->top_window());
      uia.RaiseEvent(m, E_MenuClosed);
      m->Release();
    }
  }
  Provider *p = focused();
  if (!p) { last_focus = 0; return; }
  N_Widget *f = p->w;
  bool text = p->item < 0 && can_read(f), value = p->item < 0 && N_Accessible::has_value(f);
  unsigned s = N_Accessible::state(f);
  std::wstring t;
  int from = 0, to = 0;
  if (text) { t = text_of(f); selection_of(f, t, from, to); }
  double v = value ? N_Accessible::value(f) : 0;
  VARIANT now;
  if (f != last_focus || p->item != last_item) {
    uia.RaiseEvent(p, E_FocusChanged);
    if (p->item >= 0 && p->selected()) uia.RaiseEvent(p, E_ElementSelected);
  } else {
    if (p->item >= 0 && ((p->state() ^ last_item_state) & N_A11Y_EXPANDED)) { put(&now, (int)p->expand_state()); changed(p, PR_ExpandState, &now); }
    if ((s ^ last_state) & N_A11Y_CHECKED) {
      if (p->supports(P_Toggle)) { put(&now, (int)(s & N_A11Y_CHECKED ? ToggleState_On : ToggleState_Off)); changed(p, PR_ToggleState, &now); }
      else if (s & N_A11Y_CHECKED) uia.RaiseEvent(p, E_ElementSelected);
    }
    if (value && v != last_value) { put(&now, v); changed(p, PR_RangeValueValue, &now); }
    if (text && t != last_text) {
      uia.RaiseEvent(p, E_TextChanged);
      now.vt = VT_BSTR;
      now.bstrVal = SysAllocString(t.c_str());
      changed(p, PR_ValueValue, &now);
    }
    if (text && (from != last_from || to != last_to || t != last_text)) uia.RaiseEvent(p, E_TextSelectionChanged);
  }
  last_focus = f;
  last_item = p->item;
  last_state = s;
  last_item_state = p->item >= 0 ? p->state() : 0;
  last_value = v;
  last_text.swap(t);
  last_from = from;
  last_to = to;
  p->Release();
}

// ------------------------------------------------------------------ the rest of NTK's side

static bool active = false;                     // somebody asked

// WM_GETOBJECT. False: not for us.
bool n_uia_get_object(N_Window *win, WPARAM wp, LPARAM lp, LRESULT *result) {
  if ((LONG)lp != -25 /* UiaRootObjectId */ || win->parent() || (win->menu_window() && n_a11y_hidden(win)) || win->tooltip_window()) return false;
  if (switched_off() || !load()) return false;
  if (!active) { active = true; Ntk::add_check(check_cb); }
  Provider *p = provider(win);
  *result = uia.ReturnProvider(n_xid(win), wp, lp, p);
  p->Release();
  return true;
}

// The window goes away: the system lets go of what it has for it.
void n_uia_window_gone(HWND hwnd) { if (active) uia.ReturnProvider(hwnd, 0, 0, 0); }

void n_a11y_bridge_start() {}                   // it starts when somebody asks
bool n_a11y_bridge_active() { return active && uia.Listening(); }

void n_a11y_bridge_forget(N_Widget *w) {
  if (w == last_focus) last_focus = 0;
  for (Provider *p = Provider::first; p; p = p->next) if (p->w == w) p->w = 0;
  ids.erase(w);
}

void n_a11y_bridge_changed(N_Widget *w) {
  if (!w || !n_a11y_bridge_active()) return;
  Provider *p = provider(w);
  if (N_Accessible::role(w) == N_ROLE_NOTIFICATION) {        // a toast: said at once, by the window it is in
    p->Release();
    p = provider(w->top_window());
    if (uia.Notify) {
      BSTR text = SysAllocString(wide(N_Accessible::name(w) ? N_Accessible::name(w) : "").c_str()), id = SysAllocString(L"NTK.toast");
      uia.Notify(p, 4 /* other */, 1 /* important, the most recent */, text, id);
      SysFreeString(text);
      SysFreeString(id);
    } else uia.RaiseEvent(p, E_LiveRegionChanged);
    p->Release();
    return;
  }
  VARIANT now;
  put(&now, N_Accessible::name(w));
  changed(p, PR_Name, &now);
  p->Release();
}

// For the tests: the object for a widget, without a screen reader.
IRawElementProviderSimple *n_uia_provider(N_Widget *w) { load(); return provider(w); }

#endif // _WIN32
