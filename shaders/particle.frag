#version 450 core

in vec2 v_local_pos;
in vec3 v_color;

out vec4 frag_color;

void main() {
    float d     = length(v_local_pos);
    float alpha = 1.0 - smoothstep(0.85, 1.0, d);
    if (alpha < 0.01) discard;

    // Slight shading: brighter center, darker edge
    vec3 shaded = v_color * mix(0.6, 1.0, 1.0 - d);
    frag_color  = vec4(shaded, alpha);
}
