//
// Vulkan with NTK widgets on top: a cube you turn with the mouse or a finger.
// gl-cube is the same with OpenGL, metal-cube with Metal.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/N_Box.H>
#include <NTK/N_Button.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Vulkan_Window.H>
#include <NTK/Ntk.H>
#include <NTK/n_ask.H>
#define VK_NO_PROTOTYPES                          // the functions come from NTK, so the program needs no Vulkan to start
#include <vulkan/vulkan.h>
#include "vulkan-cube-shaders.h"

#define VK(name) static const PFN_vk##name vk##name = (PFN_vk##name)N_Vulkan_Window::proc("vk" #name)

class Cube : public N_Vulkan_Window {
  VkPipelineLayout layout;
  VkPipeline pipeline;
  float x_, y_;
  int from_x, from_y;

  VkShaderModule shader(const uint32_t *code, size_t size) {
    VK(CreateShaderModule);
    VkShaderModuleCreateInfo i = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO };
    i.codeSize = size;
    i.pCode = code;
    VkShaderModule m = 0;
    vkCreateShaderModule(device(), &i, 0, &m);
    return m;
  }

  void setup() override {
    VK(CreatePipelineLayout); VK(CreateGraphicsPipelines); VK(DestroyShaderModule);
    VkPushConstantRange push = { VK_SHADER_STAGE_VERTEX_BIT, 0, 3 * sizeof(float) };
    VkPipelineLayoutCreateInfo l = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
    l.pushConstantRangeCount = 1;
    l.pPushConstantRanges = &push;
    vkCreatePipelineLayout(device(), &l, 0, &layout);
    VkPipelineShaderStageCreateInfo stages[2] = { { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO }, { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO } };
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = shader(cube_vert, sizeof(cube_vert));
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = shader(cube_frag, sizeof(cube_frag));
    stages[0].pName = stages[1].pName = "main";
    VkPipelineVertexInputStateCreateInfo vertices = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
    VkPipelineInputAssemblyStateCreateInfo triangles = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO };
    triangles.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkPipelineViewportStateCreateInfo view = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO };
    view.viewportCount = view.scissorCount = 1;   // NTK sets them: they are dynamic, below
    VkPipelineRasterizationStateCreateInfo raster = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO };
    raster.lineWidth = 1;
    VkPipelineMultisampleStateCreateInfo multi = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO };
    multi.rasterizationSamples = (VkSampleCountFlagBits)samples();
    VkPipelineDepthStencilStateCreateInfo depth = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO };
    depth.depthTestEnable = depth.depthWriteEnable = VK_TRUE;
    depth.depthCompareOp = VK_COMPARE_OP_LESS;
    VkPipelineColorBlendAttachmentState all = {};
    all.colorWriteMask = 15;
    VkPipelineColorBlendStateCreateInfo blend = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO };
    blend.attachmentCount = 1;
    blend.pAttachments = &all;
    const VkDynamicState later[] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
    VkPipelineDynamicStateCreateInfo dynamic = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO };
    dynamic.dynamicStateCount = 2;
    dynamic.pDynamicStates = later;
    VkGraphicsPipelineCreateInfo i = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO };
    i.stageCount = 2;
    i.pStages = stages;
    i.pVertexInputState = &vertices;
    i.pInputAssemblyState = &triangles;
    i.pViewportState = &view;
    i.pRasterizationState = &raster;
    i.pMultisampleState = &multi;
    i.pDepthStencilState = &depth;
    i.pColorBlendState = &blend;
    i.pDynamicState = &dynamic;
    i.layout = layout;
    i.renderPass = render_pass();
    vkCreateGraphicsPipelines(device(), 0, 1, &i, 0, &pipeline);
    for (auto &s : stages) vkDestroyShaderModule(device(), s.module, 0);
  }

  void cleanup() override {
    VK(DestroyPipeline); VK(DestroyPipelineLayout);
    vkDestroyPipeline(device(), pipeline, 0);
    vkDestroyPipelineLayout(device(), layout, 0);
    pipeline = 0;
    layout = 0;
  }

  void draw() override {
    VK(CmdBindPipeline); VK(CmdPushConstants); VK(CmdDraw);
    float view[3] = { x_, y_, (float)w() / (float)h() };
    vkCmdBindPipeline(commands(), VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
    vkCmdPushConstants(commands(), layout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(view), view);
    vkCmdDraw(commands(), 36, 1, 0, 0);
    N_Vulkan_Window::draw();                      // the widgets in it
  }

  int handle(int event) override {
    if (N_Vulkan_Window::handle(event)) return 1;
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
  Cube(int X, int Y, int W, int H) : N_Vulkan_Window(X, Y, W, H), layout(0), pipeline(0), x_(.6f), y_(.5f), from_x(0), from_y(0) {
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
  if (!N_Vulkan_Window::available()) { n_alert("There is no Vulkan driver here."); return 1; }
  N_Double_Window win(420, 480, "Cube (Vulkan)");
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
