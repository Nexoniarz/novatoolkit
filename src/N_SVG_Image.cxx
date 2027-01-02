//
// SVG image code for NovaToolkit (NTK).
//
// Copyright 2017-2024 by Bill Spitzak and others.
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

#include <config.h>

#if defined(NTK_USE_SVG) || defined(NTK_DOXYGEN)

#include <NTK/N_SVG_Image.H>
#include <NTK/N_JPEG_Image.H>
#include <NTK/N_PNG_Image.H>
#include <NTK/N_Shared_Image.H>
#include <NTK/n_utf8.h>
#include <NTK/n_draw.H>
#include <NTK/n_string_functions.h>
#include "N_Screen_Driver.H"
#include "N_System_Driver.H"
#include "n_resampled.H"
#include <stdio.h>
#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "../third_party/nanosvg/nanosvg.h"
#include "../third_party/nanosvg/nanosvgrast.h"

#if defined(HAVE_LIBZ)
#include <zlib.h>
#endif


/** Load an SVG image from a file.

 This constructor loads the SVG image from a .svg or .svgz file. The reader
 recognizes if the data is compressed, and decompresses it if zlib is available
 (HAVE_LIBZ).

 \param filename the filename for a .svg or .svgz file
 */
N_SVG_Image::N_SVG_Image(const char *filename) :
  N_RGB_Image(NULL, 0, 0, 4)
{
  init_(filename, NULL, 0);
}


/** Load an SVG image from memory.

 This constructor loads the SVG image from a block of memory. This version is
 commonly used for uncompressed text data, but the reader recognizes if the data
 is compressed, and decompresses it if zlib is available (HAVE_LIBZ).

 \param sharedname if not \c NULL, a shared image will be generated with this name
 \param svg_data a pointer to the memory location of the SVG image data

 \note In-memory SVG data is parsed by the object constructor and is no longer
 needed after construction.
 */
N_SVG_Image::N_SVG_Image(const char *sharedname, const char *svg_data) :
  N_RGB_Image(NULL, 0, 0, 4)
{
  init_(sharedname, (const unsigned char*)svg_data, 0);
}


/** Load an SVG image from memory.

 This constructor loads the SVG image from a block of memory. This version is
 commonly used for compressed binary data, but the reader recognizes if the data
 is uncompressed, and reads it as a text block.

 \param name if not \c NULL, a shared image will be generated with this name
 \param svg_data a pointer to the memory location of the SVG image data
 \param length of \p svg_data or \c 0 if the length is unknown. This will
        protect memory outside of the \p svg_data array from illegal read
        operations for compressed SVG data

 \note In-memory SVG data is parsed by the object constructor and is no longer
 needed after construction.
 */
N_SVG_Image::N_SVG_Image(const char *name, const unsigned char *svg_data, size_t length) :
  N_RGB_Image(NULL, 0, 0, 4)
{
  init_(name, svg_data, length);
}


// private constructor
N_SVG_Image::N_SVG_Image(const N_SVG_Image *source) :
  N_RGB_Image(NULL, 0, 0, 4)
{
  counted_svg_image_ = source->counted_svg_image_;
  counted_svg_image_->ref_count++;
  to_desaturate_ = false;
  average_weight_ = 1;
  proportional = true;
  w(source->w());
  h(source->h());
  rasterized_ = false;
  raster_w_ = raster_h_ = 0;
}


/** The destructor frees all memory and server resources that are used by the SVG image. */
N_SVG_Image::~N_SVG_Image() {
  if ( --counted_svg_image_->ref_count <= 0) {
    nsvgDelete(counted_svg_image_->svg_image);
    for (int i = 0; i < counted_svg_image_->npictures; i++) delete counted_svg_image_->pictures[i];
    free(counted_svg_image_->pictures);
    delete counted_svg_image_;
  }
}


float N_SVG_Image::svg_scaling_(int W, int H) {
  float f1 = float(W) / int(counted_svg_image_->svg_image->width+0.5);
  float f2 = float(H) / int(counted_svg_image_->svg_image->height+0.5);
  return (f1 < f2) ? f1 : f2;
}

#if defined(HAVE_LIBZ)

// Decompress gzip data in memory
#define CHUNK_SIZE (2048)
static int svg_inflate(uchar *src, size_t src_length, uchar *&dst, size_t &dst_length) {
  // allocate space for decompressed data in chunks
  typedef struct Chunk {
    Chunk() { next = NULL; }
    struct Chunk *next;
    uchar data[CHUNK_SIZE];
  } Chunk;
  Chunk *first = NULL;
  Chunk *chunk = NULL, *next_chunk;

  z_stream stream = { };
  int err = Z_OK;

  dst = 0;
  dst_length = 0;

  stream.next_in = (z_const Bytef *)src;
  stream.avail_in = 0;
  stream.zalloc = (alloc_func)0;
  stream.zfree = (free_func)0;
  stream.opaque = (voidpf)0;

  // initialize zlib for inflating compressed data
  err = inflateInit2(&stream, 31);
  if (err != Z_OK) return err;
  gz_header header = { };
  err = inflateGetHeader(&stream, &header);
  if (err != Z_OK) return err;

  stream.avail_out = 0;
  stream.avail_in = (uInt)(src_length ? src_length : -1);

  // inflate into as many chunks as needed
  do {
    if (stream.avail_out == 0) {
      next_chunk = new Chunk;
      if (!first) first = next_chunk; else chunk->next = next_chunk;
      chunk = next_chunk;
      stream.avail_out = CHUNK_SIZE;
      stream.next_out = chunk->data;
    }
    err = inflate(&stream, Z_NO_FLUSH);
  } while (err == Z_OK);

  inflateEnd(&stream);

  // copy chunk data into a new continuous data block
  if (err == Z_STREAM_END) {
    size_t nn = dst_length = stream.total_out;
    dst = (uchar*)malloc(dst_length+1); // leave room for a trailing NUL
    uchar *d = dst;
    chunk = first;
    while (chunk && nn>0) {
      size_t n = nn > CHUNK_SIZE ? CHUNK_SIZE : nn;
      memcpy(d, chunk->data, n);
      d += n;
      nn -= n;
      chunk = chunk->next;
    }
  }

  // delete all the chunks that we allocated
  chunk = first;
  while (chunk) {
    next_chunk = chunk->next;
    delete chunk;
    chunk = next_chunk;
  }

  return (err == Z_STREAM_END)
          ? Z_OK
          : (err == Z_NEED_DICT)
            ? Z_DATA_ERROR
            : ((err == Z_BUF_ERROR) && stream.avail_out)
              ? Z_DATA_ERROR
              : err;
}


#endif // defined(HAVE_LIBZ)


// ---- embedded pictures: <image href="data:image/png;base64,...">
//
// nanosvg skips them. Each becomes a rectangle with a name of ours, so that it
// takes part in the drawing order and in transformations; rasterize_() then
// draws the picture there instead.

static const char picture_id[] = "ntk-embedded-";
static const int most_pictures = 64;            // more isn't an icon but an attack

static int base64_digit(char c) {
  if (c >= 'A' && c <= 'Z') return c - 'A';
  if (c >= 'a' && c <= 'z') return c - 'a' + 26;
  if (c >= '0' && c <= '9') return c - '0' + 52;
  return c == '+' ? 62 : c == '/' ? 63 : -1;
}

// The bytes in [s, end), spaces between them skipped; to be freed.
static uchar *base64_decoded(const char *s, const char *end, int *length) {
  uchar *out = (uchar *)malloc((size_t)(end - s) / 4 * 3 + 3);
  if (!out) return NULL;
  size_t n = 0;
  unsigned bits = 0;
  int have = 0;
  for (; s < end && *s != '='; s++) {
    int v = base64_digit(*s);
    if (v < 0) continue;
    bits = (bits << 6 | (unsigned)v) & 0xffffff;
    have += 6;
    if (have >= 8) { have -= 8; out[n++] = (uchar)(bits >> have); }
  }
  if (n > INT_MAX) { free(out); return NULL; }
  *length = (int)n;
  return out;
}

static N_RGB_Image *embedded_picture(const char *s, const char *end) {
  static const char png[] = "data:image/png;base64,", jpeg[] = "data:image/jpeg;base64,", jpg[] = "data:image/jpg;base64,";
  size_t n = (size_t)(end - s);
  bool is_png = n > strlen(png) && !strncmp(s, png, strlen(png));
  if (!is_png && !(n > strlen(jpeg) && !strncmp(s, jpeg, strlen(jpeg))) && !(n > strlen(jpg) && !strncmp(s, jpg, strlen(jpg))))
    return NULL;
  const char *comma = (const char *)memchr(s, ',', n);
  int length = 0;
  uchar *bytes = base64_decoded(comma + 1, end, &length);
  if (!bytes) return NULL;
  N_RGB_Image *img = is_png ? (N_RGB_Image *)new N_PNG_Image(NULL, bytes, length) : (N_RGB_Image *)new N_JPEG_Image(NULL, bytes, length);
  free(bytes);
  if (img->fail() || !img->array) { delete img; return NULL; }
  return img;
}

// Takes the pictures out of the text; the text to parse instead, to be freed,
// or NULL if there are none.
char *N_SVG_Image::take_pictures_(const char *svg) {
  static const char tag[] = "<image";
  if (!strstr(svg, tag)) return NULL;
  counted_NSVGimage *c = counted_svg_image_;
  // Each rectangle needs more letters than <image>, but no more than this.
  char *out = (char *)malloc(strlen(svg) + most_pictures * 64 + 1), *o = out;
  c->pictures = (N_RGB_Image **)calloc(most_pictures, sizeof(N_RGB_Image *));
  if (!out || !c->pictures) { free(out); return NULL; }
  while (const char *at = strstr(svg, tag)) {
    memcpy(o, svg, (size_t)(at - svg)); o += at - svg;
    const char *p = at + strlen(tag), *href = NULL, *value = NULL, *value_end = NULL, *end = NULL;
    // its attributes; what is in quotes may hold any letter
    while (*p && *p != '>') {
      if (*p != '"' && *p != '\'') { p++; continue; }
      const char *close = strchr(p + 1, *p);
      if (!close) { p += strlen(p); break; }
      const char *name = p;
      while (name > at && strchr("= \t\r\n", name[-1])) name--;
      const char *name_end = name;
      while (name > at && !strchr(" \t\r\n\"'", name[-1])) name--;
      size_t n = (size_t)(name_end - name);
      if ((n == 4 && !strncmp(name, "href", n)) || (n == 10 && !strncmp(name, "xlink:href", n))) {
        href = name; value = p + 1; value_end = close;
      }
      p = close + 1;
    }
    if (*p == '>') end = p;
    N_RGB_Image *img = end && href && c->npictures < most_pictures ? embedded_picture(value, value_end) : NULL;
    const char *rest = end ? end + 1 : p;
    if (!img) {                                 // left out, as nanosvg would do
      svg = rest;
      continue;
    }
    if (end[-1] == '/') end--;
    memcpy(o, "<rect", 5); o += 5;
    memcpy(o, at + strlen(tag), (size_t)(href - at) - strlen(tag)); o += (size_t)(href - at) - strlen(tag);
    memcpy(o, value_end + 1, (size_t)(end - value_end - 1)); o += end - value_end - 1;
    o += snprintf(o, 64, " fill=\"#000\" stroke=\"none\" id=\"%s%d\"/>", picture_id, c->npictures);
    c->pictures[c->npictures++] = img;
    svg = rest;
  }
  strcpy(o, svg);
  return out;
}

// Puts one colour over a pixel of 4 bytes that aren't multiplied with their opacity.
static void put_over(uchar *under, const uchar *over, int alpha) {
  if (alpha <= 0) return;
  int below = under[3] * (255 - alpha), all = alpha * 255 + below;
  for (int c = 0; c < 3; c++) under[c] = (uchar)((over[c] * alpha * 255 + under[c] * below + all / 2) / all);
  under[3] = (uchar)((all + 127) / 255);
}

static void put_picture(uchar *to, int W, int H, const N_RGB_Image *img, const NSVGshape *place, double fx, double fy) {
  const double x1 = floor(place->bounds[0] * fx + .5), y1 = floor(place->bounds[1] * fy + .5);
  const double x2 = floor(place->bounds[2] * fx + .5), y2 = floor(place->bounds[3] * fy + .5);
  // One far larger than the drawing would only cost memory.
  if (!(x2 > x1 && y2 > y1 && x1 > -W && y1 > -H && x2 < 2.0 * W && y2 < 2.0 * H)) return;
  const int left = (int)x1, top = (int)y1, w = (int)(x2 - x1), h = (int)(y2 - y1);
  N_RGB_Image *sized = n_resampled(img, w, h);
  if (!sized && (img->data_w() != w || img->data_h() != h)) return;
  const N_RGB_Image *use = sized ? sized : img;
  const int d = use->d(), line = use->ld() ? use->ld() : w * d;
  for (int y = top < 0 ? -top : 0; y < h && top + y < H; y++)
    for (int x = left < 0 ? -left : 0; x < w && left + x < W; x++) {
      const uchar *p = use->array + (size_t)y * line + x * d;
      const uchar rgb[3] = { p[0], d > 2 ? p[1] : p[0], d > 2 ? p[2] : p[0] };
      const int alpha = d == 2 || d == 4 ? p[d - 1] : 255;
      put_over(to + ((size_t)(top + y) * W + left + x) * 4, rgb, (int)(alpha * place->opacity + .5f));
    }
  delete sized;
}


static bool has_picture(const NSVGshape *shape) {
  for (; shape; shape = shape->next)
    if (!strncmp(shape->id, picture_id, strlen(picture_id))) return true;
  return false;
}

// Takes away from a drawing what the clip paths and the masks around it cut off. One that is made
// of things we don't draw cuts nothing: too much is better than an empty icon.
static void cut(uchar *pixels, int W, int H, const NSVGimage *image, int number, NSVGrasterizer *rasterizer, double fx, double fy) {
  const size_t bytes = (size_t)W * H * 4;
  uchar *cutter = NULL;
  for (; number > 0; number = image->layers[number - 1].parent) {
    const NSVGlayer &layer = image->layers[number - 1];
    for (int i = 0; i < 2; i++) {
      NSVGshape *shapes = i ? layer.mask : layer.clip;
      if (!shapes || has_picture(shapes)) continue;
      if (!cutter) cutter = new uchar[bytes];
      NSVGimage part = *image;
      part.shapes = shapes;
      nsvgRasterizeXY(rasterizer, &part, 0, 0, float(fx), float(fy), cutter, W, H, W * 4);
      for (size_t at = 0; at < bytes; at += 4) {
        const uchar *c = cutter + at;
        // A mask lets through what is light in it (the weights of sRGB, in 1/256).
        const int light = i ? (c[0] * 54 + c[1] * 183 + c[2] * 19) >> 8 : 255;
        pixels[at + 3] = (uchar)((pixels[at + 3] * c[3] * light + 255 * 255 / 2) / (255 * 255));
      }
    }
  }
  delete[] cutter;
}


void N_SVG_Image::init_(const char *name, const unsigned char *in_data, size_t length) {
  counted_svg_image_ = new counted_NSVGimage;
  counted_svg_image_->svg_image = NULL;
  counted_svg_image_->ref_count = 1;
  counted_svg_image_->pictures = NULL;
  counted_svg_image_->npictures = 0;
  to_desaturate_ = false;
  average_weight_ = 1;
  proportional = true;

  // yes, this is a const cast to avoid duplicating user supplied data
  uchar *data = const_cast<uchar*>(in_data); // 🤨 careful with this, don't overwrite user supplied data in nsvgParse()

  // this is to make it clear what we are doing
  const char *sharedname = data ? name : NULL;
  const char *filename = data ? NULL : name;

  // prepare with error data, so we can just return if an error occurs
  d(-1);
  ld(ERR_FORMAT);
  rasterized_ = false;
  raster_w_ = raster_h_ = 0;

  // if we are reading from a file, just read the entire file into a memory block
  if (!data) {
    FILE *f = n_fopen(filename, "rb");
    if (f) {
      fseek(f, 0, SEEK_END);
      length = ftell(f);
      fseek(f, 0, SEEK_SET);
      data = (uchar*)malloc(length+1);
      if (data) {
        if (fread((void*)data, 1, length, f) == length) {
          data[length] = 0;
        } else {
          free((void*)data);
          data = NULL;
        }
      }
      fclose(f);
    }
    if (!data) return;
  }

  // now if our data is compressed, we use zlib to infalte it
  if (length==0 || length>10) {
    if (data[0] == 0x1f && data[1] == 0x8b) {
#if defined(HAVE_LIBZ)
      // this is gzip compressed data, so we decompress it and preplace the data array
      uchar *uncompressed_data = NULL;
      size_t uncompressed_data_length = 0;
      int err = svg_inflate(data, length, uncompressed_data, uncompressed_data_length);
      if (err == Z_OK) {
        // replace compressed data with uncompressed data
        if (in_data == NULL) free(data);
        length = (size_t)uncompressed_data_length;
        data = (uchar*)uncompressed_data;
        data[length] = 0;
      } else {
        if (in_data != data) free(data);
        return;
      }
#else
      if (in_data != data) free(data);
      return;
#endif // HAVE_LIBZ
    }
  }

  // now our SVG data should be in text format in `data`, terminated by a NUL
  // nsvgParse is destructive, so if in_data was set, we must duplicate the data first!
  if (in_data == data) {
    if (length) {
      data = (uchar*)malloc(length+1);
      memcpy(data, in_data, length);
      data[length] = 0;
    } else {
      data = (uchar*)n_strdup((char*)in_data);
    }
  }
  if (char *without = take_pictures_((const char*)data)) {
    counted_svg_image_->svg_image = nsvgParse(without, "px", 96);
    free(without);
  } else {
    counted_svg_image_->svg_image = nsvgParse((char*)data, "px", 96);
  }
  if (in_data != data) free(data);
  // Compared as floats, since what doesn't fit into an int can't be converted. NaN fails as well.
  const float most = 1e6f, svg_w = counted_svg_image_->svg_image->width, svg_h = counted_svg_image_->svg_image->height;
  if (svg_w > 0 && svg_h > 0 && svg_w < most && svg_h < most &&
      size_ok(int(svg_w + 1), int(svg_h + 1), 4)) {
    w(int(svg_w + 0.5));
    h(int(svg_h + 0.5));
    d(4);
    ld(0);
  }

  if (sharedname && w() && h()) {
    N_Shared_Image *si = new N_Shared_Image(sharedname, this);
    si->add();
  }
}


void N_SVG_Image::rasterize_(int W, int H) {
  static NSVGrasterizer *rasterizer = nsvgCreateRasterizer();
  double fx, fy;
  if (proportional) {
    fx = svg_scaling_(W, H);
    fy = fx;
  } else {
    fx = (double)W / counted_svg_image_->svg_image->width;
    fy = (double)H / counted_svg_image_->svg_image->height;
  }
  array = new uchar[W*H*4];
  NSVGimage *const image = counted_svg_image_->svg_image;
  if (!counted_svg_image_->npictures && !image->nlayers) {
    nsvgRasterizeXY(rasterizer, image, 0, 0, float(fx), float(fy), (uchar* )array, W, H, W*4);
  } else {
    // Pictures, and what is between them in the same layer, one over the other.
    const size_t bytes = (size_t)W * H * 4;
    uchar *all = (uchar*)array, *now = new uchar[bytes];
    memset(all, 0, bytes);
    for (NSVGshape *first = image->shapes, *next; first; first = next) {
      if (!strncmp(first->id, picture_id, strlen(picture_id))) {
        next = first->next;
        const int number = atoi(first->id + strlen(picture_id));
        if (number < 0 || number >= counted_svg_image_->npictures || !(first->flags & NSVG_FLAGS_VISIBLE)) continue;
        memset(now, 0, bytes);
        put_picture(now, W, H, counted_svg_image_->pictures[number], first, fx, fy);
      } else {
        NSVGshape *last = first;
        while (last->next && last->next->layer == first->layer && strncmp(last->next->id, picture_id, strlen(picture_id))) last = last->next;
        next = last->next;
        NSVGimage part = *image;
        part.shapes = first;
        last->next = NULL;
        nsvgRasterizeXY(rasterizer, &part, 0, 0, float(fx), float(fy), now, W, H, W*4);
        last->next = next;
      }
      cut(now, W, H, image, first->layer, rasterizer, fx, fy);
      for (size_t i = 0; i < bytes; i += 4) put_over(all + i, now + i, now[i + 3]);
    }
    delete[] now;
  }
  alloc_array = 1;
  data((const char * const *)&array, 1);
  d(4);
  if (to_desaturate_) N_RGB_Image::desaturate();
  if (average_weight_ < 1) N_RGB_Image::color_average(average_color_, average_weight_);
  rasterized_ = true;
  raster_w_ = W;
  raster_h_ = H;
}


N_Image *N_SVG_Image::copy(int W, int H) const {
  N_SVG_Image *svg2 = new N_SVG_Image(this);
  svg2->to_desaturate_ = to_desaturate_;
  svg2->average_weight_ = average_weight_;
  svg2->average_color_ = average_color_;
  svg2->proportional = proportional;
  svg2->w(W); svg2->h(H);
  return svg2;
}


/** Have the svg data (re-)rasterized using the given \p width and \p height values.
 By default, the resulting image w() and h() will be close to \p width and \p height
 while preserving the width/height ratio of the SVG data.
 If \ref proportional was set to \c false, the image is rasterized to the exact \c width
 and \c height values. In both cases, data_w() and data_h() values are set to w() and h(),
 respectively.
 */
void N_SVG_Image::resize(int width, int height) {
  if (ld() < 0 || width <= 0 || height <= 0) {
    return;
  }
  int w1 = width, h1 = height;
  if (proportional) {
    float f = svg_scaling_(width, height);
    w1 = int( counted_svg_image_->svg_image->width*f + 0.5 );
    h1 = int( counted_svg_image_->svg_image->height*f + 0.5 );
  }
  w(w1); h(h1);
  if (rasterized_ && w1 == raster_w_ && h1 == raster_h_) return;
  if (array) {
    delete[] array;
    array = NULL;
  }
  uncache();
  rasterize_(w1, h1);
}


void N_SVG_Image::cache_size_(int &width, int &height) {
  if (proportional) {
    // Keep the rasterized image proportional to its source-level width and height
    // while maintaining it large enough to allow image tiling.
    float f = counted_svg_image_->svg_image->width / counted_svg_image_->svg_image->height;
    if (height * f >= width) width =  int(height * f + 0.5);
    else height = int(width/f + 0.5);
  }
}


void N_SVG_Image::draw(int X, int Y, int W, int H, int cx, int cy) {
  /* There may be several pixels per NTK unit in an area
   of size w() x h() of the display. This occurs, e.g., with Apple retina displays
   and when the display is rescaled.
   The SVG is rasterized to the area dimension in pixels. The image is then drawn
   scaled to its size expressed in NTK units. With this procedure,
   the SVG image is drawn using the full resolution of the display.
   */
  int w1 = w(), h1 = h();
  int f = n_graphics_driver->has_feature(N_Graphics_Driver::PRINTER) ? 2 : 1;
  int w2 = f*w(), h2 = f*h();
  n_graphics_driver->cache_size(this, w2, h2);
  resize(w2, h2);
  scale(w1, h1, 0, 1);
  N_RGB_Image::draw(X, Y, W, H, cx, cy);
}


void N_SVG_Image::desaturate() {
  to_desaturate_ = true;
  N_RGB_Image::desaturate();
}


void N_SVG_Image::color_average(N_Color c, float i) {
  average_color_ = c;
  average_weight_ = i;
  N_RGB_Image::color_average(c, i);
}

/** Makes sure the object is fully initialized.
 This function rasterizes the SVG image, and consequently initializes its \ref array member, if that was not done before. */
void N_SVG_Image::normalize() {
  if (!array) resize(w(), h());
}

#endif // NTK_USE_SVG
