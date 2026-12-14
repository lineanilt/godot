// SPDX-License-Identifier: MPL-2.0
#ifndef TAA_SHADERS_H
#define TAA_SHADERS_H

namespace TAAShaders {

static const char *TAA_RESOLVE_COMPUTE_GLSL = R"GLSL(
#version 430 core
layout (local_size_x = 8, local_size_y = 8, local_size_z = 1) in;

layout (rgba16f, binding = 0) writeonly uniform image2D uOutHistory;

uniform sampler2D uSceneTex;
uniform sampler2D uHistoryTex;
uniform sampler2D uVelocityTex;

uniform int uHistoryValid;
uniform float uHistoryBlend;
uniform float uMotionRejection;
uniform float uVarianceGamma;
uniform float uSharpenIntensity;
uniform int uCatmullRom;
uniform int uVarianceClipping;
uniform vec2 uJitterPx;
uniform int uDebugMode;

shared vec4 s_scene[10][10];
shared vec4 s_vel[10][10];

vec3 rgbToYCoCg(vec3 c) {
	return vec3(
		 0.25 * c.r + 0.5 * c.g + 0.25 * c.b,
		 0.5  * c.r - 0.5 * c.b,
		-0.25 * c.r + 0.5 * c.g - 0.25 * c.b
	);
}

vec3 ycocgToRgb(vec3 c) {
	float tmp = c.x - c.z;
	return max(vec3(tmp + c.y, c.x + c.z, tmp - c.y), vec3(0.0));
}

float hdrLum(vec3 c) {
	return dot(max(c, vec3(0.0)), vec3(0.2126, 0.7152, 0.0722));
}

vec3 compressHDR(vec3 c) {
	c = max(c, vec3(0.0));
	return c / (1.0 + hdrLum(c));
}

vec3 uncompressHDR(vec3 c) {
	c = max(c, vec3(0.0));
	return c / max(1.0 - hdrLum(c), 1e-4);
}

vec3 clipAABB(vec3 aabbMin, vec3 aabbMax, vec3 history) {
	vec3 pClip = 0.5 * (aabbMax + aabbMin);
	vec3 eClip = 0.5 * (aabbMax - aabbMin) + 1e-5;
	vec3 vClip = history - pClip;
	vec3 aUnit = abs(vClip / eClip);
	float maUnit = max(aUnit.x, max(aUnit.y, aUnit.z));
	if (maUnit > 1.0) {
		return pClip + vClip / maUnit;
	}
	return history;
}

vec3 sampleHistoryCatmullRomCompressed(sampler2D tex, vec2 uv, vec2 texSize, vec2 invTexSize) {
	vec2 samplePos = uv * texSize;
	vec2 tc1 = floor(samplePos - 0.5) + 0.5;
	vec2 f = samplePos - tc1;
	vec2 f2 = f * f;
	vec2 f3 = f2 * f;

	vec2 w0 = f2 - 0.5 * (f3 + f);
	vec2 w1 = 1.5 * f3 - 2.5 * f2 + 1.0;
	vec2 w3 = 0.5 * (f3 - f2);
	vec2 w2 = 1.0 - w0 - w1 - w3;

	vec2 w12 = w1 + w2;
	vec2 tc0 = (tc1 - 1.0) * invTexSize;
	vec2 tc3 = (tc1 + 2.0) * invTexSize;
	vec2 tc12 = (tc1 + w2 / max(w12, vec2(1e-5))) * invTexSize;

	vec3 res =
		compressHDR(textureLod(tex, vec2(tc12.x, tc0.y), 0.0).rgb) * (w12.x * w0.y) +
		compressHDR(textureLod(tex, vec2(tc0.x, tc12.y), 0.0).rgb) * (w0.x * w12.y) +
		compressHDR(textureLod(tex, vec2(tc12.x, tc12.y), 0.0).rgb) * (w12.x * w12.y) +
		compressHDR(textureLod(tex, vec2(tc3.x, tc12.y), 0.0).rgb) * (w3.x * w12.y) +
		compressHDR(textureLod(tex, vec2(tc12.x, tc3.y), 0.0).rgb) * (w12.x * w3.y);

	float wSum = w12.x * w0.y + w0.x * w12.y + w12.x * w12.y + w3.x * w12.y + w12.x * w3.y;
	return max(res / max(wSum, 1e-5), vec3(0.0));
}

void main() {
	ivec2 sz = imageSize(uOutHistory);
	ivec2 px = ivec2(gl_GlobalInvocationID.xy);

	if (uHistoryValid == 0 && uDebugMode == 0) {
		if (px.x < sz.x && px.y < sz.y) {
			vec4 s = texelFetch(uSceneTex, px, 0);
			imageStore(uOutHistory, px, vec4(max(s.rgb, vec3(0.0)), s.a));
		}
		return;
	}

	ivec2 velSz = textureSize(uVelocityTex, 0);
	ivec2 groupOrigin = ivec2(gl_WorkGroupID.xy) * 8 - 1;
	uint lid = gl_LocalInvocationIndex;

	for (uint i = lid; i < 100u; i += 64u) {
		int ty = int(i / 10u);
		int tx = int(i - uint(ty) * 10u);
		ivec2 sp = clamp(groupOrigin + ivec2(tx, ty), ivec2(0), sz - 1);
		vec4 sc = texelFetch(uSceneTex, sp, 0);
		s_scene[ty][tx] = vec4(rgbToYCoCg(compressHDR(sc.rgb)), sc.a);
		ivec2 vsp = (velSz == sz) ? sp : clamp((sp * velSz) / max(sz, ivec2(1)), ivec2(0), velSz - 1);
		s_vel[ty][tx] = texelFetch(uVelocityTex, vsp, 0);
	}
	barrier();

	if (px.x >= sz.x || px.y >= sz.y) {
		return;
	}

	int lx = int(gl_LocalInvocationID.x) + 1;
	int ly = int(gl_LocalInvocationID.y) + 1;

	vec4 curShared = s_scene[ly][lx];
	vec3 curYC = curShared.rgb;

	float bestZ = 1e20;
	vec2 velUV = vec2(0.0);
	float speedPx = 0.0;

	vec3 m1 = vec3(0.0);
	vec3 m2 = vec3(0.0);
	vec3 nMin = vec3(1e10);
	vec3 nMax = vec3(-1e10);

	for (int dy = -1; dy <= 1; dy++) {
		for (int dx = -1; dx <= 1; dx++) {
			vec4 v = s_vel[ly + dy][lx + dx];
			if (v.b < bestZ) {
				bestZ = v.b;
				velUV = v.rg;
				speedPx = v.a;
			}

			vec3 sYC = s_scene[ly + dy][lx + dx].rgb;
			m1 += sYC;
			m2 += sYC * sYC;
			nMin = min(nMin, sYC);
			nMax = max(nMax, sYC);
		}
	}

	if (uDebugMode == 1) {
		imageStore(uOutHistory, px, vec4(abs(velUV) * 25.0, 0.0, 1.0));
		return;
	}
	if (uDebugMode == 2) {
		imageStore(uOutHistory, px, vec4(abs(uJitterPx) + 0.25, 0.0, 1.0));
		return;
	}

	vec2 texSize = vec2(sz);
	vec2 invTexSize = 1.0 / max(texSize, vec2(1.0));
	vec2 uv = (vec2(px) + 0.5) * invTexSize;
	vec2 prevUV = uv - velUV;
	bool onScreen = (prevUV.x >= 0.0 && prevUV.x <= 1.0 && prevUV.y >= 0.0 && prevUV.y <= 1.0);

	vec3 resolvedYC = curYC;
	float wasClipped = 0.0;

	if (onScreen) {
		vec3 histComp = (uCatmullRom != 0 && speedPx < 1.5)
			? sampleHistoryCatmullRomCompressed(uHistoryTex, prevUV, texSize, invTexSize)
			: compressHDR(textureLod(uHistoryTex, prevUV, 0.0).rgb);
		vec3 histYC = rgbToYCoCg(histComp);

		vec3 boxMin = nMin;
		vec3 boxMax = nMax;
		if (uVarianceClipping != 0) {
			vec3 mean = m1 * (1.0 / 9.0);
			vec3 stddev = sqrt(max(m2 * (1.0 / 9.0) - mean * mean, vec3(0.0)));
			boxMin = max(nMin, mean - stddev * uVarianceGamma);
			boxMax = min(nMax, mean + stddev * uVarianceGamma);
		}

		vec3 clippedYC = clipAABB(boxMin, boxMax, histYC);
		wasClipped = clamp(length(clippedYC - histYC) * 4.0, 0.0, 1.0);

		float wHist = clamp(uHistoryBlend, 0.0, 0.97);
		wHist *= 1.0 - clamp((speedPx / 24.0) * uMotionRejection, 0.0, 0.65);

		resolvedYC = mix(curYC, clippedYC, wHist);
	}

	if (uSharpenIntensity > 0.001) {
		float yN = s_scene[ly - 1][lx].x;
		float yS = s_scene[ly + 1][lx].x;
		float yE = s_scene[ly][lx + 1].x;
		float yW = s_scene[ly][lx - 1].x;
		float yMin = min(min(yN, yS), min(yE, yW));
		float yMax = max(max(yN, yS), max(yE, yW));
		float yAvg = (yN + yS + yE + yW) * 0.25;
		float ySharp = resolvedYC.x + (resolvedYC.x - yAvg) * (uSharpenIntensity * 1.25);
		resolvedYC.x = clamp(ySharp, min(resolvedYC.x, yMin), max(resolvedYC.x, yMax));
	}

	vec3 resolvedLin = uncompressHDR(ycocgToRgb(resolvedYC));

	if (uDebugMode == 3) {
		vec3 curLin = uncompressHDR(ycocgToRgb(curYC));
		vec3 diff = abs(resolvedLin - curLin) * 6.0;
		imageStore(uOutHistory, px, vec4(clamp(diff + vec3(wasClipped * 0.35, 0.0, 0.0), 0.0, 1.0), 1.0));
	} else {
		imageStore(uOutHistory, px, vec4(max(resolvedLin, vec3(0.0)), curShared.a));
	}
}
)GLSL";

} // namespace TAAShaders

#endif // TAA_SHADERS_H
