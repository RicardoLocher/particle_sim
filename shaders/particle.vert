#version 450 core

layout(location = 0) in vec2  local_pos;
layout(location = 1) in vec2  inst_pos;
layout(location = 2) in float inst_radius;
layout(location = 3) in vec3  inst_color;

uniform mat4 u_projection;

out vec2 v_local_pos;
out vec3 v_color;

void main() {
    vec2 world_pos = inst_pos + local_pos * inst_radius;
    gl_Position    = u_projection * vec4(world_pos, 0.0, 1.0);
    v_local_pos    = local_pos;
    v_color        = inst_color;
}
