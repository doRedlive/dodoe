#version 450 core

#include "common/shader_parameter_sets.glsl"
#include "common/baseline_common.glsl"

layout(location = 0) in vec2 v_UV;
layout(location = 0) out vec4 o_DecalBuffer;

layout(set = DOE_SET_PASS, binding = DOE_PASS_BINDING_CONSTANTS) uniform BaselineDecalUBO {
    mat4 u_InverseViewProjection;
    mat4 u_WorldToDecal;
    vec4 u_Tint;
    vec4 u_Parameters;
};

layout(set = DOE_SET_PASS, binding = DOE_PASS_BINDING_INPUT0) uniform texture2D u_SceneDepth;
layout(set = DOE_SET_PASS, binding = DOE_PASS_BINDING_INPUT1) uniform texture2D u_GBufferNormal;
layout(set = DOE_SET_PASS, binding = DOE_PASS_BINDING_INPUT2) uniform texture2D u_DecalTexture;
layout(set = DOE_SET_PASS, binding = DOE_PASS_BINDING_SAMPLER) uniform sampler u_Sampler;

vec3 reconstructWorldPosition(vec2 uv, float depth) {
    vec3 ndc = vec3(uv.x * 2.0 - 1.0, 1.0 - uv.y * 2.0, depth);
    vec4 world = u_InverseViewProjection * vec4(ndc, 1.0);
    return world.xyz / max(abs(world.w), 1e-6);
}

void main() {
    float depth = texture(sampler2D(u_SceneDepth, u_Sampler), v_UV).r;
    if (depth <= 1e-6) {
        discard;
    }

    vec3 world_position = reconstructWorldPosition(v_UV, depth);
    vec3 decal_position = (u_WorldToDecal * vec4(world_position, 1.0)).xyz;
    float half_depth = max(u_Parameters.x * 0.5, 1e-4);
    if (any(greaterThan(abs(decal_position.xy), vec2(0.5))) || abs(decal_position.z) > half_depth) {
        discard;
    }

    vec3 surface_normal = BaselineOctDecode(texture(sampler2D(u_GBufferNormal, u_Sampler), v_UV).rg);
    mat3 decal_to_world = inverse(mat3(u_WorldToDecal));
    vec3 projection_normal = normalize(decal_to_world[2]);
    float facing = dot(surface_normal, projection_normal);
    float normal_fade = clamp(u_Parameters.y, 0.0, 1.0);
    float min_facing = 1.0 - normal_fade;
    if (facing <= min_facing) {
        discard;
    }
    float facing_alpha = smoothstep(min_facing, 1.0, facing);

    vec2 decal_uv = vec2(decal_position.x + 0.5, 0.5 - decal_position.y);
    vec4 decal_sample = texture(sampler2D(u_DecalTexture, u_Sampler), decal_uv);
    float edge_distance = min(0.5 - abs(decal_position.x), 0.5 - abs(decal_position.y));
    float edge_fade = u_Parameters.z > 0.0
        ? smoothstep(0.0, u_Parameters.z, edge_distance)
        : 1.0;
    float alpha = decal_sample.a * u_Tint.a * u_Parameters.w * facing_alpha * edge_fade;
    if (alpha <= 1e-4) {
        discard;
    }

    vec3 decal_color = BaselineSrgbToLinear(decal_sample.rgb) * u_Tint.rgb;
    o_DecalBuffer = vec4(decal_color, alpha);
}
