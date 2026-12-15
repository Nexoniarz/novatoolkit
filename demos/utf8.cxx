//
// UTF-8 test program for NovaToolkit (NTK).
//
// Copyright 1998-2026 by Bill Spitzak and others.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.  If this
// file is missing or damaged, see the license at:
//
//     https://www.fltk.org/COPYING.php
//
// Please see the following page on how to report bugs and issues:
//
//     https://www.fltk.org/bugs.php
//

#include <NTK/Ntk.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Scroll.H>
#include <NTK/N_Choice.H>
#include <NTK/N_Input.H>
#include <NTK/N_Box.H>
#include <NTK/N_Tile.H>
#include <NTK/N_Hold_Browser.H>
#include <NTK/N_Value_Output.H>
#include <NTK/N_Button.H>
#include <NTK/N_Check_Button.H>
#include <NTK/N_Output.H>
#include <NTK/n_draw.H>
#include <NTK/n_utf8.h>
#include <NTK/n_string_functions.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

//
// Font chooser widget for the NovaToolkit(NTK).
//

static const int DEF_SIZE = 16; // default value for the font size picker

static N_Double_Window *fnt_chooser_win;
static N_Hold_Browser *fontobj;
static N_Hold_Browser *sizeobj;

static N_Value_Output *fnt_cnt;
static N_Button *refresh_btn;
static N_Button *choose_btn;
static N_Output *fix_prop;
static N_Check_Button *own_face;

static int  **sizes = NULL;
static int  *numsizes = NULL;
static int  pickedsize = DEF_SIZE;
static char label[1000];

static N_Double_Window *main_win;
static N_Scroll *thescroll;
static N_Font extra_font;

static int font_count = 0;
static int first_free = 0;

static void cb_exit(N_Button*, void*) {
  if(fnt_chooser_win) fnt_chooser_win->hide();
  if(main_win) main_win->hide();
} /* cb_exit */

/*
 Class for displaying sample fonts.
 */
class FontDisplay : public N_Widget
{
  void draw(void) NTK_OVERRIDE;

public:
  int  font, size;

  int test_fixed_pitch(void);

  FontDisplay(N_Boxtype B, int X, int Y, int W, int H, const char *L = 0)
  : N_Widget(X, Y, W, H, L)
  {
    box(B);
    font = 0;
    size = DEF_SIZE;
  }
};


/*
 Draw the sample text.
 */
void FontDisplay::draw(void)
{
  draw_box();
  n_font((N_Font)font, size);
  n_color(NTK_BLACK);
  n_draw(label(), x() + 3, y() + 3, w() - 6, h() - 6, align());
}


int FontDisplay::test_fixed_pitch(void)
{
  int w1, w2;
  int h1, h2;

  w1 = w2 = 0;
  h1 = h2 = 0;

  n_font((N_Font)font, size);

  n_measure("MHMHWWMHMHMHM###WWX__--HUW", w1, h1, 0);
  n_measure("iiiiiiiiiiiiiiiiiiiiiiiiii", w2, h2, 0);

  if (w1 == w2) return 1; // exact match - fixed pitch

  // Is the font "nearly" fixed pitch? If it is within 5%, say it is...
  double f1 = (double)w1;
  double f2 = (double)w2;
  double delta = fabs(f1 - f2) * 5.0;
  if (delta <= f1) return 2; // nearly fixed pitch...

  return 0; // NOT fixed pitch
}


static FontDisplay *textobj;


static void size_cb(N_Widget *, long)
{
  int size_idx = sizeobj->value();

  if (!size_idx) return;

  const char *c = sizeobj->text(size_idx);

  while (*c < '0' || *c > '9') c++; // find the first numeric char
  pickedsize = atoi(c);             // convert the number string to a value

  // Now set the font view to the selected size and redraw it.
  textobj->size = pickedsize;
  textobj->redraw();
}


static void font_cb(N_Widget *, long)
{
  int font_idx = fontobj->value() + first_free;

  if (!font_idx) return;
  font_idx--;

  textobj->font = font_idx;
  sizeobj->clear();

  int  size_count = numsizes[font_idx-first_free];
  int *size_array = sizes[font_idx-first_free];
  if (!size_count)
  {
    // no preferred sizes - probably TT fonts etc...
  }
  else if (size_array[0] == 0)
  {
    // many sizes, probably a scaleable font with preferred sizes
    int j = 1;
    for (int i = 1; i <= 64 || i < size_array[size_count - 1]; i++)
    {
      char buf[16];
      if (j < size_count && i == size_array[j])
      {
        snprintf(buf, 16, "@b%d", i);
        j++;
      }
      else
        snprintf(buf, 16, "%d", i);
      sizeobj->add(buf);
    }
    sizeobj->value(pickedsize);
  }
  else
  {
    // some sizes, probably a font with a few fixed sizes available
    int w = 0;
    for (int i = 0; i < size_count; i++)
    {
      // find the nearest available size to the current picked size
      if (size_array[i] <= pickedsize) w = i;

      char buf[16];
      snprintf(buf, 16, "@b%d", size_array[i]);
      sizeobj->add(buf);
    }
    sizeobj->value(w + 1);
  }
  size_cb(sizeobj, 0); // force selection of nearest valid size, then redraw

  // Now check to see if the font looks like a fixed pitch font or not...
  int looks_fixed = textobj->test_fixed_pitch();
  if(looks_fixed)
  {
    if (looks_fixed > 1)
      fix_prop->value("near");
    else
      fix_prop->value("fixed");
  }
  else
  {
    fix_prop->value("prop");
  }
}


static void choose_cb(N_Widget *, long)
{
  int font_idx = fontobj->value() + first_free;
  if (!font_idx)
  {
    puts("No font chosen");
  }
  else
  {
    int font_type;
    font_idx -= 1;
    const char *name = Ntk::get_font_name((N_Font)font_idx, &font_type);
    printf("idx %d\nUser name :%s:\n", font_idx, name);
    printf("NTK name :%s:\n", Ntk::get_font((N_Font)font_idx));

    Ntk::set_font(extra_font, (N_Font)font_idx);
    //          Ntk::set_font(extra_font, Ntk::get_font((N_Font)font_idx));
  }

  int size_idx = sizeobj->value();
  if (!size_idx)
  {
    puts("No size selected");
  }
  else
  {
    const char *c = sizeobj->text(size_idx);
    while (*c < '0' || *c > '9') c++; // find the first numeric char
    int pickedsize = atoi(c);         // convert the number string to a value

    printf("size %d\n\n", pickedsize);
  }

  fflush(stdout);
  main_win->redraw();
}


static void refresh_cb(N_Widget *, long)
{
  main_win->redraw();
}


static void own_face_cb(N_Widget *, void *)
{
  int font_idx;
  int cursor_restore = 0;
  static int i_was = -1; // used to keep track of where we were in the list...

  if (i_was < 0) { // not been here before
    i_was = 1;
  } else {
    i_was = fontobj->topline(); // record which was the topmost visible line
    fontobj->clear();
    // Populating the font widget can be slower than an old dog with three legs
    // on a bad day, show a wait cursor
    fnt_chooser_win->cursor(NTK_CURSOR_WAIT);
    cursor_restore = 1;
  }


  // Populate the font list with the names of the fonts found
  for (font_idx = first_free; font_idx < font_count; font_idx++)
  {
    int font_type;
    const char *name = Ntk::get_font_name((N_Font)font_idx, &font_type);
    char buffer[128];

    if(own_face->value() == 0) {
      char *p = buffer;
      // if the font is BOLD, set the bold attribute in the list
      if (font_type & NTK_BOLD) {
        *p++ = '@';
        *p++ = 'b';
      }
      if (font_type & NTK_ITALIC) { //  ditto for italic fonts
        *p++ = '@';
        *p++ = 'i';
      }
      // Suppress subsequent formatting - some MS fonts have '@' in their name
      *p++ = '@';
      *p++ = '.';
      strcpy(p, name);
    } else {
      // Show font in its own face
      // this is neat, but really slow on some systems:
      // uses each font to display its own name
      snprintf (buffer, sizeof(buffer), "@F%d@.%s", font_idx, name);
    }
    fontobj->add(buffer);
  }
  // now put the browser position back the way it was... more or less
  fontobj->topline(i_was);
  // restore the cursor
  if(cursor_restore) fnt_chooser_win->cursor(NTK_CURSOR_DEFAULT);
}


static void create_font_widget()
{
  // Create the font sample label
  strcpy(label, "Font Sample\n");
  int i = 12; // strlen(label);
  int n = 0;
  ulong c;
  for (c = ' '+1; c < 127; c++) {
    if (!(c&0x1f)) label[i++]='\n';
    if (c == '@') label[i++] = '@';
    label[i++] = (char)c;
  }
  label[i++] = '\n';
  for (c = 0xA1; c < 0x600; c += 9) {
    if (!(++n&(0x1f))) label[i++]='\n';
    i += n_utf8encode((unsigned int)c, label + i);
  }
  label[i] = 0;

  // Create the window layout
  fnt_chooser_win = new N_Double_Window(380, 420, "Font Selector");
  {
    N_Tile *tile = new N_Tile(0, 0, 380, 420);
    {
      N_Group *textgroup = new N_Group(0, 0, 380, 105);
      {

        textobj = new FontDisplay(NTK_FRAME_BOX, 10, 10, 360, 90, label);
        textobj->align(NTK_ALIGN_TOP|NTK_ALIGN_LEFT|NTK_ALIGN_INSIDE|NTK_ALIGN_CLIP);
        textobj->color(53, 3);

        textgroup->box(NTK_FLAT_BOX);
        textgroup->resizable(textobj);
        textgroup->end();
      }
      N_Group *fontgroup = new N_Group(0, 105, 380, 315);
      {
        fontobj = new N_Hold_Browser(10, 110, 290, 270);
        fontobj->box(NTK_FRAME_BOX);
        fontobj->color(53, 3);
        fontobj->callback(font_cb);
        fnt_chooser_win->resizable(fontobj);

        sizeobj = new N_Hold_Browser(310, 110, 60, 270);
        sizeobj->box(NTK_FRAME_BOX);
        sizeobj->color(53, 3);
        sizeobj->callback(size_cb);

        // Create the status bar
        N_Group *stat_bar = new N_Group (10, 385, 380, 30);
        {
          fnt_cnt = new N_Value_Output(10, 390, 40, 20);
          fnt_cnt->label("fonts");
          fnt_cnt->align(NTK_ALIGN_RIGHT);

          fix_prop = new N_Output(100, 390, 40, 20);
          fix_prop->color(NTK_BACKGROUND_COLOR);
          fix_prop->value("prop");
          fix_prop->clear_visible_focus();

          own_face = new N_Check_Button(150, 390, 40, 20, "Self");
          own_face->value(0);
          own_face->type(NTK_TOGGLE_BUTTON);
          own_face->clear_visible_focus();
          own_face->callback(own_face_cb);
          own_face->tooltip("Display font names in their own face");

          N_Box * dummy = new N_Box(220, 390, 1, 1);

          choose_btn = new N_Button(240, 385, 60, 30);
          choose_btn->label("Select");
          choose_btn->callback(choose_cb);

          refresh_btn = new N_Button(310, 385, 60, 30);
          refresh_btn->label("Refresh");
          refresh_btn->callback(refresh_cb);

          stat_bar->resizable (dummy);
          stat_bar->end();
        }

        fontgroup->box(NTK_FLAT_BOX);
        fontgroup->resizable(fontobj);
        fontgroup->end();
      }
      tile->end();
    }
    fnt_chooser_win->resizable(tile);
    fnt_chooser_win->end();
        fnt_chooser_win->callback((N_Callback*)cb_exit);
  }
}


int make_font_chooser(void)
{
  int font_idx;

  // create the widget frame
  create_font_widget();

  // Load the system's available fonts
#if defined(NTK_USE_X11) && !defined(NTK_USE_CAIRO)
  // ask for everything that claims to be iso10646 compatible
  font_count = Ntk::set_fonts("-*-*-*-*-*-*-*-*-*-*-*-*-iso10646-1");
#else
  // ask for everything
  font_count = Ntk::set_fonts("*");
#endif

  // allocate space for the sizes and numsizes array, now we know how many
  // entries it needs
  sizes = new int*[font_count];
  numsizes = new int[font_count];

  // Populate the font list with the names of the fonts found
  first_free = NTK_FREE_FONT;
  for (font_idx = first_free; font_idx < font_count; font_idx++)
  {
    // Find out how many sizes are supported for each font face
    int *size_array;
    int size_count = Ntk::get_font_sizes((N_Font)font_idx, size_array);
    numsizes[font_idx-first_free] = size_count;
    // if the font has multiple sizes, populate the 2-D sizes array
    if (size_count)
    {
      sizes[font_idx-first_free] = new int[size_count];
      for (int j = 0; j < size_count; j++)
        sizes[font_idx-first_free][j] = size_array[j];
    }
  } // end of font list filling loop

  // Call this once to get the font browser loaded up
  own_face_cb(NULL, 0);

  fontobj->value(1);
  // optional hard-coded font for testing - do not use!
  //    fontobj->textfont(261);

  font_cb(fontobj, 0);

  fnt_cnt->value(font_count);

  return font_count;

} // make_font_chooser

/* End of Font Chooser Widget code */



/* Unicode Font display widget */

void box_cb(N_Widget* o, void*) {
  thescroll->box(((N_Button*)o)->value() ? NTK_DOWN_FRAME : NTK_NO_BOX);
  thescroll->redraw();
}


class right_left_input : public N_Input
{
public:
  right_left_input (int x, int y, int w, int h) : N_Input(x, y, w, h) {}
  void draw() NTK_OVERRIDE {
    if (type() == NTK_HIDDEN_INPUT) return;
    N_Boxtype b = box();
    if (damage() & NTK_DAMAGE_ALL) draw_box(b, color());
    drawtext(x()+Ntk::box_dx(b)+3, y()+Ntk::box_dy(b),
             w()-Ntk::box_dw(b)-6, h()-Ntk::box_dh(b));
  }
  void drawtext(int X, int Y, int W, int H) {
    n_color(textcolor());
    n_font(textfont(), textsize());
    n_rtl_draw(value(), (int)strlen(value()),
                X + W, Y + n_height() - n_descent());
  }
};


void i7_cb(N_Widget *w, void *d)
{
  int i = 0;
  char nb[] = "01234567";
  N_Input *i7 = (N_Input*)w;
  N_Input *i8 = (N_Input*)d;
  static char buf[1024];
  const char *ptr = i7->value();
  while (ptr && *ptr) {
    if (*ptr < ' ' || *ptr > 126) {
      buf[i++] = '\\';
      buf[i++] = nb[((*ptr >> 6) & 0x3)];
      buf[i++] = nb[((*ptr >> 3) & 0x7)];
      buf[i++] = nb[(*ptr & 0x7)];
    } else {
      if (*ptr == '\\') buf[i++] = '\\';
      buf[i++] = *ptr;
    }
    ptr++;
  }
  buf[i] = 0;
  i8->value(buf);
}


class UCharDropBox : public N_Output {
public:
  UCharDropBox(int x, int y, int w, int h, const char *label=0) :
  N_Output(x, y, w, h, label) { }
  int handle(int event) NTK_OVERRIDE {
    switch (event) {
      case NTK_DND_ENTER: return 1;
      case NTK_DND_DRAG: return 1;
      case NTK_DND_RELEASE: return 1;
      case NTK_PASTE:
      {
        static const char lut[] = "0123456789abcdef";
        const char *t = Ntk::event_text();
        int i, n;
        unsigned int ucode = n_utf8decode(t, t+Ntk::event_length(), &n);
        if (n==0) {
          value("");
          return 1;
        }
        char buffer[200], *d = buffer;
        for (i=0; i<n; i++) *d++ = t[i];
        *d++ = ' ';
        for (i=0; i<n; i++) {
          *d++ = '\\'; *d++ = 'x';
          *d++ = lut[(t[i]>>4)&0x0f]; *d++ = lut[t[i]&0x0f];
        }
        *d++ = ' ';
        *d++ = '0';
        *d++ = 'x';
        *d++ = lut[(ucode>>20)&0x0f]; *d++ = lut[(ucode>>16)&0x0f];
        *d++ = lut[(ucode>>12)&0x0f]; *d++ = lut[(ucode>>8)&0x0f];
        *d++ = lut[(ucode>>4)&0x0f]; *d++ = lut[ucode&0x0f];
        *d++ = 0;
        value(buffer);
      }
        return 1;
    }
    return N_Output::handle(event);
  }
};

int main(int argc, char** argv) {

  const char *utf8 =
    "ABCabcàèéïßîöüã123"                // latin1 / ISO-8859-1
    "\360\237\230\204\360\237\221\215"  // emojis: grinning face with smiling eyes, thumbs up
    ".";                                // final '.'
  int utf8_l = (int)strlen(utf8);       // total length of UTF-8 string

  make_font_chooser();
  extra_font = NTK_TIMES_BOLD_ITALIC;

  /* setup the extra font */
  Ntk::set_font(extra_font,
#ifdef _WIN32
               " Microsoft Sans Serif"
#elif defined(__APPLE__)
               "Monaco"
#else
               "-*-*-*-*-*-*-*-*-*-*-*-*-iso10646-1"
#endif
               );

  // constants for window layout

  const int IW = 240;               // width of input widgets (left col.)
  const int WW = IW + 10 + 5 * 75;  // total window width
  const int WH = 400;               // window height

  main_win = new N_Double_Window (WW, WH, "Unicode Display Test");
  main_win->begin();

  N_Input i1(5, 5, IW, 25);
  i1.value(utf8);
  N_Scroll scroll(IW + 10, 0, 5 * 75, WH);

  int off = 2;
  int end_list = 0x10000 / 16;
  if (argc > 1) {
    off = (int)strtoul(argv[1], NULL, 0);
    end_list = off + 0x10000;
    off /= 16;
    end_list /= 16;
  }
  argc = 1;
  for (int y = off; y < end_list; y++) {
    // skip Unicode space reserved for surrogate pairs (U+D800 ... U+DFFF)
    if (y == 0xD80) { // U+D800
      N_Box *bx = new N_Box(IW + 10, (y - off) * 25, 460, 25);
      bx->label("U+D800 … U+DFFF: UTF-16 surrogate pairs");
      bx->color(n_lighter(NTK_YELLOW));
      bx->box(NTK_DOWN_BOX);
      bx->align(NTK_ALIGN_INSIDE | NTK_ALIGN_LEFT);
      y = 0xE00;
      off += 127;
      if (y >= end_list) break;
    }
    int o = 0;
    char bu[25]; // index label
    char buf[16 * 6]; // utf8 text
    int i = 16 * y;
    for (int x = 0; x < 16; x++) {
      int l;
      l = n_utf8encode(i, buf + o);
      if (l < 1) l = 1;
      o += l;
      i++;
    }
    buf[o] = '\0';
    snprintf(bu, sizeof(bu), "0x%06X", y * 16);
    N_Input *b = new N_Input(IW + 10, (y - off) * 25, 80, 25);
    b->textfont(NTK_COURIER);
    b->value(bu);
    b = new N_Input(IW + 90, (y - off) * 25, 380, 25);
    b->textfont(extra_font);
    b->value(buf);
  }
  scroll.end();
  main_win->resizable(scroll);

  thescroll = &scroll;

  // convert UTF-8 string to lowercase
  char *utf8_lc = (char *)malloc(utf8_l * 3 + 1);
  int llc = n_utf_tolower((const unsigned char *)utf8, utf8_l, utf8_lc);
  utf8_lc[llc] = '\0';

  // convert UTF-8 string to uppercase
  char *utf8_uc = (char *)malloc(utf8_l * 3 + 1);
  int luc = n_utf_toupper((const unsigned char *)utf8, utf8_l, utf8_uc);
  utf8_uc[luc] = '\0';

  N_Input i2(5, 35, IW, 25);
  i2.value(utf8_lc);

  N_Input i3(5, 65, IW, 25);
  i3.value(utf8_uc);

  // free strings that are no longer used
  free(utf8_lc);
  free(utf8_uc);

  const char *ltr_txt = "\\->e\xCC\x82=\xC3\xAA";
  N_Input i4(5, 90, IW, 25);
  i4.value(ltr_txt);
  i4.textfont(extra_font);

  wchar_t r_to_l_txt[] = {/*8238,*/
    1610, 1608, 1606, 1604, 1603, 1608, 1583, 0};

  char abuf[40];
  //  l = n_unicode2utf(r_to_l_txt, 8, abuf);
  int l = n_utf8fromwc(abuf, 40, r_to_l_txt, 8);
  abuf[l] = 0;

  right_left_input i5(5, 115, IW, 50);
  i5.textfont(extra_font);
  i5.textsize(30);
  i5.value(abuf);

  N_Input i7(5, 230, IW, 25);
  N_Input i8(5, 260, IW, 25);
  i7.callback(i7_cb, &i8);
  i7.textsize(20);
  i7.value(abuf);
  i7.when(NTK_WHEN_CHANGED);

  wchar_t r_to_l_txt1[] = { /*8238,*/
    1610, 0x20, 1608, 0x20, 1606, 0x20,
    1604, 0x20, 1603, 0x20, 1608, 0x20, 1583, 0};

  l = n_utf8fromwc(abuf, 40, r_to_l_txt1, 14);
  abuf[l] = 0;
  right_left_input i6(5, 175, IW, 50);
  i6.textfont(extra_font);
  i6.textsize(30);
  i6.value(abuf);

  // Now try Greg Ercolano's Japanese test sequence
  // English: "Do nothing."
  const char *utf8_jp =
    "\xe4\xbd\x95\xe3\x82\x82\xe8\xa1\x8c\xe3\x82\x8b\xe3\x80\x82";

  UCharDropBox db(5, 300, IW, 30);
  db.textsize(16);
  db.value("unichar drop box");

  N_Output o9(5, 330, IW, 45);
  o9.textfont(extra_font);
  o9.textsize(30);
  o9.value(utf8_jp);

  main_win->end();
  main_win->callback((N_Callback*)cb_exit);

  n_set_status(0, 370, 100, 30);

  main_win->show(argc,argv);

  fnt_chooser_win->show();

  int ret = Ntk::run();

  // Free up the sizes arrays we allocated
  if(numsizes) {delete [] numsizes;}
  if(sizes) {delete [] sizes;}

  return ret;
}
