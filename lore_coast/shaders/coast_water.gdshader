shader_type spatial;
render_mode cull_disabled;
uniform vec3 deep_color : source_color = vec3(0.12, 0.43, 0.54);
uniform vec3 shallow_color : source_color = vec3(0.28, 0.66, 0.67);
uniform float motion_rate : hint_range(0.0, 1.0) = 1.0;
varying vec3 world_pos;
void vertex() {
    world_pos = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
    float motion_time = TIME * motion_rate;
    VERTEX.y += sin(world_pos.x * 0.065 + motion_time * 0.5) * 0.10 + cos(world_pos.z * 0.09 + motion_time * 0.4) * 0.06;
}
void fragment() {
    float motion_time = TIME * motion_rate;
    float swell = sin(world_pos.x * 0.17 + motion_time * 0.6) * cos(world_pos.z * 0.13 - motion_time * 0.4);
    float glint = pow(max(0.0, sin(world_pos.x * 0.8 + world_pos.z * 0.15 + motion_time * 0.4) * cos(world_pos.z * 0.48 - motion_time * 0.3)), 18.0);
    float coastal = 1.0 - smoothstep(140.0, 240.0, abs(world_pos.x));
    ALBEDO = mix(deep_color, shallow_color, coastal * 0.6 + swell * 0.045) + glint * 0.02;
    ROUGHNESS = 0.58;
    METALLIC = 0.0;
    SPECULAR = 0.25;
    NORMAL_MAP = vec3(sin(world_pos.x * 0.17 + motion_time * 0.5) * 0.06 + 0.5, cos(world_pos.z * 0.13 + motion_time * 0.3) * 0.06 + 0.5, 1.0);
}
