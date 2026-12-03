/* clang-format off */
[vertex]

layout(location = 0) in highp vec4 vertex_attrib;
/* clang-format on */
layout(location = 4) in vec2 uv_in;

out vec2 uv_interp;

#ifdef USE_BLUR_SECTION

uniform vec4 blur_section;

#endif

void main() {
	uv_interp = uv_in;
	gl_Position = vertex_attrib;
#ifdef USE_BLUR_SECTION

	uv_interp = blur_section.xy + uv_interp * blur_section.zw;
	gl_Position.xy = (blur_section.xy + (gl_Position.xy * 0.5 + 0.5) * blur_section.zw) * 2.0 - 1.0;
#endif
}

/* clang-format off */
[fragment]

#if !defined(GLES_OVER_GL)
precision mediump float;
#endif
/* clang-format on */

in vec2 uv_interp;
uniform sampler2D source_color; //texunit:0

#ifdef SSAO_MERGE
uniform sampler2D source_ssao; //texunit:1
#endif

uniform float lod;
uniform vec2 pixel_size;

layout(location = 0) out vec4 frag_color_final;
vec4 frag_color;

#ifdef SSAO_MERGE

uniform vec4 ssao_color;

#endif

#if defined(GLOW_GAUSSIAN_HORIZONTAL) || defined(GLOW_GAUSSIAN_VERTICAL)

uniform float glow_strength;

#endif

#if defined(DOF_FAR_BLUR) || defined(DOF_NEAR_BLUR)

#ifdef DOF_QUALITY_LOW
const int dof_kernel_size = 5;
const int dof_kernel_from = 2;
const float dof_kernel[5] = float[](0.153388, 0.221461, 0.250301, 0.221461, 0.153388);
#endif

#ifdef DOF_QUALITY_MEDIUM
const int dof_kernel_size = 11;
const int dof_kernel_from = 5;
const float dof_kernel[11] = float[](0.055037, 0.072806, 0.090506, 0.105726, 0.116061, 0.119726, 0.116061, 0.105726, 0.090506, 0.072806, 0.055037);

#endif

#ifdef DOF_QUALITY_HIGH
const int dof_kernel_size = 21;
const int dof_kernel_from = 10;
const float dof_kernel[21] = float[](0.028174, 0.032676, 0.037311, 0.041944, 0.046421, 0.050582, 0.054261, 0.057307, 0.059587, 0.060998, 0.061476, 0.060998, 0.059587, 0.057307, 0.054261, 0.050582, 0.046421, 0.041944, 0.037311, 0.032676, 0.028174);
#endif

uniform sampler2D dof_source_depth; //texunit:1
uniform float dof_begin;
uniform float dof_end;
uniform vec2 dof_dir;
uniform float dof_radius;

#ifdef DOF_NEAR_BLUR_MERGE

uniform sampler2D source_dof_original; //texunit:2
#endif

#endif

#if defined(GLOW_FIRST_PASS) || defined(LENS_FLARE_THRESHOLD)
uniform float exposure;

#ifdef GLOW_USE_AUTO_EXPOSURE
uniform highp sampler2D source_auto_exposure; //texunit:1
uniform highp float auto_exposure_grey;
#endif
#endif

#ifdef GLOW_FIRST_PASS
uniform float white;
uniform highp float luminance_cap;
uniform float glow_bloom;
uniform float glow_hdr_threshold;
uniform float glow_hdr_scale;
#endif

#ifdef LENS_FLARE_THRESHOLD
uniform float lens_flare_threshold_value;
#endif

#ifdef LENS_FLARE_GENERATE
uniform int lens_flare_ghosts;
uniform float lens_flare_dispersal;
uniform float lens_flare_halo_width;
uniform float lens_flare_halo_intensity;
uniform float lens_flare_chromatic;
#endif

#if defined(GLOW_STREAKS_PASS0) || defined(GLOW_STREAKS_PASS1)
uniform vec2 glow_streak_dir;
uniform float glow_streak_atten;
#ifdef GLOW_STREAKS_PASS0
uniform float glow_streak_threshold;
#endif
#ifdef GLOW_STREAKS_PASS1
uniform float glow_streak_chromatic;
uniform float glow_streak_axes;
#endif
#endif

uniform float camera_z_far;
uniform float camera_z_near;

void main() {
#ifdef GAUSSIAN_HORIZONTAL
	vec2 pix_size = pixel_size;
	pix_size *= 0.5; //reading from larger buffer, so use more samples
	// sigma 2
	vec4 color = textureLod(source_color, uv_interp + vec2(0.0, 0.0) * pix_size, lod) * 0.214607;
	color += textureLod(source_color, uv_interp + vec2(1.0, 0.0) * pix_size, lod) * 0.189879;
	color += textureLod(source_color, uv_interp + vec2(2.0, 0.0) * pix_size, lod) * 0.131514;
	color += textureLod(source_color, uv_interp + vec2(3.0, 0.0) * pix_size, lod) * 0.071303;
	color += textureLod(source_color, uv_interp + vec2(-1.0, 0.0) * pix_size, lod) * 0.189879;
	color += textureLod(source_color, uv_interp + vec2(-2.0, 0.0) * pix_size, lod) * 0.131514;
	color += textureLod(source_color, uv_interp + vec2(-3.0, 0.0) * pix_size, lod) * 0.071303;
	frag_color = color;
#endif

#ifdef GAUSSIAN_VERTICAL
	vec4 color = textureLod(source_color, uv_interp + vec2(0.0, 0.0) * pixel_size, lod) * 0.38774;
	color += textureLod(source_color, uv_interp + vec2(0.0, 1.0) * pixel_size, lod) * 0.24477;
	color += textureLod(source_color, uv_interp + vec2(0.0, 2.0) * pixel_size, lod) * 0.06136;
	color += textureLod(source_color, uv_interp + vec2(0.0, -1.0) * pixel_size, lod) * 0.24477;
	color += textureLod(source_color, uv_interp + vec2(0.0, -2.0) * pixel_size, lod) * 0.06136;
	frag_color = color;
#endif

	//glow uses larger sigma for a more rounded blur effect

#ifdef GLOW_GAUSSIAN_HORIZONTAL
	vec2 pix_size = pixel_size;
	pix_size *= 0.5; //reading from larger buffer, so use more samples

#ifdef USE_GLOW_HIGH_QUALITY
	// Sample from two lines to capture single-pixel features.
	// This is significantly slower, but looks better and is more stable for moving objects.
	vec4 color = textureLod(source_color, uv_interp + vec2(0.0, 0.0) * pix_size, lod) * 0.152781;
	color += textureLod(source_color, uv_interp + vec2(1.0, 0.0) * pix_size, lod) * 0.144599;
	color += textureLod(source_color, uv_interp + vec2(2.0, 0.0) * pix_size, lod) * 0.122589;
	color += textureLod(source_color, uv_interp + vec2(3.0, 0.0) * pix_size, lod) * 0.093095;
	color += textureLod(source_color, uv_interp + vec2(4.0, 0.0) * pix_size, lod) * 0.063327;
	color += textureLod(source_color, uv_interp + vec2(-1.0, 0.0) * pix_size, lod) * 0.144599;
	color += textureLod(source_color, uv_interp + vec2(-2.0, 0.0) * pix_size, lod) * 0.122589;
	color += textureLod(source_color, uv_interp + vec2(-3.0, 0.0) * pix_size, lod) * 0.093095;
	color += textureLod(source_color, uv_interp + vec2(-4.0, 0.0) * pix_size, lod) * 0.063327;

	color += textureLod(source_color, uv_interp + vec2(0.0, 1.0) * pix_size, lod) * 0.152781;
	color += textureLod(source_color, uv_interp + vec2(1.0, 1.0) * pix_size, lod) * 0.144599;
	color += textureLod(source_color, uv_interp + vec2(2.0, 1.0) * pix_size, lod) * 0.122589;
	color += textureLod(source_color, uv_interp + vec2(3.0, 1.0) * pix_size, lod) * 0.093095;
	color += textureLod(source_color, uv_interp + vec2(4.0, 1.0) * pix_size, lod) * 0.063327;
	color += textureLod(source_color, uv_interp + vec2(-1.0, 1.0) * pix_size, lod) * 0.144599;
	color += textureLod(source_color, uv_interp + vec2(-2.0, 1.0) * pix_size, lod) * 0.122589;
	color += textureLod(source_color, uv_interp + vec2(-3.0, 1.0) * pix_size, lod) * 0.093095;
	color += textureLod(source_color, uv_interp + vec2(-4.0, 1.0) * pix_size, lod) * 0.063327;
	color *= 0.5;
#else
	vec4 color = textureLod(source_color, uv_interp + vec2(0.0, 0.0) * pix_size, lod) * 0.174938;
	color += textureLod(source_color, uv_interp + vec2(1.0, 0.0) * pix_size, lod) * 0.165569;
	color += textureLod(source_color, uv_interp + vec2(2.0, 0.0) * pix_size, lod) * 0.140367;
	color += textureLod(source_color, uv_interp + vec2(3.0, 0.0) * pix_size, lod) * 0.106595;
	color += textureLod(source_color, uv_interp + vec2(-1.0, 0.0) * pix_size, lod) * 0.165569;
	color += textureLod(source_color, uv_interp + vec2(-2.0, 0.0) * pix_size, lod) * 0.140367;
	color += textureLod(source_color, uv_interp + vec2(-3.0, 0.0) * pix_size, lod) * 0.106595;
#endif //USE_GLOW_HIGH_QUALITY

	color *= glow_strength;
	frag_color = color;
#endif //GLOW_GAUSSIAN_HORIZONTAL

#ifdef GLOW_GAUSSIAN_VERTICAL
	vec4 color = textureLod(source_color, uv_interp + vec2(0.0, 0.0) * pixel_size, lod) * 0.288713;
	color += textureLod(source_color, uv_interp + vec2(0.0, 1.0) * pixel_size, lod) * 0.233062;
	color += textureLod(source_color, uv_interp + vec2(0.0, 2.0) * pixel_size, lod) * 0.122581;
	color += textureLod(source_color, uv_interp + vec2(0.0, -1.0) * pixel_size, lod) * 0.233062;
	color += textureLod(source_color, uv_interp + vec2(0.0, -2.0) * pixel_size, lod) * 0.122581;
	color *= glow_strength;
	frag_color = color;
#endif

#ifdef DOF_FAR_BLUR

	vec4 color_accum = vec4(0.0);

	float depth = textureLod(dof_source_depth, uv_interp, 0.0).r;
	depth = depth * 2.0 - 1.0;
#ifdef USE_ORTHOGONAL_PROJECTION
	depth = ((depth + (camera_z_far + camera_z_near) / (camera_z_far - camera_z_near)) * (camera_z_far - camera_z_near)) / 2.0;
#else
	depth = 2.0 * camera_z_near * camera_z_far / (camera_z_far + camera_z_near - depth * (camera_z_far - camera_z_near));
#endif

	float amount = smoothstep(dof_begin, dof_end, depth);
	vec4 k_accum = vec4(0.0);

	for (int i = 0; i < dof_kernel_size; i++) {
		int int_ofs = i - dof_kernel_from;
		vec2 tap_uv = uv_interp + dof_dir * float(int_ofs) * amount * dof_radius;

		float tap_k = dof_kernel[i];

		float tap_depth = texture(dof_source_depth, tap_uv, 0.0).r;
		tap_depth = tap_depth * 2.0 - 1.0;
#ifdef USE_ORTHOGONAL_PROJECTION
		tap_depth = ((tap_depth + (camera_z_far + camera_z_near) / (camera_z_far - camera_z_near)) * (camera_z_far - camera_z_near)) / 2.0;
#else
		tap_depth = 2.0 * camera_z_near * camera_z_far / (camera_z_far + camera_z_near - tap_depth * (camera_z_far - camera_z_near));
#endif
		float tap_amount = mix(smoothstep(dof_begin, dof_end, tap_depth), 1.0, int_ofs == 0);
		tap_amount *= tap_amount * tap_amount; //prevent undesired glow effect
		tap_amount *= tap_k;

		vec4 tap_color = textureLod(source_color, tap_uv, 0.0);

		vec4 w = vec4(tap_amount) * vec4(vec3(tap_color.a), 1.0);
		k_accum += w;
		color_accum += tap_color * w;
	}

	if (k_accum.r > 0.0) {
		color_accum /= k_accum;
	}

	frag_color = color_accum; ///k_accum;

#endif

#ifdef DOF_NEAR_BLUR

	vec4 color_accum = vec4(0.0);

	float max_accum = 0.0;

	for (int i = 0; i < dof_kernel_size; i++) {
		int int_ofs = i - dof_kernel_from;
		vec2 tap_uv = uv_interp + dof_dir * float(int_ofs) * dof_radius;
		float ofs_influence = max(0.0, 1.0 - float(abs(int_ofs)) / float(dof_kernel_from));

		float tap_k = dof_kernel[i];

		vec4 tap_color = textureLod(source_color, tap_uv, 0.0);

		float tap_depth = texture(dof_source_depth, tap_uv, 0.0).r;
		tap_depth = tap_depth * 2.0 - 1.0;
#ifdef USE_ORTHOGONAL_PROJECTION
		tap_depth = ((tap_depth + (camera_z_far + camera_z_near) / (camera_z_far - camera_z_near)) * (camera_z_far - camera_z_near)) / 2.0;
#else
		tap_depth = 2.0 * camera_z_near * camera_z_far / (camera_z_far + camera_z_near - tap_depth * (camera_z_far - camera_z_near));
#endif
		float tap_amount = 1.0 - smoothstep(dof_end, dof_begin, tap_depth);
		tap_amount *= tap_amount * tap_amount; //prevent undesired glow effect

#ifdef DOF_NEAR_FIRST_TAP

		tap_color.a = 1.0 - smoothstep(dof_end, dof_begin, tap_depth);

#endif

		max_accum = max(max_accum, tap_amount * ofs_influence);

		color_accum += tap_color * tap_k;
	}

	color_accum.a = max(color_accum.a, sqrt(max_accum));

#ifdef DOF_NEAR_BLUR_MERGE

	vec4 original = textureLod(source_dof_original, uv_interp, 0.0);
	color_accum = mix(original, color_accum, color_accum.a);

#endif

#ifndef DOF_NEAR_FIRST_TAP
	//color_accum=vec4(vec3(color_accum.a),1.0);
#endif
	frag_color = color_accum;

#endif

#ifdef GLOW_FIRST_PASS

#ifdef GLOW_USE_AUTO_EXPOSURE

	frag_color /= texelFetch(source_auto_exposure, ivec2(0, 0), 0).r / auto_exposure_grey;
#endif
	frag_color *= exposure;

	float luminance = max(frag_color.r, max(frag_color.g, frag_color.b));
	float feedback = max(smoothstep(glow_hdr_threshold, glow_hdr_threshold + glow_hdr_scale, luminance), glow_bloom);

	frag_color = min(frag_color * feedback, vec4(luminance_cap));

#endif

#ifdef SIMPLE_COPY
	vec4 color = textureLod(source_color, uv_interp, 0.0);
	frag_color = color;
#endif

#ifdef GLOW_STREAKS_PASS0
	vec3 accum = vec3(0.0);
	float w_sum = 0.0;
	float w = 1.0;
	vec2 step_uv = glow_streak_dir * pixel_size;
	vec2 edge_margin = max(vec2(0.02), vec2(0.10) * vec2(pixel_size.x / max(pixel_size.y, 1e-5), 1.0));
	vec2 inv_edge_max = vec2(1.0) - edge_margin;

	for (int s = 0; s < 8; s++) {
		vec2 suv = uv_interp + step_uv * float(s);
		vec2 eg = smoothstep(vec2(0.0), edge_margin, suv) * smoothstep(vec2(1.0), inv_edge_max, suv);
		float fg = eg.x * eg.y;
		fg *= fg;

		if (fg > 0.0001) {
			vec3 c = textureLod(source_color, suv, lod).rgb * fg;
			if (glow_streak_threshold > 0.001) {
				float lum = max(c.r, max(c.g, c.b));
				c *= max(lum - glow_streak_threshold, 0.0) / max(lum, 0.0001);
			}
			accum += c * w;
		}
		w_sum += w;
		w *= glow_streak_atten;
	}

	frag_color = vec4(accum / max(w_sum, 0.0001), 1.0);
#endif

#ifdef GLOW_STREAKS_PASS1
	vec3 accum = vec3(0.0);
	float atten8 = pow(glow_streak_atten, 8.0);
	float w_sum = 0.0;
	float w = 1.0;
	vec2 step_uv = glow_streak_dir * pixel_size;

	for (int s = 0; s < 8; s++) {
		vec2 suv = uv_interp + step_uv * float(s);
		if (suv.x >= 0.0 && suv.x <= 1.0 && suv.y >= 0.0 && suv.y <= 1.0) {
			float t = float(s) / 7.0;
			vec3 chroma = mix(vec3(1.0), 0.75 + 0.5 * cos(vec3(0.0, 2.094, 4.188) + t * 4.5), glow_streak_chromatic * t);
			accum += textureLod(source_color, suv, 0.0).rgb * (w * chroma);
		}
		w_sum += w;
		w *= atten8;
	}

	frag_color = vec4(accum / max(w_sum * glow_streak_axes, 0.0001), 1.0);
#endif

#ifdef LENS_FLARE_THRESHOLD
	vec2 q_ofs = pixel_size * 0.25;
	vec3 col = (
			textureLod(source_color, uv_interp + vec2(-q_ofs.x, -q_ofs.y), 0.0).rgb +
			textureLod(source_color, uv_interp + vec2(q_ofs.x, -q_ofs.y), 0.0).rgb +
			textureLod(source_color, uv_interp + vec2(-q_ofs.x, q_ofs.y), 0.0).rgb +
			textureLod(source_color, uv_interp + vec2(q_ofs.x, q_ofs.y), 0.0).rgb) * 0.25;

#ifdef GLOW_USE_AUTO_EXPOSURE
	col /= texelFetch(source_auto_exposure, ivec2(0, 0), 0).r / auto_exposure_grey;
#endif
	col *= exposure;

	float lum = max(col.r, max(col.g, col.b));
	float knee = max(0.1, lens_flare_threshold_value * 0.5);
	float soft = clamp(lum - lens_flare_threshold_value + knee, 0.0, 2.0 * knee);
	soft = (soft * soft) / (4.0 * knee + 0.0001);
	float contrib = max(soft, max(lum - lens_flare_threshold_value, 0.0)) / max(lum, 0.0001);
	col = min(col * contrib, vec3(16.0));

	vec2 aspect_vec = vec2(pixel_size.x / max(pixel_size.y, 1e-5), 1.0);
	vec2 edge_margin = max(vec2(0.02), vec2(0.08) * aspect_vec);
	vec2 eg = smoothstep(vec2(0.0), edge_margin, uv_interp) * smoothstep(vec2(1.0), vec2(1.0) - edge_margin, uv_interp);
	float fg = eg.x * eg.y;
	col *= fg * fg;

	frag_color = vec4(col, 1.0);
#endif

#ifdef LENS_FLARE_BLUR
	vec2 b = pixel_size * 1.35;
	vec3 col = textureLod(source_color, uv_interp, 0.0).rgb * 4.0;
	col += (textureLod(source_color, uv_interp + vec2(b.x, 0.0), 0.0).rgb +
			textureLod(source_color, uv_interp - vec2(b.x, 0.0), 0.0).rgb +
			textureLod(source_color, uv_interp + vec2(0.0, b.y), 0.0).rgb +
			textureLod(source_color, uv_interp - vec2(0.0, b.y), 0.0).rgb) * 2.0;
	col += textureLod(source_color, uv_interp + vec2(b.x, b.y), 0.0).rgb +
			textureLod(source_color, uv_interp + vec2(-b.x, b.y), 0.0).rgb +
			textureLod(source_color, uv_interp + vec2(b.x, -b.y), 0.0).rgb +
			textureLod(source_color, uv_interp + vec2(-b.x, -b.y), 0.0).rgb;
	frag_color = vec4(col * (1.0 / 16.0), 1.0);
#endif

#ifdef LENS_FLARE_GENERATE
	vec2 flipped_uv = vec2(1.0) - uv_interp;
	vec2 to_center = vec2(0.5) - flipped_uv;
	vec2 inv_aspect = vec2(pixel_size.x / max(pixel_size.y, 1e-5), 1.0);
	vec2 edge_margin = max(vec2(0.02), vec2(0.08) * inv_aspect);
	vec2 inv_edge_max = vec2(1.0) - edge_margin;

	vec3 accum = vec3(0.0);

	// Chromatic Ghosts
	if (lens_flare_ghosts > 0) {
		vec2 ghost_vec = to_center * lens_flare_dispersal;
		vec2 dir_n = normalize(ghost_vec + vec2(1e-5)) * pixel_size * (10.0 * lens_flare_chromatic);

		for (int i = 0; i < 8; i++) {
			if (i >= lens_flare_ghosts) {
				break;
			}
			vec2 suv = flipped_uv + ghost_vec * float(i);
			vec2 eg = smoothstep(vec2(0.0), edge_margin, suv) * smoothstep(vec2(1.0), inv_edge_max, suv);
			float fg = eg.x * eg.y;

			if (fg > 0.0001) {
				vec2 d_sq = vec2((0.5 - suv.x) / inv_aspect.x, 0.5 - suv.y);
				float d = length(d_sq) * 1.4142;
				float weight = pow(max(0.0, 1.0 - d), 4.0) * fg;

				if (weight > 0.0001) {
					vec3 c;
					if (lens_flare_chromatic > 0.001) {
						c.r = textureLod(source_color, suv + dir_n, 0.0).r;
						c.g = textureLod(source_color, suv, 0.0).g;
						c.b = textureLod(source_color, suv - dir_n, 0.0).b;
					} else {
						c = textureLod(source_color, suv, 0.0).rgb;
					}
					float phase = float(i) * 1.2 + d * 2.5;
					vec3 prism = mix(vec3(1.0), 0.7 + 0.4 * cos(vec3(0.0, 2.094, 4.188) + phase), clamp(lens_flare_chromatic, 0.0, 1.0) * 0.65);
					accum += c * (weight * prism);
				}
			}
		}
		accum /= max(1.0, float(lens_flare_ghosts) * 0.45);
	}

	// Aspect-corrected Chromatic Halo
	if (lens_flare_halo_intensity > 0.001 && lens_flare_halo_width > 0.001) {
		vec2 to_c_sq = vec2(to_center.x / inv_aspect.x, to_center.y);
		vec2 halo_dir_sq = normalize(to_c_sq + vec2(1e-5));
		vec2 halo_ofs = vec2(halo_dir_sq.x * inv_aspect.x, halo_dir_sq.y) * lens_flare_halo_width;
		vec2 halo_uv = flipped_uv + halo_ofs;

		vec2 eg = smoothstep(vec2(0.0), edge_margin, halo_uv) * smoothstep(vec2(1.0), inv_edge_max, halo_uv);
		float fg = eg.x * eg.y;

		if (fg > 0.0001) {
			float hw_d = length(vec2((0.5 - halo_uv.x) / inv_aspect.x, 0.5 - halo_uv.y));
			float halo_weight = pow(max(0.0, 1.0 - hw_d * 2.0), 5.0) * fg;

			if (halo_weight > 0.0001) {
				vec3 hc;
				if (lens_flare_chromatic > 0.001) {
					vec2 chr_ofs = vec2(halo_dir_sq.x * inv_aspect.x, halo_dir_sq.y) * (0.025 * lens_flare_chromatic);
					hc.r = textureLod(source_color, halo_uv + chr_ofs, 0.0).r;
					hc.g = textureLod(source_color, halo_uv, 0.0).g;
					hc.b = textureLod(source_color, halo_uv - chr_ofs, 0.0).b;
				} else {
					hc = textureLod(source_color, halo_uv, 0.0).rgb;
				}
				accum += hc * (halo_weight * lens_flare_halo_intensity);
			}
		}
	}

	frag_color = vec4(accum, 1.0);
#endif

#ifdef SSAO_MERGE

	vec4 color = textureLod(source_color, uv_interp, 0.0);
	float ssao = textureLod(source_ssao, uv_interp, 0.0).r;

	frag_color = vec4(mix(color.rgb, color.rgb * mix(ssao_color.rgb, vec3(1.0), ssao), color.a), 1.0);

#endif
	frag_color_final = frag_color;
}
