#version 450
// A cube without any buffers: everything comes from the vertex's number.
layout(push_constant) uniform View { vec2 turn; float wide; };
layout(location = 0) out vec3 colour;
const vec3 TINTS[6] = vec3[](vec3(.16, .37, .67), vec3(.35, .56, .86), vec3(.10, .55, .50), vec3(.95, .70, .25), vec3(.80, .30, .35), vec3(.55, .40, .75));
const vec2 CORNERS[6] = vec2[](vec2(-1, -1), vec2(1, -1), vec2(1, 1), vec2(-1, -1), vec2(1, 1), vec2(-1, 1));
void main() {
  int side = gl_VertexIndex / 6, axis = side / 2;
  vec2 c = CORNERS[gl_VertexIndex % 6];
  vec3 at;
  at[axis] = (side & 1) == 1 ? 1.0 : -1.0;
  at[(axis + 1) % 3] = c.x;
  at[(axis + 2) % 3] = c.y;
  float a = cos(turn.x), b = sin(turn.x), k = cos(turn.y), d = sin(turn.y);
  vec3 p = vec3(a * at.x + b * at.z, at.y, a * at.z - b * at.x);
  p = vec3(p.x, k * p.y - d * p.z, d * p.y + k * p.z);
  colour = TINTS[side];
  float w = 4.0 - p.z;
  gl_Position = vec4(p.x * 2.0 / max(wide, 1.0), -p.y * 2.0 * min(wide, 1.0), (w - 2.0) * w / 4.0, w);
}
