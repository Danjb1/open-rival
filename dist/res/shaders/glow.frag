#version 330 core

uniform sampler2D tex;

// Maximum distance at which a glyph contributes to the glow, in font texels
uniform int glow_radius;

in vec3 color;
in vec2 tex_coords;

out vec4 frag_color;

void main() {
    vec2 texel_size = 1.0 / vec2(textureSize(tex, 0));
    float radius = float(glow_radius);
    float glow = 0.0;

    // Find the strongest contribution from any nearby glyph pixel, fading with distance
    for (int dy = -glow_radius; dy <= glow_radius; ++dy) {
        for (int dx = -glow_radius; dx <= glow_radius; ++dx) {
            float dist = length(vec2(dx, dy));
            if (dist > radius) {
                continue;
            }
            float coverage = texture(tex, tex_coords + vec2(dx, dy) * texel_size).r;
            float falloff = 1.0 - dist / (radius + 1.0);
            glow = max(glow, coverage * falloff);
        }
    }

    frag_color = vec4(color, glow);
}
