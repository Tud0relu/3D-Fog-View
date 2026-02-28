#version 330

in vec2 texcoord;
in vec3 world_position;
in vec3 world_normal;

uniform sampler2D texture_1;
uniform bool has_texture;
uniform bool is_ground;

uniform vec3 object_color;

uniform float fog_max_distance;
uniform vec3 fog_color;
uniform vec3 camera_position;

uniform bool is_emissive;
uniform vec3 emissive_color;

uniform float material_kd;
uniform float material_ks;
uniform int material_shininess;

#define MAX_POINT_LIGHTS 32
uniform vec3 point_light_positions[MAX_POINT_LIGHTS];
uniform vec3 point_light_colors[MAX_POINT_LIGHTS];
uniform int num_point_lights;

#define MAX_SPOTLIGHTS 2
uniform vec3 spotlight_positions[MAX_SPOTLIGHTS];
uniform vec3 spotlight_directions[MAX_SPOTLIGHTS];
uniform float spotlight_cutoffs[MAX_SPOTLIGHTS];
uniform vec3 spotlight_colors[MAX_SPOTLIGHTS];
uniform int num_spotlights;

uniform sampler2D cookie_texture;

uniform bool use_cookie;
uniform float Time;

layout(location = 0) out vec4 out_color;

vec3 ComputePointLight(vec3 light_pos, vec3 light_color, vec3 N, vec3 V, vec3 base_color)
{
    vec3 L = normalize(light_pos - world_position);
    float d = distance(light_pos, world_position);
    
    float attenuation = 1.0 / (1.0 + 0.05 * d + 0.08 * d * d);
    
    float diff = max(dot(N, L), 0.0);
    vec3 diffuse = material_kd * diff * base_color * light_color;
    
    vec3 R = reflect(-L, N);
    float spec = pow(max(dot(V, R), 0.0), float(material_shininess));
    vec3 specular = material_ks * spec * light_color;
    
    return 1.2f * attenuation * (diffuse + specular);
}

vec3 ComputeSpotlight(int idx, vec3 N, vec3 V, vec3 base_color)
{
    vec3 light_pos = spotlight_positions[idx];
    vec3 light_dir = normalize(spotlight_directions[idx]);
    float cutoff = spotlight_cutoffs[idx];
    vec3 light_color = spotlight_colors[idx];
    
    vec3 L = normalize(light_pos - world_position);
    float d = distance(light_pos, world_position);
    
    float spot_dot = dot(-L, light_dir);
    float spot_limit = cos(cutoff);
    
    if (spot_dot < spot_limit)
    {
        return vec3(0.0);
    }
    
    float spot_factor = (spot_dot - spot_limit) / (1.0 - spot_limit);
    spot_factor = pow(spot_factor, 4.0);
    
    float attenuation = 1.0 / (1.0 + 0.01 * d + 0.0008 * d * d);
    
    vec3 cookie_color = vec3(1.0);
    if (use_cookie)
    {
        vec3 v = world_position - light_pos;
        
        vec3 z_hat = light_dir;
        
        vec3 a = abs(dot(z_hat, vec3(0.0, 1.0, 0.0))) < 0.99 ? vec3(0.0, 1.0, 0.0) : vec3(1.0, 0.0, 0.0);
        
        vec3 x_hat = normalize(cross(z_hat, a));
        vec3 y_hat = cross(x_hat, z_hat);

        float x = dot(v, x_hat);
        float y = dot(v, y_hat);
        float z = dot(v, z_hat);
        
        if (z > 0.001)
        {
            float px = x / z;
            float py = y / z;
            
            float R = tan(cutoff);
            float nx = px / R;
            float ny = py / R;
            
            float cookieScale = 0.8 + 0.3 * sin(Time * 0.6 + float(idx) * 0.9);
            float cookieAngle = Time * 0.25 + float(idx) * 0.7;
            float cosA = cos(cookieAngle);
            float sinA = sin(cookieAngle);
            vec2 centered = vec2(nx, ny);
            vec2 rotated;
            rotated.x = centered.x * cosA - centered.y * sinA;
            rotated.y = centered.x * sinA + centered.y * cosA;
            rotated *= cookieScale;
            
            float u = rotated.x * 0.5 + 0.5;
            float v_coord = rotated.y * 0.5 + 0.5;
            
            if (u >= 0.0 && u <= 1.0 && v_coord >= 0.0 && v_coord <= 1.0)
            {
                cookie_color = texture(cookie_texture, vec2(u, v_coord)).rgb;
                float cookieMod = 1.2 + 0.4 * sin(Time + float(idx) * 1.4);
                cookie_color *= cookieMod;
            }
            else
            {
                cookie_color = vec3(0.0);
            }
        }
    }
    float diff = max(dot(N, L), 0.0);
    vec3 diffuse = material_kd * diff * base_color * light_color;
    
    vec3 R = reflect(-L, N);
    float spec = pow(max(dot(V, R), 0.0), float(material_shininess));
    vec3 specular = material_ks * spec * light_color;
    return 2.5f * attenuation * spot_factor * cookie_color * (diffuse + specular);
}

void main()
{
    vec3 base_color;
    
    if (is_emissive)
    {
        vec3 N = normalize(world_normal);
        vec3 V = normalize(camera_position - world_position);
        float fresnel = pow(1.0 - max(dot(N, V), 0.0), 3.0);
        float glow = 0.6 + 1.2 * fresnel;

        base_color = emissive_color * glow;
        
        float d = length(world_position - camera_position);
        float density = 0.03;
        float fog_factor = 1.0 - exp(-density * d);
        fog_factor = clamp(fog_factor, 0.0, 1.0);

        vec3 final_color = mix(base_color, fog_color, fog_factor);
        
        out_color = vec4(final_color, 1.0);
        return;
    }
    
    if (has_texture)
    {
        base_color = texture(texture_1, texcoord).rgb;
    }
    else
    {
        base_color = object_color;
    }

    if (is_ground) {
        base_color = clamp(base_color * 1.3 + vec3(0.03), 0.0, 1.0);
    }

    vec3 N = normalize(world_normal);
    vec3 V = normalize(camera_position - world_position);
    
    vec3 ambient = 0.2 * base_color;
    
    vec3 light_dir = normalize(vec3(0.3, 1.0, 0.2));
    float n_dot_l = max(dot(N, light_dir), 0.0);
    vec3 directional = 0.1 * n_dot_l * base_color;
    
    vec3 point_light_total = vec3(0.0);
    for (int i = 0; i < num_point_lights && i < MAX_POINT_LIGHTS; i++)
    {
        point_light_total += ComputePointLight(point_light_positions[i], point_light_colors[i], N, V, base_color);
    }
    
    vec3 spotlight_total = vec3(0.0);
    for (int i = 0; i < num_spotlights && i < MAX_SPOTLIGHTS; i++)
    {
        spotlight_total += ComputeSpotlight(i, N, V, base_color);
    }
    
    vec3 lit_color = ambient + directional + point_light_total + spotlight_total;
    
    float d = length(world_position - camera_position);
    float density = 1.0 / fog_max_distance;
    float fog_factor = 1.0 - exp(-density * d);
    fog_factor = clamp(fog_factor, 0.0, 1.0);

    vec3 final_color = mix(lit_color, fog_color, fog_factor);
    
    out_color = vec4(final_color, 1.0);
}
