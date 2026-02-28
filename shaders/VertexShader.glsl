#version 330

layout(location = 0) in vec3 v_position;
layout(location = 1) in vec3 v_normal;
layout(location = 2) in vec2 v_texture_coord;
layout(location = 3) in vec3 v_color;

uniform mat4 Model;
uniform mat4 View;
uniform mat4 Projection;

uniform bool is_trunk;
uniform float Time;
uniform bool is_leaf;
uniform float bend_strength;
uniform float bend_frequency;
uniform float bend_phase;
uniform float tree_height;

uniform float uv_scale;

out vec2 texcoord;
out vec3 world_position;
out vec3 world_normal;

void main()
{
    vec3 pos = v_position;

    if (is_trunk) {
        float worldY = (Model * vec4(pos, 1.0)).y;
        float t = clamp(worldY / tree_height, 0.0, 1.0);
        float scale = max(0.15, 1.0 - t);
        pos.x *= scale;
        pos.z *= scale;
    }

    if (is_leaf && bend_strength > 0.0){
        float worldY = (Model * vec4(pos, 1.0)).y;
        float t = clamp(worldY / tree_height, 0.0, 1.0);
        float wave = sin(Time * bend_frequency + t * 0.5 + bend_phase);
        pos.x += wave * bend_strength * t;
    }


    world_position = (Model * vec4(pos, 1.0)).xyz;

    mat3 normal_matrix = mat3(transpose(inverse(Model)));
    world_normal = normalize(normal_matrix * v_normal);

    texcoord = v_texture_coord * uv_scale;

    gl_Position = Projection * View * Model * vec4(pos, 1.0);
}
