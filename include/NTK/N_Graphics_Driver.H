//
// Declaration of classes N_Graphics_Driver, N_Scalable_Graphics_Driver,
// and N_Font_Descriptor for NovaToolkit (NTK).
//
// Copyright 2010-2025 by Bill Spitzak and others.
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

/**
 \cond DriverDev
 \addtogroup DriverDeveloper
 \{
 */

/** \file N_Graphics_Driver.H
 \brief Declaration of class N_Graphics_Driver.
*/

#ifndef NTK_GRAPHICS_DRIVER_H
#define NTK_GRAPHICS_DRIVER_H

#include <NTK/N_Device.H>
#include <NTK/N_Image.H>
#include <NTK/N_Bitmap.H>
#include <NTK/N_Pixmap.H>
#include <NTK/N_RGB_Image.H>

class N_Graphics_Driver;
class N_Font_Descriptor;
class N_Image_Surface;
NTK_EXPORT extern N_Graphics_Driver *n_graphics_driver;

/**
 signature of image generation callback function.
 \param[in]  data  user data passed to function
 \param[in]  x,y,w position and width of scan line in image
 \param[out] buf   buffer for generated image data. You must copy \p w
 pixels from scanline \p y, starting at pixel \p x
 to this buffer.
 */
typedef void (*N_Draw_Image_Cb)(void* data,int x,int y,int w,uchar* buf);

struct N_Fontdesc;
typedef struct _PangoFontDescription PangoFontDescription;

// FIXME: The following constants are deprecated and will be removed in NTK 1.5.0
// in favor of dynamic clipping stack allocation. This needs C++11 features.
// See issue #1139: "NTK_REGION_STACK_SIZE could be increased"
// and issue #1140: "Fix static array allocation".

#if NTK_ABI_VERSION >= 10401
# define NTK_REGION_STACK_SIZE 64
#else
# define NTK_REGION_STACK_SIZE 10
#endif

#define NTK_MATRIX_STACK_SIZE 32

/**
 An abstract class subclassed for each graphics driver NTK uses.
 Typically, NTK applications do not use directly objects from this class. Rather, they perform
 drawing operations (e.g., n_rectf()) that operate on the current drawing surface (see N_Surface_Device).
 Drawing operations are functionally presented in \ref drawing and as function lists
 in the \ref n_drawings and \ref n_attributes modules.

 <tt>N_Surface_Device::surface()->driver()</tt>
 gives at any time the graphics driver used by all drawing operations.
 For compatibility with older NTK versions, the \ref n_graphics_driver global variable gives the same result.
 Its value changes when
 drawing operations are directed to another drawing surface by N_Surface_Device::push_current() /
 N_Surface_Device::pop_current() / N_Surface_Device::set_current().

 The N_Graphics_Driver class is essential for developers of the NTK library.
 Each platform supported by NTK requires to create a derived class of N_Graphics_Driver that
 implements all its virtual member functions according to the platform.
 */
class NTK_EXPORT N_Graphics_Driver {
  friend class N_Surface_Device;
  friend class N_Pixmap;
  friend class N_Bitmap;
  friend class N_RGB_Image;
  friend class N_SVG_Image;
  friend void n_draw_image(const uchar* buf, int X,int Y,int W,int H, int D, int L);
  friend void n_draw_image_mono(const uchar* buf, int X,int Y,int W,int H, int D, int L);
  friend void n_draw_image_mono(N_Draw_Image_Cb cb, void* data, int X,int Y,int W,int H, int D);
  friend void n_draw_image(N_Draw_Image_Cb cb, void* data, int X,int Y,int W,int H, int D);
  friend void n_copy_offscreen(int x, int y, int w, int h, N_Offscreen pixmap, int srcx, int srcy);
  friend int n_convert_pixmap(const char*const* cdata, uchar* out, N_Color bg);
  friend NTK_EXPORT int n_draw_pixmap(const char*const* cdata, int x, int y, N_Color bg);
  friend NTK_EXPORT void gl_start();
  /* ============== Implementation note about image drawing =========================
   A graphics driver can implement up to 6 virtual member functions to draw images:
   virtual void draw_pixmap(N_Pixmap *pxm,int XP, int YP, int WP, int HP, int cx, int cy)
   virtual void draw_bitmap(N_Bitmap *bm,int XP, int YP, int WP, int HP, int cx, int cy)
   virtual void draw_rgb(N_RGB_Image *rgb,int XP, int YP, int WP, int HP, int cx, int cy)
and
   virtual void draw_fixed(N_Pixmap *pxm,int XP, int YP, int WP, int HP, int cx, int cy)
   virtual void draw_fixed(N_Bitmap *bm,int XP, int YP, int WP, int HP, int cx, int cy)
   virtual void draw_fixed(N_RGB_Image *rgb,int XP, int YP, int WP, int HP, int cx, int cy)
   - The 1st group of functions is used when the driver can directly map the image data,
   sized at data_w() x data_h(), to the image drawing area, sized at w()*scale x h()*scale
   where scale is the current GUI scale factor.
   - If the driver does not support such scale-and-draw operation for a given image type,
   it should implement the draw_fixed() function which is called by the library after the
   image has been internally resized to the drawing size and cached.
   - The platform-independent N_Graphics_Driver class implements the 1st group of functions.
   Each resizes the image, caches it, and calls the platform-specific implementation of
   draw_fixed(image-class *,....) with the cached image.
   - Consider an image object, say from class N_RGB_Image. N_RGB_Image::draw()
   calls the virtual member function draw_rgb(N_RGB_Image *,....). If N_XXX_Graphics_Driver
   re-implements this function, this code runs and is expected to draw the image
   adequately scaled to its drawing size. If N_XXX_Graphics_Driver does not re-implement
   this function, N_Graphics_Driver::draw_rgb(N_RGB_Image *,....) runs. It internally
   resizes the image, caches it, and calls N_XXX_Graphics_Driver::draw_fixed(N_RGB_Image *,....)
   that draws the image from its cached form which already has the adequate size.
   - Some drivers implement, for a given image class, only the function of the 1st group or
   only draw_fixed() as in these examples:
   - N_Quartz_Graphics_Driver implements only draw_rgb(N_RGB_Image *,....) because it
   can perform the scale-and-draw operation whatever the RGB image and the required scaling.
   - N_Xlib_Graphics_Driver implements only draw_fixed(N_Pixmap *,....). The library
   takes care of resizing and caching the Pixmap to the adequate drawing size.
   - Some drivers implement, for a given image class, the function of both groups, e.g. :
   N_GDI_Graphics_Driver implements both draw_rgb(N_RGB_Image *,....) and
   draw_fixed(N_RGB_Image *,....) because scale-and-draw may require function Alphablend()
   from MSIMG32.DLL. In the absence of that, the draw_rgb() implementation calls
   N_Graphics_Driver::draw_rgb() which runs N_GDI_Graphics_Driver::draw_fixed(N_RGB_Image*,...).

   Graphics drivers also implement cache(N_Pixmap*), cache(N_Bitmap*) and cache(N_RGB_Image*)
   to compute the cached form of all image types, and uncache(N_RGB_Image *,...),
   uncache_pixmap(n_uintptr_t) and delete_bitmask(n_uintptr_t) to destroy cached image forms.
   Graphics drivers that use the mask_ variable of class N_Pixmap to cache an N_Pixmap
   object also reimplement the uchar **N_Graphics_Driver::mask_bitmap() member function.
   */
private:
  virtual void draw_fixed(N_Pixmap *pxm,int XP, int YP, int WP, int HP, int cx, int cy);
  virtual void draw_fixed(N_Bitmap *bm,int XP, int YP, int WP, int HP, int cx, int cy);
  virtual void draw_fixed(N_RGB_Image *rgb,int XP, int YP, int WP, int HP, int cx, int cy);
  // the default implementation of make_unused_color_() is most probably enough
  virtual void make_unused_color_(unsigned char &r, unsigned char &g, unsigned char &b, int color_count, void **data);
  // some platforms may need to reimplement this
  virtual void set_current_();
  void draw_image_general_(const uchar *buf, int X, int Y, int W, int H, int D, int L);
  void draw_image_mono_general_(const uchar *buf, int X, int Y, int W, int H, int D, int L);
  float scale_; // scale between NTK and drawing coordinates: drawing = NTK * scale_
public:
  /** Creates the graphics driver that is used for core operations. */
  static N_Graphics_Driver *newMainGraphicsDriver();
  /** A 2D coordinate transformation matrix */
  struct matrix {double a, b, c, d, x, y;};
  /** Features that a derived class may possess.  */
  typedef enum {
    NATIVE = 1, /**< native graphics driver for the platform */
    PRINTER = 2 /**< graphics driver for a printer drawing surface */
  } driver_feature;

protected:
  int n_clip_state_number; ///< For internal use by NTK
  static const matrix m0; ///< For internal use by NTK
  N_Font font_; ///< current font
  N_Fontsize size_; ///< current font size
  N_Color color_; ///< current color
  int sptr;///< For internal use by NTK
  static const int matrix_stack_size = NTK_MATRIX_STACK_SIZE; ///< For internal use by NTK
  matrix stack[NTK_MATRIX_STACK_SIZE]; ///< For internal use by NTK
  matrix m; ///< current transformation matrix
  int n; ///< For internal use by NTK
  int gap_; ///< For internal use by NTK
  enum SHAPE {NONE=0, LINE, LOOP, POLYGON, POINTS, COMPLEX_POLYGON} what;
  int rstackptr; ///< For internal use by NTK
  static const int region_stack_max = NTK_REGION_STACK_SIZE - 1; ///< For internal use by NTK
  N_Region rstack[NTK_REGION_STACK_SIZE]; ///< For internal use by NTK
  N_Font_Descriptor *font_descriptor_; ///< For internal use by NTK
  int p_size;
  typedef struct { float x; float y; } XPOINT;
  XPOINT *xpoint;
  virtual void global_gc();
  virtual void cache(N_Pixmap *img);
  virtual void cache(N_Bitmap *img);
  virtual void cache(N_RGB_Image *img);
  virtual void uncache(N_RGB_Image *img, n_uintptr_t &id_, n_uintptr_t &mask_);
  // --- implementation is in src/drivers/xxx/N_xxx_Graphics_Driver_image.cxx
  virtual void draw_image(const uchar* buf, int X,int Y,int W,int H, int D=3, int L=0);
  virtual void draw_image_mono(const uchar* buf, int X,int Y,int W,int H, int D=1, int L=0);
  virtual void draw_image(N_Draw_Image_Cb cb, void* data, int X,int Y,int W,int H, int D=3);
  virtual void draw_image_mono(N_Draw_Image_Cb cb, void* data, int X,int Y,int W,int H, int D=1);
  virtual void draw_rgb(N_RGB_Image * rgb,int XP, int YP, int WP, int HP, int cx, int cy);
  virtual void draw_pixmap(N_Pixmap * pxm,int XP, int YP, int WP, int HP, int cx, int cy);
  virtual void draw_bitmap(N_Bitmap *bm, int XP, int YP, int WP, int HP, int cx, int cy);
  virtual void copy_offscreen(int x, int y, int w, int h, N_Offscreen pixmap, int srcx, int srcy);

  /** For internal library use only */
  static void change_image_size(N_Image *img, int W, int H) {
    img->w(W);
    img->h(H);
  }
  // Support function for image drawing
  virtual void uncache_pixmap(n_uintptr_t p);
  // accessor functions to protected image members
  int start_image(N_Image *img, int XP, int YP, int WP, int HP, int &cx, int &cy,
                int &X, int &Y, int &W, int &H);
  /** Accessor to a private member variable of N_RGB_Image */
  static n_uintptr_t* id(N_RGB_Image *rgb) {return &(rgb->id_);}
  /** Accessor to a private member variable of N_Pixmap */
  static n_uintptr_t* id(N_Pixmap *pm) {return &(pm->id_);}
  /** Accessor to a private member variable of N_Bitmap */
  static n_uintptr_t* id(N_Bitmap *bm) {return &(bm->id_);}
  /** Accessor to a private member variable of N_RGB_Image */
  static n_uintptr_t* mask(N_RGB_Image *rgb) {return &(rgb->mask_);}
  /** Accessor to a private member variable of N_Pixmap */
  static n_uintptr_t* mask(N_Pixmap *pm) {return &(pm->mask_);}
  /** Accessor to private member variables of N_Pixmap */
  static void cache_w_h(N_Pixmap *pm, int*& pwidth, int*& pheight) {
    pwidth = &(pm->cache_w_);
    pheight = &(pm->cache_h_);
  }
  /** Accessor to private member variables of N_Bitmap */
  static void cache_w_h(N_Bitmap *bm, int*& pwidth, int*& pheight) {
    pwidth = &(bm->cache_w_);
    pheight = &(bm->cache_h_);
  }
  /** Accessor to private member variables of N_RGB_Image */
  static void cache_w_h(N_RGB_Image *rgb, int*& pwidth, int*& pheight) {
    pwidth = &(rgb->cache_w_);
    pheight = &(rgb->cache_h_);
  }
  static N_Offscreen get_offscreen_and_delete_image_surface(N_Image_Surface*);
  /** For internal library use only */
  static void draw_empty(N_Image* img, int X, int Y) {img->draw_empty(X, Y);}

  N_Graphics_Driver();
  virtual void cache_size(N_Image *img, int &width, int &height);
  void cache_size_finalize(N_Image *img, int &width, int &height);
  static unsigned need_pixmap_bg_color;
public:
  virtual ~N_Graphics_Driver();
  static N_Graphics_Driver &default_driver();
  // support of "complex shapes"
  void push_matrix();
  void pop_matrix();
  void load_identity();
  void load_matrix(double a, double b, double c, double d, double x, double y);
  void mult_matrix(double a, double b, double c, double d, double x, double y);
  void rotate(double d);
  void translate(double x,double y);
  double transform_x(double x, double y);
  double transform_y(double x, double y);
  double transform_dx(double x, double y);
  double transform_dy(double x, double y);
  /** Return the current N_Font_Descriptor */
  inline N_Font_Descriptor *font_descriptor() { return font_descriptor_;}
  /** Set the current N_Font_Descriptor */
  inline void font_descriptor(N_Font_Descriptor *d) { font_descriptor_ = d;}
  /** Current scale factor between NTK and drawing units: drawing = NTK * scale() */
  float scale() { return scale_; }
  /** Sets the current value of the scaling factor */
  virtual void scale(float f);
  /** Return whether the graphics driver can do alpha blending */
  virtual char can_do_alpha_blending();
  /* internal, see src/n_line_layout.h */
  virtual class N_Line_Layout *line_layout(const char *, int, const struct N_Line_Run *, int, bool, double) { return 0; }
  /** see n_alpha() */
  virtual bool alpha(double) { return false; }
  virtual double alpha() { return 1; }
  virtual void point(int x, int y);
  virtual void rect(int x, int y, int w, int h);
  virtual void focus_rect(int x, int y, int w, int h);
  virtual void rectf(int x, int y, int w, int h);
  virtual void _rbox(int fill, int x, int y, int w, int h, int r);
  virtual void rounded_rect(int x, int y, int w, int h, int r);
  virtual void rounded_rectf(int x, int y, int w, int h, int r);
  // the default implementation is most likely enough
  virtual void colored_rectf(int x, int y, int w, int h, uchar r, uchar g, uchar b);
  virtual void line(int x, int y, int x1, int y1);
  /** see n_line(int, int, int, int, int, int) */
  virtual void line(int x, int y, int x1, int y1, int x2, int y2);
  /** see n_xyline(int, int, int) */
  virtual void xyline(int x, int y, int x1);
  /** see n_xyline(int, int, int, int) */
  virtual void xyline(int x, int y, int x1, int y2);
  /** see n_xyline(int, int, int, int, int) */
  virtual void xyline(int x, int y, int x1, int y2, int x3);
  /** see n_yxline(int, int, int) */
  virtual void yxline(int x, int y, int y1);
  /** see n_yxline(int, int, int, int) */
  virtual void yxline(int x, int y, int y1, int x2);
  /** see n_yxline(int, int, int, int, int) */
  virtual void yxline(int x, int y, int y1, int x2, int y3);
  /** see n_loop(int, int, int, int, int, int) */
  virtual void loop(int x0, int y0, int x1, int y1, int x2, int y2);
  /** see n_loop(int, int, int, int, int, int, int, int) */
  virtual void loop(int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3);
  virtual void polygon(int x0, int y0, int x1, int y1, int x2, int y2);
  /** see n_polygon(int, int, int, int, int, int, int, int) */
  virtual void polygon(int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3);
  // --- clipping
  virtual void push_clip(int x, int y, int w, int h);
  virtual int clip_box(int x, int y, int w, int h, int &X, int &Y, int &W, int &H);
  virtual int not_clipped(int x, int y, int w, int h);
  /** see n_push_no_clip() */
  virtual void push_no_clip();                  // has default implementation
  /** see n_pop_clip() */
  virtual void pop_clip();                      // has default implementation
  virtual N_Region clip_region();              // has default implementation
  virtual void clip_region(N_Region r);        // has default implementation
  virtual void restore_clip();
  virtual void begin_points();
  virtual void begin_line();
  virtual void begin_loop();
  virtual void begin_polygon();
  virtual void begin_complex_polygon();
  virtual void transformed_vertex(double xf, double yf);
  virtual void transformed_vertex0(float x, float y);
  virtual void vertex(double x, double y);
  virtual void end_points();
  virtual void end_line();
  virtual void end_loop();
  virtual void fixloop();
  virtual void end_polygon();
  virtual void end_complex_polygon();
  // default implementation is most probably enough
  virtual bool can_fill_non_convex_polygon() { return true; }
  virtual void gap();
  virtual void circle(double x, double y, double r);
  virtual void arc(double x, double y, double r, double start, double end);
  virtual void arc(int x, int y, int w, int h, double a1, double a2);
  virtual void pie(int x, int y, int w, int h, double a1, double a2);
  // To support n_draw_circle(int x, int y, int d, N_Color color),
  // the default implementation is most probably enough.
  virtual void draw_circle(int x, int y, int d, N_Color c);
  virtual void curve(double X0, double Y0, double X1, double Y1, double X2, double Y2, double X3, double Y3);
  virtual void line_style(int style, int width=0, char* dashes=0);
  virtual void color(N_Color c);
  virtual void set_color(N_Color i, unsigned int c);
  virtual void free_color(N_Color i, int overlay);
  virtual N_Color color();
  virtual void color(uchar r, uchar g, uchar b);
  virtual void draw(const char *str, int nChars, int x, int y);
  virtual void draw(const char *str, int nChars, float x, float y);
  virtual void draw(int angle, const char *str, int nChars, int x, int y);
  virtual void rtl_draw(const char *str, int nChars, int x, int y);
  virtual int has_feature(driver_feature feature);
  virtual void font(N_Font face, N_Fontsize fsize);
  virtual N_Font font();
  virtual N_Fontsize size();
  virtual double width(const char *str, int nChars);
  virtual double width(unsigned int c);
  virtual void text_extents(const char*, int n, int& dx, int& dy, int& w, int& h);
  virtual int height();
  virtual int descent();
  virtual void gc(void*);
  virtual void *gc(void);
  virtual uchar **mask_bitmap();
  // default implementation may be enough
  virtual float scale_font_for_PostScript(N_Font_Descriptor *desc, int s);
  // default implementation may be enough
  virtual float scale_bitmap_for_PostScript();
  // each platform implements these 3 functions its own way
  virtual void add_rectangle_to_region(N_Region r, int x, int y, int w, int h);
  virtual N_Region XRectangleRegion(int x, int y, int w, int h);
  virtual void XDestroyRegion(N_Region r);
  virtual const char* get_font_name(N_Font fnum, int* ap);
  virtual int get_font_sizes(N_Font fnum, int*& sizep);
  virtual N_Font set_fonts(const char *name);
  virtual N_Fontdesc* calc_fl_fonts(void);
  virtual unsigned font_desc_size();
  virtual const char *font_name(int num);
  virtual void font_name(int num, const char *name);
  // Defaut implementation may be enough
  virtual void overlay_rect(int x, int y, int w , int h);
  virtual float override_scale();
  virtual void restore_scale(float);
  virtual PangoFontDescription* pango_font_description() { return NULL; }
  virtual void antialias(int state);
  virtual int antialias();
  virtual void delete_bitmask(n_uintptr_t bm);
};

#ifndef NTK_DOXYGEN

/* This class is not part of NTK's public API.
 Platforms usually define a derived class called N_XXX_Font_Descriptor
 containing extra platform-specific data/functions.
 This is a class for an actual system font, with junk to
 help choose it and info on character sizes.  Each N_Fontdesc has a
 linked list of these.  These are created the first time each system
 font/size combination is used.
 */
class N_Font_Descriptor {
public:
  /** linked list for this N_Fontdesc */
  N_Font_Descriptor *next;
  N_Fontsize size; /**< font size */
  N_Font_Descriptor(const char* fontname, N_Fontsize size);
  virtual /* NTK_EXPORT */ ~N_Font_Descriptor() {}
  int ascent, descent;
  unsigned int listbase;// base of display list, 0 = none
};

// This struct is not part of NTK's public API.
struct N_Fontdesc {
  const char *name;
  char fontname[128];  // "Pretty" font name
  N_Font_Descriptor *first;  // linked list of sizes of this style
};

/* Abstract class N_Scalable_Graphics_Driver is platform-independent.
 It supports the scaling of all graphics coordinates by a
 float factor helpful to support HiDPI displays.
 This class does :
 - compute scaled coordinates
 - scale the cached offscreen of image objects
 - scale the pixel arrays used when performing direct image draws
 - call the member functions of a platform-specific,
 N_Scalable_Graphics_Driver-derived class that do the drawings with adequately
 scaled coordinates. The member functions are named with the _unscaled suffix.
 - scale and unscale the clipping region.

 This class is presently used by the X11 and Windows platforms to support HiDPI displays.
 In the future, it may also be used by other platforms.
 */
class NTK_EXPORT N_Scalable_Graphics_Driver : public N_Graphics_Driver {
  N_Fontsize fontsize_; // scale-independent font size value
public:
  N_Scalable_Graphics_Driver();
  static int floor(int x, float s);
  inline int floor(int x) { return N_Scalable_Graphics_Driver::floor(x, scale()); }
protected:
  int line_width_;
#if NTK_ABI_VERSION >= 10403     // Issue #1214
  bool is_solid_;
#endif
  virtual N_Region scale_clip(float f);
  void unscale_clip(N_Region r);
  void point(int x, int y) NTK_OVERRIDE;
  virtual void point_unscaled(float x, float y);
  void rect(int x, int y, int w, int h) NTK_OVERRIDE;
  void rectf(int x, int y, int w, int h) NTK_OVERRIDE;
  virtual void rect_unscaled(int x, int y, int w, int h);
  virtual void rectf_unscaled(int x, int y, int w, int h);
  void line(int x, int y, int x1, int y1) NTK_OVERRIDE;
  virtual void line_unscaled(int x, int y, int x1, int y1);
  void line(int x, int y, int x1, int y1, int x2, int y2) NTK_OVERRIDE;
  virtual void line_unscaled(int x, int y, int x1, int y1, int x2, int y2);
  void xyline(int x, int y, int x1) NTK_OVERRIDE;
  virtual void xyline_unscaled(int x, int y, int x1);
  void xyline(int x, int y, int x1, int y2) NTK_OVERRIDE {N_Graphics_Driver::xyline(x, y, x1, y2);}
  void xyline(int x, int y, int x1, int y2, int x3) NTK_OVERRIDE {N_Graphics_Driver::xyline(x, y, x1, y2, x3);}
  void yxline(int x, int y, int y1) NTK_OVERRIDE;
  virtual void yxline_unscaled(int x, int y, int y1);
  void yxline(int x, int y, int y1, int x2) NTK_OVERRIDE {N_Graphics_Driver::yxline(x, y, y1, x2);}
  void yxline(int x, int y, int y1, int x2, int y3) NTK_OVERRIDE {N_Graphics_Driver::yxline(x, y, y1, x2, y3);}
  void loop(int x0, int y0, int x1, int y1, int x2, int y2) NTK_OVERRIDE;
  virtual void loop_unscaled(int x0, int y0, int x1, int y1, int x2, int y2);
  void loop(int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3) NTK_OVERRIDE;
  virtual void loop_unscaled(int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3);
  void polygon(int x0, int y0, int x1, int y1, int x2, int y2) NTK_OVERRIDE;
  virtual void polygon_unscaled(int x0, int y0, int x1, int y1, int x2, int y2);
  void polygon(int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3) NTK_OVERRIDE;
  virtual void polygon_unscaled(int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3);
  void circle(double x, double y, double r) NTK_OVERRIDE;
  virtual void ellipse_unscaled(double xt, double yt, double rx, double ry);
  void font(N_Font face, N_Fontsize size) NTK_OVERRIDE;
  N_Font font() NTK_OVERRIDE;
  virtual void font_unscaled(N_Font face, N_Fontsize size);
  double width(const char *str, int n) NTK_OVERRIDE;
  double width(unsigned int c) NTK_OVERRIDE;
  virtual double width_unscaled(const char *str, int n);
  virtual double width_unscaled(unsigned int c);
  N_Fontsize size() NTK_OVERRIDE;
  virtual N_Fontsize size_unscaled();
  void text_extents(const char *str, int n, int &dx, int &dy, int &w, int &h) NTK_OVERRIDE;
  virtual void text_extents_unscaled(const char *str, int n, int &dx, int &dy, int &w, int &h);
  int height() NTK_OVERRIDE;
  int descent() NTK_OVERRIDE;
  virtual int height_unscaled();
  virtual int descent_unscaled();
  void draw(const char *str, int n, int x, int y) NTK_OVERRIDE;
  virtual void draw_unscaled(const char *str, int n, int x, int y);
  void draw(int angle, const char *str, int n, int x, int y) NTK_OVERRIDE;
  virtual void draw_unscaled(int angle, const char *str, int n, int x, int y);
  void draw(const char *str, int nChars, float x, float y) NTK_OVERRIDE;
  void rtl_draw(const char* str, int n, int x, int y) NTK_OVERRIDE;
  virtual void rtl_draw_unscaled(const char* str, int n, int x, int y);
  void arc(double x, double y, double r, double start, double end) NTK_OVERRIDE;
  void arc(int x, int y, int w, int h, double a1, double a2) NTK_OVERRIDE;
  virtual void arc_unscaled(int x, int y, int w, int h, double a1, double a2);
  void pie(int x, int y, int w, int h, double a1, double a2) NTK_OVERRIDE;
  virtual void pie_unscaled(int x, int y, int w, int h, double a1, double a2);
  void draw_circle(int x, int y, int d, N_Color c) NTK_OVERRIDE;
  void line_style(int style, int width=0, char* dashes=0) NTK_OVERRIDE;
  virtual void line_style_unscaled(int style, int width, char* dashes);
  void draw_image_rescale(void *buf, N_Draw_Image_Cb cb, int X, int Y, int W, int H, int D, int L, bool mono);
  virtual void draw_image_unscaled(const uchar* buf, int X,int Y,int W,int H, int D=3, int L=0);
  virtual void draw_image_unscaled(N_Draw_Image_Cb cb, void* data, int X,int Y,int W,int H, int D=3);
  void draw_image(const uchar* buf, int X,int Y,int W,int H, int D=3, int L=0) NTK_OVERRIDE;
  void draw_image(N_Draw_Image_Cb cb, void* data, int X,int Y,int W,int H, int D=3) NTK_OVERRIDE;
  virtual void draw_image_mono_unscaled(const uchar* buf, int x, int y, int w, int h, int d, int l);
  void draw_image_mono(const uchar* buf, int X,int Y,int W,int H, int D=1, int L=0) NTK_OVERRIDE;
  virtual void draw_image_mono_unscaled(N_Draw_Image_Cb cb, void* data, int X,int Y,int W,int H, int D=1);
  void draw_image_mono(N_Draw_Image_Cb cb, void* data, int X,int Y,int W,int H, int D=1) NTK_OVERRIDE;

  void transformed_vertex(double xf, double yf) NTK_OVERRIDE;
  void vertex(double x, double y) NTK_OVERRIDE;
  float override_scale() NTK_OVERRIDE;
  void restore_scale(float) NTK_OVERRIDE;
  virtual void *change_pen_width(int lwidth);
  virtual void reset_pen_width(void *data);
};
#endif // NTK_DOXYGEN

#endif // NTK_GRAPHICS_DRIVER_H

/**
 \}
 \endcond
 */
