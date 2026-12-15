//
// Color functions for NovaToolkit (NTK).
//
// Copyright 1998-2018 by Bill Spitzak and others.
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

// Implementation of n_color(i), n_color(r,g,b).

// FIXME: all the global functions in this file should probably be protected
// members of the driver class. Starting with 1.4 we will allow multiple drivers
// to co-exist, creating conflicts with multipe mapping.

// FIXME: maybe we can forget about color mapping and assume RGB?

// Also code to look at the X visual and figure out the best way to turn
// a color into a pixel value.

// SGI compiler seems to have problems with unsigned char arguments
// being used to index arrays.  So I always copy them to an integer
// before use.

#include <config.h>
#include "N_Xlib_Graphics_Driver.H"
#  include "../../N_XColor.H"
#  include <NTK/Ntk.H>
#  include <NTK/platform.H>
#  include <NTK/n_draw.H>

extern unsigned n_cmap[256]; // defined in n_color.cxx

////////////////////////////////////////////////////////////////
// figure_out_visual() calculates masks & shifts for generating
// pixels in true-color visuals:

uchar n_redmask;       /**< color mask used in current color map handling */
uchar n_greenmask;     /**< color mask used in current color map handling */
uchar n_bluemask;      /**< color mask used in current color map handling */

int n_redshift;        /**< color shift used in current color map handling */
int n_greenshift;      /**< color shift used in current color map handling */
int n_blueshift;       /**< color shift used in current color map handling */
int n_extrashift;      /**< color shift used in current color map handling */

static uchar beenhere;

static void figure_out_visual() {
  beenhere = 1;
  if (!n_visual->red_mask || !n_visual->green_mask || !n_visual->blue_mask){
#  if USE_COLORMAP
    n_redmask = 0;
    return;
#  else
    Ntk::fatal("Requires true color visual");
#  endif
  }

  // get the bit masks into a more useful form:
  int i,j,m;

  for (i = 0, m = 1; m; i++, m<<=1) if (n_visual->red_mask & m) break;
  for (j = i; m; j++, m<<=1) if (!(n_visual->red_mask & m)) break;
  n_redshift = j-8;
  n_redmask = (j-i >= 8) ? 0xFF : 0xFF-(255>>(j-i));

  for (i = 0, m = 1; m; i++, m<<=1) if (n_visual->green_mask & m) break;
  for (j = i; m; j++, m<<=1) if (!(n_visual->green_mask & m)) break;
  n_greenshift = j-8;
  n_greenmask = (j-i >= 8) ? 0xFF : 0xFF-(255>>(j-i));

  for (i = 0, m = 1; m; i++, m<<=1) if (n_visual->blue_mask & m) break;
  for (j = i; m; j++, m<<=1) if (!(n_visual->blue_mask & m)) break;
  n_blueshift = j-8;
  n_bluemask = (j-i >= 8) ? 0xFF : 0xFF-(255>>(j-i));

  i = n_redshift;
  if (n_greenshift < i) i = n_greenshift;
  if (n_blueshift < i) i = n_blueshift;
  if (i < 0) {
    n_extrashift = -i;
    n_redshift -= i; n_greenshift -= i; n_blueshift -= i;
  } else
    n_extrashift = 0;

}

N_XColor n_xmap[1][256];

void N_Xlib_Graphics_Driver::color(N_Color i) {
  if (i & 0xffffff00) {
    unsigned rgb = (unsigned)i;
    color((uchar)(rgb >> 24), (uchar)(rgb >> 16), (uchar)(rgb >> 8));
  } else {
    N_Graphics_Driver::color(i);
    if(!gc_) return; // don't get a default gc if current window is not yet created/valid
    XSetForeground(n_display, gc_, n_xpixel(i));
  }
}

void N_Xlib_Graphics_Driver::color(uchar r,uchar g,uchar b) {
  N_Graphics_Driver::color( n_rgb_color(r, g, b) );
  if(!gc_) return; // don't get a default gc if current window is not yet created/valid
  XSetForeground(n_display, gc_, n_xpixel(r,g,b));
}

/** \addtogroup  n_attributes
    @{ */
////////////////////////////////////////////////////////////////
// Get an rgb color.  This is easy for a truecolor visual.  For
// colormapped it picks the closest color out of the cube in the
// ntk colormap.  However if this color cube entry has been
// requested before, you will get the earlier requested color, and
// even this may be approximated if the X colormap was full.

/**
  Returns the X pixel number used to draw the given rgb color.
  This is the X pixel that n_color() would use.
  \param[in] r,g,b color components
  \return X pixel number
*/
ulong n_xpixel(uchar r,uchar g,uchar b) {
  if (!beenhere) figure_out_visual();
#  if USE_COLORMAP
  if (!n_redmask) {
    // find closest entry in the colormap:
    N_Color i =
      n_color_cube(r*NTK_NUM_RED/256,g*NTK_NUM_GREEN/256,b*NTK_NUM_BLUE/256);
    N_XColor &xmap = n_xmap[N_Xlib_Graphics_Driver::n_overlay][i];
    if (xmap.mapped) return xmap.pixel;
    // if not black or white, change the entry to be an exact match:
    if (i != NTK_COLOR_CUBE && i != 0xFF)
      n_cmap[i] = (r<<24)|(g<<16)|(b<<8);
    return n_xpixel(i); // allocate an X color
  }
#  endif
  return
    (((r&n_redmask) << n_redshift)+
     ((g&n_greenmask)<<n_greenshift)+
     ((b&n_bluemask)<< n_blueshift)
     ) >> n_extrashift;
}

////////////////////////////////////////////////////////////////
// Get a color out of the ntk colormap.  Again for truecolor
// visuals this is easy.  For colormap this actually tries to allocate
// an X color, and does a least-squares match to find the closest
// color if X cannot allocate that color.

// calculate what color is actually on the screen for a mask:
static inline uchar realcolor(uchar color, uchar mask) {
#  if 0
  // accurate version if the display has linear gamma, but n_draw_image
  // works better with the simpler version on most screens...
  uchar m = mask;
  uchar result = color&m;
  for (;;) {
    while (m&mask) {m>>=1; color>>=1;}
    if (!m) break;
    mask = m;
    result |= color&m;
  }
  return result;
#  else
  return (color&mask) | ( (~mask)&(mask>>1) );
#  endif
}

/**
  Returns the X pixel number used to draw the given NTK color index.
  This is the X pixel that n_color() would use.
  \param[in] i color index
  \return X pixel number
*/
ulong n_xpixel(N_Color i) {
  if (i & 0xffffff00) {
    return n_xpixel((i >> 24) & 255, (i >> 16) & 255, (i >> 8) & 255);
  }

  N_XColor &xmap = n_xmap[N_Xlib_Graphics_Driver::n_overlay][i];
  if (xmap.mapped) return xmap.pixel;

  if (!beenhere) figure_out_visual();

  uchar r,g,b;
  {unsigned c = n_cmap[i]; r=uchar(c>>24); g=uchar(c>>16); b=uchar(c>>8);}

#  if USE_COLORMAP
  Colormap colormap = n_colormap;
  if (n_redmask) {
#  endif
    // return color for a truecolor visual:
    xmap.mapped = 2; // 2 prevents XFreeColor from being called
    xmap.r = realcolor(r, n_redmask);
    xmap.g = realcolor(g, n_greenmask);
    xmap.b = realcolor(b, n_bluemask);
    return xmap.pixel =
      (((r&n_redmask) << n_redshift)+
       ((g&n_greenmask)<<n_greenshift)+
       ((b&n_bluemask)<< n_blueshift)
       ) >> n_extrashift;
#  if USE_COLORMAP
  }
  static XColor *allcolors;
  static int numcolors;

  // I don't try to allocate colors with XAllocColor once it fails
  // with any color.  It is possible that it will work, since a color
  // may have been freed, but some servers are extremely slow and this
  // avoids one round trip:
  if (!numcolors) { // don't try after a failure
    XColor xcol;
    xcol.red = r<<8; xcol.green = g<<8; xcol.blue = b<<8;
    if (XAllocColor(n_display, colormap, &xcol)) {
      xmap.mapped = 1;
      xmap.r = xcol.red>>8;
      xmap.g = xcol.green>>8;
      xmap.b = xcol.blue>>8;
      return xmap.pixel = xcol.pixel;
    }

    // I only read the colormap once.  Again this is due to the slowness
    // of round-trips to the X server, even though other programs may alter
    // the colormap after this and make decisions here wrong.
    numcolors = n_visual->colormap_size;
    if (!allcolors) allcolors = new XColor[numcolors];
    for (int p = numcolors; p--;) allcolors[p].pixel = p;
    XQueryColors(n_display, colormap, allcolors, numcolors);
  }

  // find least-squares match:
  int mindist = 0x7FFFFFFF;
  unsigned int bestmatch = 0;
  for (unsigned int n = numcolors; n--;) {
    XColor &a = allcolors[n];
    int d, t;
    t = int(r)-int(a.red>>8); d = t*t;
    t = int(g)-int(a.green>>8); d += t*t;
    t = int(b)-int(a.blue>>8); d += t*t;
    if (d <= mindist) {bestmatch = n; mindist = d;}
  }
  XColor &p = allcolors[bestmatch];

  // It appears to "work" to not call this XAllocColor, which will
  // avoid another round-trip to the server.  But then X does not
  // know that this program "owns" this value, and can (and will)
  // change it when the program that did allocate it exits:
  if (XAllocColor(n_display, colormap, &p)) {
    xmap.mapped = 1;
    xmap.pixel = p.pixel;
  } else {
    // However, if that XAllocColor fails, I have to give up and
    // assume the pixel is ok for the duration of the program.  This
    // is due to bugs (?) in the Solaris X and some X terminals
    // where XAllocColor *always* fails when the colormap is full,
    // even if we ask for a color already in it...
    xmap.mapped = 2; // 2 prevents XFreeColor from being called
    xmap.pixel = bestmatch;
  }
  xmap.r = p.red>>8;
  xmap.g = p.green>>8;
  xmap.b = p.blue>>8;
  return xmap.pixel;
#  endif
}

/**
  Free color \p i if used, and clear mapping table entry.
  \param[in] i color index
  \param[in] overlay 0 for normal, 1 for overlay color
*/
void N_Xlib_Graphics_Driver::free_color(N_Color i, int overlay) {
  if (overlay) return;
  if (n_xmap[overlay][i].mapped) {
#  if USE_COLORMAP
    Colormap colormap = n_colormap;
    if (n_xmap[overlay][i].mapped == 1)
      XFreeColors(n_display, colormap, &(n_xmap[overlay][i].pixel), 1, 0);
#  endif
    n_xmap[overlay][i].mapped = 0;
  }
}

/**
  Set color mapping table entry \p i to color \p c
  \param[in] i color index
  \param[in] c color
*/
void N_Xlib_Graphics_Driver::set_color(N_Color i, unsigned c) {
  if (n_cmap[i] != c) {
    free_color(i,0);
    n_cmap[i] = c;
  }
}

/**
 \}
 */
