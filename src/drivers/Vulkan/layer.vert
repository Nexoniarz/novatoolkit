#version 450
// A rectangle with the widgets: two triangles from the vertex's number.
layout(push_constant) uniform Place { vec4 at; vec4 from; };       // left, top, right, bottom: on the screen, in the picture
layout(location = 0) out vec2 uv;
void main() {
  vec2 c = vec2(gl_VertexIndex & 1, gl_VertexIndex >> 1);
  uv = mix(from.xy, from.zw, c);
  gl_Position = vec4(mix(at.xy, at.zw, c), 0.0, 1.0);
}
