//
// Metal with NTK widgets on top, for macOS and iOS: a cube you turn with the
// mouse or a finger. gl-cube is the same with OpenGL, vulkan-cube with Vulkan.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/N_Box.H>
#include <NTK/N_Button.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Metal_Window.H>
#include <NTK/Ntk.H>
#include <NTK/n_ask.H>

static NSString *const CODE = @
  "#include <metal_stdlib>\n"
  "using namespace metal;\n"
  "struct View { float2 turn; float wide; };\n"
  "struct Point { float4 at [[position]]; float3 colour; };\n"
  "constant float3 TINTS[6] = { float3(.16, .37, .67), float3(.35, .56, .86), float3(.10, .55, .50), float3(.95, .70, .25), float3(.80, .30, .35), float3(.55, .40, .75) };\n"
  "constant float2 CORNERS[6] = { float2(-1, -1), float2(1, -1), float2(1, 1), float2(-1, -1), float2(1, 1), float2(-1, 1) };\n"
  "vertex Point cube_vertex(uint i [[vertex_id]], constant View &v [[buffer(0)]]) {\n"
  "  uint side = i / 6, axis = side / 2;\n"
  "  float2 c = CORNERS[i % 6];\n"
  "  float3 at;\n"
  "  at[axis] = (side & 1) ? 1.0 : -1.0;\n"
  "  at[(axis + 1) % 3] = c.x;\n"
  "  at[(axis + 2) % 3] = c.y;\n"
  "  float a = cos(v.turn.x), b = sin(v.turn.x), k = cos(v.turn.y), d = sin(v.turn.y);\n"
  "  float3 p = float3(a * at.x + b * at.z, at.y, a * at.z - b * at.x);\n"
  "  p = float3(p.x, k * p.y - d * p.z, d * p.y + k * p.z);\n"
  "  float w = 4.0 - p.z;\n"
  "  return { float4(p.x * 2.0 / max(v.wide, 1.0), p.y * 2.0 * min(v.wide, 1.0), (w - 2.0) * w / 4.0, w), TINTS[side] };\n"
  "}\n"
  "fragment float4 cube_fragment(Point p [[stage_in]]) { return float4(p.colour, 1); }\n";

class Cube : public N_Metal_Window {
  id<MTLRenderPipelineState> pipeline;
  id<MTLDepthStencilState> depth;
  float x_, y_;
  int from_x, from_y;

  void setup() override {
    NSError *error = nil;
    id<MTLLibrary> library = [device() newLibraryWithSource:CODE options:nil error:&error];
    MTLRenderPipelineDescriptor *d = [[MTLRenderPipelineDescriptor alloc] init];
    d.vertexFunction = [library newFunctionWithName:@"cube_vertex"];
    d.fragmentFunction = [library newFunctionWithName:@"cube_fragment"];
    d.rasterSampleCount = samples();
    d.colorAttachments[0].pixelFormat = (MTLPixelFormat)pixel_format();
    d.depthAttachmentPixelFormat = (MTLPixelFormat)depth_format();
    if (library) pipeline = [device() newRenderPipelineStateWithDescriptor:d error:&error];
    if (!pipeline) Ntk::warning("%s", [[error localizedDescription] UTF8String]);
    MTLDepthStencilDescriptor *near = [[MTLDepthStencilDescriptor alloc] init];
    near.depthCompareFunction = MTLCompareFunctionLess;
    near.depthWriteEnabled = YES;
    depth = [device() newDepthStencilStateWithDescriptor:near];
  }

  void cleanup() override { pipeline = nil; depth = nil; }

  void draw() override {
    float view[4] = { x_, y_, (float)w() / (float)h(), 0 };
    if (pipeline) {
      [encoder() setRenderPipelineState:pipeline];
      [encoder() setDepthStencilState:depth];
      [encoder() setVertexBytes:view length:sizeof(view) atIndex:0];
      [encoder() drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:36];
    }
    N_Metal_Window::draw();                       // the widgets in it
  }

  int handle(int event) override {
    if (N_Metal_Window::handle(event)) return 1;
    if (event == NTK_PUSH) { from_x = Ntk::event_x(); from_y = Ntk::event_y(); return 1; }
    if (event == NTK_DRAG) {
      turn((Ntk::event_x() - from_x) * .01f, (Ntk::event_y() - from_y) * .01f);
      from_x = Ntk::event_x();
      from_y = Ntk::event_y();
      return 1;
    }
    return 0;
  }

public:
  Cube(int X, int Y, int W, int H) : N_Metal_Window(X, Y, W, H), pipeline(nil), depth(nil), x_(.6f), y_(.5f), from_x(0), from_y(0) {
    mode(NTK_DEPTH | NTK_MULTISAMPLE);
    clear_color(.07f, .09f, .13f);
  }
  ~Cube() { hide(); }
  void turn(float x, float y) { x_ += x; y_ += y; redraw(); }
};

static Cube *cube;
static bool spinning = false;
static void spin(void *) {
  cube->turn(.02f, .007f);
  Ntk::repeat_timeout(1 / 60., spin);
}

int main(int argc, char **argv) {
  if (!N_Metal_Window::available()) { n_alert("There is no Metal here."); return 1; }
  N_Double_Window win(420, 480, "Cube (Metal)");
  cube = new Cube(0, 0, 420, 480);
  cube->begin();
  N_Button *b = new N_Button(16, 424, 120, 40, "Spin");
  b->callback([](N_Widget *w, void *) {
    spinning = !spinning;
    if (spinning) Ntk::add_timeout(0, spin); else Ntk::remove_timeout(spin);
    w->label(spinning ? "Stop" : "Spin");
  });
  cube->resizable(new N_Box(136, 0, 284, 424));
  cube->end();
  win.resizable(cube);
  win.end();
  win.size_range(240, 240);
  win.show(argc, argv);
  return Ntk::run();
}
