//
// exercisetablerow -- Exercise all aspects of the N_Table_Row widget
//

#include <NTK/Ntk.H>
#include <NTK/N_Window.H>
#include <NTK/N_Input.H>
#include <NTK/N_Check_Button.H>
#include <NTK/N_Choice.H>
#include <NTK/n_draw.H>
#include <NTK/n_ask.H>
#include <NTK/N_Table_Row.H>
#include <NTK/N_Terminal.H>

#include <stdio.h>
#include <string.h>
#include <stdlib.h>     // atoi

#define TERMINAL_HEIGHT 120

// Globals
N_Terminal *G_tty = 0;

// Simple demonstration class to derive from N_Table_Row
class DemoTable : public N_Table_Row
{
private:
    N_Color cell_bgcolor;                              // color of cell's bg color
    N_Color cell_fgcolor;                              // color of cell's fg color
    bool show_callbacks;                                // set to show callback msgs

protected:
    void draw_cell(TableContext context,                // table cell drawing
                   int R=0, int C=0, int X=0, int Y=0, int W=0, int H=0) NTK_OVERRIDE;
    static void event_callback(N_Widget*, void*);
    void event_callback2();                             // callback for table events

public:
    DemoTable(int x, int y, int w, int h, const char *l=0) : N_Table_Row(x,y,w,h,l)
    {
        cell_bgcolor = NTK_WHITE;
        cell_fgcolor = NTK_BLACK;
        show_callbacks = false;
        callback(&event_callback, (void*)this);
        end();
    }
    ~DemoTable() { }
    N_Color GetCellFGColor() const { return(cell_fgcolor); }
    N_Color GetCellBGColor() const { return(cell_bgcolor); }
    void SetCellFGColor(N_Color val) { cell_fgcolor = val; }
    void SetCellBGColor(N_Color val) { cell_bgcolor = val; }
    void ShowCallbacks(bool val)      { show_callbacks = val; }
};

// Handle drawing all cells in table
void DemoTable::draw_cell(TableContext context,
                          int R, int C, int X, int Y, int W, int H)
{
    static char s[40];
    snprintf(s, 40, "%d/%d", R, C);          // text for each cell

    switch ( context )
    {
        case CONTEXT_STARTPAGE:
            n_font(NTK_HELVETICA, 16);
            return;

        case CONTEXT_COL_HEADER:
            n_push_clip(X, Y, W, H);
            {
                n_draw_box(NTK_THIN_UP_BOX, X, Y, W, H, col_header_color());
                n_color(NTK_BLACK);
                n_draw(s, X, Y, W, H, NTK_ALIGN_CENTER);
            }
            n_pop_clip();
            return;

        case CONTEXT_ROW_HEADER:
            n_push_clip(X, Y, W, H);
            {
                n_draw_box(NTK_THIN_UP_BOX, X, Y, W, H, row_header_color());
                n_color(NTK_BLACK);
                n_draw(s, X, Y, W, H, NTK_ALIGN_CENTER);
            }
            n_pop_clip();
            return;

        case CONTEXT_CELL:
        {
            n_push_clip(X, Y, W, H);
            {
                // BG COLOR
                n_color( row_selected(R) ? selection_color() : cell_bgcolor);
                n_rectf(X, Y, W, H);

                // TEXT
                n_color(cell_fgcolor);
                n_draw(s, X, Y, W, H, NTK_ALIGN_CENTER);

                // BORDER
                n_color(color());
                n_rect(X, Y, W, H);
            }
            n_pop_clip();
            return;
        }

        case CONTEXT_TABLE:
            G_tty->printf("TABLE CONTEXT CALLED\n");
            return;

        case CONTEXT_ENDPAGE:
        case CONTEXT_RC_RESIZE:
        case CONTEXT_NONE:
            return;
    }
}

// Callback whenever someone clicks on different parts of the table
void DemoTable::event_callback(N_Widget*, void *data)
{
    DemoTable *o = (DemoTable*)data;
    o->event_callback2();
}

void DemoTable::event_callback2()
{
    int R = callback_row(),
        C = callback_col();
    TableContext context = callback_context();
    const char *name = label() ? label() : "?";
    if ( show_callbacks )
      G_tty->printf("'%s' callback: Row=%d Col=%d Context=%d Event=%d InteractiveResize? %d\n",
                    name, R, C, (int)context, (int)Ntk::event(), (int)is_interactive_resize());
}

// GLOBAL TABLE WIDGET
static DemoTable *G_table = 0;

void setrows_cb(N_Widget*, void *data)
{
    N_Input *in = (N_Input*)data;
    int rows = atoi(in->value());
    if ( rows < 0 ) rows = 0;
    G_table->rows(rows);
}

void setcols_cb(N_Widget*, void *data)
{
    N_Input *in = (N_Input*)data;
    int cols = atoi(in->value());
    if ( cols < 0 ) cols = 0;
    G_table->cols(cols);
}

void setrowheader_cb(N_Widget*, void *data)
{
    N_Check_Button *check = (N_Check_Button*)data;
    G_table->row_header(check->value());
}

void setcolheader_cb(N_Widget*, void *data)
{
    N_Check_Button *check = (N_Check_Button*)data;
    G_table->col_header(check->value());
}

void setrowresize_cb(N_Widget*, void *data)
{
    N_Check_Button *check = (N_Check_Button*)data;
    G_table->row_resize(check->value());
}

void setcolresize_cb(N_Widget*, void *data)
{
    N_Check_Button *check = (N_Check_Button*)data;
    G_table->col_resize(check->value());
}

void setpositionrow_cb(N_Widget *w, void *data)
{
    N_Input *in = (N_Input*)data;
    int toprow = atoi(in->value());
    if ( toprow < 0 || toprow >= G_table->rows() )
        { n_alert("Must be in range 0 thru #rows"); }
    else
        { G_table->row_position(toprow); }
}

void setpositioncol_cb(N_Widget *w, void *data)
{
    N_Input *in = (N_Input*)data;
    int leftcol = atoi(in->value());
    if ( leftcol < 0 || leftcol >= G_table->cols() )
        { n_alert("Must be in range 0 thru #cols"); }
    else
        { G_table->col_position(leftcol); }
}

void setrowheaderwidth_cb(N_Widget *w, void *data)
{
    N_Input *in = (N_Input*)data;
    int val = atoi(in->value());
    if ( val < 1 ) { val = 1; in->value("1"); }
    G_table->row_header_width(val);
}

void setcolheaderheight_cb(N_Widget *w, void *data)
{
    N_Input *in = (N_Input*)data;
    int val = atoi(in->value());
    if ( val < 1 ) { val = 1; in->value("1"); }
    G_table->col_header_height(val);
}

void setrowheadercolor_cb(N_Widget *w, void *data)
{
    N_Input *in = (N_Input*)data;
    int val = atoi(in->value());
    if ( val < 0 ) { n_alert("Must be a color >0"); }
    else { G_table->row_header_color(N_Color(val)); }
}

void setcolheadercolor_cb(N_Widget *w, void *data)
{
    N_Input *in = (N_Input*)data;
    int val = atoi(in->value());
    if ( val < 0 ) { n_alert("Must be a color >0"); }
    else { G_table->col_header_color(N_Color(val)); }
}

void setrowheightall_cb(N_Widget *w, void *data)
{
    N_Input *in = (N_Input*)data;
    int val = atoi(in->value());
    if ( val < 0 ) { val = 0; in->value("0"); }
    G_table->row_height_all(val);
}

void setcolwidthall_cb(N_Widget *w, void *data)
{
    N_Input *in = (N_Input*)data;
    int val = atoi(in->value());
    if ( val < 0 ) { val = 0; in->value("0"); }
    G_table->col_width_all(val);
}

void settablecolor_cb(N_Widget *w, void *data)
{
    N_Input *in = (N_Input*)data;
    int val = atoi(in->value());
    if ( val < 0 ) { n_alert("Must be a color >0"); }
    else { G_table->color(N_Color(val)); }
    G_table->redraw();
}

void setcellfgcolor_cb(N_Widget *w, void *data)
{
    N_Input *in = (N_Input*)data;
    int val = atoi(in->value());
    if ( val < 0 ) { n_alert("Must be a color >0"); }
    else { G_table->SetCellFGColor(N_Color(val)); }
    G_table->redraw();
}

void setcellbgcolor_cb(N_Widget *w, void *data)
{
    N_Input *in = (N_Input*)data;
    int val = atoi(in->value());
    if ( val < 0 ) { n_alert("Must be a color >0"); }
    else { G_table->SetCellBGColor(N_Color(val)); }
    G_table->redraw();
}

char *itoa(int val)
{
    static char s[80];
    snprintf(s, 80, "%d", val);
    return(s);
}

void tablebox_choice_cb(N_Widget *w, void *data)
{
    G_table->table_box((N_Boxtype)(n_intptr_t)data);
    G_table->redraw();
}

void widgetbox_choice_cb(N_Widget *w, void *data)
{
    G_table->box((N_Boxtype)(n_intptr_t)data);
    G_table->resize(G_table->x(), G_table->y(), G_table->w(), G_table->h());
}

void type_choice_cb(N_Widget *w, void *data)
{
    G_table->type((N_Table_Row::TableRowSelectMode)(n_intptr_t)data);
}

N_Menu_Item tablebox_choices[] = {
  {"No Box",         0, tablebox_choice_cb, (void*)NTK_NO_BOX },
  {"Flat Box",       0, tablebox_choice_cb, (void*)NTK_FLAT_BOX },
  {"Up Box",         0, tablebox_choice_cb, (void*)NTK_UP_BOX },
  {"Down Box",       0, tablebox_choice_cb, (void*)NTK_DOWN_BOX },
  {"Up Frame",       0, tablebox_choice_cb, (void*)NTK_UP_FRAME },
  {"Down Frame",     0, tablebox_choice_cb, (void*)NTK_DOWN_FRAME },
  {"Thin Up Box",    0, tablebox_choice_cb, (void*)NTK_THIN_UP_BOX },
  {"Thin Down Box",  0, tablebox_choice_cb, (void*)NTK_THIN_DOWN_BOX },
  {"Thin Up Frame",  0, tablebox_choice_cb, (void*)NTK_THIN_UP_FRAME },
  {"Thin Down Frame",0, tablebox_choice_cb, (void*)NTK_THIN_DOWN_FRAME },
  {"Engraved Box",   0, tablebox_choice_cb, (void*)NTK_ENGRAVED_BOX },
  {"Embossed Box",   0, tablebox_choice_cb, (void*)NTK_EMBOSSED_BOX },
  {"Engraved Frame", 0, tablebox_choice_cb, (void*)NTK_ENGRAVED_FRAME },
  {"Embossed Frame", 0, tablebox_choice_cb, (void*)NTK_EMBOSSED_FRAME },
  {"Border Box",     0, tablebox_choice_cb, (void*)NTK_BORDER_BOX },
  {"Shadow Box",     0, tablebox_choice_cb, (void*)NTK_SHADOW_BOX },
  {"Border Frame",   0, tablebox_choice_cb, (void*)NTK_BORDER_FRAME },
  {0}
};

N_Menu_Item widgetbox_choices[] = {
  {"No Box",         0, widgetbox_choice_cb, (void*)NTK_NO_BOX },
//{"Flat Box",       0, widgetbox_choice_cb, (void*)NTK_FLAT_BOX },
//{"Up Box",         0, widgetbox_choice_cb, (void*)NTK_UP_BOX },
//{"Down Box",       0, widgetbox_choice_cb, (void*)NTK_DOWN_BOX },
  {"Up Frame",       0, widgetbox_choice_cb, (void*)NTK_UP_FRAME },
  {"Down Frame",     0, widgetbox_choice_cb, (void*)NTK_DOWN_FRAME },
//{"Thin Up Box",    0, widgetbox_choice_cb, (void*)NTK_THIN_UP_BOX },
//{"Thin Down Box",  0, widgetbox_choice_cb, (void*)NTK_THIN_DOWN_BOX },
  {"Thin Up Frame",  0, widgetbox_choice_cb, (void*)NTK_THIN_UP_FRAME },
  {"Thin Down Frame",0, widgetbox_choice_cb, (void*)NTK_THIN_DOWN_FRAME },
//{"Engraved Box",   0, widgetbox_choice_cb, (void*)NTK_ENGRAVED_BOX },
//{"Embossed Box",   0, widgetbox_choice_cb, (void*)NTK_EMBOSSED_BOX },
  {"Engraved Frame", 0, widgetbox_choice_cb, (void*)NTK_ENGRAVED_FRAME },
  {"Embossed Frame", 0, widgetbox_choice_cb, (void*)NTK_EMBOSSED_FRAME },
//{"Border Box",     0, widgetbox_choice_cb, (void*)NTK_BORDER_BOX },
//{"Shadow Box",     0, widgetbox_choice_cb, (void*)NTK_SHADOW_BOX },
  {"Border Frame",   0, widgetbox_choice_cb, (void*)NTK_BORDER_FRAME },
  {0}
};

N_Menu_Item type_choices[] = {
  {"SelectNone",         0, type_choice_cb, (void*)N_Table_Row::SELECT_NONE },
  {"SelectSingle",       0, type_choice_cb, (void*)N_Table_Row::SELECT_SINGLE },
  {"SelectMulti",        0, type_choice_cb, (void*)N_Table_Row::SELECT_MULTI },
  {0}
};

int main(int argc, char **argv)
{
    N_Window win(900, 730+TERMINAL_HEIGHT);

    G_tty = new N_Terminal(0,730,win.w(),TERMINAL_HEIGHT);

    G_table = new DemoTable(20, 20, 860, 460, "Demo");
    G_table->selection_color(NTK_YELLOW);
    G_table->when(NTK_WHEN_RELEASE|NTK_WHEN_CHANGED);
    G_table->table_box(NTK_NO_BOX);
    G_table->col_resize_min(4);
    G_table->row_resize_min(4);

    // ROWS
    G_table->row_header(1);
    G_table->row_header_width(60);
    G_table->row_resize(1);
    G_table->rows(500);
    G_table->row_height_all(20);

    // COLS
    G_table->cols(500);
    G_table->col_header(1);
    G_table->col_header_height(25);
    G_table->col_resize(1);
    G_table->col_width_all(80);

    // After initialization, show table's callbacks
    G_table->ShowCallbacks(true);

    // Add children to window
    win.begin();

    // ROW
    N_Input setrows(150, 500, 120, 25, "Rows");
    setrows.labelsize(12);
    setrows.value(itoa(G_table->rows()));
    setrows.callback(setrows_cb, (void*)&setrows);
    setrows.when(NTK_WHEN_RELEASE);

    N_Input rowheightall(400, 500, 120, 25, "Row Height");
    rowheightall.labelsize(12);
    rowheightall.value(itoa(G_table->row_height(0)));
    rowheightall.callback(setrowheightall_cb, (void*)&rowheightall);
    rowheightall.when(NTK_WHEN_RELEASE);

    N_Input positionrow(650, 500, 120, 25, "Row Position");
    positionrow.labelsize(12);
    positionrow.value("1");
    positionrow.callback(setpositionrow_cb, (void*)&positionrow);
    positionrow.when(NTK_WHEN_RELEASE);

    // COL
    N_Input setcols(150, 530, 120, 25, "Cols");
    setcols.labelsize(12);
    setcols.value(itoa(G_table->cols()));
    setcols.callback(setcols_cb, (void*)&setcols);
    setcols.when(NTK_WHEN_RELEASE);

    N_Input colwidthall(400, 530, 120, 25, "Col Width");
    colwidthall.labelsize(12);
    colwidthall.value(itoa(G_table->col_width(0)));
    colwidthall.callback(setcolwidthall_cb, (void*)&colwidthall);
    colwidthall.when(NTK_WHEN_RELEASE);

    N_Input positioncol(650, 530, 120, 25, "Col Position");
    positioncol.labelsize(12);
    positioncol.value("1");
    positioncol.callback(setpositioncol_cb, (void*)&positioncol);
    positioncol.when(NTK_WHEN_RELEASE);

    // ROW HEADER
    N_Input rowheaderwidth(150, 570, 120, 25, "Row Header Width");
    rowheaderwidth.labelsize(12);
    rowheaderwidth.value(itoa(G_table->row_header_width()));
    rowheaderwidth.callback(setrowheaderwidth_cb, (void*)&rowheaderwidth);
    rowheaderwidth.when(NTK_WHEN_RELEASE);

    N_Input rowheadercolor(400, 570, 120, 25, "Row Header Color");
    rowheadercolor.labelsize(12);
    rowheadercolor.value(itoa((int)G_table->row_header_color()));
    rowheadercolor.callback(setrowheadercolor_cb, (void*)&rowheadercolor);
    rowheadercolor.when(NTK_WHEN_RELEASE);

    N_Check_Button rowheader(550, 570, 120, 25, "Row Headers?");
    rowheader.labelsize(12);
    rowheader.callback(setrowheader_cb, (void*)&rowheader);
    rowheader.value(G_table->row_header() ? 1 : 0);

    N_Check_Button rowresize(700, 570, 120, 25, "Row Resize?");
    rowresize.labelsize(12);
    rowresize.callback(setrowresize_cb, (void*)&rowresize);
    rowresize.value(G_table->row_resize() ? 1 : 0);

    // COL HEADER
    N_Input colheaderheight(150, 600, 120, 25, "Col Header Height");
    colheaderheight.labelsize(12);
    colheaderheight.value(itoa(G_table->col_header_height()));
    colheaderheight.callback(setcolheaderheight_cb, (void*)&colheaderheight);
    colheaderheight.when(NTK_WHEN_RELEASE);

    N_Input colheadercolor(400, 600, 120, 25, "Col Header Color");
    colheadercolor.labelsize(12);
    colheadercolor.value(itoa((int)G_table->col_header_color()));
    colheadercolor.callback(setcolheadercolor_cb, (void*)&colheadercolor);
    colheadercolor.when(NTK_WHEN_RELEASE);

    N_Check_Button colheader(550, 600, 120, 25, "Col Headers?");
    colheader.labelsize(12);
    colheader.callback(setcolheader_cb, (void*)&colheader);
    colheader.value(G_table->col_header() ? 1 : 0);

    N_Check_Button colresize(700, 600, 120, 25, "Col Resize?");
    colresize.labelsize(12);
    colresize.callback(setcolresize_cb, (void*)&colresize);
    colresize.value(G_table->col_resize() ? 1 : 0);

    N_Choice tablebox(150, 640, 120, 25, "Table Box");
    tablebox.labelsize(12);
    tablebox.textsize(12);
    tablebox.menu(tablebox_choices);
    tablebox.value(0);

    N_Choice widgetbox(150, 670, 120, 25, "Widget Box");
    widgetbox.labelsize(12);
    widgetbox.textsize(12);
    widgetbox.menu(widgetbox_choices);
    widgetbox.value(2);         // down frame

    N_Input tablecolor(400, 640, 120, 25, "Table Color");
    tablecolor.labelsize(12);
    tablecolor.value(itoa((int)G_table->color()));
    tablecolor.callback(settablecolor_cb, (void*)&tablecolor);
    tablecolor.when(NTK_WHEN_RELEASE);

    N_Input cellbgcolor(400, 670, 120, 25, "Cell BG Color");
    cellbgcolor.labelsize(12);
    cellbgcolor.value(itoa((int)G_table->GetCellBGColor()));
    cellbgcolor.callback(setcellbgcolor_cb, (void*)&cellbgcolor);
    cellbgcolor.when(NTK_WHEN_RELEASE);

    N_Input cellfgcolor(400, 700, 120, 25, "Cell FG Color");
    cellfgcolor.labelsize(12);
    cellfgcolor.value(itoa((int)G_table->GetCellFGColor()));
    cellfgcolor.callback(setcellfgcolor_cb, (void*)&cellfgcolor);
    cellfgcolor.when(NTK_WHEN_RELEASE);

    N_Choice type(650, 640, 120, 25, "Type");
    type.labelsize(12);
    type.textsize(12);
    type.menu(type_choices);
    type.value(2);

    win.end();
    win.resizable(*G_table);
    win.show(argc, argv);

    return(Ntk::run());
}
