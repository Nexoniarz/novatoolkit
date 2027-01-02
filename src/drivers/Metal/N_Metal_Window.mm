//
// N_Metal_Window: a window to draw in with Metal. Built with ARC.
//
// On macOS the picture goes into a CAMetalLayer, and the widgets, drawn into an
// N_Layer, over the scene as a texture. On iOS all windows are pictures in one
// view: Metal draws where nobody sees it, the result goes into the window's
// picture, and the widgets are drawn there as in any window.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <config.h>
#include <NTK/N_Metal_Window.H>
#include <NTK/N_RGB_Image.H>
#include <NTK/Ntk.H>
#include <NTK/n_draw.H>
#include <NTK/platform.H>
#include "../../N_Screen_Driver.H"
#include "../../N_Window_Driver.H"
#ifdef NTK_USE_UIKIT
#  include "../Mobile/N_Mobile_Screen_Driver.H"
#  include "../Mobile/n_canvas.h"
#else
#  import <Cocoa/Cocoa.h>
#  include "../Cocoa/N_Cocoa_Window_Driver.H"
#  include "../../N_Layer.H"
#endif
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#include <string.h>
#include <vector>

#ifndef NTK_USE_UIKIT
// Above the window's own view, which gets all events.
@interface N_Metal_View : NSView
@end
@implementation N_Metal_View
- (CALayer *)makeBackingLayer { return [CAMetalLayer layer]; }
- (NSView *)hitTest:(NSPoint)p { return nil; }
- (BOOL)isOpaque { return YES; }
@end
#endif

static id<MTLDevice> the_device() {
  static id<MTLDevice> d = nil;
  static bool tried = false;
  if (!tried) {
    tried = true;
    d = MTLCreateSystemDefaultDevice();
#ifndef NTK_USE_UIKIT
    if (!d) d = [MTLCopyAllDevices() firstObject];                 // programs without a session on the screen
#endif
  }
  return d;
}

static id<MTLCommandQueue> the_queue() {
  static id<MTLCommandQueue> q = nil;
  if (!q) q = [the_device() newCommandQueue];
  return q;
}

bool N_Metal_Window::available() { return the_device() != nil; }
N_Metal_Device N_Metal_Window::device() { return the_device(); }
N_Metal_Queue N_Metal_Window::queue() { return the_queue(); }

static const MTLPixelFormat COLOUR = MTLPixelFormatBGRA8Unorm, DEPTH = MTLPixelFormatDepth32Float;

class N_Metal_Window::Private {
public:
  id<MTLTexture> many, deep, still;
  id<MTLCommandBuffer> before, commands, last;
  id<MTLRenderCommandEncoder> encoder;
  bool set_up;
#ifndef NTK_USE_UIKIT
  N_Metal_View *view;
  CAMetalLayer *surface;
  N_Layer layer;
  bool has_layer;
  id<MTLRenderPipelineState> pipeline;
  id<MTLTexture> layer_picture;
#endif
  std::vector<uchar> pixels;

  Private() : many(nil), deep(nil), still(nil), before(nil), commands(nil), last(nil), encoder(nil), set_up(false)
#ifndef NTK_USE_UIKIT
    , view(nil), surface(nil), has_layer(false), pipeline(nil), layer_picture(nil)
#endif
  {}

  void wait() { if (last) [last waitUntilCompleted]; last = nil; }

  static id<MTLTexture> picture(int w, int h, MTLPixelFormat f, int samples, MTLTextureUsage use, bool readable) {
    MTLTextureDescriptor *d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:f width:w height:h mipmapped:NO];
    if (samples > 1) { d.textureType = MTLTextureType2DMultisample; d.sampleCount = samples; }
    d.usage = use;
    d.storageMode = MTLStorageModePrivate;
#ifdef NTK_USE_UIKIT
    if (readable) d.storageMode = MTLStorageModeShared;
#else
    if (readable) d.storageMode = MTLStorageModeManaged;
#endif
    return [the_device() newTextureWithDescriptor:d];
  }

  bool begin(N_Metal_Window *w) {
    if (set_up) return true;
    if (!the_device()) { Ntk::error("There is no Metal here"); return false; }
#ifndef NTK_USE_UIKIT
    static NSString *const code = @
      "#include <metal_stdlib>\n"
      "using namespace metal;\n"
      "struct Place { float4 at, from; };\n"      // left, top, right, bottom: on the screen, in the picture
      "struct Point { float4 at [[position]]; float2 uv; };\n"
      "vertex Point n_layer_vertex(uint i [[vertex_id]], constant Place &p [[buffer(0)]]) {\n"
      "  float2 c = float2(i & 1, i >> 1);\n"
      "  return { float4(mix(p.at.xy, p.at.zw, c), 0, 1), mix(p.from.xy, p.from.zw, c) };\n"
      "}\n"
      "fragment float4 n_layer_fragment(Point p [[stage_in]], texture2d<float> widgets [[texture(0)]]) {\n"
      "  constexpr sampler s(filter::nearest);\n"
      "  return widgets.sample(s, p.uv);\n"
      "}\n";
    NSError *error = nil;
    static id<MTLLibrary> library = nil;
    if (!library) library = [the_device() newLibraryWithSource:code options:nil error:&error];
    if (library) {
      MTLRenderPipelineDescriptor *d = [[MTLRenderPipelineDescriptor alloc] init];
      d.vertexFunction = [library newFunctionWithName:@"n_layer_vertex"];
      d.fragmentFunction = [library newFunctionWithName:@"n_layer_fragment"];
      d.rasterSampleCount = w->samples();
      if (w->depth_format()) d.depthAttachmentPixelFormat = DEPTH;
      MTLRenderPipelineColorAttachmentDescriptor *c = d.colorAttachments[0];
      c.pixelFormat = COLOUR;
      c.blendingEnabled = YES;                    // the colours have their alpha in them
      c.sourceRGBBlendFactor = c.sourceAlphaBlendFactor = MTLBlendFactorOne;
      c.destinationRGBBlendFactor = c.destinationAlphaBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
      pipeline = [the_device() newRenderPipelineStateWithDescriptor:d error:&error];
    }
    if (!pipeline) { Ntk::error("Metal: %s", error ? [[error localizedDescription] UTF8String] : "no pipeline"); return false; }
#endif
    set_up = true;
    w->setup();
    return true;
  }

  bool start(N_Metal_Window *win, id<MTLTexture> to) {
    int w = (int)to.width, h = (int)to.height, samples = win->samples();
    if (samples > 1 && (!many || (int)many.width != w || (int)many.height != h)) many = picture(w, h, COLOUR, samples, MTLTextureUsageRenderTarget, false);
    if (win->depth_format() && (!deep || (int)deep.width != w || (int)deep.height != h)) deep = picture(w, h, DEPTH, samples, MTLTextureUsageRenderTarget, false);
    MTLRenderPassDescriptor *d = [MTLRenderPassDescriptor renderPassDescriptor];
    MTLRenderPassColorAttachmentDescriptor *c = d.colorAttachments[0];
    c.texture = samples > 1 ? many : to;
    if (samples > 1) c.resolveTexture = to;
    c.loadAction = MTLLoadActionClear;
    c.storeAction = samples > 1 ? MTLStoreActionMultisampleResolve : MTLStoreActionStore;
    c.clearColor = MTLClearColorMake(win->clear_[0], win->clear_[1], win->clear_[2], win->clear_[3]);
    if (win->depth_format()) {
      d.depthAttachment.texture = deep;
      d.depthAttachment.loadAction = MTLLoadActionClear;
      d.depthAttachment.storeAction = MTLStoreActionDontCare;
      d.depthAttachment.clearDepth = 1;
    }
    before = [the_queue() commandBuffer];
    commands = [the_queue() commandBuffer];
    encoder = [commands renderCommandEncoderWithDescriptor:d];
#ifndef NTK_USE_UIKIT
    has_layer = false;
#endif
    return encoder != nil;
  }

  void finish(id<MTLDrawable> show, id<MTLTexture> read) {
#ifndef NTK_USE_UIKIT
    draw_layer();                                 // on top of all
#endif
    [encoder endEncoding];
    encoder = nil;
    if (show) [commands presentDrawable:show];
#ifndef NTK_USE_UIKIT
    if (read) {
      id<MTLBlitCommandEncoder> b = [commands blitCommandEncoder];
      [b synchronizeResource:read];
      [b endEncoding];
    }
#endif
    [before commit];                              // the queue does them in this order
    [commands commit];
    last = commands;
    before = commands = nil;
  }

#ifndef NTK_USE_UIKIT
  void draw_layer() {
    int x, y, w, h;
    if (!has_layer || !layer.used(x, y, w, h)) return;
    int W = layer.pixel_w(), H = layer.pixel_h();
    if (!layer_picture || (int)layer_picture.width != W || (int)layer_picture.height != H)
      layer_picture = picture(W, H, N_Layer::bgra() ? MTLPixelFormatBGRA8Unorm : MTLPixelFormatRGBA8Unorm, 1, MTLTextureUsageShaderRead, true);
    if (!layer_picture) return;
    [layer_picture replaceRegion:MTLRegionMake2D(x, y, w, h) mipmapLevel:0 withBytes:layer.pixels() + ((size_t)y * W + x) * 4 bytesPerRow:(size_t)W * 4];
    float place[8] = { x * 2.f / W - 1, 1 - y * 2.f / H, (x + w) * 2.f / W - 1, 1 - (y + h) * 2.f / H,
      float(x) / W, float(y) / H, float(x + w) / W, float(y + h) / H };
    int tw = 0, th = 0;
    size(tw, th);
    MTLViewport v = { 0, 0, (double)tw, (double)th, 0, 1 };
    MTLScissorRect s = { 0, 0, (NSUInteger)tw, (NSUInteger)th };
    [encoder setViewport:v];
    [encoder setScissorRect:s];
    [encoder setCullMode:MTLCullModeNone];
    [encoder setTriangleFillMode:MTLTriangleFillModeFill];
    if (deep) {
      static id<MTLDepthStencilState> always = nil;
      if (!always) always = [the_device() newDepthStencilStateWithDescriptor:[[MTLDepthStencilDescriptor alloc] init]];
      [encoder setDepthStencilState:always];
    }
    [encoder setRenderPipelineState:pipeline];
    [encoder setVertexBytes:place length:sizeof(place) atIndex:0];
    [encoder setFragmentTexture:layer_picture atIndex:0];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];
  }
  id<MTLTexture> target = nil;                    // of this frame
  void size(int &w, int &h) { w = (int)target.width; h = (int)target.height; }
#endif

  static void again(void *w) { ((N_Metal_Window *)w)->redraw(); }
};

// ------------------------------------------------------------------ the window

void N_Metal_Window::init() {
  p_ = new Private;
  mode_ = NTK_DEPTH;
  vsync_ = true;
  clear_[0] = clear_[1] = clear_[2] = 0;
  clear_[3] = 1;
  end();
  box(NTK_NO_BOX);
}

void N_Metal_Window::drop() {
  Ntk::remove_timeout(Private::again, this);
  p_->wait();
  if (p_->set_up) { p_->set_up = false; cleanup(); }
#ifndef NTK_USE_UIKIT
  [p_->view removeFromSuperview];
#endif
  delete p_;
  p_ = new Private;
}

N_Metal_Window::~N_Metal_Window() {
  hide();
  delete p_;
}

bool N_Metal_Window::has_own_surface() const {
#ifdef NTK_USE_UIKIT
  return false;                                   // a picture like any other window
#else
  return true;
#endif
}

void N_Metal_Window::mode(int m) {
  if (m == mode_) return;
  mode_ = m;
  if (shown()) { drop(); redraw(); }
}
void N_Metal_Window::vsync(bool on) { vsync_ = on; redraw(); }
int N_Metal_Window::pixel_format() const { return COLOUR; }
int N_Metal_Window::depth_format() const { return mode_ & NTK_DEPTH ? (int)DEPTH : 0; }
int N_Metal_Window::samples() const { return (mode_ & NTK_MULTISAMPLE) && [the_device() supportsTextureSampleCount:4] ? 4 : 1; }
N_Metal_Encoder N_Metal_Window::encoder() const { return p_->encoder; }
N_Metal_Commands N_Metal_Window::commands_before() const { return p_->before; }

float N_Metal_Window::pixels_per_unit() {
#ifdef NTK_USE_UIKIT
  return N_Mobile_Screen_Driver::driver()->scale(0);
#else
  return N_Graphics_Driver::default_driver().scale() * (shown() && N_Cocoa_Window_Driver::driver(this)->mapped_to_retina() ? 2 : 1);
#endif
}

void N_Metal_Window::show() { N_Window::show(); }

void N_Metal_Window::hide() {
  if (shown()) drop();
  N_Window::hide();
}

void N_Metal_Window::resize(int X, int Y, int W, int H) {
  bool size = W != w() || H != h() || is_a_rescale();
  N_Window::resize(X, Y, W, H);
  if (size) redraw();
}

void N_Metal_Window::draw() {
  draw_begin();
  N_Window::draw();
  draw_end();
}

#ifndef NTK_USE_UIKIT

void N_Metal_Window::draw_begin() {
  damage(NTK_DAMAGE_ALL);
  p_->layer.begin(w(), h(), pixels_per_unit(), !p_->has_layer);
  p_->has_layer = true;
}

void N_Metal_Window::draw_end() { p_->layer.end(); }

void N_Metal_Window::flush() {
  if (!shown()) return;
  @autoreleasepool {
    N_X *x = N_X::flx(this);
    if (x->region) { n_graphics_driver->XDestroyRegion(x->region); x->region = 0; }   // it is always all of it
    Private &p = *p_;
    if (!p.begin(this)) return;
    p.wait();
    if (!p.view) {
      NSView *under = [(NSWindow *)n_mac_xid(this) contentView];
      p.view = [[N_Metal_View alloc] initWithFrame:[under bounds]];
      [p.view setAutoresizingMask:NSViewWidthSizable | NSViewHeightSizable];
      [p.view setWantsLayer:YES];
      [under addSubview:p.view];
      p.surface = (CAMetalLayer *)[p.view layer];
      p.surface.device = the_device();
      p.surface.pixelFormat = COLOUR;
      p.surface.opaque = YES;
      p.surface.framebufferOnly = YES;
    }
    int W = pixel_w(), H = pixel_h();
    if (W < 1 || H < 1) return;
    p.surface.contentsScale = pixels_per_unit() / N_Graphics_Driver::default_driver().scale();
    if (@available(macOS 10.13, *)) p.surface.displaySyncEnabled = vsync_;
    if ((int)p.surface.drawableSize.width != W || (int)p.surface.drawableSize.height != H) p.surface.drawableSize = CGSizeMake(W, H);
    id<CAMetalDrawable> next = [p.surface nextDrawable];           // waits for a second at most
    if (!next) {
      Ntk::remove_timeout(Private::again, this);
      Ntk::add_timeout(0.1, Private::again, this);
      return;
    }
    p.target = next.texture;
    if (p.start(this, next.texture)) {
      draw();
      p.finish(next, nil);
    }
    p.target = nil;
  }
}

N_RGB_Image *N_Metal_Window::own_surface_image(int X, int Y, int W, int H) {
  if (!shown() || p_->encoder) return 0;
  @autoreleasepool {
    Private &p = *p_;
    int pw = pixel_w(), ph = pixel_h();
    if (pw < 1 || ph < 1 || !p.begin(this)) return 0;
    p.wait();
    if (!p.still || (int)p.still.width != pw || (int)p.still.height != ph)
      p.still = Private::picture(pw, ph, COLOUR, 1, MTLTextureUsageRenderTarget, true);
    p.target = p.still;
    uchar was = damage();
    if (!p.still || !p.start(this, p.still)) return 0;
    draw();
    p.finish(nil, p.still);
    p.target = nil;
    p.wait();
    clear_damage(was);
    p.pixels.resize((size_t)pw * ph * 4);
    [p.still getBytes:&p.pixels[0] bytesPerRow:(size_t)pw * 4 fromRegion:MTLRegionMake2D(0, 0, pw, ph) mipmapLevel:0];
    double s = double(pw) / w();
    int x = int(X * s + .5), y = int(Y * s + .5), r = int((X + W) * s + .5), b = int((Y + H) * s + .5);
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (r > pw) r = pw;
    if (b > ph) b = ph;
    if (r <= x || b <= y) return 0;
    uchar *out = new uchar[(size_t)(r - x) * (b - y) * 3], *q = out;
    for (int j = y; j < b; j++) {
      const uchar *from = &p.pixels[((size_t)j * pw + x) * 4];
      for (int i = x; i < r; i++, from += 4, q += 3) { q[0] = from[2]; q[1] = from[1]; q[2] = from[0]; }
    }
    N_RGB_Image *image = new N_RGB_Image(out, r - x, b - y, 3);
    image->alloc_array = 1;
    return image;
  }
}

#else

void N_Metal_Window::draw_begin() {
  n_canvas *c = (n_canvas *)n_xid(this);
  Private &p = *p_;
  if (p.encoder && c) {
    p.finish(nil, p.still);
    p.wait();
    int w = (int)p.still.width, h = (int)p.still.height, stride;
    if (unsigned char *to = c->lock(stride)) {
      [p.still getBytes:to bytesPerRow:stride fromRegion:MTLRegionMake2D(0, 0, w, h) mipmapLevel:0];
      for (int y = 0; y < h; y++) {
        unsigned char *t = to + (size_t)y * stride;
        for (int x = 0; x < w; x++, t += 4) { unsigned char b = t[0]; t[0] = t[2]; t[2] = b; t[3] = 255; }
      }
      c->unlock();
      c->changes();
    }
  }
  damage(NTK_DAMAGE_ALL);
  N_Window_Driver::driver(this)->make_current();
}

void N_Metal_Window::draw_end() {}

void N_Metal_Window::flush() {
  n_canvas *c = shown() ? (n_canvas *)n_xid(this) : 0;
  if (!c) return;
  @autoreleasepool {
    N_X *x = N_X::flx(this);
    if (x->region) { n_graphics_driver->XDestroyRegion(x->region); x->region = 0; }
    Private &p = *p_;
    if (!p.begin(this)) return;
    p.wait();
    if (!p.still || (int)p.still.width != c->pw || (int)p.still.height != c->ph)
      p.still = Private::picture(c->pw, c->ph, COLOUR, 1, MTLTextureUsageRenderTarget, true);
    if (!p.still || !p.start(this, p.still)) return;
    draw();
    if (p.encoder) { draw_begin(); draw_end(); }  // the app draws no widgets
    N_Mobile_Screen_Driver::driver()->dirty();
  }
}

// For printing: draw() can't be called outside of flush()
N_RGB_Image *N_Metal_Window::own_surface_image(int X, int Y, int W, int H) {
  bool sub;
  return shown() ? Ntk::screen_driver()->read_win_rectangle(X, Y, W, H, this, false, &sub) : 0;
}

#endif
