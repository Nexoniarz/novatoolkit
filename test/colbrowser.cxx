//
// X Color Browser demo program for NovaToolkit (NTK).
//
// Copyright 1998-2019 by Bill Spitzak and others.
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
#include <NTK/N_Button.H>
#include <NTK/N_Value_Slider.H>
#include <NTK/N_Hold_Browser.H>
#include <NTK/N_Box.H>

#include <NTK/n_ask.H>
#include <NTK/filename.H>

#include <stdlib.h>
#include <stdio.h>
#include <string.h>


// some constants

#define MAX_RGB 3000

#define NTK_FREE_COL4    ((N_Color)(NTK_FREE_COLOR+3))
#define NTK_INDIANRED    ((N_Color)(164))


static N_Double_Window *cl;
static N_Box *rescol;
static N_Button *dbobj;
static N_Hold_Browser *colbr;
static N_Value_Slider *rs, *gs, *bs;

static char dbname[NTK_PATH_MAX];

static void create_form_cl(void);
static int load_browser(const char *);

typedef struct { int r, g, b; } RGBdb;

static RGBdb rgbdb[MAX_RGB];


int main(int argc, char *argv[]) {
  int i;
  Ntk::args_to_utf8(argc, argv); // for MSYS2/MinGW
  if (!Ntk::args(argc, argv, i)) Ntk::fatal(Ntk::help);
  const char *dbname = (i < argc) ? argv[i] : "rgb.txt";

  create_form_cl();

  if (load_browser(dbname))
    dbobj->label(dbname);
  else
    dbobj->label("None");
  dbobj->redraw();

  cl->size_range(cl->w(),cl->h(),2*cl->w(),2*cl->h());

  cl->label("RGB Browser");
  cl->free_position();
  cl->show(argc,argv);

  return Ntk::run();
}


static void set_entry(int i)
{
  RGBdb *db = rgbdb + i;
  Ntk::set_color(NTK_FREE_COL4, db->r, db->g, db->b);
  rs->value(db->r);
  gs->value(db->g);
  bs->value(db->b);
  rescol->redraw();
}


static void br_cb(N_Widget *ob, long)
{
  int r = ((N_Browser *)ob)->value();

  if (r <= 0)
    return;
  set_entry(r - 1);
}


static int read_entry(FILE * fp, int *r, int *g, int *b, char *name)
{
  int  n;
  char buf[512], *p;

  if (!fgets(buf, sizeof(buf) - 1, fp))
    return 0;

  if(buf[0] == '!') {
    if (fgets(buf,sizeof(buf)-1,fp)==0) {
      /* ignore */
    }
  }

  if(sscanf(buf, " %d %d %d %n", r, g, b, &n) < 3)
    return 0;

  p = buf + n;

  /* squeeze out all spaces */
  while (*p)
  {
    if (*p != ' ' && *p != '\n')
      *name++ = *p;
    p++;
  }
  *name = 0;

  return (feof(fp) || ferror(fp)) ? 0 : 1;
}


static int load_browser(const char *fname)
{
  FILE *fp;
  RGBdb *db = rgbdb, *dbs = db + MAX_RGB;
  int r, g, b,  lr  = -1 , lg = -1, lb = -1;
  char name[256], buf[300];

  if (!(fp = n_fopen(fname, "r"))) {
    n_alert("Load:\nCan't open '%s'", fname);
    return 0;
  }

  /* read the items */

  for (; db < dbs && read_entry(fp, &r, &g, &b, name);)
  {
    db->r = r;
    db->g = g;
    db->b = b;

    /* unique the entries on the fly */
    if (lr != r || lg != g || lb != b)
    {
      db++;
      lr = r;
      lg = g;
      lb = b;
      snprintf(buf, sizeof(buf), "(%3d %3d %3d) %s", r, g, b, name);
      colbr->add(buf);
    }
  }
  fclose(fp);

  if (db < dbs)
    db->r = 1000;               /* sentinel */
  else
  {
    db--;
    db->r = 1000;
  }

  colbr->topline(1);
  colbr->select(1,1);
  set_entry(0);

  return 1;
}


static int search_entry(int r, int g, int b)
{
  RGBdb *db = rgbdb;
  int i, j, diffr, diffg, diffb;
  unsigned int diff, mindiff;

  mindiff = (unsigned int)~0;
  for (i = j = 0; db->r < 256; db++, i++)
  {
    diffr = r - db->r;
    diffg = g - db->g;
    diffb = b - db->b;

#ifdef NTK_LINEAR
    diff = unsigned(3.0 * (NTK_abs(r - db->r)) +
                    (5.9 * NTK_abs(g - db->g)) +
                    (1.1 * (NTK_abs(b - db->b))));
#else
    diff = unsigned(3.0 * (diffr *diffr) +
                    5.9 * (diffg *diffg) +
                    1.1 * (diffb *diffb));
#endif

    if (mindiff > diff)
    {
      mindiff = diff;
      j = i;
    }
  }

  return j;
}


static void search_rgb(N_Widget *, long)
{
  int r, g, b, i;
  int top  = colbr->topline();

  r = int(rs->value());
  g = int(gs->value());
  b = int(bs->value());

  // n_freeze_form(cl);
  Ntk::set_color(NTK_FREE_COL4, r, g, b);
  rescol->redraw();
  i = search_entry(r, g, b);
  /* change topline only if necessary */
  if(i < top || i > (top+15))
    colbr->topline(i-8);
  colbr->select(i+1, 1);
  // n_unfreeze_form(cl);
}


/* change database */
static void db_cb(N_Widget * ob, long)
{
  const char *p = n_input("Enter New Database Name", dbname);
  char buf[512];

  if (!p || strcmp(p, dbname) == 0)
    return;

  strcpy(buf, p);
  if (load_browser(buf))
    strcpy(dbname, buf);
  else
    ob->label(dbname);
}


static void done_cb(N_Widget *, long)
{
  exit(0);
}


static void create_form_cl(void)
{
  if (cl)
    return;

  cl = new N_Double_Window(400,385);
  cl->box(NTK_UP_BOX);
  cl->color(NTK_INDIANRED, NTK_GRAY);

  N_Box *title = new N_Box(40, 10, 300, 30, "Color Browser");
  title->box(NTK_NO_BOX);
  title->labelcolor(NTK_RED);
  title->labelsize(32);
  title->labelfont(NTK_HELVETICA_BOLD);
  title->labeltype(NTK_SHADOW_LABEL);

  dbobj = new N_Button(40, 50, 300, 25, "");
  dbobj->type(NTK_NORMAL_BUTTON);
  dbobj->box(NTK_BORDER_BOX);
  dbobj->color(NTK_INDIANRED,NTK_INDIANRED);
  dbobj->callback(db_cb, 0);

  colbr = new N_Hold_Browser(10, 90, 280, 240, "");
  colbr->textfont(NTK_COURIER);
  colbr->callback(br_cb, 0);
  colbr->box(NTK_DOWN_BOX);

  rescol = new N_Box(300, 90, 90, 35, "");
  rescol->color(NTK_FREE_COL4, NTK_FREE_COL4);
  rescol->box(NTK_BORDER_BOX);

  rs = new N_Value_Slider(300, 130, 30, 200, "");
  rs->type(NTK_VERT_FILL_SLIDER);
  rs->color(NTK_INDIANRED, NTK_RED);
  rs->bounds(0, 255);
  rs->precision(0);
  rs->callback(search_rgb, 0);
  rs->when(NTK_WHEN_RELEASE);

  gs = new N_Value_Slider(330, 130, 30, 200, "");
  gs->type(NTK_VERT_FILL_SLIDER);
  gs->color(NTK_INDIANRED, NTK_GREEN);
  gs->bounds(0, 255);
  gs->precision(0);
  gs->callback(search_rgb, 1);
  gs->when(NTK_WHEN_RELEASE);

  bs = new N_Value_Slider(360, 130, 30, 200, "");
  bs->type(NTK_VERT_FILL_SLIDER);
  bs->color(NTK_INDIANRED, NTK_BLUE);
  bs->bounds(0, 255);
  bs->precision(0);
  bs->callback(search_rgb, 2);
  bs->when(NTK_WHEN_RELEASE);

  N_Button *done = new N_Button(160, 345, 80, 30, "Done");
  done->type(NTK_NORMAL_BUTTON);
  done->callback(done_cb, 0);

  cl->end();
  cl->resizable(cl);
}
