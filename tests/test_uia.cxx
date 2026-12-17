// Screen readers on Windows: asks the widgets what UI Automation asks them.
#ifdef _WIN32
#include "test.h"
#include <windows.h>
#include <ole2.h>
#include <uiautomationcore.h>
#include <uiautomationclient.h>
#include <NTK/platform.H>
#include <NTK/N_Accessible.H>
#include <NTK/N_Browser.H>
#include <NTK/N_Button.H>
#include <NTK/N_Check_Button.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Input.H>
#include <NTK/N_Slider.H>
#include <NTK/N_Text_Editor.H>
#include <NTK/N_Task.H>
#include <NTK/N_Data_View.H>
#include <NTK/N_Tree.H>
#include <stdio.h>
#include <thread>

IRawElementProviderSimple *n_uia_provider(N_Widget *w);      // n_uia.cxx

static std::string str(BSTR b) {
  std::string s;
  for (; b && *b; b++) s += (char)*b;
  return s;
}

template <class T> static T *pattern(N_Widget *w, int id) {
  IUnknown *u = 0;
  T *t = 0;
  IRawElementProviderSimple *p = n_uia_provider(w);
  p->GetPatternProvider(id, &u);
  if (u) { u->QueryInterface(__uuidof(T), (void **)&t); u->Release(); }
  p->Release();
  return t;
}

static std::string property(IRawElementProviderSimple *p, int id) {
  VARIANT v;
  v.vt = VT_EMPTY;
  if (FAILED(p->GetPropertyValue(id, &v))) return "gone";
  std::string s = v.vt == VT_BSTR ? str(v.bstrVal) : v.vt == VT_I4 ? std::to_string(v.lVal) : v.vt == VT_BOOL ? (v.boolVal ? "true" : "false") : "";
  VariantClear(&v);
  return s;
}

// "name:type name:type(child ...)"
static std::string tree(IRawElementProviderFragment *f) {
  std::string s;
  IRawElementProviderSimple *p = 0;
  f->QueryInterface(__uuidof(IRawElementProviderSimple), (void **)&p);
  s = property(p, 30005) + ":" + property(p, 30003);
  p->Release();
  IRawElementProviderFragment *c = 0, *n = 0;
  f->Navigate(NavigateDirection_FirstChild, &c);
  if (!c) return s;
  s += "(";
  while (c) {
    s += tree(c);
    c->Navigate(NavigateDirection_NextSibling, &n);
    c->Release();
    c = n;
    if (c) s += " ";
  }
  return s + ")";
}

TEST(uia_provider) {
  N_Double_Window win(320, 300, "Main");
  N_Button ok(10, 10, 80, 30, "&OK");
  N_Check_Button check(10, 50, 80, 30, "Check");
  N_Slider slider(10, 90, 200, 20, "Size");
  slider.bounds(0, 10);
  N_Input in(60, 120, 200, 30, "Name");
  in.value("one \xc5\xbc\xc3\xb3w three");
  N_Browser list(10, 160, 200, 60, "Things");
  list.type(NTK_HOLD_BROWSER);
  list.add("first");
  list.add("second");
  win.end();
  show(&win);
  int pressed = 0;
  ok.on([&] { pressed++; });

  IRawElementProviderSimple *root = n_uia_provider(&win);
  IRawElementProviderFragment *f = 0;
  root->QueryInterface(__uuidof(IRawElementProviderFragment), (void **)&f);
  CHECK_EQ(tree(f), "Main:50032(OK:50000 Check:50002 Size:50015 Name:50004 Things:50008(first:50007 second:50007))");

  IInvokeProvider *invoke = pattern<IInvokeProvider>(&ok, 10000);
  invoke->Invoke();
  CHECK_EQ(pressed, 0);                           // not while the caller waits
  wait_until([&] { return pressed; });
  CHECK_EQ(pressed, 1);
  invoke->Release();

  IToggleProvider *toggle = pattern<IToggleProvider>(&check, 10015);
  toggle->Toggle();
  wait_until([&] { return check.value(); });
  ToggleState st;
  toggle->get_ToggleState(&st);
  CHECK_EQ((int)st, (int)ToggleState_On);
  toggle->Release();

  IRangeValueProvider *range = pattern<IRangeValueProvider>(&slider, 10003);
  CHECK(SUCCEEDED(range->SetValue(7.0)) && FAILED(range->SetValue(70.0)));
  CHECK_EQ(slider.value(), 7.0);
  range->Release();
  CHECK(!pattern<IInvokeProvider>(&slider, 10000));

  // the second item, found at its place
  int X, Y, W, H;
  CHECK(N_Accessible::item_box(&list, 1, X, Y, W, H));
  POINT pt = { X + 5, Y + 5 };
  ClientToScreen(n_xid(&win), &pt);
  IRawElementProviderFragmentRoot *fr = 0;
  f->get_FragmentRoot(&fr);
  IRawElementProviderFragment *at = 0;
  fr->ElementProviderFromPoint(pt.x, pt.y, &at);
  CHECK_EQ(tree(at), "second:50007");
  at->SetFocus();
  wait_until([&] { return list.value() == 2; });
  CHECK_EQ(list.value(), 2);
  at->Release();
  fr->GetFocus(&at);
  CHECK_EQ(tree(at), "second:50007");
  at->Release();
  fr->Release();
  f->Release();
  root->Release();
}

static std::string range_text(ITextRangeProvider *r) {
  BSTR b = 0;
  r->GetText(-1, &b);
  int n = SysStringLen(b);
  std::string s;
  for (int i = 0; i < n; i++) s += b[i] < 128 ? (char)b[i] : '?';
  SysFreeString(b);
  return s;
}

TEST(uia_tables_and_trees) {
  N_Double_Window win(320, 300, "Main");
  N_Text_Model m(2);
  m.add({"Ada", "London"});
  m.add({"Bob", "Paris"});
  N_Data_View view(10, 10, 300, 120, "People");
  view.column("Name");
  view.column("City");
  view.model(&m);
  N_Tree t(10, 140, 300, 120, "Folders");
  t.showroot(0);
  t.add("Mail/Work");
  win.end();
  show(&win);
  IGridProvider *grid = pattern<IGridProvider>(&view, 10006);
  CHECK(grid);
  int rows = 0, cols = 0, row = 0;
  grid->get_RowCount(&rows);
  grid->get_ColumnCount(&cols);
  CHECK(rows == 2 && cols == 2);
  IRawElementProviderSimple *cell = 0;
  CHECK(SUCCEEDED(grid->GetItem(1, 1, &cell)) && cell);
  CHECK_EQ(property(cell, 30005), "Paris");
  IGridItemProvider *at = 0;
  cell->QueryInterface(__uuidof(IGridItemProvider), (void **)&at);
  at->get_Row(&row);
  CHECK_EQ(row, 1);
  at->Release();
  cell->Release();
  grid->Release();
  IRawElementProviderFragment *f = 0;
  IRawElementProviderSimple *p = n_uia_provider(&t);
  p->QueryInterface(__uuidof(IRawElementProviderFragment), (void **)&f);
  p->Release();
  CHECK_EQ(tree(f), "Folders:50023(Mail:50024 Work:50024)");
  CHECK(N_Accessible::expand_item(&t, 0, false));
  CHECK_EQ(tree(f), "Folders:50023(Mail:50024)");
  f->Release();
  view.model(0);
}

TEST(uia_text) {
  N_Double_Window win(320, 300, "Main");
  N_Text_Editor ed(10, 10, 300, 200);
  N_Text_Buffer buf;
  ed.buffer(&buf);
  buf.text("one \xc5\xbc\xc3\xb3w three\nsecond line\n");
  win.end();
  show(&win);
  ITextProvider *t = pattern<ITextProvider>(&ed, 10014);
  ITextRangeProvider *r = 0, *found = 0;
  int n;
  t->get_DocumentRange(&r);
  CHECK_EQ(range_text(r), "one ??w three\nsecond line\n");
  r->MoveEndpointByRange(TextPatternRangeEndpoint_End, r, TextPatternRangeEndpoint_Start);
  r->ExpandToEnclosingUnit(TextUnit_Word);
  CHECK_EQ(range_text(r), "one ");
  r->Move(TextUnit_Word, 1, &n);
  CHECK_EQ(range_text(r), "??w ");
  r->Select();
  int a, b;
  CHECK(buf.selection_position(&a, &b) && a == 4 && b == 10);   // bytes
  r->Release();
  SAFEARRAY *sel = 0;
  t->GetSelection(&sel);
  LONG zero = 0;
  IUnknown *u = 0;
  SafeArrayGetElement(sel, &zero, &u);
  u->QueryInterface(__uuidof(ITextRangeProvider), (void **)&r);
  u->Release();
  SafeArrayDestroy(sel);
  CHECK_EQ(range_text(r), "??w ");
  r->ExpandToEnclosingUnit(TextUnit_Line);
  CHECK_EQ(range_text(r), "one ??w three\n");
  r->Move(TextUnit_Line, 1, &n);
  CHECK_EQ(range_text(r), "second line\n");
  r->Move(TextUnit_Line, 5, &n);                  // there is no more
  CHECK_EQ(n, 0);
  CHECK_EQ(range_text(r), "second line\n");
  BSTR what = SysAllocString(L"LINE");
  r->FindText(what, FALSE, TRUE, &found);
  SysFreeString(what);
  CHECK(found && range_text(found) == "line");
  if (found) found->Release();
  buf.text("");                                   // the text went away under it
  CHECK_EQ(range_text(r), "");
  r->Release();
  t->Release();
}

TEST(uia_outlives_its_widget) {
  N_Double_Window win(320, 300, "Main");
  N_Button *b = new N_Button(10, 10, 80, 30, "x");
  win.end();
  show(&win);
  IInvokeProvider *i = pattern<IInvokeProvider>(b, 10000);
  i->Invoke();
  IRawElementProviderSimple *p = n_uia_provider(b);
  delete b;
  for (int k = 0; k < 5; k++) Ntk::wait(0.01);
  CHECK_EQ(property(p, 30005), "gone");
  CHECK(FAILED(i->Invoke()));
  i->Release();
  p->Release();
}

// The whole way, like a screen reader goes it: through the system, and from another
// thread, as a client waits for the window's answers.
static void ask(HWND hwnd, std::string *names, bool *no_client) {
  CoInitializeEx(0, COINIT_MULTITHREADED);
  IUIAutomation *c = 0;
  if (FAILED(CoCreateInstance(__uuidof(CUIAutomation), 0, CLSCTX_INPROC_SERVER, __uuidof(IUIAutomation), (void **)&c)) || !c) {
    *no_client = true;
    CoUninitialize();
    return;
  }
  IUIAutomationElement *e = 0, *kid = 0;
  IUIAutomationTreeWalker *walk = 0;
  c->ElementFromHandle(hwnd, &e);
  if (e) {
    BSTR name = 0;
    e->get_CurrentName(&name);
    *names = str(name) + ":";
    IUIAutomationCondition *all = 0;
    c->CreateTrueCondition(&all);
    if (all) { c->CreateTreeWalker(all, &walk); all->Release(); }
    if (walk) walk->GetFirstChildElement(e, &kid);
    while (kid) {
      name = 0;
      kid->get_CurrentName(&name);
      *names += "[" + str(name) + "]";
      IUIAutomationElement *n = 0;
      walk->GetNextSiblingElement(kid, &n);
      kid->Release();
      kid = n;
    }
    if (walk) walk->Release();
    e->Release();
  }
  c->Release();
  CoUninitialize();
}

TEST(uia_client) {
  _putenv("NTK_A11Y=1");
  N_Double_Window win(320, 300, "Main window");
  N_Button b(10, 10, 80, 30, "Press me");
  win.end();
  show(&win);
  std::string names;
  bool no_client = false, done = false;
  HWND hwnd = n_xid(&win);
  std::thread t([&] { ask(hwnd, &names, &no_client); N_Task::post([&] { done = true; }); });
  bool in_time = wait_until([&] { return done; }, 20);
  CHECK(in_time);
  if (!in_time) { t.detach(); exit(1); }          // it has our variables
  t.join();
  if (no_client) printf("    (no UI Automation client here)\n");
  else {
    CHECK_EQ(names.substr(0, 12), "Main window:");
    CHECK(names.find("[Press me]") != std::string::npos);      // the title bar is one, too
  }
  _putenv("NTK_A11Y=0");
}
#endif
