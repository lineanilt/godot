/* clang-format off */


[vertex]

#if !defined(IS_UBERSHADER) && defined(SHADELESS) && defined(SHADOW_MODE_PCF_LOW) && defined(SHADOW_MODE_PCF_HIGH)
#define SHADOW_MODE_PCSS
#undef SHADELESS
#undef SHADOW_MODE_PCF_LOW
#undef SHADOW_MODE_PCF_HIGH
#endif

#if defined(IS_UBERSHADER)
uniform highp int ubershader_flags;
#endif

#define M_PI 3.14159265359

#define SHADER_IS_SRGB false

/*
from VisualServer:

ARRAY_VERTEX=0,
ARRAY_NORMAL=1,
ARRAY_TANGENT=2,
ARRAY_COLOR=3,
ARRAY_TEX_UV=4,
ARRAY_TEX_UV2=5,
ARRAY_BONES=6,
ARRAY_WEIGHTS=7,
ARRAY_INDEX=8,
*/

// hack to use uv if no uv present so it works with lightmap

/* INPUT ATTRIBS */

layout(location = 0) in highp vec4 vertex_attrib;
/* clang-format on */
#ifdef ENABLE_OCTAHEDRAL_COMPRESSION //ubershader-skip
layout(location = 2) in vec4 normal_tangent_attrib;
#else //ubershader-skip
layout(location = 1) in vec3 normal_attrib;
#endif //ubershader-skip
#if defined(ENABLE_TANGENT_INTERP) || defined(ENABLE_NORMALMAP) || defined(LIGHT_USE_ANISOTROPY)
#ifdef ENABLE_OCTAHEDRAL_COMPRESSION //ubershader-skip
// packed into normal_attrib zw component
#else //ubershader-skip
layout(location = 2) in vec4 normal_tangent_attrib; //ubershader-skip
#endif //ubershader-skip
#endif

#if defined(ENABLE_COLOR_INTERP)
layout(location = 3) in vec4 color_attrib;
#endif

#if defined(ENABLE_UV_INTERP)
layout(location = 4) in vec2 uv_attrib;
#endif

#if defined(ENABLE_UV2_INTERP)
layout(location = 5) in vec2 uv2_attrib;
#else
#ifdef USE_LIGHTMAP //ubershader-skip
layout(location = 5) in vec2 uv2_attrib;
#endif //ubershader-skip
#endif

#ifdef USE_SKELETON //ubershader-skip
layout(location = 6) in uvec4 bone_indices; // attrib:6
layout(location = 7) in highp vec4 bone_weights; // attrib:7
#endif //ubershader-skip

#ifdef USE_INSTANCING //ubershader-skip

layout(location = 8) in highp vec4 instance_xform0;
layout(location = 9) in highp vec4 instance_xform1;
layout(location = 10) in highp vec4 instance_xform2;
layout(location = 11) in lowp vec4 instance_color;

#if defined(ENABLE_INSTANCE_CUSTOM)
layout(location = 12) in highp vec4 instance_custom_data;
#endif

#endif //ubershader-skip

layout(std140) uniform SceneData { // ubo:0

	highp mat4 projection_matrix;
	highp mat4 inv_projection_matrix;
	highp mat4 camera_inverse_matrix;
	highp mat4 camera_matrix;

	mediump vec4 ambient_light_color;
	mediump vec4 bg_color;

	mediump vec4 fog_color_enabled;
	mediump vec4 fog_sun_color_amount;

	mediump float ambient_energy;
	mediump float bg_energy;

	mediump float z_offset;
	mediump float z_slope_scale;
	highp float shadow_dual_paraboloid_render_zfar;
	highp float shadow_dual_paraboloid_render_side;

	highp vec2 viewport_size;
	highp vec2 screen_pixel_size;
	highp vec2 shadow_atlas_pixel_size;
	highp vec2 directional_shadow_pixel_size;

	highp float time;
	highp float z_far;
	mediump float reflection_multiplier;
	mediump float subsurface_scatter_width;
	mediump float ambient_occlusion_affect_light;
	mediump float ambient_occlusion_affect_ao_channel;
	mediump float opaque_prepass_threshold;

	bool fog_depth_enabled;
	highp float fog_depth_begin;
	highp float fog_depth_end;
	mediump float fog_density;
	highp float fog_depth_curve;
	bool fog_transmit_enabled;
	highp float fog_transmit_curve;
	bool fog_height_enabled;
	highp float fog_height_min;
	highp float fog_height_max;
	highp float fog_height_curve;

	int view_index;
};

uniform highp mat4 world_transform;

#ifdef USE_LIGHTMAP //ubershader-skip
uniform highp vec4 lightmap_uv_rect;
#endif //ubershader-skip

#ifdef USE_LIGHT_DIRECTIONAL //ubershader-skip

layout(std140) uniform DirectionalLightData { //ubo:3

	highp vec4 light_pos_inv_radius;
	mediump vec4 light_direction_attenuation;
	mediump vec4 light_color_energy;
	mediump vec4 light_params; // cone attenuation, angle, specular, shadow enabled,
	mediump vec4 light_clamp;
	mediump vec4 shadow_color_contact;
	highp mat4 shadow_matrix1;
	highp mat4 shadow_matrix2;
	highp mat4 shadow_matrix3;
	highp mat4 shadow_matrix4;
	mediump vec4 shadow_split_offsets;

	mediump float fade_from;
	mediump float shadow_blur;
	mediump float shadow_dither_mode;
	mediump float shadow_temporal_offset;

	mediump vec4 dir_projector_color;
	mediump vec4 dir_projector_params1;
	mediump vec4 dir_projector_params2;
	mediump vec4 dir_projector_params3;
	highp mat4 dir_projector_matrix;
};

#endif //ubershader-skip

#ifdef USE_VERTEX_LIGHTING //ubershader-skip
//omni and spot

struct LightData {
	mediump vec4 light_pos_inv_radius;
	mediump vec4 light_direction_attenuation;
	mediump vec4 light_color_energy;
	mediump vec4 light_params;
	mediump vec4 light_clamp;
	mediump vec4 shadow_color_contact;
	highp mat4 shadow_matrix;
	mediump vec4 shadow_extra_params;
	highp mat4 light_inverse_matrix;
	mediump vec4 light_projector_color;
	mediump vec4 light_projector_params;
	mediump vec4 light_projector_uv_xform; // scale.xy, offset.xy
	mediump vec4 light_projector_extra;    // rotation, lod, repeat, projector_only
};

layout(std140) uniform OmniLightData { //ubo:4

	LightData omni_lights[MAX_LIGHT_DATA_STRUCTS];
};

layout(std140) uniform SpotLightData { //ubo:5

	LightData spot_lights[MAX_LIGHT_DATA_STRUCTS];
};

#ifdef USE_FORWARD_LIGHTING //ubershader-skip

uniform int omni_light_indices[MAX_FORWARD_LIGHTS];
uniform int omni_light_count;

uniform int spot_light_indices[MAX_FORWARD_LIGHTS];
uniform int spot_light_count;

#endif //ubershader-skip

out vec4 diffuse_light_interp;
out vec4 specular_light_interp;

void light_compute(vec3 N, vec3 L, vec3 V, vec3 light_color, float roughness, inout vec3 diffuse, inout vec3 specular) {
	float NdotL = dot(N, L);
	float cNdotL = max(NdotL, 0.0); // clamped NdotL
	float NdotV = dot(N, V);
	float cNdotV = max(NdotV, 0.0);

#if defined(DIFFUSE_OREN_NAYAR)
	vec3 diffuse_brdf_NL;
#else
	float diffuse_brdf_NL; // BRDF times N.L for calculating diffuse radiance
#endif

#if defined(DIFFUSE_LAMBERT_WRAP)
	// energy conserving lambert wrap shader
	diffuse_brdf_NL = max(0.0, (NdotL + roughness) / ((1.0 + roughness) * (1.0 + roughness)));

#elif defined(DIFFUSE_OREN_NAYAR)

	{
		// see http://mimosa-pudica.net/improved-oren-nayar.html
		float LdotV = dot(L, V);

		float s = LdotV - NdotL * NdotV;
		float t = mix(1.0, max(NdotL, NdotV), step(0.0, s));

		float sigma2 = roughness * roughness; // TODO: this needs checking
		vec3 A = 1.0 + sigma2 * (-0.5 / (sigma2 + 0.33) + 0.17 * diffuse / (sigma2 + 0.13));
		float B = 0.45 * sigma2 / (sigma2 + 0.09);

		diffuse_brdf_NL = cNdotL * (A + vec3(B) * s / t) * (1.0 / M_PI);
	}
#else
	// lambert by default for everything else
	diffuse_brdf_NL = cNdotL * (1.0 / M_PI);
#endif

	diffuse += light_color * diffuse_brdf_NL;

	if (roughness > 0.0) {
		// D
		float specular_brdf_NL = 0.0;

#if !defined(SPECULAR_DISABLED)
		//normalized blinn always unless disabled
		vec3 H = normalize(V + L);
		float cNdotH = max(dot(N, H), 0.0);
		float shininess = exp2(15.0 * (1.0 - roughness) + 1.0) * 0.25;
		float blinn = pow(cNdotH, shininess);
		blinn *= (shininess + 2.0) * (1.0 / (8.0 * M_PI));
		specular_brdf_NL = blinn;
#endif

		specular += specular_brdf_NL * light_color;
	}
}

#ifdef USE_PHYSICAL_LIGHT_ATTENUATION
float get_omni_attenuation(float distance, float inv_range, float decay) {
	float nd = distance * inv_range;
	nd *= nd;
	nd *= nd; // nd^4
	nd = max(1.0 - nd, 0.0);
	nd *= nd; // nd^2
	return nd * pow(max(distance, 0.0001), -decay);
}
#endif

void light_process_omni(int idx, vec3 vertex, vec3 eye_vec, vec3 normal, float roughness, inout vec3 diffuse, inout vec3 specular) {
	vec3 light_rel_vec = omni_lights[idx].light_pos_inv_radius.xyz - vertex;
	vec3 local_light_rel_vec = -(omni_lights[idx].light_inverse_matrix * vec4(vertex, 1.0)).xyz;

	float sq_length = max(max(abs(local_light_rel_vec.x), abs(local_light_rel_vec.y)), abs(local_light_rel_vec.z));
	float omni_is_square = float(int(omni_lights[idx].shadow_extra_params.y + 0.5) & 1);
	float light_length = mix(length(local_light_rel_vec), sq_length, omni_is_square);

#ifdef USE_PHYSICAL_LIGHT_ATTENUATION
	vec3 light_attenuation = vec3(get_omni_attenuation(light_length, omni_lights[idx].light_pos_inv_radius.w, omni_lights[idx].light_direction_attenuation.w));
#else
	float normalized_distance = light_length * omni_lights[idx].light_pos_inv_radius.w;
	vec3 light_attenuation = vec3(pow(max(1.0 - normalized_distance, 0.0), omni_lights[idx].light_direction_attenuation.w));
#endif

	light_compute(normal, normalize(light_rel_vec), eye_vec, omni_lights[idx].light_color_energy.rgb * light_attenuation, roughness, diffuse, specular);
}


void light_process_spot(int idx, vec3 vertex, vec3 eye_vec, vec3 normal, float roughness, inout vec3 diffuse, inout vec3 specular) {
	int shape_flags = int(spot_lights[idx].shadow_extra_params.y + 0.5);
	float is_square = float(shape_flags & 1);
	float is_tube = float((shape_flags >> 1) & 1);

	vec3 light_rel_vec = spot_lights[idx].light_pos_inv_radius.xyz - vertex;
	vec3 local_light_rel_vec = -(spot_lights[idx].light_inverse_matrix * vec4(vertex, 1.0)).xyz;
	vec3 L = -local_light_rel_vec;

	float light_length = mix(length(local_light_rel_vec), max(-L.z, 0.0), is_tube);

#ifdef USE_PHYSICAL_LIGHT_ATTENUATION
	vec3 light_attenuation = vec3(get_omni_attenuation(light_length, spot_lights[idx].light_pos_inv_radius.w, spot_lights[idx].light_direction_attenuation.w));
#else
	float normalized_distance = light_length * spot_lights[idx].light_pos_inv_radius.w;
	vec3 light_attenuation = vec3(pow(max(1.0 - normalized_distance, 0.001), spot_lights[idx].light_direction_attenuation.w));
#endif

	// Spot cone / tube angular attenuation
	vec3 spot_dir = vec3(0.0, 0.0, -1.0);
	float spot_cutoff = spot_lights[idx].light_params.y;
	float tan_angle = sqrt(max(0.0, 1.0 - spot_cutoff * spot_cutoff)) / max(0.001, spot_cutoff);

	float spot_rim_circ = 1.0;
	float spot_rim_sq = 1.0;
	if (L.z < -0.0001) {
		if (is_tube > 0.5) {
			vec2 uv = L.xy / max(0.0001, tan_angle);
			spot_rim_circ = clamp(dot(uv, uv), 0.0001, 1.0);
			if (max(abs(uv.x), abs(uv.y)) <= 1.0) {
				vec2 uv2 = uv * uv;
				spot_rim_sq = max(0.0001, uv2.x + uv2.y - uv2.x * uv2.y);
			}
		} else {
			float scos_circ = max(dot(normalize(L), spot_dir), spot_cutoff);
			spot_rim_circ = max(0.0001, (1.0 - scos_circ) / (1.0 - spot_cutoff));

			vec2 uv = L.xy / (-L.z * tan_angle);
			if (max(abs(uv.x), abs(uv.y)) <= 1.0) {
				vec2 uv2 = uv * uv;
				spot_rim_sq = max(0.0001, uv2.x + uv2.y - uv2.x * uv2.y);
			}
		}
	}

	float spot_rim = mix(spot_rim_circ, spot_rim_sq, is_square);
	light_attenuation *= 1.0 - pow(spot_rim, spot_lights[idx].light_params.x);
	if (is_tube > 0.5 && L.z >= -0.0001) {
		light_attenuation = vec3(0.0);
	}

	vec3 light_dir_to_src = normalize(mix(normalize(light_rel_vec), -spot_lights[idx].light_direction_attenuation.xyz, is_tube));
	light_compute(normal, light_dir_to_src, eye_vec, spot_lights[idx].light_color_energy.rgb * light_attenuation, roughness, diffuse, specular);
}

#endif //ubershader-skip

#ifdef ENABLE_OCTAHEDRAL_COMPRESSION //ubershader-skip
vec3 oct_to_vec3(vec2 e) {
	vec3 v = vec3(e.xy, 1.0 - abs(e.x) - abs(e.y));
	float t = max(-v.z, 0.0);
	v.xy += t * -sign(v.xy);
	return normalize(v);
}
#endif //ubershader-skip

/* Varyings */

out highp vec3 vertex_interp;
out vec3 normal_interp;

#if defined(ENABLE_COLOR_INTERP)
out vec4 color_interp;
#endif

#if defined(ENABLE_UV_INTERP)
out vec2 uv_interp;
#endif

#if defined(ENABLE_UV2_INTERP)
out vec2 uv2_interp;
#else
#ifdef USE_LIGHTMAP //ubershader-skip
out vec2 uv2_interp;
#endif //ubershader-skip
#endif

#if defined(ENABLE_TANGENT_INTERP) || defined(ENABLE_NORMALMAP) || defined(LIGHT_USE_ANISOTROPY)
out vec3 tangent_interp;
out vec3 binormal_interp;
#endif

#ifdef USE_BLOB_SHADOWS
out highp vec3 blob_pixel_world_pos;
#endif

#if defined(USE_MATERIAL)

/* clang-format off */
layout(std140) uniform UniformData { // ubo:1

MATERIAL_UNIFORMS

};
/* clang-format on */

#endif

/* clang-format off */

VERTEX_SHADER_GLOBALS

/* clang-format on */

#ifdef RENDER_DEPTH_DUAL_PARABOLOID //ubershader-skip

out highp float dp_clip;

#endif //ubershader-skip

#define SKELETON_TEXTURE_WIDTH 256

#ifdef USE_SKELETON //ubershader-skip
uniform highp sampler2D skeleton_texture; // texunit:-1
#endif //ubershader-skip

out highp vec4 position_interp;

// FIXME: This triggers a Mesa bug that breaks rendering, so disabled for now.
// See GH-13450 and https://bugs.freedesktop.org/show_bug.cgi?id=100316
//invariant gl_Position;

void main() {
	highp vec4 vertex = vertex_attrib; // vec4(vertex_attrib.xyz * data_attrib.x,1.0);

	highp mat4 world_matrix = world_transform;

#ifdef USE_INSTANCING //ubershader-runtime

	{
		highp mat4 m = mat4(instance_xform0, instance_xform1, instance_xform2, vec4(0.0, 0.0, 0.0, 1.0));
		world_matrix = world_matrix * transpose(m);
	}
#endif //ubershader-runtime

	vec3 normal;
#ifdef ENABLE_OCTAHEDRAL_COMPRESSION //ubershader-runtime
	normal = oct_to_vec3(normal_tangent_attrib.xy);
#else //ubershader-runtime
	normal = normal_attrib;
#endif //ubershader-runtime

#if defined(ENABLE_TANGENT_INTERP) || defined(ENABLE_NORMALMAP) || defined(LIGHT_USE_ANISOTROPY)
	vec3 tangent;
	float binormalf;
#ifdef ENABLE_OCTAHEDRAL_COMPRESSION //ubershader-runtime
	tangent = oct_to_vec3(vec2(normal_tangent_attrib.z, abs(normal_tangent_attrib.w) * 2.0 - 1.0));
	binormalf = sign(normal_tangent_attrib.w);
#else //ubershader-runtime
	tangent = normal_tangent_attrib.xyz;
	binormalf = normal_tangent_attrib.a;
#endif //ubershader-runtime
#endif

#if defined(ENABLE_COLOR_INTERP)
	color_interp = color_attrib;
#ifdef USE_INSTANCING //ubershader-runtime
	color_interp *= instance_color;
#endif //ubershader-runtime

#endif

#if defined(ENABLE_TANGENT_INTERP) || defined(ENABLE_NORMALMAP) || defined(LIGHT_USE_ANISOTROPY)
	vec3 binormal = normalize(cross(normal, tangent) * binormalf);
#endif

#if defined(ENABLE_UV_INTERP)
	uv_interp = uv_attrib;
#endif

#ifdef USE_LIGHTMAP //ubershader-runtime
	uv2_interp = lightmap_uv_rect.zw * uv2_attrib + lightmap_uv_rect.xy;
#else //ubershader-runtime
#if defined(ENABLE_UV2_INTERP)
	uv2_interp = uv2_attrib;
#endif
#endif //ubershader-runtime

#if defined(OVERRIDE_POSITION)
	highp vec4 position;
#endif

	vec4 instance_custom;
#ifdef USE_INSTANCING //ubershader-runtime
#if defined(ENABLE_INSTANCE_CUSTOM)
	instance_custom = instance_custom_data;
#else
	instance_custom = vec4(0.0);
#endif
#else //ubershader-runtime
	instance_custom = vec4(0.0);
#endif //ubershader-runtime

	highp mat4 local_projection = projection_matrix;

#ifdef USE_BLOB_SHADOWS
	blob_pixel_world_pos = (world_matrix * vec4(vertex.xyz, 1.0)).xyz;
#endif

//using world coordinates
#if !defined(SKIP_TRANSFORM_USED) && defined(VERTEX_WORLD_COORDS_USED)

	vertex = world_matrix * vertex;

#if defined(ENSURE_CORRECT_NORMALS)
	mat3 normal_matrix = mat3(transpose(inverse(world_matrix)));
	normal = normal_matrix * normal;
#else
	normal = normalize((world_matrix * vec4(normal, 0.0)).xyz);
#endif

#if defined(ENABLE_TANGENT_INTERP) || defined(ENABLE_NORMALMAP) || defined(LIGHT_USE_ANISOTROPY)

	tangent = normalize((world_matrix * vec4(tangent, 0.0)).xyz);
	binormal = normalize((world_matrix * vec4(binormal, 0.0)).xyz);
#endif
#endif

	float roughness = 1.0;

//defines that make writing custom shaders easier
#define projection_matrix local_projection
#define world_transform world_matrix

#ifdef USE_SKELETON //ubershader-runtime
	{
		//skeleton transform
		ivec4 bone_indicesi = ivec4(bone_indices); // cast to signed int

		ivec2 tex_ofs = ivec2(bone_indicesi.x % 256, (bone_indicesi.x / 256) * 3);
		highp mat4 m;
		m = mat4(
					texelFetch(skeleton_texture, tex_ofs, 0),
					texelFetch(skeleton_texture, tex_ofs + ivec2(0, 1), 0),
					texelFetch(skeleton_texture, tex_ofs + ivec2(0, 2), 0),
					vec4(0.0, 0.0, 0.0, 1.0)) *
				bone_weights.x;

		tex_ofs = ivec2(bone_indicesi.y % 256, (bone_indicesi.y / 256) * 3);

		m += mat4(
					 texelFetch(skeleton_texture, tex_ofs, 0),
					 texelFetch(skeleton_texture, tex_ofs + ivec2(0, 1), 0),
					 texelFetch(skeleton_texture, tex_ofs + ivec2(0, 2), 0),
					 vec4(0.0, 0.0, 0.0, 1.0)) *
				bone_weights.y;

		tex_ofs = ivec2(bone_indicesi.z % 256, (bone_indicesi.z / 256) * 3);

		m += mat4(
					 texelFetch(skeleton_texture, tex_ofs, 0),
					 texelFetch(skeleton_texture, tex_ofs + ivec2(0, 1), 0),
					 texelFetch(skeleton_texture, tex_ofs + ivec2(0, 2), 0),
					 vec4(0.0, 0.0, 0.0, 1.0)) *
				bone_weights.z;

		tex_ofs = ivec2(bone_indicesi.w % 256, (bone_indicesi.w / 256) * 3);

		m += mat4(
					 texelFetch(skeleton_texture, tex_ofs, 0),
					 texelFetch(skeleton_texture, tex_ofs + ivec2(0, 1), 0),
					 texelFetch(skeleton_texture, tex_ofs + ivec2(0, 2), 0),
					 vec4(0.0, 0.0, 0.0, 1.0)) *
				bone_weights.w;

		world_matrix = world_matrix * transpose(m);
	}
#endif //ubershader-runtime

	float point_size = 1.0;

	highp mat4 modelview = camera_inverse_matrix * world_matrix;
	{
		/* clang-format off */

VERTEX_SHADER_CODE

		/* clang-format on */
	}

	gl_PointSize = point_size;

// using local coordinates (default)
#if !defined(SKIP_TRANSFORM_USED) && !defined(VERTEX_WORLD_COORDS_USED)

	vertex = modelview * vertex;

#if defined(ENSURE_CORRECT_NORMALS)
	mat3 normal_matrix = mat3(transpose(inverse(modelview)));
	normal = normal_matrix * normal;
#else
	normal = normalize((modelview * vec4(normal, 0.0)).xyz);
#endif

#if defined(ENABLE_TANGENT_INTERP) || defined(ENABLE_NORMALMAP) || defined(LIGHT_USE_ANISOTROPY)

	tangent = normalize((modelview * vec4(tangent, 0.0)).xyz);
	binormal = normalize((modelview * vec4(binormal, 0.0)).xyz);
#endif
#endif

//using world coordinates
#if !defined(SKIP_TRANSFORM_USED) && defined(VERTEX_WORLD_COORDS_USED)

	vertex = camera_inverse_matrix * vertex;
	normal = normalize((camera_inverse_matrix * vec4(normal, 0.0)).xyz);

#if defined(ENABLE_TANGENT_INTERP) || defined(ENABLE_NORMALMAP) || defined(LIGHT_USE_ANISOTROPY)

	tangent = normalize((camera_inverse_matrix * vec4(tangent, 0.0)).xyz);
	binormal = normalize((camera_inverse_matrix * vec4(binormal, 0.0)).xyz);
#endif
#endif

	vertex_interp = vertex.xyz;
	normal_interp = normal;

#if defined(ENABLE_TANGENT_INTERP) || defined(ENABLE_NORMALMAP) || defined(LIGHT_USE_ANISOTROPY)
	tangent_interp = tangent;
	binormal_interp = binormal;
#endif

#ifdef RENDER_DEPTH //ubershader-runtime

#ifdef RENDER_DEPTH_DUAL_PARABOLOID //ubershader-runtime

	vertex_interp.z *= shadow_dual_paraboloid_render_side;
	normal_interp.z *= shadow_dual_paraboloid_render_side;

	dp_clip = vertex_interp.z; //this attempts to avoid noise caused by objects sent to the other parabolloid side due to bias

	//for dual paraboloid shadow mapping, this is the fastest but least correct way, as it curves straight edges

	highp vec3 vtx = vertex_interp + normalize(vertex_interp) * z_offset;
	highp float distance = length(vtx);
	vtx = normalize(vtx);
	vtx.xy /= 1.0 - vtx.z;
	vtx.z = (distance / shadow_dual_paraboloid_render_zfar);
	vtx.z = vtx.z * 2.0 - 1.0;

	vertex_interp = vtx;

#else //ubershader-runtime

	float z_ofs = z_offset;
	z_ofs += (1.0 - abs(normal_interp.z)) * z_slope_scale;
	vertex_interp.z -= z_ofs;

#endif //RENDER_DEPTH_DUAL_PARABOLOID //ubershader-runtime

#endif //RENDER_DEPTH //ubershader-runtime

#if defined(OVERRIDE_POSITION)
	gl_Position = position;
#else
	gl_Position = projection_matrix * vec4(vertex_interp, 1.0);
#endif

	position_interp = gl_Position;

#ifdef USE_VERTEX_LIGHTING //ubershader-runtime

	diffuse_light_interp = vec4(0.0);
	specular_light_interp = vec4(0.0);

#ifdef USE_FORWARD_LIGHTING //ubershader-runtime

	for (int i = 0; i < omni_light_count; i++) {
		light_process_omni(omni_light_indices[i], vertex_interp, -normalize(vertex_interp), normal_interp, roughness, diffuse_light_interp.rgb, specular_light_interp.rgb);
	}

	for (int i = 0; i < spot_light_count; i++) {
		light_process_spot(spot_light_indices[i], vertex_interp, -normalize(vertex_interp), normal_interp, roughness, diffuse_light_interp.rgb, specular_light_interp.rgb);
	}
#endif //ubershader-runtime

#ifdef USE_LIGHT_DIRECTIONAL //ubershader-runtime

	vec3 directional_diffuse = vec3(0.0);
	vec3 directional_specular = vec3(0.0);
	light_compute(normal_interp, -light_direction_attenuation.xyz, -normalize(vertex_interp), light_color_energy.rgb, roughness, directional_diffuse, directional_specular);

	float diff_avg = dot(diffuse_light_interp.rgb, vec3(0.33333));
	float diff_dir_avg = dot(directional_diffuse, vec3(0.33333));
	if (diff_avg > 0.0) {
		diffuse_light_interp.a = diff_dir_avg / (diff_avg + diff_dir_avg);
	} else {
		diffuse_light_interp.a = 1.0;
	}

	diffuse_light_interp.rgb += directional_diffuse;

	float spec_avg = dot(specular_light_interp.rgb, vec3(0.33333));
	float spec_dir_avg = dot(directional_specular, vec3(0.33333));
	if (spec_avg > 0.0) {
		specular_light_interp.a = spec_dir_avg / (spec_avg + spec_dir_avg);
	} else {
		specular_light_interp.a = 1.0;
	}

	specular_light_interp.rgb += directional_specular;

#endif //USE_LIGHT_DIRECTIONAL //ubershader-runtime

#endif // USE_VERTEX_LIGHTING //ubershader-runtime
}

/* clang-format off */
[fragment]

#if !defined(IS_UBERSHADER) && defined(SHADELESS) && defined(SHADOW_MODE_PCF_LOW) && defined(SHADOW_MODE_PCF_HIGH)
#define SHADOW_MODE_PCSS
#undef SHADELESS
#undef SHADOW_MODE_PCF_LOW
#undef SHADOW_MODE_PCF_HIGH
#endif

#if defined(IS_UBERSHADER)
uniform highp int ubershader_flags;
// These are more performant and make the ubershaderification simpler
#define VCT_QUALITY_HIGH
#define USE_LIGHTMAP_FILTER_BICUBIC
#endif

/* texture unit usage, N is max_texture_unity-N

1-skeleton
2-radiance
3-radiance_array
4-reflection_atlas
5-directional_shadow
6-shadow_atlas
7-irradiance
8-screen
9-depth
10-probe1, lightmap
11-probe2, lightmap_array

*/

uniform highp mat4 world_transform;
/* clang-format on */

#define M_PI 3.14159265359
#define SHADER_IS_SRGB false

/* Varyings */

#if defined(ENABLE_COLOR_INTERP)
in vec4 color_interp;
#endif

#if defined(ENABLE_UV_INTERP)
in vec2 uv_interp;
#endif

#if defined(ENABLE_UV2_INTERP)
in vec2 uv2_interp;
#else
#ifdef USE_LIGHTMAP //ubershader-skip
in vec2 uv2_interp;
#endif //ubershader-skip
#endif

#if defined(ENABLE_TANGENT_INTERP) || defined(ENABLE_NORMALMAP) || defined(LIGHT_USE_ANISOTROPY)
in vec3 tangent_interp;
in vec3 binormal_interp;
#endif

#ifdef USE_BLOB_SHADOWS
in highp vec3 blob_pixel_world_pos;
#endif

in highp vec3 vertex_interp;
in vec3 normal_interp;

/* PBR CHANNELS */

#ifdef USE_RADIANCE_MAP //ubershader-skip

layout(std140) uniform Radiance { // ubo:2

	mat4 radiance_inverse_xform;
	float radiance_ambient_contribution;
};

#define RADIANCE_MAX_LOD 5.0

uniform sampler2D irradiance_map; // texunit:-7

#ifdef USE_RADIANCE_MAP_ARRAY //ubershader-skip

uniform sampler2DArray radiance_map_array; // texunit:-3

vec3 textureDualParaboloidArray(sampler2DArray p_tex, vec3 p_vec, float p_roughness) {
	vec3 norm = normalize(p_vec);
	norm.xy /= 1.0 + abs(norm.z);
	norm.xy = norm.xy * vec2(0.5, 0.25) + vec2(0.5, 0.25);

	// we need to lie the derivatives (normg) and assume that DP side is always the same
	// to get proper texture filtering
	vec2 normg = norm.xy;
	if (norm.z > 0.0) {
		norm.y = 0.5 - norm.y + 0.5;
	}

	// thanks to OpenGL spec using floor(layer + 0.5) for texture arrays,
	// it's easy to have precision errors using fract() to interpolate layers
	// as such, using fixed point to ensure it works.

	float index = p_roughness * RADIANCE_MAX_LOD;
	int indexi = int(index * 256.0);
	vec3 base = textureGrad(p_tex, vec3(norm.xy, float(indexi / 256)), dFdx(normg), dFdy(normg)).xyz;
	vec3 next = textureGrad(p_tex, vec3(norm.xy, float(indexi / 256 + 1)), dFdx(normg), dFdy(normg)).xyz;
	return mix(base, next, float(indexi % 256) / 256.0);
}

#else //ubershader-skip

uniform sampler2D radiance_map; // texunit:-2

vec3 textureDualParaboloid(sampler2D p_tex, vec3 p_vec, float p_roughness) {
	vec3 norm = normalize(p_vec);
	norm.xy /= 1.0 + abs(norm.z);
	norm.xy = norm.xy * vec2(0.5, 0.25) + vec2(0.5, 0.25);
	if (norm.z > 0.0) {
		norm.y = 0.5 - norm.y + 0.5;
	}
	return textureLod(p_tex, norm.xy, p_roughness * RADIANCE_MAX_LOD).xyz;
}

#endif //ubershader-skip

#endif //ubershader-skip

/* Material Uniforms */

#if defined(USE_MATERIAL)

/* clang-format off */
layout(std140) uniform UniformData {

MATERIAL_UNIFORMS

};
/* clang-format on */

#endif

layout(std140) uniform SceneData {
	highp mat4 projection_matrix;
	highp mat4 inv_projection_matrix;
	highp mat4 camera_inverse_matrix;
	highp mat4 camera_matrix;

	mediump vec4 ambient_light_color;
	mediump vec4 bg_color;

	mediump vec4 fog_color_enabled;
	mediump vec4 fog_sun_color_amount;

	mediump float ambient_energy;
	mediump float bg_energy;

	mediump float z_offset;
	mediump float z_slope_scale;
	highp float shadow_dual_paraboloid_render_zfar;
	highp float shadow_dual_paraboloid_render_side;

	highp vec2 viewport_size;
	highp vec2 screen_pixel_size;
	highp vec2 shadow_atlas_pixel_size;
	highp vec2 directional_shadow_pixel_size;

	highp float time;
	highp float z_far;
	mediump float reflection_multiplier;
	mediump float subsurface_scatter_width;
	mediump float ambient_occlusion_affect_light;
	mediump float ambient_occlusion_affect_ao_channel;
	mediump float opaque_prepass_threshold;

	bool fog_depth_enabled;
	highp float fog_depth_begin;
	highp float fog_depth_end;
	mediump float fog_density;
	highp float fog_depth_curve;
	bool fog_transmit_enabled;
	highp float fog_transmit_curve;
	bool fog_height_enabled;
	highp float fog_height_min;
	highp float fog_height_max;
	highp float fog_height_curve;

	int view_index;
};

/* clang-format off */

FRAGMENT_SHADER_GLOBALS

/* clang-format on */

//directional light data

#ifdef USE_LIGHT_DIRECTIONAL //ubershader-skip

layout(std140) uniform DirectionalLightData {
	highp vec4 light_pos_inv_radius;
	mediump vec4 light_direction_attenuation;
	mediump vec4 light_color_energy;
	mediump vec4 light_params; // cone attenuation, angle, specular, shadow enabled,
	mediump vec4 light_clamp;
	mediump vec4 shadow_color_contact;
	highp mat4 shadow_matrix1;
	highp mat4 shadow_matrix2;
	highp mat4 shadow_matrix3;
	highp mat4 shadow_matrix4;
	mediump vec4 shadow_split_offsets;

	mediump float fade_from;
	mediump float shadow_blur;
	mediump float shadow_dither_mode;
	mediump float shadow_temporal_offset;

	mediump vec4 dir_projector_color;
	mediump vec4 dir_projector_params1; // preset, layer, repeat, projector_only
	mediump vec4 dir_projector_params2; // scale.xy, offset.xy
	mediump vec4 dir_projector_params3; // rotation, lod, mode, unused
	highp mat4 dir_projector_matrix;
};

#endif //ubershader-skip

#if defined(SHADOW_MODE_PCSS)
uniform highp sampler2D directional_shadow_pcss; // texunit:-5
#define directional_shadow directional_shadow_pcss
#else
uniform highp sampler2DShadow directional_shadow; // texunit:-5
#endif

float texture_shadow(highp sampler2DShadow p_shadow, vec4 p_coord) {
	return textureProj(p_shadow, p_coord);
}
float texture_shadow(highp sampler2DShadow p_shadow, vec3 p_coord) {
	return texture(p_shadow, p_coord);
}
float texture_shadow(sampler2D p_sampler, vec4 p_coord) {
	return textureProj(p_sampler, p_coord).r;
}
float texture_shadow(sampler2D p_sampler, vec3 p_coord) {
	return textureProj(p_sampler, p_coord).r;
}

vec4 textureGather_shadow(highp sampler2DShadow p_shadow, vec4 p_coord) {
    return textureGather(p_shadow, p_coord.xy / p_coord.w, p_coord.z / p_coord.w);
}

vec4 textureGather_shadow(highp sampler2DShadow p_shadow, vec3 p_coord) {
    return textureGather(p_shadow, p_coord.xy, p_coord.z);
}

vec4 textureGather_shadow(sampler2D p_sampler, vec4 p_coord) {
    return textureGather(p_sampler, p_coord.xy / p_coord.w, 0);
}

vec4 textureGather_shadow(sampler2D p_sampler, vec3 p_coord) {
    return textureGather(p_sampler, p_coord.xy / p_coord.z, 0);
}

#ifdef USE_VERTEX_LIGHTING //ubershader-skip
in vec4 diffuse_light_interp;
in vec4 specular_light_interp;
#endif //ubershader-skip
// omni and spot


struct LightData {
	mediump vec4 light_pos_inv_radius;
	mediump vec4 light_direction_attenuation;
	mediump vec4 light_color_energy;
	mediump vec4 light_params;
	mediump vec4 light_clamp;
	mediump vec4 shadow_color_contact;
	highp mat4 shadow_matrix;
	mediump vec4 shadow_extra_params;
	highp mat4 light_inverse_matrix;
	mediump vec4 light_projector_color;
	mediump vec4 light_projector_params;
	mediump vec4 light_projector_uv_xform; // scale.xy, offset.xy
	mediump vec4 light_projector_extra;    // rotation, lod, repeat, projector_only
};

vec2 transform_projector_uv(vec2 uv, vec2 scale, vec2 offset, float rotation) {
	vec2 p = uv - 0.5;
	float c = cos(rotation);
	float s = sin(rotation);
	p = mat2(c, -s, s, c) * p;
	p = p * scale + offset;
	return p + 0.5;
}


layout(std140) uniform OmniLightData { // ubo:4

	LightData omni_lights[MAX_LIGHT_DATA_STRUCTS];
};

layout(std140) uniform SpotLightData { // ubo:5

	LightData spot_lights[MAX_LIGHT_DATA_STRUCTS];
};

#if defined(SHADOW_MODE_PCSS)
uniform highp sampler2D shadow_atlas_pcss; // texunit:-6
#define shadow_atlas shadow_atlas_pcss
#else
uniform highp sampler2DShadow shadow_atlas; // texunit:-6
#endif

uniform bool use_rt_shadows;
uniform mediump vec4 rts_tile_params;
uniform mediump vec2 rts_trace_res;

#ifdef USE_BLOB_SHADOWS
uniform vec2 blob_range_and_gamma;
uniform ivec2 sphere_capsule_num_casters;

#if MAX_SPHERE_CASTERS != 0
uniform vec4 sphere_data_casters[MAX_SPHERE_CASTERS];
uniform vec4 sphere_data_lights[MAX_SPHERE_CASTERS];
#endif

#define CAPSULE_DATA_CASTERS_UNITS (MAX_CAPSULE_CASTERS * 2)

#if MAX_CAPSULE_CASTERS != 0
uniform vec4 capsule_data_casters[CAPSULE_DATA_CASTERS_UNITS];
uniform vec4 capsule_data_lights[MAX_CAPSULE_CASTERS];
#endif

#endif

struct ReflectionData {
	mediump vec4 box_extents;
	mediump vec4 box_offset;
	mediump vec4 params; // intensity, 0, interior , boxproject
	mediump vec4 ambient; // ambient color, energy
	mediump vec4 atlas_clamp;
	highp mat4 local_matrix; // up to here for spot and omni, rest is for directional
	// notes: for ambientblend, use distance to edge to blend between already existing global environment
};

layout(std140) uniform ReflectionProbeData { //ubo:6

	ReflectionData reflections[MAX_REFLECTION_DATA_STRUCTS];
};
uniform mediump sampler2D reflection_atlas; // texunit:-4

#ifdef USE_FORWARD_LIGHTING //ubershader-skip

uniform int omni_light_indices[MAX_FORWARD_LIGHTS];
uniform int omni_light_count;

uniform int spot_light_indices[MAX_FORWARD_LIGHTS];
uniform int spot_light_count;

uniform int reflection_indices[MAX_FORWARD_LIGHTS];
uniform int reflection_count;

#endif //ubershader-skip

#if defined(SCREEN_TEXTURE_USED)

uniform highp sampler2D screen_texture; // texunit:-8

#endif

uniform highp sampler2DArray projector_array; // texunit:-11

vec4 projector_bicubic_mip(highp sampler2DArray tex, vec2 uv, float layer, int mip, vec2 mip_size) {
	vec2 inv_size = 1.0 / mip_size;
	vec2 tex_coords = uv * mip_size - 0.5;
	vec2 fxy = fract(tex_coords);
	tex_coords -= fxy;

	vec2 fxy2 = fxy * fxy;
	vec2 fxy3 = fxy2 * fxy;

	vec2 w0 = (1.0 / 6.0) * (1.0 - 3.0 * fxy + 3.0 * fxy2 - fxy3);
	vec2 w1 = (1.0 / 6.0) * (4.0 - 6.0 * fxy2 + 3.0 * fxy3);
	vec2 w2 = (1.0 / 6.0) * (1.0 + 3.0 * fxy + 3.0 * fxy2 - 3.0 * fxy3);
	vec2 w3 = (1.0 / 6.0) * fxy3;

	vec2 g0 = w0 + w1;
	vec2 g1 = w2 + w3;
	vec2 h0 = (w1 / g0) - 0.5 + tex_coords;
	vec2 h1 = (w3 / g1) + 1.5 + tex_coords;

	vec2 uv0 = h0 * inv_size;
	vec2 uv1 = h1 * inv_size;

	float fl_mip = float(mip);
	vec4 tex00 = textureLod(tex, vec3(uv0.x, uv0.y, layer), fl_mip);
	vec4 tex10 = textureLod(tex, vec3(uv1.x, uv0.y, layer), fl_mip);
	vec4 tex01 = textureLod(tex, vec3(uv0.x, uv1.y, layer), fl_mip);
	vec4 tex11 = textureLod(tex, vec3(uv1.x, uv1.y, layer), fl_mip);

	tex00 = mix(tex10, tex00, g0.x);
	tex01 = mix(tex11, tex01, g0.x);
	return mix(tex01, tex00, g0.y);
}

vec4 texture_projector_bicubic(highp sampler2DArray tex, vec2 uv, float layer, float lod) {
	vec2 base_size = vec2(textureSize(tex, 0).xy);
	float max_lod = log2(max(base_size.x, 1.0));
	lod = clamp(lod, 0.0, max_lod);

	int mip0 = int(floor(lod));
	int mip1 = min(mip0 + 1, int(max_lod));
	float f = fract(lod);

	vec4 c0 = projector_bicubic_mip(tex, uv, layer, mip0, max(vec2(1.0), base_size * exp2(-float(mip0))));
	if (f < 0.001 || mip0 == mip1) {
		return c0;
	}
	vec4 c1 = projector_bicubic_mip(tex, uv, layer, mip1, max(vec2(1.0), base_size * exp2(-float(mip1))));
	return mix(c0, c1, f);
}

#if defined(CUSTOM_TEXTURE_USED)
uniform highp sampler2D custom_pass_texture; // texunit:-12
#endif

#if defined(SLN_TEXTURE_USED)
uniform highp sampler2D sln_texture; // texunit:-13
#endif

layout(location = 0) out vec4 frag_color_final;
vec4 frag_color;

#ifdef USE_MULTIPLE_RENDER_TARGETS //ubershader-skip

#define diffuse_buffer frag_color
layout(location = 1) out vec4 specular_buffer;
layout(location = 2) out vec4 normal_mr_buffer;
#if defined(ENABLE_SSS)
layout(location = 3) out float sss_buffer;
#endif

layout(location = 4) out vec4 custom_buffer;
layout(location = 5) out float material_id_buffer;
layout(location = 6) out vec4 sln_buffer;
#endif //ubershader-skip

vec4 custom_pass_data;
float material_id = 0.0;
vec3 current_shadow_attenuation = vec3(1.0);
vec3 current_distance_attenuation = vec3(1.0);
const int LIGHT_DIRECTIONAL = 0;
const int LIGHT_OMNI = 1;
const int LIGHT_SPOT = 2;
int current_light_type = 0;
vec4 current_shadow_coords = vec4(0.0);
vec4 current_pssm_offset = vec4(0.0);
//#ifdef USE_MULTIPLE_RENDER_TARGETS
vec3 unshadowed_diffuse_light = vec3(0.0);
vec3 unshadowed_specular_light = vec3(0.0);
//#endif

in highp vec4 position_interp;
uniform highp sampler2D depth_buffer; // texunit:-9

#if defined(SCREEN_UV_USED)
#define screen_uv (gl_FragCoord.xy * screen_pixel_size)
#endif

#ifdef USE_BLOB_SHADOWS

// Blob shadow sphere and capsule shaders based on:
// https://www.shadertoy.com/view/3stcD4 (Copyright 2024, Romain Guy, Apache 2.0)
// https://www.shadertoy.com/view/4d2XWV
// https://www.shadertoy.com/view/MlGczG (Copyright 2019, Inigo Quilez, MIT)
float shadows_acos_fast(float x) {
	// Lagarde 2014, \"Inverse trigonometric functions GPU optimization for AMD GCN architecture\"
	// This is the approximation of degree 1, with a max absolute error of 9.0x10^-3
	float y = abs(x);
	float p = -0.1565827 * y + 1.570796;
	p *= sqrt(1.0 - y);
	const float pi = 3.14159265359;
	return x >= 0.0 ? p : pi - p;
}

float shadows_acos_fast_positive(float x) {
	// Lagarde 2014, \"Inverse trigonometric functions GPU optimization for AMD GCN architecture\"
	float p = -0.1565827 * x + 1.570796;
	return p * sqrt(1.0 - x);
}

float shadows_saturate(float x) {
	return clamp(x, 0.0, 1.0);
}

float shadows_spherical_caps_intersection(float cos_cap1, float cos_cap2, float cap2, float cos_distance) {
	// Oat and Sander 2007, \"Ambient Aperture Lighting\"
	// Approximation mentioned by Jimenez et al. 2016
	float r1 = shadows_acos_fast_positive(cos_cap1);
	float r2 = cap2;
	float d = shadows_acos_fast(cos_distance);

	// We work with cosine angles, replace the original paper's use of
	// cos(min(r1, r2)_ with max(cos_cap1, cos_cap2)
	// We also remove a multiplication by 2 * PI to simplify the computation
	// since we divide by 2 * PI at the call site

	if (min(r1, r2) <= max(r1, r2) - d) {
		return 1.0 - max(cos_cap1, cos_cap2);
	} else if (r1 + r2 <= d) {
		return 0.0;
	}

	float delta = abs(r1 - r2);
	float x = 1.0 - shadows_saturate((d - delta) / max(r1 + r2 - delta, 0.0001));

	// simplified smoothstep()
	float area = (x * x) * (-2.0 * x + 3.0);
	return area * (1.0 - max(cos_cap1, cos_cap2));
}

// Note that sphere.w is expected to be radius SQUARED.
// Is cheaper to calculate this as a one off on CPU.
float shadows_directional_occlusion_sphere(in vec3 pos, in vec4 sphere, in vec4 cone) {
	vec3 occluder = sphere.xyz - pos;
	float occluder_length2 = dot(occluder, occluder);
	vec3 occluder_dir = occluder * inversesqrt(occluder_length2);

	float cos_phi = dot(occluder_dir, cone.xyz);
	float cos_theta = sqrt(occluder_length2 / ((sphere.w) + occluder_length2));
	float cos_cone = cos(cone.w);

	return shadows_spherical_caps_intersection(cos_theta, cos_cone, cone.w, cos_phi) / (1.0 - cos_cone);
}

// Note that sphere.w is expected to be radius SQUARED.
// Is cheaper to calculate this as a one off on CPU.
float shadows_directional_occlusion_sphere_optimized(in vec3 pos, in vec4 sphere, in vec4 cone, in vec3 occluder_dir, in float occluder_length2) {
	float cos_phi = dot(occluder_dir, cone.xyz);
	float cos_theta = sqrt(occluder_length2 / ((sphere.w) + occluder_length2));
	float cos_cone = cos(cone.w);

	return shadows_spherical_caps_intersection(cos_theta, cos_cone, cone.w, cos_phi) / (1.0 - cos_cone);
}

// Function to find the closest point on segment A to segment B.
// Returns the fraction between A0 and A1.
float capsule_shadows_closest_point_on_line_segment(const vec3 A0, const vec3 A1, const vec3 B0, const vec3 B1) {
	vec3 d1 = A1 - A0; // Direction vector of segment A
	vec3 d2 = B1 - B0; // Direction vector of segment B
	vec3 r = A0 - B0;

	float a = dot(d1, d1); // Squared length of segment A
	float e = dot(d2, d2); // Squared length of segment B
	float f = dot(d2, r);

	float c = dot(d1, r);
	float b = dot(d1, d2);

	float denom = a * e - b * b; // Denominator for line-line distance

	float s, t;

	// If segments are not parallel (denom != 0)
	if (denom != 0.0) {
		s = clamp((b * f - c * e) / denom, 0.0, 1.0);
	} else {
		// If parallel, choose arbitrary s (e.g., midpoint of segment A)
		s = 0.5;
	}

	// Compute t based on s
	t = (b * s + f) / e;

	// If t is outside [0, 1], clamp it and recompute s
	if (t < 0.0) {
		//t = 0.0;
		s = clamp(-c / a, 0.0, 1.0);
	} else if (t > 1.0) {
		//t = 1.0;
		s = clamp((b - c) / a, 0.0, 1.0);
	}

	return s;
}

float blob_shadows_multi_shadow(vec3 pos) {
	float shadow = 1.0;

	const float cone_angle = radians(45.0) * 0.5;

#if MAX_SPHERE_CASTERS != 0
	for (int i = 0; i < sphere_capsule_num_casters.x; i++) {
		vec4 cd = sphere_data_casters[i];

		float cutoff = cd.w + blob_range_and_gamma.x;

		vec3 offset = cd.xyz - pos;
		float sl = dot(offset, offset);

		cutoff *= cutoff;
		if (sl >= cutoff) {
			continue;
		}

		vec4 ld = sphere_data_lights[i];

		float modulate = ld.w;
		modulate *= 1.0 - (sl / cutoff);

		vec3 occluder_dir = offset * inversesqrt(sl);
		float sh = shadows_directional_occlusion_sphere_optimized(pos, sphere_data_casters[i], vec4(ld.xyz, cone_angle), occluder_dir, sl);

		// Apply modulate before or after 1.0 -?
		sh *= modulate;
		sh = 1.0 - sh;
		shadow *= sh;
	}
#endif // MAX_SPHERE_CASTERS != 0

#if MAX_CAPSULE_CASTERS != 0
	int caster_count = 0;

	for (int i = 0; i < sphere_capsule_num_casters.y; i++) {
		vec4 capsuleA = capsule_data_casters[caster_count++];
		vec4 capsuleB = capsule_data_casters[caster_count++];
		vec4 ld = capsule_data_lights[i];

		float capsule_fraction = capsule_shadows_closest_point_on_line_segment(capsuleA.xyz, capsuleB.xyz, ld.xyz, pos);

		vec4 sphere;
		sphere.xyz = capsuleA.xyz + ((capsuleB.xyz - capsuleA.xyz) * capsule_fraction);
		sphere.w = capsuleA.w + ((capsuleB.w - capsuleA.w) * capsule_fraction);

		float cutoff = sphere.w + blob_range_and_gamma.x;

		vec3 offset = sphere.xyz - pos;
		float sl = dot(offset, offset);

		cutoff *= cutoff;
		if (sl >= cutoff) {
			continue;
		}

		float modulate = ld.w;
		modulate *= 1.0 - (sl / cutoff);

		vec4 cone = vec4(normalize(vec3(ld.xyz - sphere.xyz)), cone_angle);
		float sh = shadows_directional_occlusion_sphere(pos, sphere, cone);

		sh *= modulate;
		sh = 1.0 - sh;

		shadow *= sh;
	}
#endif // MAX_CAPSULE_CASTERS != 0

	// Deepen the shadow as desired by the user.
	shadow = pow(shadow, blob_range_and_gamma.y);

	// Negative shadow in particular can lead to NaN,
	// so clamp to be safe.
	shadow = clamp(shadow, 0.0, 1.0);

	return shadow;
}
#endif // USE_BLOB_SHADOWS

vec2 oct_wrap(vec2 v) {
    return (1.0 - abs(v.yx)) * mix(vec2(-1.0), vec2(1.0), step(vec2(0.0), v));
}
vec2 encode_normal_oct(vec3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0.0 ? n.xy : oct_wrap(n.xy);
    return n.xy * 0.5 + 0.5;
}

// Packs 2D normal into a single float with 4096x4096 precision
float pack_normal_2d(vec2 n) {
    vec2 c = clamp(n, 0.0, 1.0) * 4095.0;
    return floor(c.x) + floor(c.y) * 4096.0;
}

// Unpacks single float back into 2D normal
vec2 unpack_normal_2d(float p) {
    float y = floor(p / 4096.0);
    float x = mod(p, 4096.0);
    return vec2(x, y) / 4095.0;
}

#ifdef USE_CONTACT_SHADOWS //ubershader-skip

// Interleaved Gradient Noise function for dithering
float interleaved_gradient_noise(vec2 n) {
    return fract(52.9829189 * fract(dot(n, vec2(0.06711056, 0.00583715))));
}

float contact_shadow_compute(vec3 pos, vec3 normal, vec3 dir, float max_distance) {
    // 1. TERMINATOR CULLING:
    // If the surface faces away from the light, standard diffuse lighting handles it.
    // Tracing here only causes self-shadowing acne.
    float NdotL = dot(normal, dir);
    if (NdotL <= 0.0) return 1.0;

    if (abs(dir.z) > 0.999) return 1.0;

    // 2. NORMAL OFFSET BIAS:
    // Lift the ray slightly off the geometry along the normal vector to prevent self-collision.
    float slope_bias = 1.0 - NdotL;
    float bias_amount = 0.005 + 0.015 * slope_bias;
    vec3 ray_start = pos + normal * bias_amount;

    vec3 ray_end = ray_start + dir * max_distance;

    // Near-Plane Clipping
    float near_plane = -0.1;
    if (ray_end.z > near_plane) {
        float t = (near_plane - ray_start.z) / dir.z;
        ray_end = ray_start + dir * t;
    }

    vec4 clip_start = projection_matrix * vec4(ray_start, 1.0);
    vec4 clip_end = projection_matrix * vec4(ray_end, 1.0);

    vec3 uv_start = (clip_start.xyz / clip_start.w) * 0.5 + 0.5;
    vec3 uv_end = (clip_end.xyz / clip_end.w) * 0.5 + 0.5;

    // Dynamic Thickness Calculation
    vec4 bias_clip = projection_matrix * vec4(ray_start + vec3(0.0, 0.0, max_distance * 0.5), 1.0);
    float bias_depth = (bias_clip.z / bias_clip.w) * 0.5 + 0.5;
    float thickness_tolerance = abs(bias_depth - uv_start.z);
    thickness_tolerance = clamp(thickness_tolerance, 0.0001, 0.05);

    vec3 delta_uv = uv_end - uv_start;
    vec2 delta_pixels = abs(delta_uv.xy / screen_pixel_size);

    float steps = max(delta_pixels.x, delta_pixels.y);
    if (steps < 1.0) return 1.0;

    float max_steps = 64.0;
    steps = min(steps, max_steps);
    vec3 step_uv = delta_uv / steps;

    // Dither jitter
    vec2 frag_coord = uv_start.xy / screen_pixel_size;
    float jitter = interleaved_gradient_noise(frag_coord);

    // Step forward 1.5 pixels + jitter to completely exit the originating texel
    vec3 current_uv = uv_start + step_uv * (1.5 + jitter);

    float shadow = 1.0;

    int isteps = int(ceil(steps));
    for (int i = 0; i < 64; i++) {
        if (i >= isteps) break;

        if (any(lessThan(current_uv.xy, vec2(0.0))) || any(greaterThan(current_uv.xy, vec2(1.0)))) {
            break;
        }

        float depth_sampled = texture(depth_buffer, current_uv.xy).r;
        float depth_diff = current_uv.z - depth_sampled;

        // Depth epsilon prevents surface grazing float precision errors
        if (depth_diff > 0.00005 && depth_diff < thickness_tolerance) {
            float ratio = (float(i) + jitter) / steps;
            shadow = min(pow(ratio, 4.0), 1.0);
            break;
        }

        current_uv += step_uv;
    }

    // Smoothly fade out the shadow at grazing angles to prevent a hard, pixelated edge
    return mix(1.0, shadow, smoothstep(0.0, 0.15, NdotL));
}

#endif //ubershader-skip

// This returns the G_GGX function divided by 2 cos_theta_m, where in practice cos_theta_m is either N.L or N.V.
// We're dividing this factor off because the overall term we'll end up looks like
// (see, for example, the first unnumbered equation in B. Burley, "Physically Based Shading at Disney", SIGGRAPH 2012):
//
//   F(L.V) D(N.H) G(N.L) G(N.V) / (4 N.L N.V)
//
// We're basically regouping this as
//
//   F(L.V) D(N.H) [G(N.L)/(2 N.L)] [G(N.V) / (2 N.V)]
//
// and thus, this function implements the [G(N.m)/(2 N.m)] part with m = L or V.
//
// The contents of the D and G (G1) functions (GGX) are taken from
// E. Heitz, "Understanding the Masking-Shadowing Function in Microfacet-Based BRDFs", J. Comp. Graph. Tech. 3 (2) (2014).
// Eqns 71-72 and 85-86 (see also Eqns 43 and 80).

float G_GGX_2cos(float cos_theta_m, float alpha) {
	// Schlick's approximation
	// C. Schlick, "An Inexpensive BRDF Model for Physically-based Rendering", Computer Graphics Forum. 13 (3): 233 (1994)
	// Eq. (19), although see Heitz (2014) the about the problems with his derivation.
	// It nevertheless approximates GGX well with k = alpha/2.
	float k = 0.5 * alpha;
	return 0.5 / (cos_theta_m * (1.0 - k) + k);

	// float cos2 = cos_theta_m * cos_theta_m;
	// float sin2 = (1.0 - cos2);
	// return 1.0 / (cos_theta_m + sqrt(cos2 + alpha * alpha * sin2));
}

float D_GGX(float cos_theta_m, float alpha) {
	float alpha2 = alpha * alpha;
	float d = 1.0 + (alpha2 - 1.0) * cos_theta_m * cos_theta_m;
	return alpha2 / (M_PI * d * d);
}

float G_GGX_anisotropic_2cos(float cos_theta_m, float alpha_x, float alpha_y, float cos_phi, float sin_phi) {
	float cos2 = cos_theta_m * cos_theta_m;
	float sin2 = (1.0 - cos2);
	float s_x = alpha_x * cos_phi;
	float s_y = alpha_y * sin_phi;
	return 1.0 / max(cos_theta_m + sqrt(cos2 + (s_x * s_x + s_y * s_y) * sin2), 0.001);
}

float D_GGX_anisotropic(float cos_theta_m, float alpha_x, float alpha_y, float cos_phi, float sin_phi) {
	float cos2 = cos_theta_m * cos_theta_m;
	float sin2 = (1.0 - cos2);
	float r_x = cos_phi / alpha_x;
	float r_y = sin_phi / alpha_y;
	float d = cos2 + sin2 * (r_x * r_x + r_y * r_y);
	return 1.0 / max(M_PI * alpha_x * alpha_y * d * d, 0.001);
}

float SchlickFresnel(float u) {
	float m = 1.0 - u;
	float m2 = m * m;
	return m2 * m2 * m; // pow(m,5)
}

float GTR1(float NdotH, float a) {
	if (a >= 1.0)
		return 1.0 / M_PI;
	float a2 = a * a;
	float t = 1.0 + (a2 - 1.0) * NdotH * NdotH;
	return (a2 - 1.0) / (M_PI * log(a2) * t);
}

vec3 F0(float metallic, float specular, vec3 albedo) {
	float dielectric = 0.16 * specular * specular;
	// use albedo * metallic as colored specular reflectance at 0 angle for metallic materials;
	// see https://google.github.io/filament/Filament.md.html
	return mix(vec3(dielectric), albedo, vec3(metallic));
}

void light_compute(vec3 N, vec3 L, vec3 V, vec3 B, vec3 T, vec3 light_color, vec3 attenuation, vec3 diffuse_color, vec3 transmission, float specular_blob_intensity, float roughness, float metallic, float specular, float rim, float rim_tint, float clearcoat, float clearcoat_gloss, float anisotropy, inout vec3 diffuse_light, inout vec3 specular_light, inout float alpha) {
#if !defined(IS_UBERSHADER)
#if defined(USE_LIGHT_SHADER_CODE)
	// light is written by the light shader

	vec3 normal = N;
	vec3 albedo = diffuse_color;
	vec3 light = L;
	vec3 view = V;
	vec3 shadows = current_shadow_attenuation;
	vec3 light_attenuation = current_distance_attenuation;
	int light_type = current_light_type;
	vec4 shadow_coords = current_shadow_coords;
	vec4 pssm_offset = current_pssm_offset;

	/* clang-format off */

#define textureProj(p_sampler, p_coords) vec4(textureProj(p_sampler, p_coords))

LIGHT_SHADER_CODE

#undef textureProj

	/* clang-format on */

#else
	float NdotL = dot(N, L);
	float cNdotL = max(NdotL, 0.0); // clamped NdotL
	float NdotV = dot(N, V);
	float cNdotV = max(NdotV, 0.0);

/* Make a default specular mode SPECULAR_SCHLICK_GGX. */
#if !defined(SPECULAR_DISABLED) && !defined(SPECULAR_SCHLICK_GGX) && !defined(SPECULAR_BLINN) && !defined(SPECULAR_PHONG) && !defined(SPECULAR_TOON)
#define SPECULAR_SCHLICK_GGX
#endif

#if defined(DIFFUSE_BURLEY) || defined(SPECULAR_BLINN) || defined(SPECULAR_SCHLICK_GGX) || defined(LIGHT_USE_CLEARCOAT)
	vec3 H = normalize(V + L);
#endif

#if defined(SPECULAR_BLINN) || defined(SPECULAR_SCHLICK_GGX) || defined(LIGHT_USE_CLEARCOAT)
	float cNdotH = max(dot(N, H), 0.0);
#endif

#if defined(DIFFUSE_BURLEY) || defined(SPECULAR_SCHLICK_GGX) || defined(LIGHT_USE_CLEARCOAT)
	float cLdotH = max(dot(L, H), 0.0);
#endif

	if (metallic < 1.0) {
#if defined(DIFFUSE_OREN_NAYAR)
		vec3 diffuse_brdf_NL;
#else
		float diffuse_brdf_NL; // BRDF times N.L for calculating diffuse radiance
#endif

#if defined(DIFFUSE_LAMBERT_WRAP)
		// energy conserving lambert wrap shader
		diffuse_brdf_NL = max(0.0, (NdotL + roughness) / ((1.0 + roughness) * (1.0 + roughness)));

#elif defined(DIFFUSE_OREN_NAYAR)

		{
			// see http://mimosa-pudica.net/improved-oren-nayar.html
			float LdotV = dot(L, V);

			float s = LdotV - NdotL * NdotV;
			float t = mix(1.0, max(NdotL, NdotV), step(0.0, s));

			float sigma2 = roughness * roughness; // TODO: this needs checking
			vec3 A = 1.0 + sigma2 * (-0.5 / (sigma2 + 0.33) + 0.17 * diffuse_color / (sigma2 + 0.13));
			float B = 0.45 * sigma2 / (sigma2 + 0.09);

			diffuse_brdf_NL = cNdotL * (A + vec3(B) * s / t) * (1.0 / M_PI);
		}

#elif defined(DIFFUSE_TOON)

		diffuse_brdf_NL = smoothstep(-roughness, max(roughness, 0.01), NdotL);

#elif defined(DIFFUSE_BURLEY)

		{
			float FD90_minus_1 = 2.0 * cLdotH * cLdotH * roughness - 0.5;
			float FdV = 1.0 + FD90_minus_1 * SchlickFresnel(cNdotV);
			float FdL = 1.0 + FD90_minus_1 * SchlickFresnel(cNdotL);
			diffuse_brdf_NL = (1.0 / M_PI) * FdV * FdL * cNdotL;
			/*
			float energyBias = mix(roughness, 0.0, 0.5);
			float energyFactor = mix(roughness, 1.0, 1.0 / 1.51);
			float fd90 = energyBias + 2.0 * VoH * VoH * roughness;
			float f0 = 1.0;
			float lightScatter = f0 + (fd90 - f0) * pow(1.0 - cNdotL, 5.0);
			float viewScatter = f0 + (fd90 - f0) * pow(1.0 - cNdotV, 5.0);

			diffuse_brdf_NL = lightScatter * viewScatter * energyFactor;
			*/
		}
#else
		// lambert
		diffuse_brdf_NL = cNdotL * (1.0 / M_PI);
#endif

		vec3 diff_term = light_color * diffuse_color * diffuse_brdf_NL;
#if defined(TRANSMISSION_USED)
		diff_term += light_color * diffuse_color * (vec3(1.0 / M_PI) - diffuse_brdf_NL) * transmission;
#endif
		diffuse_light += diff_term * attenuation;
#ifdef USE_MULTIPLE_RENDER_TARGETS
		unshadowed_diffuse_light += diff_term * current_distance_attenuation;
#endif

#if defined(LIGHT_USE_RIM)
		float rim_light = pow(max(0.0, 1.0 - cNdotV), max(0.0, (1.0 - roughness) * 16.0));
		vec3 rim_term = rim_light * rim * mix(vec3(1.0), diffuse_color, rim_tint) * light_color;
		diffuse_light += rim_term;
#ifdef USE_MULTIPLE_RENDER_TARGETS
		unshadowed_diffuse_light += rim_term;
#endif
#endif
	}

	if (roughness > 0.0) { // FIXME: roughness == 0 should not disable specular light entirely

		// D

#if defined(SPECULAR_BLINN)

		//normalized blinn
		float shininess = exp2(15.0 * (1.0 - roughness) + 1.0) * 0.25;
		float blinn = pow(cNdotH, shininess);
		blinn *= (shininess + 2.0) * (1.0 / (8.0 * M_PI)); // Normalized NDF and Geometric term
		float intensity = blinn;

		vec3 spec_term = light_color * intensity * specular_blob_intensity * diffuse_color * specular;
		specular_light += spec_term * attenuation;
#ifdef USE_MULTIPLE_RENDER_TARGETS
		unshadowed_specular_light += spec_term * current_distance_attenuation;
#endif

#elif defined(SPECULAR_PHONG)

		vec3 R = normalize(-reflect(L, N));
		float cRdotV = max(0.0, dot(R, V));
		float shininess = exp2(15.0 * (1.0 - roughness) + 1.0) * 0.25;
		float phong = pow(cRdotV, shininess);
		phong *= (shininess + 1.0) * (1.0 / (8.0 * M_PI)); // Normalized NDF and Geometric term
		float intensity = phong;

		vec3 spec_term = light_color * intensity * specular_blob_intensity * diffuse_color * specular;
		specular_light += spec_term * attenuation;
#ifdef USE_MULTIPLE_RENDER_TARGETS
		unshadowed_specular_light += spec_term * current_distance_attenuation;
#endif

#elif defined(SPECULAR_TOON)

		vec3 R = normalize(-reflect(L, N));
		float RdotV = dot(R, V);
		float mid = 1.0 - roughness;
		mid *= mid;
		float intensity = smoothstep(mid - roughness * 0.5, mid + roughness * 0.5, RdotV) * mid;
		vec3 toon_term = light_color * intensity * specular_blob_intensity;
		diffuse_light += toon_term * attenuation; // write to diffuse_light, as in toon shading you generally want no reflection
#ifdef USE_MULTIPLE_RENDER_TARGETS
		unshadowed_diffuse_light += toon_term * current_distance_attenuation;
#endif

#elif defined(SPECULAR_DISABLED)
		// none..

#elif defined(SPECULAR_SCHLICK_GGX)
		// shlick+ggx as default

#if defined(LIGHT_USE_ANISOTROPY)

		float alpha_ggx = roughness * roughness;
		float aspect = sqrt(1.0 - anisotropy * 0.9);
		float ax = alpha_ggx / aspect;
		float ay = alpha_ggx * aspect;
		float XdotH = dot(T, H);
		float YdotH = dot(B, H);
		float D = D_GGX_anisotropic(cNdotH, ax, ay, XdotH, YdotH);
		float G = G_GGX_anisotropic_2cos(cNdotL, ax, ay, XdotH, YdotH) * G_GGX_anisotropic_2cos(cNdotV, ax, ay, XdotH, YdotH);

#else
		float alpha_ggx = roughness * roughness;
		float D = D_GGX(cNdotH, alpha_ggx);
		float G = G_GGX_2cos(cNdotL, alpha_ggx) * G_GGX_2cos(cNdotV, alpha_ggx);
#endif
		// F
		vec3 f0 = F0(metallic, specular, diffuse_color);
		float cLdotH5 = SchlickFresnel(cLdotH);
		vec3 F = mix(vec3(cLdotH5), vec3(1.0), f0);

		vec3 specular_brdf_NL = cNdotL * D * F * G;

		vec3 spec_term = specular_brdf_NL * light_color * specular_blob_intensity;
		specular_light += spec_term * attenuation;
#ifdef USE_MULTIPLE_RENDER_TARGETS
		unshadowed_specular_light += spec_term * current_distance_attenuation;
#endif
#endif

#if defined(LIGHT_USE_CLEARCOAT)

#if !defined(SPECULAR_SCHLICK_GGX)
		float cLdotH5 = SchlickFresnel(cLdotH);
#endif
		float Dr = GTR1(cNdotH, mix(.1, .001, clearcoat_gloss));
		float Fr = mix(.04, 1.0, cLdotH5);
		float Gr = G_GGX_2cos(cNdotL, .25) * G_GGX_2cos(cNdotV, .25);

		float clearcoat_specular_brdf_NL = 0.25 * clearcoat * Gr * Fr * Dr * cNdotL;

		vec3 cc_term = clearcoat_specular_brdf_NL * light_color * specular_blob_intensity;
		specular_light += cc_term * attenuation;
#ifdef USE_MULTIPLE_RENDER_TARGETS
		unshadowed_specular_light += cc_term * current_distance_attenuation;
#endif
#endif
	}

#if defined(USE_SHADOW_TO_OPACITY)
	alpha = min(alpha, clamp(1.0 - length(attenuation), 0.0, 1.0));
#endif

#endif //defined(USE_LIGHT_SHADER_CODE)
#endif // !IS_UBERSHADER
}

float dither_ign(vec2 pos) {
	const vec3 magic = vec3(0.06711056, 0.00583715, 52.9829189);
	return fract(magic.z * fract(dot(pos, magic.xy)));
}

float dither_bayer16(vec2 pos) {
	ivec2 p = ivec2(pos) & 3;
	int index = p.y * 4 + p.x;
	const float bayer16[16] = float[16](
		 0.0 / 16.0,  8.0 / 16.0,  2.0 / 16.0, 10.0 / 16.0,
		12.0 / 16.0,  4.0 / 16.0, 14.0 / 16.0,  6.0 / 16.0,
		 3.0 / 16.0, 11.0 / 16.0,  1.0 / 16.0,  9.0 / 16.0,
		15.0 / 16.0,  7.0 / 16.0, 13.0 / 16.0,  5.0 / 16.0
	);
	return bayer16[index];
}


float dither_r2(vec2 pos) {
	uvec2 p = uvec2(pos);
	uint cell_hash = ((p.x >> 2u) * 0x1f1f1f1fu) ^ ((p.y >> 2u) * 0x5a5a5a5au);
	cell_hash = (cell_hash ^ (cell_hash >> 16u)) * 0x27d4eb2du;
	float jitter = float(cell_hash & 0xFFu) / 256.0;
	return fract(dot(pos, vec2(0.754877666, 0.569840291)) + jitter);
}

float dither_white(vec2 pos) {
	uvec2 p = uvec2(pos);
	uint h = (p.x * 0x27d4eb2du) ^ (p.y * 0x85ebca6bu);
	h = (h ^ (h >> 15u)) * 0xc2b2ae35u;
	h = (h ^ (h >> 16u)) * 0x85ebca6bu;
	float white = float(h) * (1.0 / 4294967296.0);
	return ((p.x + p.y) & 1u) == 0u ? white : (1.0 - white);
}

float _dither_sine(vec2 pos) {
    return fract(sin(dot(pos, vec2(12.9898, 78.233))) * 43758.5453123);
}

float dither_sine(vec2 pos) { // something stupid
    vec2 p = pos * -0.18;
    vec2 i = floor(p);
    vec2 f = fract(p);

    vec2 dab = smoothstep(0.0, 0.4, f) * smoothstep(1.0, 0.6, f);
    float blend = dab.x * dab.y;

    float centerQuad = _dither_sine(i);

    return mix(0.0, centerQuad, blend);
}

float get_shadow_dither(vec2 pos, float mode_f, float temporal_offset) {
	int mode = int(mode_f + 0.5);
	float d;
	if (mode == 1) {
		d = dither_bayer16(pos);
	} else if (mode == 2) {
		d = dither_r2(pos);
	} else if (mode == 3) {
		d = dither_white(pos);
	} else if (mode == 4) {
		d = dither_sine(pos);
	} else {
		d = dither_ign(pos);
	}
	return fract(d + temporal_offset);
}

float quick_hash(vec2 pos) {
	return dither_ign(pos);
}

vec4 get_directional_split_clamp(vec4 p_light_clamp, vec2 p_pos) {
#if defined(LIGHT_USE_PSSM4) || defined(LIGHT_USE_PSSM3) || defined(LIGHT_USE_PSSM2)
	vec2 split_size = max(p_light_clamp.zw, vec2(1e-6));
	vec2 split_origin = floor(clamp(p_pos, vec2(0.0), vec2(0.999999)) / split_size) * split_size;
	return vec4(split_origin, split_size);
#else
	return p_light_clamp;
#endif
}

vec2 get_split_uv_per_meter(mat4 m) {
	return vec2(
		length(vec3(m[0].x, m[1].x, m[2].x)),
		length(vec3(m[0].y, m[1].y, m[2].y))
	);
}

float get_split_depth_per_meter(mat4 m) {
	return max(length(vec3(m[0].z, m[1].z, m[2].z)), 1e-6);
}

#if defined(SHADOW_MODE_PCSS)
#if !defined(IS_UBERSHADER)
vec3 sample_rts_directional(float full_z) {
	if (rts_trace_res.x <= 0.0) return vec3(1.0);
	vec2 suv = gl_FragCoord.xy * screen_pixel_size;
	vec2 fcoord = suv * rts_trace_res - 0.5;
	ivec2 base = ivec2(floor(fcoord));
	vec2 f = clamp(fcoord - vec2(base), vec2(0.0), vec2(1.0));
	ivec2 max_idx = ivec2(rts_trace_res) - 1;

	vec4 s00 = texelFetch(directional_shadow_pcss, clamp(base + ivec2(0, 0), ivec2(0), max_idx), 0);
	vec4 s10 = texelFetch(directional_shadow_pcss, clamp(base + ivec2(1, 0), ivec2(0), max_idx), 0);
	vec4 s01 = texelFetch(directional_shadow_pcss, clamp(base + ivec2(0, 1), ivec2(0), max_idx), 0);
	vec4 s11 = texelFetch(directional_shadow_pcss, clamp(base + ivec2(1, 1), ivec2(0), max_idx), 0);

	float tol = max(0.3, full_z * 0.12);
	float sigma = max(0.04, full_z * 0.025);
	float d00 = (full_z - s00.a) / sigma;
	float d10 = (full_z - s10.a) / sigma;
	float d01 = (full_z - s01.a) / sigma;
	float d11 = (full_z - s11.a) / sigma;

	float w00 = (s00.a >= 0.0 && abs(full_z - s00.a) < tol) ? ((1.0 - f.x) * (1.0 - f.y) * exp(-0.5 * d00 * d00)) : 0.0;
	float w10 = (s10.a >= 0.0 && abs(full_z - s10.a) < tol) ? (      f.x  * (1.0 - f.y) * exp(-0.5 * d10 * d10)) : 0.0;
	float w01 = (s01.a >= 0.0 && abs(full_z - s01.a) < tol) ? ((1.0 - f.x) *       f.y  * exp(-0.5 * d01 * d01)) : 0.0;
	float w11 = (s11.a >= 0.0 && abs(full_z - s11.a) < tol) ? (      f.x  *       f.y  * exp(-0.5 * d11 * d11)) : 0.0;

	float wsum = w00 + w10 + w01 + w11;
	if (wsum > 1e-4) {
		return (s00.rgb * w00 + s10.rgb * w10 + s01.rgb * w01 + s11.rgb * w11) / wsum;
	}
	return vec3(1.0);
}

float sample_rts_local(int slot, float full_z) {
	if (slot < 0 || rts_trace_res.x <= 0.0) return 1.0;
	int tile = slot >> 2;
	int chan = slot & 3;
	int tiles_x = max(int(1.0 / max(rts_tile_params.x, 0.001) + 0.5), 1);
	ivec2 tile_origin = ivec2((tile % tiles_x) * int(rts_trace_res.x), (tile / tiles_x) * int(rts_trace_res.y));

	vec2 suv = gl_FragCoord.xy * screen_pixel_size;
	vec2 fcoord = suv * rts_trace_res - 0.5;
	ivec2 base = ivec2(floor(fcoord));
	vec2 f = clamp(fcoord - vec2(base), vec2(0.0), vec2(1.0));
	ivec2 max_idx = ivec2(rts_trace_res) - 1;

	ivec2 c00 = clamp(base + ivec2(0, 0), ivec2(0), max_idx);
	ivec2 c10 = clamp(base + ivec2(1, 0), ivec2(0), max_idx);
	ivec2 c01 = clamp(base + ivec2(0, 1), ivec2(0), max_idx);
	ivec2 c11 = clamp(base + ivec2(1, 1), ivec2(0), max_idx);

	float z00 = texelFetch(directional_shadow_pcss, c00, 0).a;
	float z10 = texelFetch(directional_shadow_pcss, c10, 0).a;
	float z01 = texelFetch(directional_shadow_pcss, c01, 0).a;
	float z11 = texelFetch(directional_shadow_pcss, c11, 0).a;

	float v00 = texelFetch(shadow_atlas_pcss, tile_origin + c00, 0)[chan];
	float v10 = texelFetch(shadow_atlas_pcss, tile_origin + c10, 0)[chan];
	float v01 = texelFetch(shadow_atlas_pcss, tile_origin + c01, 0)[chan];
	float v11 = texelFetch(shadow_atlas_pcss, tile_origin + c11, 0)[chan];

	float tol = max(0.3, full_z * 0.12);
	float sigma = max(0.04, full_z * 0.025);
	float d00 = (full_z - z00) / sigma;
	float d10 = (full_z - z10) / sigma;
	float d01 = (full_z - z01) / sigma;
	float d11 = (full_z - z11) / sigma;

	float w00 = (z00 >= 0.0 && abs(full_z - z00) < tol) ? ((1.0 - f.x) * (1.0 - f.y) * exp(-0.5 * d00 * d00)) : 0.0;
	float w10 = (z10 >= 0.0 && abs(full_z - z10) < tol) ? (      f.x  * (1.0 - f.y) * exp(-0.5 * d10 * d10)) : 0.0;
	float w01 = (z01 >= 0.0 && abs(full_z - z01) < tol) ? ((1.0 - f.x) *       f.y  * exp(-0.5 * d01 * d01)) : 0.0;
	float w11 = (z11 >= 0.0 && abs(full_z - z11) < tol) ? (      f.x  *       f.y  * exp(-0.5 * d11 * d11)) : 0.0;

	float wsum = w00 + w10 + w01 + w11;
	if (wsum > 1e-4) {
		return (v00 * w00 + v10 * w10 + v01 * w01 + v11 * w11) / wsum;
	}
	return 1.0;
}
#endif

// depth_mode: 0 = Directional (orthographic linear), 1 = Omni (linear dist/range), 2 = Spot (perspective NDC)
float sample_shadow_pcss(highp sampler2D shadow, vec2 shadow_pixel_size, vec2 pos, float depth, vec4 clamp_rect, float light_size, vec2 search_radius_uv, vec2 penumbra_scale_uv, int depth_mode, float shadow_dither_mode, float shadow_temporal_offset) {
#if defined(IS_UBERSHADER)
	return 1.0;
#else
	vec2 tex_size = 1.0 / shadow_pixel_size;
	vec2 min_uv = clamp_rect.xy + shadow_pixel_size * 1.5;
	vec2 max_uv = clamp_rect.xy + clamp_rect.zw - shadow_pixel_size * 1.5;
	if (min_uv.x > max_uv.x) {
		min_uv.x = max_uv.x = clamp_rect.x + clamp_rect.z * 0.5;
	}
	if (min_uv.y > max_uv.y) {
		min_uv.y = max_uv.y = clamp_rect.y + clamp_rect.w * 0.5;
	}

	if (light_size < 0.001) {
		vec2 suv = clamp(pos, min_uv, max_uv);
		return (depth <= textureLod(shadow, suv, 0.0).r) ? 1.0 : 0.0;
	}

#ifdef SHADOW_USE_DITHERING
	float dither_val = get_shadow_dither(gl_FragCoord.xy, shadow_dither_mode, shadow_temporal_offset);
	vec2 dither = (-vec2(0.5) + dither_val) * shadow_pixel_size;
	pos += dither;
#endif

	float noise_angle = get_shadow_dither(gl_FragCoord.xy, shadow_dither_mode, shadow_temporal_offset) * 6.28318530718;
	float s_noise = sin(noise_angle);
	float c_noise = cos(noise_angle);
	mat2 rot = mat2(c_noise, -s_noise, s_noise, c_noise);

	const vec2 pcss_disk[16] = vec2[](
		vec2( 0.176777,  0.000000),
		vec2(-0.225634,  0.206936),
		vec2( 0.034729, -0.393770),
		vec2( 0.289223,  0.367131),
		vec2(-0.510742, -0.142758),
		vec2( 0.496353, -0.312516),
		vec2(-0.147551,  0.620031),
		vec2(-0.342694, -0.592412),
		vec2( 0.658785,  0.311739),
		vec2(-0.632419,  0.440808),
		vec2( 0.270948, -0.763554),
		vec2( 0.337721,  0.777639),
		vec2(-0.838041, -0.351613),
		vec2( 0.888642, -0.256480),
		vec2(-0.525695,  0.805860),
		vec2(-0.044530, -0.999008)
	);

	// 1. Blocker Search (driven by PCSS light size in shadow UV space)
	vec2 search_radius = min(search_radius_uv, clamp_rect.zw * 0.12);
	float blocker_sum = 0.0;
	float blocker_weight_sum = 0.0;

	float z_center = textureLod(shadow, clamp(pos, min_uv, max_uv), 0.0).r;
	if (z_center < depth) {
		blocker_sum += z_center * 1.5;
		blocker_weight_sum += 1.5;
	}

	for (int i = 0; i < 16; i++) {
		vec2 suv = clamp(pos + (rot * pcss_disk[i]) * search_radius, min_uv, max_uv);
		float z = textureLod(shadow, suv, 0.0).r;
		if (z < depth) {
			float w = 1.0 - float(i) * (0.6 / 15.0);
			blocker_sum += z * w;
			blocker_weight_sum += w;
		}
	}

	if (blocker_weight_sum < 0.001) {
		return 1.0;
	}

	// 2. Penumbra Estimation
	float avg_blocker_depth = blocker_sum / blocker_weight_sum;
	float penumbra = 0.0;
	if (depth_mode == 0) {
		penumbra = max(depth - avg_blocker_depth, 0.0);
	} else if (depth_mode == 1) {
		penumbra = clamp((depth - avg_blocker_depth) / max(avg_blocker_depth, 0.01), 0.0, 2.0);
	} else {
		penumbra = clamp((depth - avg_blocker_depth) / max(1.0 - avg_blocker_depth, 0.01), 0.0, 2.0);
	}
	vec2 filter_radius = min(penumbra * penumbra_scale_uv, search_radius);

	// 3. Variable-Radius PCF with 2x2 Bilinear Depth Comparison
	float shadow_sum = 0.0;
	for (int i = 0; i < 16; i++) {
		vec2 suv = clamp(pos + (rot * pcss_disk[i]) * filter_radius, min_uv, max_uv);
		vec2 texel_pos = suv * tex_size - 0.5;
		vec2 f = fract(texel_pos);
		vec2 gather_uv = (floor(texel_pos) + 1.0) * shadow_pixel_size;
		vec4 depths = textureGather(shadow, gather_uv, 0);
		vec4 vis = step(vec4(depth), depths);
		shadow_sum += mix(mix(vis.w, vis.z, f.x), mix(vis.x, vis.y, f.x), f.y);
	}

	return shadow_sum * (1.0 / 16.0);
#endif // IS_UBERSHADER
}

float sample_shadow(highp sampler2D shadow, vec2 shadow_pixel_size, vec2 pos, float depth, vec4 clamp_rect, float shadow_blur, float shadow_dither_mode, float shadow_temporal_offset) {
	vec2 light_uv = clamp_rect.zw * (0.012 * shadow_blur);
	return sample_shadow_pcss(shadow, shadow_pixel_size, pos, depth, clamp_rect, shadow_blur, light_uv, light_uv, 1, shadow_dither_mode, shadow_temporal_offset);
}
#else
float sample_shadow(highp sampler2DShadow shadow, vec2 shadow_pixel_size, vec2 pos, float depth, vec4 clamp_rect, float shadow_blur, float shadow_dither_mode, float shadow_temporal_offset) {
#if defined(IS_UBERSHADER)
	return 1.0;
#endif
#if !defined(IS_UBERSHADER)
    if (shadow_blur < 0.001) {
        return textureProj(shadow, vec4(pos, depth, 1.0));
    }

	vec2 inv_tex_size = 1.0 / vec2(textureSize(shadow, 0));
	vec2 min_uv = clamp_rect.xy + inv_tex_size * 0.5;
	vec2 max_uv = clamp_rect.xy + clamp_rect.zw - inv_tex_size * 0.5;
	if (min_uv.x > max_uv.x) {
		min_uv.x = max_uv.x = clamp_rect.x + clamp_rect.z * 0.5;
	}
	if (min_uv.y > max_uv.y) {
		min_uv.y = max_uv.y = clamp_rect.y + clamp_rect.w * 0.5;
	}

    shadow_pixel_size *= shadow_blur;

#ifdef SHADOW_USE_DITHERING
	float dither_val = get_shadow_dither(gl_FragCoord.xy, shadow_dither_mode, shadow_temporal_offset);
	vec2 dither = (-vec2(0.5) + dither_val) * shadow_pixel_size;
	pos = clamp(pos + dither, min_uv, max_uv);
#else
	pos = clamp(pos, min_uv, max_uv);
#endif

	float avg = textureProj(shadow, vec4(pos, depth, 1.0));

#ifdef SHADOW_MODE_PCF_LOW //ubershader-runtime
#ifdef SHADOW_MODE_PCF_HIGH //ubershader-runtime
	// PCF25 (highest quality).
	avg += textureProj(shadow, vec4(clamp(pos + vec2(shadow_pixel_size.x * 3.0, 0.0), min_uv, max_uv), depth, 1.0));
	avg += textureProj(shadow, vec4(clamp(pos + vec2(-shadow_pixel_size.x * 3.0, 0.0), min_uv, max_uv), depth, 1.0));
	avg += textureProj(shadow, vec4(clamp(pos + vec2(0.0, shadow_pixel_size.y * 3.0), min_uv, max_uv), depth, 1.0));
	avg += textureProj(shadow, vec4(clamp(pos + vec2(0.0, -shadow_pixel_size.y * 3.0), min_uv, max_uv), depth, 1.0));
	// Early bail if distant samples are fully shaded (or none are shaded) to improve performance.
	if (avg <= 0.000001) {
		// None shaded at all.
		return 0.0;
	} else if (avg >= 4.999999) {
		// All fully shaded.
		return 1.0;
	}

	avg += textureProj(shadow, vec4(clamp(pos + vec2(shadow_pixel_size.x, 0.0), min_uv, max_uv), depth, 1.0));
	avg += textureProj(shadow, vec4(clamp(pos + vec2(-shadow_pixel_size.x, 0.0), min_uv, max_uv), depth, 1.0));
	avg += textureProj(shadow, vec4(clamp(pos + vec2(0.0, shadow_pixel_size.y), min_uv, max_uv), depth, 1.0));
	avg += textureProj(shadow, vec4(clamp(pos + vec2(0.0, -shadow_pixel_size.y), min_uv, max_uv), depth, 1.0));
	avg += textureProj(shadow, vec4(clamp(pos + vec2(shadow_pixel_size.x, shadow_pixel_size.y), min_uv, max_uv), depth, 1.0));
	avg += textureProj(shadow, vec4(clamp(pos + vec2(-shadow_pixel_size.x, shadow_pixel_size.y), min_uv, max_uv), depth, 1.0));
	avg += textureProj(shadow, vec4(clamp(pos + vec2(shadow_pixel_size.x, -shadow_pixel_size.y), min_uv, max_uv), depth, 1.0));
	avg += textureProj(shadow, vec4(clamp(pos + vec2(-shadow_pixel_size.x, -shadow_pixel_size.y), min_uv, max_uv), depth, 1.0));

	avg += textureProj(shadow, vec4(clamp(pos + vec2(shadow_pixel_size.x * 2.0, 0.0), min_uv, max_uv), depth, 1.0));
	avg += textureProj(shadow, vec4(clamp(pos + vec2(-shadow_pixel_size.x * 2.0, 0.0), min_uv, max_uv), depth, 1.0));
	avg += textureProj(shadow, vec4(clamp(pos + vec2(0.0, shadow_pixel_size.y * 2.0), min_uv, max_uv), depth, 1.0));
	avg += textureProj(shadow, vec4(clamp(pos + vec2(0.0, -shadow_pixel_size.y * 2.0), min_uv, max_uv), depth, 1.0));

	// Outer ring (excluding the points at each end).
	avg += textureProj(shadow, vec4(clamp(pos + vec2(shadow_pixel_size.x * 2.0, -shadow_pixel_size.y), min_uv, max_uv), depth, 1.0));
	avg += textureProj(shadow, vec4(clamp(pos + vec2(-shadow_pixel_size.x * 2.0, -shadow_pixel_size.y), min_uv, max_uv), depth, 1.0));
	avg += textureProj(shadow, vec4(clamp(pos + vec2(shadow_pixel_size.x * 2.0, shadow_pixel_size.y), min_uv, max_uv), depth, 1.0));
	avg += textureProj(shadow, vec4(clamp(pos + vec2(-shadow_pixel_size.x * 2.0, shadow_pixel_size.y), min_uv, max_uv), depth, 1.0));
	avg += textureProj(shadow, vec4(clamp(pos + vec2(shadow_pixel_size.x, -shadow_pixel_size.y * 2.0), min_uv, max_uv), depth, 1.0));
	avg += textureProj(shadow, vec4(clamp(pos + vec2(-shadow_pixel_size.x, -shadow_pixel_size.y * 2.0), min_uv, max_uv), depth, 1.0));
	avg += textureProj(shadow, vec4(clamp(pos + vec2(shadow_pixel_size.x, shadow_pixel_size.y * 2.0), min_uv, max_uv), depth, 1.0));
	avg += textureProj(shadow, vec4(clamp(pos + vec2(-shadow_pixel_size.x, shadow_pixel_size.y * 2.0), min_uv, max_uv), depth, 1.0));
	return avg * (1.0 / 25.0);
#endif //ubershader-runtime
#endif //ubershader-runtime


#ifndef SHADOW_MODE_PCF_LOW //ubershader-runtime
#ifdef SHADOW_MODE_PCF_HIGH //ubershader-runtime
	// PCF13 (high quality)
	avg += textureProj(shadow, vec4(clamp(pos + vec2(shadow_pixel_size.x * 2.0, 0.0), min_uv, max_uv), depth, 1.0));
	avg += textureProj(shadow, vec4(clamp(pos + vec2(-shadow_pixel_size.x * 2.0, 0.0), min_uv, max_uv), depth, 1.0));
	avg += textureProj(shadow, vec4(clamp(pos + vec2(0.0, shadow_pixel_size.y * 2.0), min_uv, max_uv), depth, 1.0));
	avg += textureProj(shadow, vec4(clamp(pos + vec2(0.0, -shadow_pixel_size.y * 2.0), min_uv, max_uv), depth, 1.0));
	// Early bail if distant samples are fully shaded (or none are shaded) to improve performance.
	if (avg <= 0.000001) {
		return 0.0;
	} else if (avg >= 4.999999) {
		return 1.0;
	}

	vec2 gather_min = clamp_rect.xy + inv_tex_size;
	vec2 gather_max = clamp_rect.xy + clamp_rect.zw - inv_tex_size;
	// Gather the 3x3 inner neighborhood using four 2x2 textureGather calls.
	vec4 g0 = textureGather(shadow, clamp(pos + vec2(-0.5, -0.5) * shadow_pixel_size, gather_min, gather_max), depth);
	vec4 g1 = textureGather(shadow, clamp(pos + vec2( 0.5, -0.5) * shadow_pixel_size, gather_min, gather_max), depth);
	vec4 g2 = textureGather(shadow, clamp(pos + vec2(-0.5,  0.5) * shadow_pixel_size, gather_min, gather_max), depth);
	vec4 g3 = textureGather(shadow, clamp(pos + vec2( 0.5,  0.5) * shadow_pixel_size, gather_min, gather_max), depth);

	avg += dot(g0, vec4(1.0)) + dot(g1, vec4(1.0)) + dot(g2, vec4(1.0)) + dot(g3, vec4(1.0));

	// Total accumulated: 1 (initial center) + 4 (outer cross) + 16 (inner 3x3 gathers) = 21 samples.
	return avg * (1.0 / 21.0);
#endif //ubershader-runtime
#endif //ubershader-runtime


#ifdef SHADOW_MODE_PCF_LOW //ubershader-runtime
#ifndef SHADOW_MODE_PCF_HIGH //ubershader-runtime
	// 12-Point Golden Ratio Vogel Disk
	float noise_angle = get_shadow_dither(gl_FragCoord.xy, shadow_dither_mode, shadow_temporal_offset) * 6.28318530718;

	float s_noise = sin(noise_angle);
	float c_noise = cos(noise_angle);
	mat2 rot = mat2(c_noise, -s_noise, s_noise, c_noise);

	const vec2 vogel_samples[12] = vec2[](
		vec2(0.2041, 0.0000),
		vec2(-0.2605, 0.2389),
		vec2(0.0401, -0.4547),
		vec2(0.3340, 0.4239),
		vec2(-0.5898, -0.1648),
		vec2(0.5731, -0.3609),
		vec2(-0.1704, 0.7160),
		vec2(-0.3957, -0.6841),
		vec2(0.7607, 0.3600),
		vec2(-0.7303, 0.5090),
		vec2(0.3129, -0.8817),
		vec2(0.3900, 0.8979)
	);

	// Center sample
	float total_shadow = textureProj(shadow, vec4(pos, depth, 1.0));

	// 12 distributed taps
	for (int i = 0; i < 12; i++) {
		vec2 sample_offset = (rot * vogel_samples[i]) * shadow_pixel_size;
		total_shadow += textureProj(shadow, vec4(clamp(pos + sample_offset, min_uv, max_uv), depth, 1.0));
	}

	// Average 13 total samples (1 center + 12 taps)
	return total_shadow * (1.0 / 13.0);
#endif //ubershader-runtime
#endif //ubershader-runtime

#ifndef SHADOW_MODE_PCF_LOW //ubershader-runtime
#ifndef SHADOW_MODE_PCF_HIGH //ubershader-runtime
	// AAPCF: Anti-aliased hard shadow edge reconstruction (no penumbra softening)
	vec2 radius = inv_tex_size * 1.35;

	const vec2 hex_taps[6] = vec2[](
		vec2( 0.965926,  0.258819),
		vec2( 0.258819,  0.965926),
		vec2(-0.707107,  0.707107),
		vec2(-0.965926, -0.258819),
		vec2(-0.258819, -0.965926),
		vec2( 0.707107, -0.707107)
	);

	float shadow_val = avg * 3.0;
	for (int i = 0; i < 6; i++) {
		vec2 suv = clamp(pos + hex_taps[i] * radius, min_uv, max_uv);
		shadow_val += textureProj(shadow, vec4(suv, depth, 1.0));
	}
	shadow_val *= (1.0 / 9.0);

	return smoothstep(0.35, 0.65, shadow_val);
#endif //ubershader-runtime
#endif //ubershader-runtime
#endif // !IS_UBERSHADER
}
#endif // SHADOW_MODE_PCSS

#ifdef RENDER_DEPTH_DUAL_PARABOLOID //ubershader-skip

in highp float dp_clip;

#endif //ubershader-skip

#ifdef USE_PHYSICAL_LIGHT_ATTENUATION
float get_omni_attenuation(float distance, float inv_range, float decay) {
	float nd = distance * inv_range;
	nd *= nd;
	nd *= nd; // nd^4
	nd = max(1.0 - nd, 0.0);
	nd *= nd; // nd^2
	return nd * pow(max(distance, 0.0001), -decay);
}
#endif

void light_process_omni(int idx, vec3 vertex, vec3 eye_vec, vec3 normal, vec3 binormal, vec3 tangent, vec3 albedo, vec3 transmission, float roughness, float metallic, float specular, float rim, float rim_tint, float clearcoat, float clearcoat_gloss, float anisotropy, float p_blob_intensity, inout vec3 diffuse_light, inout vec3 specular_light, inout float alpha) {
#if !defined(IS_UBERSHADER)
    vec3 light_rel_vec = omni_lights[idx].light_pos_inv_radius.xyz - vertex;
	vec3 local_light_rel_vec = -(omni_lights[idx].light_inverse_matrix * vec4(vertex, 1.0)).xyz;

	float sq_length = max(max(abs(local_light_rel_vec.x), abs(local_light_rel_vec.y)), abs(local_light_rel_vec.z));
	float omni_is_square = float(int(omni_lights[idx].shadow_extra_params.y + 0.5) & 1);
	float light_length = mix(length(local_light_rel_vec), sq_length, omni_is_square);

	float normalized_distance = light_length * omni_lights[idx].light_pos_inv_radius.w;
	float omni_attenuation;
	if (normalized_distance < 1.0) {
#ifdef USE_PHYSICAL_LIGHT_ATTENUATION
		omni_attenuation = get_omni_attenuation(light_length, omni_lights[idx].light_pos_inv_radius.w, omni_lights[idx].light_direction_attenuation.w);
#else
		omni_attenuation = pow(1.0 - normalized_distance, omni_lights[idx].light_direction_attenuation.w);
#endif
	} else {
		omni_attenuation = 0.0;
	}

	if (omni_attenuation <= 0.0001) return;

	vec3 light_attenuation = vec3(omni_attenuation);

	int omni_tex_layer = int(omni_lights[idx].light_projector_params.y + 0.5);
	int omni_proj_flags = int(omni_lights[idx].light_projector_params.z + 0.5);
	bool omni_proj_blur_map = (omni_proj_flags & 1) != 0;
	bool omni_proj_disabled = (omni_proj_flags & 2) != 0;
	bool omni_proj_invert_blur = (omni_proj_flags & 4) != 0;

	float omni_proj_mask = 1.0;
	vec4 omni_proj_sample = vec4(1.0);
	bool has_omni_proj = false;

	if (omni_lights[idx].light_projector_params.y >= -0.5) {
		vec3 proj_dir = normalize(local_light_rel_vec);
		float theta = atan(-proj_dir.x, proj_dir.z);
		float phi = asin(clamp(-proj_dir.y, -1.0, 1.0));
		vec2 tex_uv = vec2(theta / 6.28318530718 + 0.5, phi / 3.14159265359 + 0.5);
		tex_uv = transform_projector_uv(tex_uv, omni_lights[idx].light_projector_uv_xform.xy, omni_lights[idx].light_projector_uv_xform.zw, omni_lights[idx].light_projector_extra.x);
		if (omni_lights[idx].light_projector_extra.z > 0.5) {
			tex_uv = fract(tex_uv);
		}
		float omni_max_lod = log2(float(max(textureSize(projector_array, 0).x, 1)));
		float omni_base_lod = omni_lights[idx].light_projector_extra.y;
		float omni_lod = mix(omni_base_lod, max(omni_base_lod, omni_max_lod), clamp(normalized_distance * omni_lights[idx].light_projector_color.a, 0.0, 1.0));
		omni_proj_sample = texture_projector_bicubic(projector_array, tex_uv, float(omni_tex_layer), omni_lod);
		omni_proj_mask = dot(omni_proj_sample.rgb, vec3(0.299, 0.587, 0.114));
		has_omni_proj = true;
	}

	float omni_blur = omni_lights[idx].shadow_extra_params.x;
	if (omni_proj_blur_map && has_omni_proj) {
		float blur_val = omni_proj_mask;
		if (omni_proj_invert_blur) {
			blur_val = 1.0 - blur_val;
		}
		omni_blur *= blur_val;
	}


    float shadow = 1.0;
	vec4 omni_shadow_coords = vec4(0.0);
#if !defined(SHADOWS_DISABLED)
#ifdef USE_SHADOW //ubershader-runtime

	if (omni_lights[idx].light_params.w > 0.5) {
#if defined(SHADOW_MODE_PCSS)
		if (use_rt_shadows) {
			int rts_slot = int(omni_lights[idx].light_projector_params.x + 0.5);
			shadow = sample_rts_local(rts_slot, -vertex.z);
		} else
#endif
		{
			// there is a shadowmap
			float NdotL_omni = max(dot(normal, normalize(light_rel_vec)), 0.0);
			float slope_factor_omni = clamp(1.0 - NdotL_omni, 0.0, 1.0);
			vec3 omni_shadow_vertex = vertex + normal * (0.02 * slope_factor_omni);

			highp vec3 splane = (omni_lights[idx].shadow_matrix * vec4(omni_shadow_vertex, 1.0)).xyz;
			float shadow_len = length(splane); // MUST strictly be Euclidean distance!
			splane = normalize(splane);
			vec4 clamp_rect = omni_lights[idx].light_clamp;

			if (splane.z >= 0.0) {
				splane.z += 1.0;
				clamp_rect.y += clamp_rect.w;

			} else {
				splane.z = 1.0 - splane.z;
			}

			splane.xy /= splane.z;
			splane.xy = splane.xy * 0.5 + 0.5;
			splane.z = shadow_len * omni_lights[idx].light_pos_inv_radius.w;

			splane.xy = clamp_rect.xy + splane.xy * clamp_rect.zw;
			omni_shadow_coords = vec4(splane, 1.0);
#if defined(SHADOW_MODE_PCSS)
			vec2 omni_uv_per_rad = clamp_rect.zw * 0.25;
			float omni_ang_denom = max(shadow_len, 0.25);
			vec2 omni_search_uv = omni_uv_per_rad * (0.18 * omni_blur / omni_ang_denom);
			vec2 omni_penumbra_uv = omni_uv_per_rad * (0.12 * omni_blur / omni_ang_denom);
			shadow = sample_shadow_pcss(shadow_atlas, shadow_atlas_pixel_size, splane.xy, splane.z, clamp_rect, omni_blur, omni_search_uv, omni_penumbra_uv, 1, omni_lights[idx].shadow_extra_params.z, omni_lights[idx].shadow_extra_params.w);
#else
			shadow = sample_shadow(shadow_atlas, shadow_atlas_pixel_size, splane.xy, splane.z, clamp_rect, omni_blur, omni_lights[idx].shadow_extra_params.z, omni_lights[idx].shadow_extra_params.w);
#endif

			// Bypass shadow darkening in cube corners outside the dual-paraboloid mapping range.
			shadow = mix(shadow, 1.0, smoothstep(0.98, 1.0, splane.z) * omni_is_square);

#ifdef USE_CONTACT_SHADOWS //ubershader-runtime

			if (shadow > 0.01 && omni_lights[idx].shadow_color_contact.a > 0.0) {
				float contact_shadow = contact_shadow_compute(vertex, normal, normalize(light_rel_vec), min(light_length, omni_lights[idx].shadow_color_contact.a));
				shadow = min(shadow, contact_shadow);
			}
#endif //ubershader-runtime
		}
		light_attenuation *= mix(omni_lights[idx].shadow_color_contact.rgb, vec3(1.0), shadow);
	}
#endif //USE_SHADOW //ubershader-runtime
#endif //SHADOWS_DISABLED
    current_shadow_attenuation = vec3(shadow);
    current_distance_attenuation = vec3(omni_attenuation);
	current_light_type = LIGHT_OMNI;
	current_shadow_coords = omni_shadow_coords;
	current_pssm_offset = vec4(0.0);

	vec3 light_color = omni_lights[idx].light_color_energy.rgb;
	bool omni_proj_only = (!omni_proj_disabled) && (omni_lights[idx].light_projector_extra.w > 0.5);

	if (!omni_proj_disabled && has_omni_proj) {
		vec3 tinted_light = light_color * omni_proj_sample.rgb;
		light_color = mix(omni_lights[idx].light_projector_color.rgb, tinted_light, omni_proj_sample.a);
	}

	if (omni_proj_only) {
		diffuse_light += light_color * albedo;
#ifdef USE_MULTIPLE_RENDER_TARGETS
		unshadowed_diffuse_light += light_color * albedo;
#endif
		return;
	}

	light_compute(normal, normalize(light_rel_vec), eye_vec, binormal, tangent, light_color, light_attenuation, albedo, transmission, omni_lights[idx].light_params.z * p_blob_intensity, roughness, metallic, specular, rim * omni_attenuation, rim_tint, clearcoat, clearcoat_gloss, anisotropy, diffuse_light, specular_light, alpha);
#endif // !IS_UBERSHADER
}

void light_process_spot(int idx, vec3 vertex, vec3 eye_vec, vec3 normal, vec3 binormal, vec3 tangent, vec3 albedo, vec3 transmission, float roughness, float metallic, float specular, float rim, float rim_tint, float clearcoat, float clearcoat_gloss, float anisotropy, float p_blob_intensity, inout vec3 diffuse_light, inout vec3 specular_light, inout float alpha) {
#if !defined(IS_UBERSHADER)
	int shape_flags = int(spot_lights[idx].shadow_extra_params.y + 0.5);
	float is_square = float(shape_flags & 1);
	float is_tube = float((shape_flags >> 1) & 1);

	vec3 light_rel_vec = spot_lights[idx].light_pos_inv_radius.xyz - vertex;
	vec3 local_light_rel_vec = -(spot_lights[idx].light_inverse_matrix * vec4(vertex, 1.0)).xyz;
	vec3 L = -local_light_rel_vec;

	if (is_tube > 0.5 && L.z >= -0.0001) return;

	float light_length = mix(length(local_light_rel_vec), max(-L.z, 0.0), is_tube);
	float normalized_distance = light_length * spot_lights[idx].light_pos_inv_radius.w;
	float spot_attenuation;
	if (normalized_distance < 1.0) {
#ifdef USE_PHYSICAL_LIGHT_ATTENUATION
		spot_attenuation = get_omni_attenuation(light_length, spot_lights[idx].light_pos_inv_radius.w, spot_lights[idx].light_direction_attenuation.w);
#else
		spot_attenuation = pow(1.0 - normalized_distance, spot_lights[idx].light_direction_attenuation.w);
#endif
	} else {
		spot_attenuation = 0.0;
	}

	if (spot_attenuation <= 0.0001) return;

	// Spot cone / tube angular attenuation
	vec3 spot_dir = vec3(0.0, 0.0, -1.0);
	float spot_cutoff = spot_lights[idx].light_params.y;
	float tan_angle = sqrt(max(0.0, 1.0 - spot_cutoff * spot_cutoff)) / max(0.001, spot_cutoff);

	float spot_rim_circ = 1.0;
	float spot_rim_sq = 1.0;
	if (L.z < -0.0001) {
		if (is_tube > 0.5) {
			vec2 uv = L.xy / max(0.0001, tan_angle);
			spot_rim_circ = clamp(dot(uv, uv), 0.0001, 1.0);
			if (max(abs(uv.x), abs(uv.y)) <= 1.0) {
				vec2 uv2 = uv * uv;
				spot_rim_sq = max(0.0001, uv2.x + uv2.y - uv2.x * uv2.y);
			}
		} else {
			float scos_circ = max(dot(normalize(L), spot_dir), spot_cutoff);
			spot_rim_circ = max(0.0001, (1.0 - scos_circ) / (1.0 - spot_cutoff));

			vec2 uv = L.xy / (-L.z * tan_angle);
			if (max(abs(uv.x), abs(uv.y)) <= 1.0) {
				vec2 uv2 = uv * uv;
				spot_rim_sq = max(0.0001, uv2.x + uv2.y - uv2.x * uv2.y);
			}
		}
	}

	float spot_rim = mix(spot_rim_circ, spot_rim_sq, is_square);
	spot_attenuation *= 1.0 - pow(spot_rim, spot_lights[idx].light_params.x);
	if (spot_attenuation <= 0.0001) return;
	vec3 light_attenuation = vec3(spot_attenuation);

	int spot_tex_layer = int(spot_lights[idx].light_projector_params.y + 0.5);
	int spot_proj_flags = int(spot_lights[idx].light_projector_params.z + 0.5);
	bool spot_proj_blur_map = (spot_proj_flags & 1) != 0;
	bool spot_proj_disabled = (spot_proj_flags & 2) != 0;
	bool spot_proj_invert_blur = (spot_proj_flags & 4) != 0;
	bool spot_proj_only = (!spot_proj_disabled) && (spot_lights[idx].light_projector_extra.w > 0.5);

	float spot_proj_mask = 1.0;
	vec4 spot_proj_sample = vec4(1.0);
	bool has_spot_proj = false;
	bool spot_in_bounds = false;

	if (spot_lights[idx].light_projector_params.y >= -0.5) {
		has_spot_proj = true;
		float dist_z = local_light_rel_vec.z;
		if (dist_z > 0.001) {
			float spot_cutoff_v = spot_lights[idx].light_params.y;
			float tan_angle = max(0.001, sqrt(max(0.0, 1.0 - spot_cutoff_v * spot_cutoff_v)) / max(0.001, spot_cutoff_v));
			vec2 proj_coords = vec2(-local_light_rel_vec.x, -local_light_rel_vec.y) / (mix(dist_z, 1.0, is_tube) * tan_angle);
			vec2 tex_uv = proj_coords * 0.5 + 0.5;
			tex_uv = transform_projector_uv(tex_uv, spot_lights[idx].light_projector_uv_xform.xy, spot_lights[idx].light_projector_uv_xform.zw, spot_lights[idx].light_projector_extra.x);
			bool repeat = spot_lights[idx].light_projector_extra.z > 0.5;
			if (repeat) {
				tex_uv = fract(tex_uv);
			}
			spot_in_bounds = repeat || (tex_uv.x >= 0.0 && tex_uv.x <= 1.0 && tex_uv.y >= 0.0 && tex_uv.y <= 1.0);
			if (spot_in_bounds) {
				float spot_max_lod = log2(float(max(textureSize(projector_array, 0).x, 1)));
				float spot_base_lod = spot_lights[idx].light_projector_extra.y;
				float spot_lod = mix(spot_base_lod, max(spot_base_lod, spot_max_lod), clamp(normalized_distance * spot_lights[idx].light_projector_color.a, 0.0, 1.0));
				spot_proj_sample = texture_projector_bicubic(projector_array, tex_uv, float(spot_tex_layer), spot_lod);
				spot_proj_mask = dot(spot_proj_sample.rgb, vec3(0.299, 0.587, 0.114));
			}
		}
	}

#if defined(SHADOW_MODE_PCSS)
	float spot_blur = spot_lights[idx].shadow_extra_params.x;
#else
	float spot_blur = spot_lights[idx].shadow_extra_params.x * 2.0;
#endif
	if (spot_proj_blur_map && has_spot_proj) {
		float blur_val = spot_in_bounds ? spot_proj_mask : 0.0;
		if (spot_proj_invert_blur) {
			blur_val = 1.0 - blur_val;
		}
		spot_blur *= blur_val;
	}

    float shadow = 1.0;
	vec4 spot_shadow_coords = vec4(0.0);
	vec3 light_dir_to_src = normalize(mix(normalize(light_rel_vec), -spot_lights[idx].light_direction_attenuation.xyz, is_tube));

#if !defined(SHADOWS_DISABLED)
#ifdef USE_SHADOW //ubershader-runtime

	if (spot_lights[idx].light_params.w > 0.5) {
#if defined(SHADOW_MODE_PCSS)
		if (use_rt_shadows) {
			int rts_slot = int(spot_lights[idx].light_projector_params.x + 0.5);
			shadow = sample_rts_local(rts_slot, -vertex.z);
		} else
#endif
		{
			// there is a shadowmap
			float NdotL_spot = max(dot(normal, light_dir_to_src), 0.0);
			float slope_factor_spot = clamp(1.0 - NdotL_spot, 0.0, 1.0);
			vec3 spot_shadow_vertex = vertex + normal * (0.02 * slope_factor_spot);

			highp vec4 splane = (spot_lights[idx].shadow_matrix * vec4(spot_shadow_vertex, 1.0));
			splane.xyz /= splane.w;
			spot_shadow_coords = vec4(splane.xyz, 1.0);

#if defined(SHADOW_MODE_PCSS)
			float spot_dist_z = mix(max(local_light_rel_vec.z, 0.05), 1.0, is_tube);
			float spot_cutoff_s = spot_lights[idx].light_params.y;
			float spot_tan_s = max(0.001, sqrt(max(0.0, 1.0 - spot_cutoff_s * spot_cutoff_s)) / max(0.001, spot_cutoff_s));
			vec2 spot_uv_per_meter = spot_lights[idx].light_clamp.zw / (2.0 * spot_dist_z * spot_tan_s);
			vec2 spot_search_uv = spot_uv_per_meter * (0.18 * spot_blur);
			vec2 spot_penumbra_uv = spot_uv_per_meter * (0.12 * spot_blur);
			int pcss_depth_mode = (is_tube > 0.5) ? 0 : 2;
			shadow = sample_shadow_pcss(shadow_atlas, shadow_atlas_pixel_size, splane.xy, splane.z, spot_lights[idx].light_clamp, spot_blur, spot_search_uv, spot_penumbra_uv, pcss_depth_mode, spot_lights[idx].shadow_extra_params.z, spot_lights[idx].shadow_extra_params.w);
#else
			shadow = sample_shadow(shadow_atlas, shadow_atlas_pixel_size, splane.xy, splane.z, spot_lights[idx].light_clamp, spot_blur, spot_lights[idx].shadow_extra_params.z, spot_lights[idx].shadow_extra_params.w);
#endif

#ifdef USE_CONTACT_SHADOWS //ubershader-runtime
			if (shadow > 0.01 && spot_lights[idx].shadow_color_contact.a > 0.0) {
				float contact_shadow = contact_shadow_compute(vertex, normal, light_dir_to_src, min(light_length, spot_lights[idx].shadow_color_contact.a));
				shadow = min(shadow, contact_shadow);
			}
#endif //ubershader-runtime
		}
		light_attenuation *= mix(spot_lights[idx].shadow_color_contact.rgb, vec3(1.0), shadow);
	}
#endif //USE_SHADOW //ubershader-runtime
#endif //SHADOWS_DISABLED

    current_shadow_attenuation = vec3(shadow);
    current_distance_attenuation = vec3(spot_attenuation);
	current_light_type = LIGHT_SPOT;
	current_shadow_coords = spot_shadow_coords;
	current_pssm_offset = vec4(0.0);

	vec3 light_color = spot_lights[idx].light_color_energy.rgb;

	if (!spot_proj_disabled && has_spot_proj) {
		if (spot_in_bounds) {
			vec3 tinted_light = light_color * spot_proj_sample.rgb;
			light_color = mix(spot_lights[idx].light_projector_color.rgb, tinted_light, spot_proj_sample.a);
		} else {
			light_color = spot_lights[idx].light_projector_color.rgb;
		}
	}

	if (spot_proj_only) {
		diffuse_light += light_color * albedo;
#ifdef USE_MULTIPLE_RENDER_TARGETS
		unshadowed_diffuse_light += light_color * albedo;
#endif
		return;
	}

	light_compute(normal, light_dir_to_src, eye_vec, binormal, tangent, light_color, light_attenuation, albedo, transmission, spot_lights[idx].light_params.z * p_blob_intensity, roughness, metallic, specular, rim * spot_attenuation, rim_tint, clearcoat, clearcoat_gloss, anisotropy, diffuse_light, specular_light, alpha);
#endif // !IS_UBERSHADER
}

void reflection_process(int idx, vec3 vertex, vec3 normal, vec3 binormal, vec3 tangent, float roughness, float anisotropy, vec3 ambient, vec3 skybox, inout highp vec4 reflection_accum, inout highp vec4 ambient_accum) {
	vec3 ref_vec = normalize(reflect(vertex, normal));
	vec3 local_pos = (reflections[idx].local_matrix * vec4(vertex, 1.0)).xyz;
	vec3 box_extents = reflections[idx].box_extents.xyz;

	if (any(greaterThan(abs(local_pos), box_extents))) { //out of the reflection box
		return;
	}

	vec3 inner_pos = abs(local_pos / box_extents);
	float blend = max(inner_pos.x, max(inner_pos.y, inner_pos.z));
	//make blend more rounded
	blend = mix(length(inner_pos), blend, blend);
	blend *= blend;
	blend = max(0.0, 1.0 - blend);

	if (reflections[idx].params.x > 0.0) { // compute reflection

		vec3 local_ref_vec = (reflections[idx].local_matrix * vec4(ref_vec, 0.0)).xyz;

		if (reflections[idx].params.w > 0.5) { //box project

			vec3 nrdir = normalize(local_ref_vec);
			vec3 rbmax = (box_extents - local_pos) / nrdir;
			vec3 rbmin = (-box_extents - local_pos) / nrdir;

			vec3 rbminmax = mix(rbmin, rbmax, greaterThan(nrdir, vec3(0.0, 0.0, 0.0)));

			float fa = min(min(rbminmax.x, rbminmax.y), rbminmax.z);
			vec3 posonbox = local_pos + nrdir * fa;
			local_ref_vec = posonbox - reflections[idx].box_offset.xyz;
		}

		vec4 clamp_rect = reflections[idx].atlas_clamp;
		vec3 norm = normalize(local_ref_vec);
		norm.xy /= 1.0 + abs(norm.z);
		norm.xy = norm.xy * vec2(0.5, 0.25) + vec2(0.5, 0.25);
		if (norm.z > 0.0) {
			norm.y = 0.5 - norm.y + 0.5;
		}

		vec2 atlas_uv = norm.xy * clamp_rect.zw + clamp_rect.xy;
		atlas_uv = clamp(atlas_uv, clamp_rect.xy, clamp_rect.xy + clamp_rect.zw);

		highp vec4 reflection;
		reflection.rgb = textureLod(reflection_atlas, atlas_uv, roughness * 5.0).rgb;

		if (reflections[idx].params.z < 0.5) {
			reflection.rgb = mix(skybox, reflection.rgb, blend);
		}
		reflection.rgb *= reflections[idx].params.x;
		reflection.a = blend;
		reflection.rgb *= reflection.a;

		reflection_accum += reflection;
	}
#ifndef USE_LIGHTMAP //ubershader-runtime
#ifndef USE_LIGHTMAP_CAPTURE //ubershader-runtime
	if (reflections[idx].ambient.a > 0.0) { //compute ambient using skybox

		vec3 local_amb_vec = (reflections[idx].local_matrix * vec4(normal, 0.0)).xyz;

		vec3 splane = normalize(local_amb_vec);
		vec4 clamp_rect = reflections[idx].atlas_clamp;

		splane.z *= -1.0;
		if (splane.z >= 0.0) {
			splane.z += 1.0;
			clamp_rect.y += clamp_rect.w;
		} else {
			splane.z = 1.0 - splane.z;
			splane.y = -splane.y;
		}

		splane.xy /= splane.z;
		splane.xy = splane.xy * 0.5 + 0.5;

		splane.xy = splane.xy * clamp_rect.zw + clamp_rect.xy;
		splane.xy = clamp(splane.xy, clamp_rect.xy, clamp_rect.xy + clamp_rect.zw);

		highp vec4 ambient_out;
		ambient_out.a = blend;
		ambient_out.rgb = textureLod(reflection_atlas, splane.xy, 5.0).rgb;
		ambient_out.rgb = mix(reflections[idx].ambient.rgb, ambient_out.rgb, reflections[idx].ambient.a);
		if (reflections[idx].params.z < 0.5) {
			ambient_out.rgb = mix(ambient, ambient_out.rgb, blend);
		}

		ambient_out.rgb *= ambient_out.a;
		ambient_accum += ambient_out;
	} else {
		highp vec4 ambient_out;
		ambient_out.a = blend;
		ambient_out.rgb = reflections[idx].ambient.rgb;
		if (reflections[idx].params.z < 0.5) {
			ambient_out.rgb = mix(ambient, ambient_out.rgb, blend);
		}
		ambient_out.rgb *= ambient_out.a;
		ambient_accum += ambient_out;
	}
#endif //ubershader-runtime
#endif //ubershader-runtime
}

#ifdef USE_LIGHTMAP //ubershader-skip
#ifdef USE_LIGHTMAP_LAYERED //ubershader-skip
uniform mediump sampler2DArray lightmap_array; //texunit:-11
uniform int lightmap_layer;
#else //ubershader-skip
uniform mediump sampler2D lightmap; //texunit:-10
#endif //ubershader-skip

uniform mediump float lightmap_energy;

#ifdef USE_LIGHTMAP_FILTER_BICUBIC
uniform vec2 lightmap_texture_size;

// w0, w1, w2, and w3 are the four cubic B-spline basis functions
float w0(float a) {
	return (1.0 / 6.0) * (a * (a * (-a + 3.0) - 3.0) + 1.0);
}

float w1(float a) {
	return (1.0 / 6.0) * (a * a * (3.0 * a - 6.0) + 4.0);
}

float w2(float a) {
	return (1.0 / 6.0) * (a * (a * (-3.0 * a + 3.0) + 3.0) + 1.0);
}

float w3(float a) {
	return (1.0 / 6.0) * (a * a * a);
}

// g0 and g1 are the two amplitude functions
float g0(float a) {
	return w0(a) + w1(a);
}

float g1(float a) {
	return w2(a) + w3(a);
}

// h0 and h1 are the two offset functions
float h0(float a) {
	return -1.0 + w1(a) / (w0(a) + w1(a));
}

float h1(float a) {
	return 1.0 + w3(a) / (w2(a) + w3(a));
}

vec4 texture_bicubic(sampler2D tex, vec2 uv) {
	vec2 texel_size = vec2(1.0) / lightmap_texture_size;

	uv = uv * lightmap_texture_size + vec2(0.5);

	vec2 iuv = floor(uv);
	vec2 fuv = fract(uv);

	float g0x = g0(fuv.x);
	float g1x = g1(fuv.x);
	float h0x = h0(fuv.x);
	float h1x = h1(fuv.x);
	float h0y = h0(fuv.y);
	float h1y = h1(fuv.y);

	vec2 p0 = (vec2(iuv.x + h0x, iuv.y + h0y) - vec2(0.5)) * texel_size;
	vec2 p1 = (vec2(iuv.x + h1x, iuv.y + h0y) - vec2(0.5)) * texel_size;
	vec2 p2 = (vec2(iuv.x + h0x, iuv.y + h1y) - vec2(0.5)) * texel_size;
	vec2 p3 = (vec2(iuv.x + h1x, iuv.y + h1y) - vec2(0.5)) * texel_size;

	return (g0(fuv.y) * (g0x * texture(tex, p0) + g1x * texture(tex, p1))) +
			(g1(fuv.y) * (g0x * texture(tex, p2) + g1x * texture(tex, p3)));
}

vec4 textureArray_bicubic(sampler2DArray tex, vec3 uv) {
	vec2 texel_size = vec2(1.0) / lightmap_texture_size;

	uv.xy = uv.xy * lightmap_texture_size + vec2(0.5);

	vec2 iuv = floor(uv.xy);
	vec2 fuv = fract(uv.xy);

	float g0x = g0(fuv.x);
	float g1x = g1(fuv.x);
	float h0x = h0(fuv.x);
	float h1x = h1(fuv.x);
	float h0y = h0(fuv.y);
	float h1y = h1(fuv.y);

	vec2 p0 = (vec2(iuv.x + h0x, iuv.y + h0y) - vec2(0.5)) * texel_size;
	vec2 p1 = (vec2(iuv.x + h1x, iuv.y + h0y) - vec2(0.5)) * texel_size;
	vec2 p2 = (vec2(iuv.x + h0x, iuv.y + h1y) - vec2(0.5)) * texel_size;
	vec2 p3 = (vec2(iuv.x + h1x, iuv.y + h1y) - vec2(0.5)) * texel_size;

	return (g0(fuv.y) * (g0x * texture(tex, vec3(p0, uv.z)) + g1x * texture(tex, vec3(p1, uv.z)))) +
			(g1(fuv.y) * (g0x * texture(tex, vec3(p2, uv.z)) + g1x * texture(tex, vec3(p3, uv.z))));
}

#define LIGHTMAP_TEXTURE_SAMPLE(m_tex, m_uv) texture_bicubic(m_tex, m_uv)
#define LIGHTMAP_TEXTURE_LAYERED_SAMPLE(m_tex, m_uv) textureArray_bicubic(m_tex, m_uv)

#else //!USE_LIGHTMAP_FILTER_BICUBIC
#define LIGHTMAP_TEXTURE_SAMPLE(m_tex, m_uv) texture(m_tex, m_uv)
#define LIGHTMAP_TEXTURE_LAYERED_SAMPLE(m_tex, m_uv) texture(m_tex, m_uv)

#endif //USE_LIGHTMAP_FILTER_BICUBIC
#endif //ubershader-skip

#ifdef USE_LIGHTMAP_CAPTURE //ubershader-skip
uniform mediump vec4[12] lightmap_captures;
#endif //ubershader-skip

#ifdef USE_GI_PROBES //ubershader-skip

uniform mediump sampler3D gi_probe1; //texunit:-10
uniform highp mat4 gi_probe_xform1;
uniform highp vec3 gi_probe_bounds1;
uniform highp vec3 gi_probe_cell_size1;
uniform highp float gi_probe_multiplier1;
uniform highp float gi_probe_bias1;
uniform highp float gi_probe_normal_bias1;
uniform bool gi_probe_blend_ambient1;

// #if !defined(UBERSHADER_COMPAT)
// uniform mediump sampler3D gi_probe2; //texunit:-11
// #else
// uniform mediump sampler3D gi_probe2_uber; //texunit:-13
// #define gi_probe2 gi_probe2_uber
// #endif
// uniform highp mat4 gi_probe_xform2;
// uniform highp vec3 gi_probe_bounds2;
// uniform highp vec3 gi_probe_cell_size2;
// uniform highp float gi_probe_multiplier2;
// uniform highp float gi_probe_bias2;
// uniform highp float gi_probe_normal_bias2;
// uniform bool gi_probe2_enabled;
// uniform bool gi_probe_blend_ambient2;

vec3 voxel_cone_trace(mediump sampler3D probe, vec3 cell_size, vec3 pos, vec3 ambient, bool blend_ambient, vec3 direction, float tan_half_angle, float max_distance, float p_bias) {
	float dist = p_bias; //1.0; //dot(direction,mix(vec3(-1.0),vec3(1.0),greaterThan(direction,vec3(0.0))))*2.0;
	float alpha = 0.0;
	vec3 color = vec3(0.0);

	while (dist < max_distance && alpha < 0.95) {
		float diameter = max(1.0, 2.0 * tan_half_angle * dist);
		vec4 scolor = textureLod(probe, (pos + dist * direction) * cell_size, log2(diameter));
		float a = (1.0 - alpha);
		color += scolor.rgb * a;
		alpha += a * scolor.a;
		dist += diameter * 0.5;
	}

	if (blend_ambient) {
		color.rgb = mix(ambient, color.rgb, min(1.0, alpha / 0.95));
	}

	return color;
}

void gi_probe_compute(mediump sampler3D probe, mat4 probe_xform, vec3 bounds, vec3 cell_size, vec3 pos, vec3 ambient, vec3 environment, bool blend_ambient, float multiplier, mat3 normal_mtx, vec3 ref_vec, float roughness, float p_bias, float p_normal_bias, inout vec4 out_spec, inout vec4 out_diff) {
	vec3 probe_pos = (probe_xform * vec4(pos, 1.0)).xyz;
	vec3 ref_pos = (probe_xform * vec4(pos + ref_vec, 1.0)).xyz;
	ref_vec = normalize(ref_pos - probe_pos);

	probe_pos += (probe_xform * vec4(normal_mtx[2], 0.0)).xyz * p_normal_bias;

	/*	out_diff.rgb = voxel_cone_trace(probe,cell_size,probe_pos,normalize((probe_xform * vec4(ref_vec,0.0)).xyz),0.0 ,100.0);
	out_diff.a = 1.0;
	return;*/
	//out_diff = vec4(textureLod(probe,probe_pos*cell_size,3.0).rgb,1.0);
	//return;

	//this causes corrupted pixels, i have no idea why..
	if (any(bvec2(any(lessThan(probe_pos, vec3(0.0))), any(greaterThan(probe_pos, bounds))))) {
		return;
	}

	vec3 blendv = abs(probe_pos / bounds * 2.0 - 1.0);
	float blend = clamp(1.0 - max(blendv.x, max(blendv.y, blendv.z)), 0.0, 1.0);
	//float blend=1.0;

	float max_distance = length(bounds);

	//radiance
#ifdef VCT_QUALITY_HIGH

#define MAX_CONE_DIRS 6
	vec3 cone_dirs[MAX_CONE_DIRS] = vec3[](
			vec3(0.0, 0.0, 1.0),
			vec3(0.866025, 0.0, 0.5),
			vec3(0.267617, 0.823639, 0.5),
			vec3(-0.700629, 0.509037, 0.5),
			vec3(-0.700629, -0.509037, 0.5),
			vec3(0.267617, -0.823639, 0.5));

	float cone_weights[MAX_CONE_DIRS] = float[](0.25, 0.15, 0.15, 0.15, 0.15, 0.15);
	float cone_angle_tan = 0.577;
	float min_ref_tan = 0.0;
#else

#define MAX_CONE_DIRS 4

	vec3 cone_dirs[MAX_CONE_DIRS] = vec3[](
			vec3(0.707107, 0.0, 0.707107),
			vec3(0.0, 0.707107, 0.707107),
			vec3(-0.707107, 0.0, 0.707107),
			vec3(0.0, -0.707107, 0.707107));

	float cone_weights[MAX_CONE_DIRS] = float[](0.25, 0.25, 0.25, 0.25);
	float cone_angle_tan = 0.98269;
	max_distance *= 0.5;
	float min_ref_tan = 0.2;

#endif
	vec3 light = vec3(0.0);
	for (int i = 0; i < MAX_CONE_DIRS; i++) {
		vec3 dir = normalize((probe_xform * vec4(pos + normal_mtx * cone_dirs[i], 1.0)).xyz - probe_pos);
		light += cone_weights[i] * voxel_cone_trace(probe, cell_size, probe_pos, ambient, blend_ambient, dir, cone_angle_tan, max_distance, p_bias);
	}

	light *= multiplier;

	out_diff += vec4(light * blend, blend);

	//irradiance

	vec3 irr_light = voxel_cone_trace(probe, cell_size, probe_pos, environment, blend_ambient, ref_vec, max(min_ref_tan, tan(roughness * 0.5 * M_PI * 0.99)), max_distance, p_bias);

	irr_light *= multiplier;
	//irr_light=vec3(0.0);

	out_spec += vec4(irr_light * blend, blend);
}

void gi_probes_compute(vec3 pos, vec3 normal, float roughness, inout vec3 out_specular, inout vec3 out_ambient) {
	roughness = roughness * roughness;

	vec3 ref_vec = normalize(reflect(normalize(pos), normal));

	//find arbitrary tangent and bitangent, then build a matrix
	vec3 v0 = abs(normal.z) < 0.999 ? vec3(0.0, 0.0, 1.0) : vec3(0.0, 1.0, 0.0);
	vec3 tangent = normalize(cross(v0, normal));
	vec3 bitangent = normalize(cross(tangent, normal));
	mat3 normal_mat = mat3(tangent, bitangent, normal);

	vec4 diff_accum = vec4(0.0);
	vec4 spec_accum = vec4(0.0);

	vec3 ambient = out_ambient;
	out_ambient = vec3(0.0);

	vec3 environment = out_specular;

	out_specular = vec3(0.0);

	gi_probe_compute(gi_probe1, gi_probe_xform1, gi_probe_bounds1, gi_probe_cell_size1, pos, ambient, environment, gi_probe_blend_ambient1, gi_probe_multiplier1, normal_mat, ref_vec, roughness, gi_probe_bias1, gi_probe_normal_bias1, spec_accum, diff_accum);

// 	if (gi_probe2_enabled) {
// 		gi_probe_compute(gi_probe2, gi_probe_xform2, gi_probe_bounds2, gi_probe_cell_size2, pos, ambient, environment, gi_probe_blend_ambient2, gi_probe_multiplier2, normal_mat, ref_vec, roughness, gi_probe_bias2, gi_probe_normal_bias2, spec_accum, diff_accum);
// 	}

	if (diff_accum.a > 0.0) {
		diff_accum.rgb /= diff_accum.a;
	}

	if (spec_accum.a > 0.0) {
		spec_accum.rgb /= spec_accum.a;
	}

	out_specular += spec_accum.rgb;
	out_ambient += diff_accum.rgb;
}

#endif //ubershader-skip

void main() {
#ifdef RENDER_DEPTH_DUAL_PARABOLOID //ubershader-runtime

	if (dp_clip > 0.0)
		discard;
#endif //ubershader-runtime

	//lay out everything, whatever is unused is optimized away anyway
	highp vec3 vertex = vertex_interp;
	vec3 view = -normalize(vertex_interp);
	vec3 albedo = vec3(1.0);
	vec3 transmission = vec3(0.0);
	float metallic = 0.0;
	float specular = 0.5;
	vec3 emission = vec3(0.0);
	float roughness = 1.0;
	float rim = 0.0;
	float rim_tint = 0.0;
	float clearcoat = 0.0;
	float clearcoat_gloss = 0.0;
	float anisotropy = 0.0;
	vec2 anisotropy_flow = vec2(1.0, 0.0);

#if defined(ENABLE_AO)
	float ao = 1.0;
	float ao_light_affect = 0.0;
#endif

	float alpha = 1.0;
	custom_pass_data = vec4(0.0);

#if defined(ALPHA_SCISSOR_USED)
	float alpha_scissor = 0.5;
#endif

#if defined(ENABLE_TANGENT_INTERP) || defined(ENABLE_NORMALMAP) || defined(LIGHT_USE_ANISOTROPY)
	vec3 binormal = normalize(binormal_interp);
	vec3 tangent = normalize(tangent_interp);
#else
	vec3 binormal = vec3(0.0);
	vec3 tangent = vec3(0.0);
#endif
	vec3 normal = normalize(normal_interp);

#if defined(DO_SIDE_CHECK)
	if (!gl_FrontFacing) {
		normal = -normal;
	}
#endif

#if defined(ENABLE_UV_INTERP)
	vec2 uv = uv_interp;
#endif

#if defined(ENABLE_UV2_INTERP)
	vec2 uv2 = uv2_interp;
#else
#ifdef USE_LIGHTMAP //ubershader-skip
	vec2 uv2 = uv2_interp;
#endif //ubershader-skip
#endif

#if defined(ENABLE_COLOR_INTERP)
	vec4 color = color_interp;
#endif

#if defined(ENABLE_NORMALMAP)

	vec3 normalmap = vec3(0.5);
#endif

	float normaldepth = 1.0;

//#if defined(SCREEN_UV_USED)
//	vec2 screen_uv = gl_FragCoord.xy * screen_pixel_size;
//#endif

#if defined(ENABLE_SSS)
	float sss_strength = 0.0;
#endif

#ifdef USE_BLOB_SHADOWS
	float blob_shadow_total = blob_shadows_multi_shadow(blob_pixel_world_pos);
#else
	// Prevent shader compilation failure when we try to use "BLOB_SHADOW" builtin when blob shadows are off.
	float blob_shadow_total = 1.0;
#endif

	{
		/* clang-format off */

FRAGMENT_SHADER_CODE

		/* clang-format on */
	}

#if !defined(USE_SHADOW_TO_OPACITY)

#if defined(ALPHA_SCISSOR_USED)
	if (alpha < alpha_scissor) {
		discard;
	}
#endif // ALPHA_SCISSOR_USED

#ifdef USE_OPAQUE_PREPASS //ubershader-runtime
#if !defined(ALPHA_SCISSOR_USED)

	if (alpha < opaque_prepass_threshold) {
		discard;
	}

#endif // not ALPHA_SCISSOR_USED
#endif // USE_OPAQUE_PREPASS //ubershader-runtime

#endif // !USE_SHADOW_TO_OPACITY

#if defined(ENABLE_NORMALMAP)

	normalmap.xy = normalmap.xy * 2.0 - 1.0;
	normalmap.z = sqrt(max(0.0, 1.0 - dot(normalmap.xy, normalmap.xy))); //always ignore Z, as it can be RG packed, Z may be pos/neg, etc.

	normal = normalize(mix(normal, tangent * normalmap.x + binormal * normalmap.y + normal * normalmap.z, normaldepth));

#endif

#if defined(LIGHT_USE_ANISOTROPY)

	if (anisotropy > 0.01) {
		//rotation matrix
		mat3 rot = mat3(tangent, binormal, normal);
		//make local to space
		tangent = normalize(rot * vec3(anisotropy_flow.x, anisotropy_flow.y, 0.0));
		binormal = normalize(rot * vec3(-anisotropy_flow.y, anisotropy_flow.x, 0.0));
	}

#endif

	/////////////////////// LIGHTING //////////////////////////////

	//apply energy conservation

	vec3 specular_light;
	vec3 diffuse_light;
#ifdef USE_VERTEX_LIGHTING //ubershader-runtime

	specular_light = specular_light_interp.rgb;
	diffuse_light = diffuse_light_interp.rgb;
#else //ubershader-runtime

	specular_light = vec3(0.0, 0.0, 0.0);
	diffuse_light = vec3(0.0, 0.0, 0.0);

#endif //ubershader-runtime

	vec3 ambient_light = vec3(0.0);
	vec3 env_reflection_light = vec3(0.0, 0.0, 0.0);

#if !defined(IS_UBERSHADER)
	vec3 eye_vec = view;

	// IBL precalculations
	float ndotv = clamp(dot(normal, eye_vec), 0.0, 1.0);
	vec3 f0 = F0(metallic, specular, albedo);
	vec3 F = f0 + (max(vec3(1.0 - roughness), f0) - f0) * pow(1.0 - ndotv, 5.0);

#ifdef USE_RADIANCE_MAP //ubershader-runtime

#if defined(AMBIENT_LIGHT_DISABLED)
	ambient_light = vec3(0.0, 0.0, 0.0);
#else
	{ //read radiance from dual paraboloid
		vec3 ref_vec = reflect(-eye_vec, normal);
		float horizon = min(1.0 + dot(ref_vec, normal), 1.0);
		ref_vec = normalize((radiance_inverse_xform * vec4(ref_vec, 0.0)).xyz);
		vec3 radiance;
#ifdef USE_RADIANCE_MAP_ARRAY //ubershader-runtime
		radiance = textureDualParaboloidArray(radiance_map_array, ref_vec, roughness) * bg_energy;
#else //ubershader-runtime
		radiance = textureDualParaboloid(radiance_map, ref_vec, roughness) * bg_energy;
#endif //ubershader-runtime
		env_reflection_light = radiance;
		env_reflection_light *= horizon * horizon;
	}
#ifndef USE_LIGHTMAP //ubershader-runtime
	{
		vec3 norm = normal;
		norm = normalize((radiance_inverse_xform * vec4(norm, 0.0)).xyz);
		norm.xy /= 1.0 + abs(norm.z);
		norm.xy = norm.xy * vec2(0.5, 0.25) + vec2(0.5, 0.25);
		if (norm.z > 0.0001) {
			norm.y = 0.5 - norm.y + 0.5;
		}

		vec3 env_ambient = texture(irradiance_map, norm.xy).rgb * bg_energy;
		env_ambient *= 1.0 - F;

		ambient_light = mix(ambient_light_color.rgb, env_ambient, radiance_ambient_contribution);
	}
#endif //ubershader-runtime
#endif //AMBIENT_LIGHT_DISABLED

#else //ubershader-runtime

#if defined(AMBIENT_LIGHT_DISABLED)
	ambient_light = vec3(0.0, 0.0, 0.0);
#else
	ambient_light = ambient_light_color.rgb;
	env_reflection_light = bg_color.rgb * bg_energy;
#endif //AMBIENT_LIGHT_DISABLED

#endif //ubershader-runtime

	ambient_light *= ambient_energy;

	float specular_blob_intensity = 1.0;

#if defined(SPECULAR_TOON)
	specular_blob_intensity *= specular * 2.0;
#endif

#ifdef USE_GI_PROBES //ubershader-runtime
	gi_probes_compute(vertex, normal, roughness, env_reflection_light, ambient_light);

#endif //ubershader-runtime

	// Defined outside the lightmap block to make the ubershader approach work.
	vec4 lightmap_sample = vec4(1.0);

#ifdef USE_LIGHTMAP //ubershader-runtime
	// Also store the alpha channel as it's used for shadowmasking further below.
#ifdef USE_LIGHTMAP_LAYERED //ubershader-runtime
	lightmap_sample = LIGHTMAP_TEXTURE_LAYERED_SAMPLE(lightmap_array, vec3(uv2, float(lightmap_layer)));
#else //ubershader-runtime
	lightmap_sample = LIGHTMAP_TEXTURE_SAMPLE(lightmap, uv2);
#endif //ubershader-runtime
	ambient_light = lightmap_sample.rgb * lightmap_energy;
#endif //ubershader-runtime

#ifdef USE_LIGHTMAP_CAPTURE //ubershader-runtime
	{
		vec3 cone_dirs[12] = vec3[](
				vec3(0.0, 0.0, 1.0),
				vec3(0.866025, 0.0, 0.5),
				vec3(0.267617, 0.823639, 0.5),
				vec3(-0.700629, 0.509037, 0.5),
				vec3(-0.700629, -0.509037, 0.5),
				vec3(0.267617, -0.823639, 0.5),
				vec3(0.0, 0.0, -1.0),
				vec3(0.866025, 0.0, -0.5),
				vec3(0.267617, 0.823639, -0.5),
				vec3(-0.700629, 0.509037, -0.5),
				vec3(-0.700629, -0.509037, -0.5),
				vec3(0.267617, -0.823639, -0.5));

		vec3 local_normal = normalize(camera_matrix * vec4(normal, 0.0)).xyz;
		vec4 captured = vec4(0.0);
		float sum = 0.0;
		for (int i = 0; i < 12; i++) {
			float amount = max(0.0, dot(local_normal, cone_dirs[i])); //not correct, but creates a nice wrap around effect
			captured += lightmap_captures[i] * amount;
			sum += amount;
		}

		captured /= sum;

		// Alpha channel is used to indicate if dynamic objects keep the environment lighting
		if (lightmap_captures[0].a > 0.5) {
			ambient_light += captured.rgb;
		} else {
			ambient_light = captured.rgb;
		}
	}
#endif //ubershader-runtime

#ifdef USE_FORWARD_LIGHTING //ubershader-runtime

	highp vec4 reflection_accum = vec4(0.0, 0.0, 0.0, 0.0);
	highp vec4 ambient_accum = vec4(0.0, 0.0, 0.0, 0.0);
	for (int i = 0; i < reflection_count; i++) {
		reflection_process(reflection_indices[i], vertex, normal, binormal, tangent, roughness, anisotropy, ambient_light, env_reflection_light, reflection_accum, ambient_accum);
	}

	if (reflection_accum.a > 0.0) {
		specular_light += reflection_accum.rgb / reflection_accum.a;
	} else {
		specular_light += env_reflection_light;
	}
#ifndef USE_LIGHTMAP //ubershader-runtime
#ifndef USE_LIGHTMAP_CAPTURE //ubershader-runtime
	if (ambient_accum.a > 0.0) {
		ambient_light = ambient_accum.rgb / ambient_accum.a;
	}
#endif //ubershader-runtime
#endif //ubershader-runtime

#endif //ubershader-runtime

	{
#if defined(DIFFUSE_TOON)
		//simplify for toon, as
		specular_light *= specular * metallic * albedo * 2.0;
#else

		// scales the specular reflections, needs to be be computed before lighting happens,
		// but after environment, GI, and reflection probes are added
		// Environment brdf approximation (Lazarov 2013)
		// see https://www.unrealengine.com/en-US/blog/physically-based-shading-on-mobile
		const vec4 c0 = vec4(-1.0, -0.0275, -0.572, 0.022);
		const vec4 c1 = vec4(1.0, 0.0425, 1.04, -0.04);
		vec4 r = roughness * c0 + c1;
		float a004 = min(r.x * r.x, exp2(-9.28 * ndotv)) * r.x + r.y;
		vec2 env = vec2(-1.04, 1.04) * a004 + r.zw;
		specular_light *= env.x * F + env.y;
#endif
	}

#ifdef USE_MULTIPLE_RENDER_TARGETS
	unshadowed_specular_light = specular_light;
	unshadowed_diffuse_light = diffuse_light;
#endif


#ifdef USE_LIGHT_DIRECTIONAL //ubershader-runtime
	current_light_type = LIGHT_DIRECTIONAL;
	current_pssm_offset = shadow_split_offsets;
	current_shadow_coords = vec4(0.0);

	// No lightmaps, fallback to no shadows in the distance.
	vec3 light_attenuation = vec3(1.0);
	float shadow = 1.0;

	int dir_proj_flags = int(dir_projector_params3.w + 0.5);
	bool dir_proj_blur_map = (dir_proj_flags & 1) != 0;
	bool dir_proj_disabled = (dir_proj_flags & 2) != 0;
	bool dir_proj_invert_blur = (dir_proj_flags & 4) != 0;

	bool has_dir_proj = dir_projector_params1.y >= 0.0;
	vec4 dir_proj_sample = vec4(1.0);
	float dir_proj_mask = 1.0;
	bool dir_in_bounds = false;

	if (has_dir_proj) {
		int dir_tex_layer = int(dir_projector_params1.y + 0.5);
		vec2 dir_uv;
		if (dir_projector_params3.z > 0.5) {
			// Follow View: camera screen UV
			dir_uv = (position_interp.xy / position_interp.w) * 0.5 + 0.5;
		} else {
			// Sun Orthographic Projection:
			// Project down the sunlight's rays aligned with the sun node's orientation
			vec4 sun_local_pos = dir_projector_matrix * vec4(vertex, 1.0);
			dir_uv = sun_local_pos.xy;
		}
		dir_uv = transform_projector_uv(dir_uv, dir_projector_params2.xy, dir_projector_params2.zw, dir_projector_params3.x);
		if (dir_projector_params1.z > 0.5) {
			dir_uv = fract(dir_uv);
		}
		dir_in_bounds = dir_projector_params1.z > 0.5 || (dir_uv.x >= 0.0 && dir_uv.x <= 1.0 && dir_uv.y >= 0.0 && dir_uv.y <= 1.0);
		if (dir_in_bounds) {
			dir_proj_sample = texture_projector_bicubic(projector_array, dir_uv, float(dir_tex_layer), dir_projector_params3.y);
			dir_proj_mask = dot(dir_proj_sample.rgb, vec3(0.299, 0.587, 0.114));
		}
	}

	float dir_blur = shadow_blur;
	if (dir_proj_blur_map && has_dir_proj) {
		float blur_val = dir_in_bounds ? dir_proj_mask : 0.0;
		if (dir_proj_invert_blur) {
			blur_val = 1.0 - blur_val;
		}
		dir_blur *= blur_val;
	}

#ifdef USE_LIGHTMAP //ubershader-runtime
	// Take the DirectionalLight's shadow color into account for the shadowmask.
	// This applies even if the DirectionalLight shadow is disabled, which can be
	// done to improve performance by disabling shadows for dynamic objects only.
	light_attenuation = mix(shadow_color_contact.rgb, vec3(1.0), lightmap_sample.a);
#endif //ubershader-runtime

	float depth_z = -vertex.z;
#ifdef LIGHT_DIRECTIONAL_SHADOW //ubershader-runtime
#if defined(SHADOW_MODE_PCSS)
	if (use_rt_shadows) {
		vec3 rts_shadow = sample_rts_directional(depth_z);
		shadow = dot(rts_shadow, vec3(0.2126, 0.7152, 0.0722));
		float fade_end_dist = max(shadow_split_offsets.w, 0.001);
		float fade_start_dist = clamp(abs(fade_from), 0.0, fade_end_dist - 0.001);
		float pssm_fade = smoothstep(fade_start_dist, fade_end_dist, depth_z);
		light_attenuation = mix(mix(shadow_color_contact.rgb, light_attenuation, rts_shadow), light_attenuation, pssm_fade);
	} else
#endif
	{
#if !defined(SHADOWS_DISABLED)

	float value;
#ifdef LIGHT_USE_PSSM4 //ubershader-runtime
	value = shadow_split_offsets.w;
#else //ubershader-runtime
#ifdef LIGHT_USE_PSSM3 //ubershader-runtime
	value = shadow_split_offsets.z;
#else //ubershader-runtime
#ifdef LIGHT_USE_PSSM2 //ubershader-runtime
	value = shadow_split_offsets.y;
#else //ubershader-runtime
	value = shadow_split_offsets.x;
#endif //ubershader-runtime
#endif //ubershader-runtime
#endif //LIGHT_USE_PSSM4 //ubershader-runtime
	if (depth_z < value) {
		vec3 pssm_coord;
		vec4 dir_clamp = light_clamp;
		vec2 dir_uv_per_meter = get_split_uv_per_meter(shadow_matrix1);
		float dir_depth_per_meter = get_split_depth_per_meter(shadow_matrix1);

#ifdef LIGHT_USE_PSSM_BLEND //ubershader-skip
		float pssm_blend;
		vec3 pssm_coord2;
		vec4 dir_clamp2 = light_clamp;
		vec2 dir_uv_per_meter2 = vec2(0.0);
		float dir_depth_per_meter2 = 1.0;
		bool use_blend = true;
#endif //ubershader-skip

#ifdef LIGHT_USE_PSSM4 //ubershader-runtime

		if (depth_z < shadow_split_offsets.y) {
			if (depth_z < shadow_split_offsets.x) {
				highp vec4 splane = (shadow_matrix1 * vec4(vertex, 1.0));
				pssm_coord = splane.xyz / splane.w;
				dir_clamp = vec4(light_clamp.xy - light_clamp.zw, light_clamp.zw);
				dir_uv_per_meter = get_split_uv_per_meter(shadow_matrix1);
				dir_depth_per_meter = get_split_depth_per_meter(shadow_matrix1);

#ifdef LIGHT_USE_PSSM_BLEND //ubershader-runtime

				splane = (shadow_matrix2 * vec4(vertex, 1.0));
				pssm_coord2 = splane.xyz / splane.w;
				dir_clamp2 = vec4(light_clamp.x, light_clamp.y - light_clamp.w, light_clamp.zw);
				dir_uv_per_meter2 = get_split_uv_per_meter(shadow_matrix2);
				dir_depth_per_meter2 = get_split_depth_per_meter(shadow_matrix2);
				pssm_blend = smoothstep(0.0, shadow_split_offsets.x, depth_z);
#endif //ubershader-runtime

			} else {
				highp vec4 splane = (shadow_matrix2 * vec4(vertex, 1.0));
				pssm_coord = splane.xyz / splane.w;
				dir_clamp = vec4(light_clamp.x, light_clamp.y - light_clamp.w, light_clamp.zw);
				dir_uv_per_meter = get_split_uv_per_meter(shadow_matrix2);
				dir_depth_per_meter = get_split_depth_per_meter(shadow_matrix2);

#ifdef LIGHT_USE_PSSM_BLEND //ubershader-runtime
				splane = (shadow_matrix3 * vec4(vertex, 1.0));
				pssm_coord2 = splane.xyz / splane.w;
				dir_clamp2 = vec4(light_clamp.x - light_clamp.z, light_clamp.y, light_clamp.zw);
				dir_uv_per_meter2 = get_split_uv_per_meter(shadow_matrix3);
				dir_depth_per_meter2 = get_split_depth_per_meter(shadow_matrix3);
				pssm_blend = smoothstep(shadow_split_offsets.x, shadow_split_offsets.y, depth_z);
#endif //ubershader-runtime
			}
		} else {
			if (depth_z < shadow_split_offsets.z) {
				highp vec4 splane = (shadow_matrix3 * vec4(vertex, 1.0));
				pssm_coord = splane.xyz / splane.w;
				dir_clamp = vec4(light_clamp.x - light_clamp.z, light_clamp.y, light_clamp.zw);
				dir_uv_per_meter = get_split_uv_per_meter(shadow_matrix3);
				dir_depth_per_meter = get_split_depth_per_meter(shadow_matrix3);

#ifdef LIGHT_USE_PSSM_BLEND //ubershader-runtime
				splane = (shadow_matrix4 * vec4(vertex, 1.0));
				pssm_coord2 = splane.xyz / splane.w;
				dir_clamp2 = light_clamp;
				dir_uv_per_meter2 = get_split_uv_per_meter(shadow_matrix4);
				dir_depth_per_meter2 = get_split_depth_per_meter(shadow_matrix4);
				pssm_blend = smoothstep(shadow_split_offsets.y, shadow_split_offsets.z, depth_z);
#endif //ubershader-runtime

			} else {
				highp vec4 splane = (shadow_matrix4 * vec4(vertex, 1.0));
				pssm_coord = splane.xyz / splane.w;
				dir_clamp = light_clamp;
				dir_uv_per_meter = get_split_uv_per_meter(shadow_matrix4);
				dir_depth_per_meter = get_split_depth_per_meter(shadow_matrix4);

#ifdef LIGHT_USE_PSSM_BLEND //ubershader-runtime
				use_blend = false;

#endif //ubershader-runtime
			}
		}

#endif //LIGHT_USE_PSSM4 //ubershader-runtime

#ifdef LIGHT_USE_PSSM3 //ubershader-runtime

		if (depth_z < shadow_split_offsets.y) {
			if (depth_z < shadow_split_offsets.x) {
				highp vec4 splane = (shadow_matrix1 * vec4(vertex, 1.0));
				pssm_coord = splane.xyz / splane.w;
				dir_clamp = vec4(light_clamp.x, light_clamp.y - light_clamp.w, light_clamp.zw);
				dir_uv_per_meter = get_split_uv_per_meter(shadow_matrix1);
				dir_depth_per_meter = get_split_depth_per_meter(shadow_matrix1);

#ifdef LIGHT_USE_PSSM_BLEND //ubershader-runtime

				splane = (shadow_matrix2 * vec4(vertex, 1.0));
				pssm_coord2 = splane.xyz / splane.w;
				dir_clamp2 = vec4(light_clamp.x + light_clamp.z, light_clamp.y - light_clamp.w, light_clamp.zw);
				dir_uv_per_meter2 = get_split_uv_per_meter(shadow_matrix2);
				dir_depth_per_meter2 = get_split_depth_per_meter(shadow_matrix2);
				pssm_blend = smoothstep(0.0, shadow_split_offsets.x, depth_z);
#endif //ubershader-runtime

			} else {
				highp vec4 splane = (shadow_matrix2 * vec4(vertex, 1.0));
				pssm_coord = splane.xyz / splane.w;
				dir_clamp = vec4(light_clamp.x + light_clamp.z, light_clamp.y - light_clamp.w, light_clamp.zw);
				dir_uv_per_meter = get_split_uv_per_meter(shadow_matrix2);
				dir_depth_per_meter = get_split_depth_per_meter(shadow_matrix2);

#ifdef LIGHT_USE_PSSM_BLEND //ubershader-runtime
				splane = (shadow_matrix3 * vec4(vertex, 1.0));
				pssm_coord2 = splane.xyz / splane.w;
				dir_clamp2 = light_clamp;
				dir_uv_per_meter2 = get_split_uv_per_meter(shadow_matrix3);
				dir_depth_per_meter2 = get_split_depth_per_meter(shadow_matrix3);
				pssm_blend = smoothstep(shadow_split_offsets.x, shadow_split_offsets.y, depth_z);
#endif //ubershader-runtime
			}
		} else {
			highp vec4 splane = (shadow_matrix3 * vec4(vertex, 1.0));
			pssm_coord = splane.xyz / splane.w;
			dir_clamp = light_clamp;
			dir_uv_per_meter = get_split_uv_per_meter(shadow_matrix3);
			dir_depth_per_meter = get_split_depth_per_meter(shadow_matrix3);

#ifdef LIGHT_USE_PSSM_BLEND //ubershader-runtime
			use_blend = false;

#endif //ubershader-runtime
		}

#endif //LIGHT_USE_PSSM3 //ubershader-runtime

#ifdef LIGHT_USE_PSSM2 //ubershader-runtime

		if (depth_z < shadow_split_offsets.x) {
			highp vec4 splane = (shadow_matrix1 * vec4(vertex, 1.0));
			pssm_coord = splane.xyz / splane.w;
			dir_clamp = vec4(light_clamp.x, light_clamp.y - light_clamp.w, light_clamp.zw);
			dir_uv_per_meter = get_split_uv_per_meter(shadow_matrix1);
			dir_depth_per_meter = get_split_depth_per_meter(shadow_matrix1);

#ifdef LIGHT_USE_PSSM_BLEND //ubershader-runtime

			splane = (shadow_matrix2 * vec4(vertex, 1.0));
			pssm_coord2 = splane.xyz / splane.w;
			dir_clamp2 = light_clamp;
			dir_uv_per_meter2 = get_split_uv_per_meter(shadow_matrix2);
			dir_depth_per_meter2 = get_split_depth_per_meter(shadow_matrix2);
			pssm_blend = smoothstep(0.0, shadow_split_offsets.x, depth_z);
#endif //ubershader-runtime

		} else {
			highp vec4 splane = (shadow_matrix2 * vec4(vertex, 1.0));
			pssm_coord = splane.xyz / splane.w;
			dir_clamp = light_clamp;
			dir_uv_per_meter = get_split_uv_per_meter(shadow_matrix2);
			dir_depth_per_meter = get_split_depth_per_meter(shadow_matrix2);

#ifdef LIGHT_USE_PSSM_BLEND //ubershader-runtime
			use_blend = false;

#endif //ubershader-runtime
		}

#endif //LIGHT_USE_PSSM2 //ubershader-runtime

#ifndef LIGHT_USE_PSSM2 //ubershader-runtime
#ifndef LIGHT_USE_PSSM3 //ubershader-runtime
#ifndef LIGHT_USE_PSSM4 //ubershader-runtime
		{ //regular orthogonal
			highp vec4 splane = (shadow_matrix1 * vec4(vertex, 1.0));
			pssm_coord = splane.xyz / splane.w;
		}
#endif //ubershader-runtime
#endif //ubershader-runtime
#endif //ubershader-runtime

		//one one sample

		current_shadow_coords = vec4(pssm_coord, 1.0);
		vec2 dir_min = dir_clamp.xy + directional_shadow_pixel_size;
		vec2 dir_max = dir_clamp.xy + dir_clamp.zw - directional_shadow_pixel_size;
		if (any(lessThan(pssm_coord.xy, dir_min)) || any(greaterThan(pssm_coord.xy, dir_max)) || pssm_coord.z < 0.0 || pssm_coord.z > 1.0) {
			shadow = 1.0;
		} else {
#if defined(SHADOW_MODE_PCSS)
			vec2 dir_search_uv = dir_uv_per_meter * (0.15 * dir_blur);
			vec2 dir_penumbra_uv = dir_uv_per_meter * ((0.022 * dir_blur) / dir_depth_per_meter);
			shadow = sample_shadow_pcss(directional_shadow, directional_shadow_pixel_size, pssm_coord.xy, pssm_coord.z, dir_clamp, dir_blur, dir_search_uv, dir_penumbra_uv, 0, shadow_dither_mode, shadow_temporal_offset);
#else
			shadow = sample_shadow(directional_shadow, directional_shadow_pixel_size, pssm_coord.xy, pssm_coord.z, dir_clamp, dir_blur, shadow_dither_mode, shadow_temporal_offset);
#endif
		}

#ifdef LIGHT_USE_PSSM_BLEND //ubershader-runtime

		if (use_blend) {
			float shadow2 = 1.0;
			vec2 dir_min2 = dir_clamp2.xy + directional_shadow_pixel_size;
			vec2 dir_max2 = dir_clamp2.xy + dir_clamp2.zw - directional_shadow_pixel_size;
			if (!any(lessThan(pssm_coord2.xy, dir_min2)) && !any(greaterThan(pssm_coord2.xy, dir_max2)) && pssm_coord2.z >= 0.0 && pssm_coord2.z <= 1.0) {
#if defined(SHADOW_MODE_PCSS)
				vec2 dir_search_uv2 = dir_uv_per_meter2 * (0.15 * dir_blur);
				vec2 dir_penumbra_uv2 = dir_uv_per_meter2 * ((0.022 * dir_blur) / dir_depth_per_meter2);
				shadow2 = sample_shadow_pcss(directional_shadow, directional_shadow_pixel_size, pssm_coord2.xy, pssm_coord2.z, dir_clamp2, dir_blur, dir_search_uv2, dir_penumbra_uv2, 0, shadow_dither_mode, shadow_temporal_offset);
#else
				shadow2 = sample_shadow(directional_shadow, directional_shadow_pixel_size, pssm_coord2.xy, pssm_coord2.z, dir_clamp2, dir_blur, shadow_dither_mode, shadow_temporal_offset);
#endif
			}
			shadow = mix(shadow, shadow2, pssm_blend);
		}
#endif //ubershader-runtime

#ifdef USE_CONTACT_SHADOWS //ubershader-runtime
		if (shadow > 0.01 && shadow_color_contact.a > 0.0) {
			float contact_shadow = contact_shadow_compute(vertex, normal, -light_direction_attenuation.xyz, shadow_color_contact.a);
			shadow = min(shadow, contact_shadow);
		}
#endif //ubershader-runtime
        float pssm_fade = smoothstep(fade_from, -shadow_split_offsets.w, vertex.z);
		light_attenuation = mix(mix(shadow_color_contact.rgb, light_attenuation, shadow), light_attenuation, pssm_fade);
	}
	}

#endif // !defined(SHADOWS_DISABLED)
#endif //LIGHT_DIRECTIONAL_SHADOW //ubershader-runtime

#ifdef USE_VERTEX_LIGHTING //ubershader-runtime
	diffuse_light *= mix(vec3(1.0), light_attenuation, diffuse_light_interp.a);
	specular_light *= mix(vec3(1.0), light_attenuation, specular_light_interp.a);
#else //ubershader-runtime
    current_shadow_attenuation = vec3(shadow);
    current_distance_attenuation = vec3(1.0);

	vec3 d_light_color = light_color_energy.rgb;
	bool dir_proj_only = (!dir_proj_disabled) && has_dir_proj && (dir_projector_params1.w > 0.5);

	if (!dir_proj_disabled && has_dir_proj) {
		if (dir_in_bounds) {
			vec3 tinted = d_light_color * dir_proj_sample.rgb;
			d_light_color = mix(dir_projector_color.rgb, tinted, dir_proj_sample.a);
		} else {
			d_light_color = dir_projector_color.rgb;
		}
	}

	if (dir_proj_only) {
		diffuse_light += d_light_color * albedo;
#ifdef USE_MULTIPLE_RENDER_TARGETS
		unshadowed_diffuse_light += d_light_color * albedo;
#endif
	} else {
		light_compute(normal, -light_direction_attenuation.xyz, eye_vec, binormal, tangent, d_light_color, light_attenuation, albedo, transmission, light_params.z * specular_blob_intensity, roughness, metallic, specular, rim, rim_tint, clearcoat, clearcoat_gloss, anisotropy, diffuse_light, specular_light, alpha);
	}
#endif //ubershader-runtime

#endif //#USE_LIGHT_DIRECTIONAL //ubershader-runtime

#ifdef USE_VERTEX_LIGHTING //ubershader-runtime
	diffuse_light *= albedo;
#endif //ubershader-runtime

#ifdef USE_FORWARD_LIGHTING //ubershader-runtime

#ifndef USE_VERTEX_LIGHTING //ubershader-runtime

	for (int i = 0; i < omni_light_count; i++) {
		light_process_omni(omni_light_indices[i], vertex, eye_vec, normal, binormal, tangent, albedo, transmission, roughness, metallic, specular, rim, rim_tint, clearcoat, clearcoat_gloss, anisotropy, specular_blob_intensity, diffuse_light, specular_light, alpha);
	}

	for (int i = 0; i < spot_light_count; i++) {
		light_process_spot(spot_light_indices[i], vertex, eye_vec, normal, binormal, tangent, albedo, transmission, roughness, metallic, specular, rim, rim_tint, clearcoat, clearcoat_gloss, anisotropy, specular_blob_intensity, diffuse_light, specular_light, alpha);
	}

#endif //USE_VERTEX_LIGHTING //ubershader-runtime

#endif //ubershader-runtime

#if defined(USE_SHADOW_TO_OPACITY)
	alpha = min(alpha, clamp(length(ambient_light), 0.0, 1.0));

#if defined(ALPHA_SCISSOR_USED)
	if (alpha < alpha_scissor) {
		discard;
	}
#endif // ALPHA_SCISSOR_USED

#ifdef USE_OPAQUE_PREPASS //ubershader-runtime
#if !defined(ALPHA_SCISSOR_USED)

	if (alpha < opaque_prepass_threshold) {
		discard;
	}

#endif // not ALPHA_SCISSOR_USED
#endif // USE_OPAQUE_PREPASS //ubershader-runtime

#endif // USE_SHADOW_TO_OPACITY

#endif // !IS_UBERSHADER

#ifdef RENDER_DEPTH //ubershader-runtime
//nothing happens, so a tree-ssa optimizer will result in no fragment shader :)
#else //ubershader-runtime

#if !defined(IS_UBERSHADER)

	specular_light *= reflection_multiplier;
	ambient_light *= albedo; //ambient must be multiplied by albedo at the end

#ifdef USE_MULTIPLE_RENDER_TARGETS
	unshadowed_specular_light *= reflection_multiplier;
#endif

#if defined(ENABLE_AO)
	ambient_light *= ao;
	ao_light_affect = mix(1.0, ao, ao_light_affect);
	specular_light *= ao_light_affect;
	diffuse_light *= ao_light_affect;
#ifdef USE_MULTIPLE_RENDER_TARGETS
	unshadowed_specular_light *= ao_light_affect;
	unshadowed_diffuse_light *= ao_light_affect;
#endif
#endif

	// base color remapping
	diffuse_light *= 1.0 - metallic; // TODO: avoid all diffuse and ambient light calculations when metallic == 1 up to this point
	ambient_light *= 1.0 - metallic;
#ifdef USE_MULTIPLE_RENDER_TARGETS
	unshadowed_diffuse_light *= 1.0 - metallic;
#endif

	if (fog_color_enabled.a > 0.5) {
		float fog_amount = 0.0;

		vec3 fog_color;
#ifdef USE_LIGHT_DIRECTIONAL //ubershader-runtime

		fog_color = mix(fog_color_enabled.rgb, fog_sun_color_amount.rgb, fog_sun_color_amount.a * pow(max(dot(normalize(vertex), -light_direction_attenuation.xyz), 0.0), 8.0));
#else //ubershader-runtime

		fog_color = fog_color_enabled.rgb;
#endif //ubershader-runtime

		//apply fog

		if (fog_depth_enabled) {
			float fog_far = fog_depth_end > 0.0 ? fog_depth_end : z_far;

			float fog_z = smoothstep(fog_depth_begin, fog_far, length(vertex));

			fog_amount = pow(fog_z, fog_depth_curve) * fog_density;
			if (fog_transmit_enabled) {
				vec3 total_light = emission + ambient_light + specular_light + diffuse_light;
				float transmit = pow(fog_z, fog_transmit_curve);
				fog_color = mix(max(total_light, fog_color), fog_color, transmit);
			}
		}

		if (fog_height_enabled) {
			float y = (camera_matrix * vec4(vertex, 1.0)).y;
			fog_amount = max(fog_amount, pow(smoothstep(fog_height_min, fog_height_max, y), fog_height_curve));
		}

		float rev_amount = 1.0 - fog_amount;

		emission = emission * rev_amount + fog_color * fog_amount;
		ambient_light *= rev_amount;
		specular_light *= rev_amount;
		diffuse_light *= rev_amount;
#ifdef USE_MULTIPLE_RENDER_TARGETS
		unshadowed_specular_light *= rev_amount;
		unshadowed_diffuse_light *= rev_amount;
#endif
	}

#else // IS_UBERSHADER

	diffuse_light = albedo;
	specular_light = vec3(0.0);
	ambient_light = vec3(0.0);

#endif // !IS_UBERSHADER

#ifdef USE_MULTIPLE_RENDER_TARGETS //ubershader-runtime

#ifdef SHADELESS //ubershader-runtime
	diffuse_buffer = vec4(albedo.rgb, 0.0);
	specular_buffer = vec4(0.0);

#else //ubershader-runtime

	//approximate ambient scale for SSAO, since we will lack full ambient
	float max_emission = max(emission.r, max(emission.g, emission.b));
	float max_ambient = max(ambient_light.r, max(ambient_light.g, ambient_light.b));
	float max_diffuse = max(diffuse_light.r, max(diffuse_light.g, diffuse_light.b));
	float total_ambient = max_ambient + max_diffuse;
#ifdef USE_FORWARD_LIGHTING //ubershader-runtime
	total_ambient += max_emission;
#endif //ubershader-runtime
	float ambient_scale = (total_ambient > 0.0) ? (max_ambient + ambient_occlusion_affect_light * max_diffuse) / total_ambient : 0.0;

#if defined(ENABLE_AO)
	ambient_scale = mix(0.0, ambient_scale, ambient_occlusion_affect_ao_channel);
#endif
	diffuse_buffer = vec4(diffuse_light + ambient_light, ambient_scale);
	specular_buffer = vec4(specular_light, metallic);

#ifdef USE_FORWARD_LIGHTING //ubershader-runtime
	diffuse_buffer.rgb += emission;
#endif //ubershader-runtime
#endif //SHADELESS //ubershader-runtime

	normal_mr_buffer = vec4(normalize(normal) * 0.5 + 0.5, roughness);

#if defined(ENABLE_SSS)
	sss_buffer = sss_strength;
#endif

	custom_buffer = custom_pass_data;
	material_id_buffer = material_id;


	vec2 oct_normal = encode_normal_oct(normal);
	float scene_shadows = current_shadow_attenuation.r;
	float total_light_luminance = dot(unshadowed_diffuse_light + unshadowed_specular_light, vec3(0.333333));

	// R: Shadow, G: Light, B: Packed Normal, A: Material ID
	sln_buffer = vec4(scene_shadows, total_light_luminance, pack_normal_2d(oct_normal), material_id);

#else //USE_MULTIPLE_RENDER_TARGETS //ubershader-runtime

#ifdef SHADELESS //ubershader-runtime
	frag_color = vec4(albedo, alpha);
#else //ubershader-runtime
	frag_color = vec4(ambient_light + diffuse_light + specular_light, alpha);
#ifdef USE_FORWARD_LIGHTING //ubershader-runtime
	frag_color.rgb += emission;
#endif //ubershader-runtime
#endif //SHADELESS //ubershader-runtime

#ifdef USE_BLOB_SHADOWS
	frag_color.rgb *= blob_shadow_total;
#endif

#endif //USE_MULTIPLE_RENDER_TARGETS //ubershader-runtime

	// Write to the final output once and only once.
	// Use a temporary in the rest of the shader.
	// This is for drivers that have a performance drop
	// when the output is read during the shader.
	frag_color_final = frag_color;

#endif //RENDER_DEPTH //ubershader-runtime
}
