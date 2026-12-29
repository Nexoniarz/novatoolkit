//
// N_Flex widget header file for NovaToolkit (NTK).
//
// Copyright 2020 by Karsten Pedersen
// Copyright 2022-2024 by Bill Spitzak and others.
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

#ifndef N_Flex_H
#define N_Flex_H

#include <NTK/N_Group.H>
#include <NTK/N_Box.H>
#include <vector>

/**
  N_Flex is a container (layout) widget for one row or one column of widgets.

  It provides flexible positioning of its children either in one row or in one
  column.

  N_Flex is designed to be as simple as possible. You can set individual widget
  sizes or let N_Flex position and size the widgets to fit in the container.
  All "flexible" (i.e. non-fixed size) widgets are assigned the same width or
  height, respectively. For details see below.

  You can set the margins \b around all children at the inner side of the box
  frame (if any). N_Flex supports setting different margin sizes on top,
  bottom, left, and right sides.
  The default margin size is 0 on all edges of the container.

  You can set the gap size \b between all children. The gap size is always the
  same between all of its children. This is similar to the 'spacing' of N_Pack.
  The default gap size is 0.

  N_Flex can either consist of a single row, i.e. \p type(N_Flex::HORIZONTAL)
  or a single column, i.e. \p type(N_Flex::VERTICAL). The default value is
  N_Flex::VERTICAL for consistency with N_Pack but you can use \p type()
  to assign a row (N_Flex::HORIZONTAL) layout.

  If type() == N_Flex::HORIZONTAL widgets are resized horizontally to fit in
  the container and their height is the full N_Flex height minus border size
  and margins. You can set a fixed widget width by using fixed().

  If type() == N_Flex::VERTICAL widgets are resized vertically to fit in
  the container and their width is the full N_Flex width minus border size
  and margins. You can set a fixed widget height by using fixed().

  To create arbitrary spacing you can use invisible boxes of flexible or
  fixed sizes (see example below).

  Alternate constructors let you specify the layout as N_Flex::HORIZONTAL or
  N_Flex::VERTICAL directly. N_Flex::ROW is an alias of N_Flex::HORIZONTAL
  and N_Flex::COLUMN is an alias of N_Flex::VERTICAL.

  The default box type is NTK_NO_BOX as inherited from N_Group. You \b may
  need to set a box type with a solid background depending on your layout.

  \b Important: You should always make sure that the N_Flex container cannot
  be resized smaller than its designed minimal size. This can usually be done by
  setting a size_range() on the window as shown in the example below. N_Flex
  does not take care of sensible sizes. If it is resized too small the behavior
  is undefined, i.e. widgets may overlap and/or shrink to zero size.

  \b Hint: In many cases N_Flex can be used as a drop-in replacement
  for N_Pack. This is the recommended single row/column container
  since NTK 1.4.0. Its resizing behavior is much more predictable
  than that of N_Pack which <i>"resizes itself to shrink-wrap itself
  around all of the children"</i>.

  N_Flex containers can be nested so you can create flexible layouts with
  multiple columns and rows. However, if your UI design is more complex you
  may want to use N_Grid instead.

  Example:
  \image html N_Flex_simple.png
  \image latex  N_Flex_simple.png "N_Flex" width=6cm

  Example code:
  \code
  #include <NTK/Ntk.H>
  #include <NTK/N_Double_Window.H>
  #include <NTK/N_Flex.H>
  #include <NTK/N_Box.H>
  #include <NTK/N_Button.H>

  int main(int argc, char **argv) {
    N_Double_Window window(410, 40, "Simple N_Flex Demo");
    N_Flex flex(5, 5, 400, 30, N_Flex::HORIZONTAL);
    N_Button b1(0, 0, 0, 0, "File");
    N_Button b2(0, 0, 0, 0, "Save");
    N_Box    bx(0, 0, 0, 0);
    N_Button b3(0, 0, 0, 0, "Exit");
    flex.fixed(bx, 60); // set fix width of invisible box
    flex.gap(10);
    flex.end();
    window.resizable(flex);
    window.end();
    window.size_range(300, 30);
    window.show(argc, argv);
    return Ntk::run();
  }
  \endcode

  \since 1.4.0
*/
class NTK_EXPORT N_Flex : public N_Group {

  int margin_left_;           // left margin
  int margin_top_;            // top margin
  int margin_right_;          // right margin
  int margin_bottom_;         // bottom margin
  int gap_;                   // gap between widgets
  bool fit_all_;              // fit_all(): every child takes its natural size
  bool wrap_;                 // a row goes on in the next line
  struct Item {               // what is known about a child; without one it is as usual
    N_Widget *widget;
    bool fixed, fit;
    int grow;                 // its share of what is left; -1: 1 if it is neither fixed nor fits, else 0
    int across;               // an Across, or -1: that of all
  };
  std::vector<Item> items_;
  int across_;

  Item *item(const N_Widget *w);
  const Item *item(const N_Widget *w) const { return const_cast<N_Flex *>(this)->item(w); }
  Item &own_item(N_Widget *w);
  struct Place;               // where a child goes
  struct Line;                // children beside each other
  void measure(int room, std::vector<Line> &lines) const;
  static void share(std::vector<Place> &places, size_t from, size_t to, int room);
  std::vector<int> heights(int room, bool least) const;
  int inside_w() const;
  int inside_h() const;
  void place(bool always);

public:
  void natural_size(int &w, int &h) NTK_OVERRIDE;
  int height_for(int w) NTK_OVERRIDE;
  int least_width() NTK_OVERRIDE;
  int least_height(int w) NTK_OVERRIDE;

  enum { // values for type(int)
    VERTICAL   = 0,     ///< vertical layout (one column)
    HORIZONTAL = 1,     ///< horizontal layout (one row)
    COLUMN     = 0,     ///< alias for VERTICAL
    ROW        = 1      ///< alias for HORIZONTAL
  };

  // NTK standard constructor
  N_Flex(int X, int Y, int W, int H, const char *L = 0);

  // original N_Flex constructors:
  // backwards compatible if direction enums { ROW | COLUMN } are used

  N_Flex(int direction);
  N_Flex(int w, int h, int direction);
  N_Flex(int x, int y, int w, int h, int direction);

  virtual ~N_Flex();

  virtual void end();
  void resize(int x, int y, int w, int h) NTK_OVERRIDE;

  /**
    Set the horizontal or vertical size of a child widget.

    \param[in]  w     widget to be affected
    \param[in]  size  width (N_Flex::HORIZONTAL) or height (N_Flex::VERTICAL)

    \see fixed(N_Widget *w, int size)
  */
  void fixed(N_Widget &w, int size) {
    fixed(&w, size);
  }

  void fixed(N_Widget *w, int size);
  int fixed(N_Widget *w) const;

  /**
    Gives a child its natural size (N_Widget::natural_size()) along the
    row or column. It follows the label, the font and the theme: a longer
    text or a larger density makes it larger, and nothing is cut off. The
    other children share what is left. If there is too little room, children
    that can (N_Widget::least_width(), least_height()) get smaller.
    \p on false makes it flexible again.
  */
  void fit(N_Widget *w, bool on = true);
  void fit(N_Widget &w, bool on = true) { fit(&w, on); }
  /** True if \p w takes its natural size (fit() or fit_all()). */
  bool fits(N_Widget *w) const;
  /** Every child, now and later, takes its natural size: a toolbar, a row of buttons. That
    is how an N_Row and an N_Column are. */
  void fit_all();

  /** Lets a child take what is left along the row or column, beyond its natural size. Several share it
    by their \p weight. 0: it doesn't grow. */
  void grow(N_Widget *w, int weight = 1);
  void grow(N_Widget &w, int weight = 1) { grow(&w, weight); }
  /** An empty place that grows: what comes after it goes to the end. */
  void space(int weight = 1);

  /** Where a child is across the row or column, if it needs less than there is. */
  enum Across {
    FILL,               ///< it takes all (default)
    START,              ///< at the top, or on the side where lines of text start
    CENTER,
    END
  };
  /** For all children that have none of their own. */
  void across(Across a);
  /** For one child. */
  void across(N_Widget *w, Across a);

  /** A row whose children don't fit beside each other goes on in a next line, as text does. */
  void wrap(bool on);
  bool wrap() const { return wrap_; }

protected:

  void init(int t = VERTICAL);

  void on_remove(int) NTK_OVERRIDE;
  void draw() NTK_OVERRIDE;
  void lay_out() NTK_OVERRIDE;

public:

  /**
    Set or reset the request to calculate the layout of children.

    This is intended for internal use but can also be used by user
    code to request layout calculation before the widget is drawn.

    Call this if you changed attributes or sizes of children to ensure
    that the layout is calculated properly. Changing other N_Flex
    attributes or resizing the widget does this automatically.

    \note Never call this with '\c set == 0' because this would defeat its
      purpose to recalculate the layout before the widget is drawn.
  */
  void need_layout(int set) {
    if (set) set_flag(NEEDS_LAYOUT);
    else clear_flag(NEEDS_LAYOUT);
  }

  /**
    Returns whether layout calculation is required.

    This should rarely be needed by user code. Used internally in draw().
  */
  bool need_layout() const {
    return (flags() & NEEDS_LAYOUT) != 0;
  }

  /** Returns the left margin size of the widget.

    This returns the \b left margin of the widget which is not necessarily
    the same as all other margins.

    \note This method is useful if you never set different margin sizes.

    \see int margin(int *left, int *top, int *right, int *bottom)
      to get all four margin values.
    \return  size of left margin.
  */
  int margin() const { return margin_left_; }

  /** Returns all (four) margin sizes of the widget.

    All margin sizes are returned in the given arguments. If any argument
    is \p NULL the respective value is not returned.

    \param[in]  left    returns left margin if not \p NULL
    \param[in]  top     returns top margin if not \p NULL
    \param[in]  right   returns right margin if not \p NULL
    \param[in]  bottom  returns bottom margin if not \p NULL

    \return     whether all margins are equal
    \retval  1  all margins have the same size
    \retval  0  at least one margin has a different size
  */
  int margin(int *left, int *top, int *right, int *bottom) const {
    if (left) *left = margin_left_;
    if (top) *top = margin_top_;
    if (right) *right = margin_right_;
    if (bottom) *bottom = margin_bottom_;
    if (margin_left_ == margin_top_ && margin_top_ == margin_right_ && margin_right_ == margin_bottom_)
      return 1;
    return 0;
  }

  /** Set the margin and optionally the gap size of the widget.
    This method can be used to set both the margin and the gap size.

    If you don't use the second parameter \p g or supply a negative value
    the gap size is not changed.

    The margin is the free space inside the widget border \b around all child widgets.

    This method sets the margin to the same size at all four edges of the N_Flex widget.

    The gap size \p g is the free space \b between child widgets. Negative values
    do not change the gap value. This is the default if this argument is omitted.

    \param[in]    m   margin size, must be \>= 0
    \param[in]    g   gap size (ignored, if negative)

    \see gap(int)
  */

  void margin(int m, int g = -1) {
    if (m < 0)
      m = 0;
    margin_left_ = margin_top_ = margin_right_ = margin_bottom_ = m;
    if (g >= 0)
      gap_ = g;
    need_layout(1);
  }

  /** Set the margin sizes at all four edges of the N_Flex widget.

    The margin is the free space inside the widget border \b around all child widgets.

    You must use all four parameters of this method to set the four margins in the
    order \p left, \p top, \p right, \p bottom. Negative values are set to 0 (zero).

    To set all margins to equal sizes, use margin(int m) which sets all four margins
    to the same size.

    \param[in]    left,top,right,bottom   margin sizes, must be \>= 0

    \see margin(int, int)
  */
  void margin(int left, int top, int right, int bottom) {
    margin_left_   = left < 0 ? 0 : left;
    margin_top_    = top < 0 ? 0 : top;
    margin_right_  = right < 0 ? 0 : right;
    margin_bottom_ = bottom < 0 ? 0 : bottom;
    need_layout(1);
  }

  /** Return the gap size of the widget.
    \return gap size between all child widgets.
  */
  int gap() const {
    return gap_;
  }

  /**
    Set the gap size of the widget.

    The gap size is some free space \b between child widgets.
    The size must be \>= 0. Negative values are clamped to 0.

    \param[in]  g   gap size
  */
  void gap(int g) {
    gap_ = g < 0 ? 0 : g;
    need_layout(1);
  }

  /** Returns non-zero (true) if N_Flex alignment is horizontal (row mode).

    \returns non-zero if N_Flex alignment is horizontal
    \retval 1   if type() == N_Flex::HORIZONTAL
    \retval 0   if type() == N_Flex::VERTICAL

    See class N_Flex documentation for details.
  */
  int horizontal() const {
    return type() == N_Flex::HORIZONTAL ? 1 : 0;
  }

  // Calculate the layout of the widget and redraw it.
  void layout();

  /**
    Gets the number of extra pixels of blank space that are added
    between the children.

    This method is the same as 'int gap()' and is defined to enable
    using N_Flex as a drop-in replacement of N_Pack.

    \see int gap()
  */
  int spacing() const {
    return gap_;
  }

  /**
    Sets the number of extra pixels of blank space that are added
    between the children.

    This method is the same as 'gap(int)' and is defined to enable
    using N_Flex as a drop-in replacement of N_Pack.

    \see void gap(int)
  */
  void spacing(int i) {
    gap(i);
    need_layout(1);
  }

};

/** Children beside each other, each with its natural size: the usual row. grow() lets one take
  the rest, across() says where the lower ones are.
  \code
  N_Row *keys = new N_Row;
    keys->space();                                 // the keys go to the end
    new N_Button(0, 0, 0, 0, _("Cancel"));
    new N_Return_Button(0, 0, 0, 0, _("Rename"));
  keys->end();
  \endcode
  Places and sizes of the children don't matter: layouts set them. */
class NTK_EXPORT N_Row : public N_Flex {
public:
  /** \p gap is between the children, in pixels; -1: the usual 8, less when compact. */
  explicit N_Row(int gap = -1);
};

/** Children below each other, each as wide as the column and with its natural height for that width. */
class NTK_EXPORT N_Column : public N_Flex {
public:
  /** \p gap is between the children, in pixels; -1: the usual 8, less when compact. */
  explicit N_Column(int gap = -1);
};

/** Text in a layout: a sentence or a paragraph that wraps and is as high as it needs to be. */
class NTK_EXPORT N_Text : public N_Box {
public:
  explicit N_Text(const char *text = 0);
};

#endif // N_Flex_H
