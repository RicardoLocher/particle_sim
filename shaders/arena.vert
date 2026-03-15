#version 450 core

layout(location = 0) in vec2 pos;

uniform mat4 u_projection;

void main() {
    gl_Position = u_projection * vec4(pos, 0.0, 1.0);
}
