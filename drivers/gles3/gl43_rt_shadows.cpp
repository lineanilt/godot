// SPDX-License-Identifier: MPL-2.0
#include "gl43_rt_shadows.h"

#include "core/engine.h"
#include "core/math/math_funcs.h"
#include "core/os/os.h"
#include "core/project_settings.h"
#include "drivers/gles3/gl43_effect_helpers.h"
#include "drivers/gles3/rasterizer_storage_gles3.h"
#include "drivers/gles3/shared_gl43_context.h"
#include "modules/modules_enabled.gen.h"
#include "scene/3d/camera.h"
#include "scene/3d/mesh_instance.h"
#include "scene/3d/multimesh_instance.h"
#include "scene/gui/viewport_container.h"
#include "scene/main/scene_tree.h"
#include "scene/main/viewport.h"
#include "scene/resources/material.h"
#include "scene/resources/world.h"
#include "servers/visual_server.h"

#ifdef TOOLS_ENABLED
#include "editor/editor_node.h"
#include "editor/plugins/spatial_editor_plugin.h"
#endif

#ifdef MODULE_CSG_ENABLED
#include "modules/csg/csg_shape.h"
#endif

#include <algorithm>
#include <cmath>
#include <cstring>

#ifndef GL_SHADER_STORAGE_BUFFER
#define GL_SHADER_STORAGE_BUFFER 0x90D2
#endif
#ifndef GL_SHADER_IMAGE_ACCESS_BARRIER_BIT
#define GL_SHADER_IMAGE_ACCESS_BARRIER_BIT 0x00000020
#endif
#ifndef GL_TEXTURE_FETCH_BARRIER_BIT
#define GL_TEXTURE_FETCH_BARRIER_BIT 0x00000008
#endif
#ifndef GL_READ_ONLY
#define GL_READ_ONLY 0x88B8
#endif
#ifndef GL_WRITE_ONLY
#define GL_WRITE_ONLY 0x88B9
#endif
#ifndef GL_RGBA8
#define GL_RGBA8 0x8058
#endif
#ifndef GL_RGBA16F
#define GL_RGBA16F 0x881A
#endif
#ifndef GL_R32F
#define GL_R32F 0x822E
#endif
#ifndef GL_TEXTURE_2D_ARRAY
#define GL_TEXTURE_2D_ARRAY 0x8C1A
#endif
#ifndef GL_FRAMEBUFFER_SRGB
#define GL_FRAMEBUFFER_SRGB 0x8DB9
#endif

namespace {

static const char *RTS_TRACE_HEADER_GLSL = R"GLSL(
#version 430 core
layout (local_size_x = 8, local_size_y = 8, local_size_z = 1) in;

layout (rgba16f, binding = 0) writeonly uniform image2D uOutDirShadow;
layout (rgba8, binding = 1) writeonly uniform image2D uOutLocalShadows;

uniform sampler2D uSceneDepthTex;
uniform sampler2DArray uTexArray;

uniform mat4 uInvProj;
uniform mat4 uCamMatrix;
uniform vec3 uCamPos;

uniform int uHasTLAS;
uniform int uRespectCullMode;
uniform int uAlphaTransmission;
uniform float uNormalBias;
uniform float uRayBias;
uniform int uSamplesPerPixel;
uniform int uFrameIdx;
uniform int uDirOnly;

uniform int uHasDirLight;
uniform vec4 uDirDirRadius;   // xyz = dir toward light, w = angular radius (rad)
uniform float uDirMaxDist;
uniform uint uDirCullMask;

uniform int uLocalCount;
uniform int uTilesX;
uniform int uTilesY;
uniform ivec2 uTraceSize;
)GLSL";

static const char *RTS_TRACE_BODY_GLSL = R"GLSL(
struct ShadowMaterial {
	vec4 albedoAlpha;
	vec4 uvScaleOffset;
	ivec4 flags; // x = albedo_layer, y = alpha_mode, z = cull_mode, w = float_bits(alpha_scissor)
};

struct ShadowLight {
	vec4 posRange;   // xyz = world pos, w = range
	vec4 dirRadius;  // xyz = forward dir (spot), w = soft radius (m)
	vec4 params;     // x = type (1=omni, 2=spot), y = spot_cos_cutoff, z = shape_flags, w = slot
	uvec4 masks;     // x = shadow_cull_mask
};

layout (std430, binding = 5) readonly buffer MaterialBuf { ShadowMaterial materials[]; };
layout (std430, binding = 6) readonly buffer LightBuf    { ShadowLight localLights[]; };

shared int s_tlasStackId[20][64];
shared int s_blasStackId[20][64];

const float PI = 3.14159265359;

float ignNoise(vec2 p) {
	return fract(52.9829189 * fract(dot(p, vec2(0.06711056, 0.00583715))));
}

vec2 r2Sample(int idx, vec2 jitter) {
	return fract(jitter + float(idx) * vec2(0.7548776662, 0.5698402910));
}

vec2 sampleConcentricDisk(vec2 xi) {
	vec2 u = xi * 2.0 - 1.0;
	if (u.x == 0.0 && u.y == 0.0) return vec2(0.0);
	float theta, r;
	if (abs(u.x) > abs(u.y)) {
		r = u.x;
		theta = (PI * 0.25) * (u.y / u.x);
	} else {
		r = u.y;
		theta = (PI * 0.5) - (PI * 0.25) * (u.x / u.y);
	}
	return r * vec2(cos(theta), sin(theta));
}

void buildBasis(vec3 n, out vec3 t, out vec3 b) {
	vec3 up = abs(n.z) < 0.999 ? vec3(0.0, 0.0, 1.0) : vec3(1.0, 0.0, 0.0);
	t = normalize(cross(up, n));
	b = cross(n, t);
}

vec3 getViewPos(vec2 uv, float rawD) {
	vec4 vp = uInvProj * vec4(uv * 2.0 - 1.0, min(rawD, 0.99999) * 2.0 - 1.0, 1.0);
	return vp.xyz / vp.w;
}

bool traverseBLASShadow(int rootNode, int matOffset, int shadowCullMode, vec3 ro, vec3 rd, vec3 invRd, float maxT, inout vec3 vis) {
	if (intersectAABB(blasNodes[rootNode].aabbMin.xyz, blasNodes[rootNode].aabbMax.xyz, ro, invRd, maxT) >= maxT)
		return true;

	uint lid = gl_LocalInvocationIndex;
	int sp = 0;
	s_blasStackId[sp++][lid] = rootNode;

	int matLen = max(materials.length(), 1);

	while (sp > 0) {
		int nodeIdx = s_blasStackId[--sp][lid];
		BVHNode node = blasNodes[nodeIdx];
		int leftOrFirst = floatBitsToInt(node.aabbMin.w);
		int count = floatBitsToInt(node.aabbMax.w);

		if (count > 0) {
			for (int i = 0; i < count; i++) {
				int triIdx = leftOrFirst + i;
				float det, t, u, v;
				if (!rayTriangleGeomIdx(triIdx, ro, rd, maxT, det, t, u, v)) continue;

				int mId = clamp(matOffset + floatBitsToInt(triangles[triIdx].p0.w), 0, matLen - 1);
				ShadowMaterial hm = materials[mId];

				if (shadowCullMode != 0) {
					int cm = hm.flags.z & 3;
					if (cm == 0 && det <= 0.0) continue;
					if (cm == 1 && det >= 0.0) continue;
				}

				int alphaMode = hm.flags.y;
				if (alphaMode == 0) {
					vis = vec3(0.0);
					return false;
				}

				if (uAlphaTransmission == 0) {
					if (alphaMode == 1) {
						vis = vec3(0.0);
						return false;
					}
					continue;
				}

				RTTriangle tri = triangles[triIdx];
				float w = 1.0 - u - v;
				vec2 uv = (w * tri.uv01.xy + u * tri.uv01.zw + v * tri.uv2pad.xy) * hm.uvScaleOffset.xy + hm.uvScaleOffset.zw;
				vec4 alb = hm.albedoAlpha;
				if (hm.flags.x >= 0) {
					alb *= textureLod(uTexArray, vec3(uv, float(hm.flags.x)), 1.0);
				}
				float a = clamp(alb.a, 0.0, 1.0);

				if (alphaMode == 1) {
					float scissor = intBitsToFloat(hm.flags.w);
					if (a >= scissor) {
						vis = vec3(0.0);
						return false;
					}
				} else if (a > 0.01) {
					vis *= mix(vec3(1.0), max(alb.rgb, vec3(0.15)), a) * (1.0 - a);
					if (max(max(vis.r, vis.g), vis.b) < 0.02) {
						vis = vec3(0.0);
						return false;
					}
				}
			}
		} else {
			int left = nodeIdx + 1;
			int right = leftOrFirst;
			if (intersectAABB(blasNodes[left].aabbMin.xyz, blasNodes[left].aabbMax.xyz, ro, invRd, maxT) < maxT && sp < 20)
				s_blasStackId[sp++][lid] = left;
			if (intersectAABB(blasNodes[right].aabbMin.xyz, blasNodes[right].aabbMax.xyz, ro, invRd, maxT) < maxT && sp < 20)
				s_blasStackId[sp++][lid] = right;
		}
	}
	return true;
}

vec3 traceShadowRay(vec3 ro, vec3 rd, float maxDist, uint shadowCullMask) {
	if (uHasTLAS == 0 || tlasNodes.length() == 0) return vec3(1.0);

	vec3 invRd = safeInvDir(rd);
	if (intersectAABB(tlasNodes[0].aabbMin.xyz, tlasNodes[0].aabbMax.xyz, ro, invRd, maxDist) >= maxDist)
		return vec3(1.0);

	uint lid = gl_LocalInvocationIndex;
	int sp = 0;
	s_tlasStackId[sp++][lid] = 0;
	vec3 vis = vec3(1.0);

	while (sp > 0) {
		int nodeIdx = s_tlasStackId[--sp][lid];
		BVHNode node = tlasNodes[nodeIdx];
		int leftOrFirst = floatBitsToInt(node.aabbMin.w);
		int count = floatBitsToInt(node.aabbMax.w);

		if (count > 0) {
			for (int i = 0; i < count; i++) {
				RTInstance inst = instances[tlasIndices[leftOrFirst + i]];
				if ((inst.flags.x & 2) == 0) continue;
				if ((uint(inst.flags.y) & shadowCullMask) == 0u) continue;
				if (intersectAABB(inst.aabbMin.xyz, inst.aabbMax.xyz, ro, invRd, maxDist) >= maxDist) continue;

				int shadowCull = (uRespectCullMode != 0 && (inst.flags.x & 4) == 0) ? 2 : 0;
				vec3 lro = (inst.invModel * vec4(ro, 1.0)).xyz;
				vec3 lrd = (inst.invModel * vec4(rd, 0.0)).xyz;
				if (!traverseBLASShadow(floatBitsToInt(inst.aabbMin.w), floatBitsToInt(inst.aabbMax.w), shadowCull, lro, lrd, safeInvDir(lrd), maxDist, vis))
					return vec3(0.0);
			}
		} else {
			int left = nodeIdx + 1;
			int right = leftOrFirst;
			if (intersectAABB(tlasNodes[left].aabbMin.xyz, tlasNodes[left].aabbMax.xyz, ro, invRd, maxDist) < maxDist && sp < 20)
				s_tlasStackId[sp++][lid] = left;
			if (intersectAABB(tlasNodes[right].aabbMin.xyz, tlasNodes[right].aabbMax.xyz, ro, invRd, maxDist) < maxDist && sp < 20)
				s_tlasStackId[sp++][lid] = right;
		}
	}
	return vis;
}

void main() {
	ivec2 px = ivec2(gl_GlobalInvocationID.xy);
	if (px.x >= uTraceSize.x || px.y >= uTraceSize.y) return;

	vec2 uv = (vec2(px) + 0.5) / vec2(uTraceSize);
	ivec2 sceneSz = textureSize(uSceneDepthTex, 0);
	ivec2 spx = clamp(ivec2(uv * vec2(sceneSz)), ivec2(0), sceneSz - 1);
	float rawD = texelFetch(uSceneDepthTex, spx, 0).r;

	if (rawD >= 0.99999) {
		imageStore(uOutDirShadow, px, vec4(1.0, 1.0, 1.0, -1.0));
		if (uDirOnly == 0) {
			int totalTiles = uTilesX * uTilesY;
			for (int t = 0; t < totalTiles; t++) {
				ivec2 dstPx = ivec2((t % uTilesX) * uTraceSize.x + px.x, (t / uTilesX) * uTraceSize.y + px.y);
				imageStore(uOutLocalShadows, dstPx, vec4(1.0));
			}
		}
		return;
	}

	ivec2 spxL = clamp(spx - ivec2(1, 0), ivec2(0), sceneSz - 1);
	ivec2 spxR = clamp(spx + ivec2(1, 0), ivec2(0), sceneSz - 1);
	ivec2 spxD = clamp(spx - ivec2(0, 1), ivec2(0), sceneSz - 1);
	ivec2 spxU = clamp(spx + ivec2(0, 1), ivec2(0), sceneSz - 1);

	vec2 suv  = (vec2(spx)  + 0.5) / vec2(sceneSz);
	vec2 suvL = (vec2(spxL) + 0.5) / vec2(sceneSz);
	vec2 suvR = (vec2(spxR) + 0.5) / vec2(sceneSz);
	vec2 suvD = (vec2(spxD) + 0.5) / vec2(sceneSz);
	vec2 suvU = (vec2(spxU) + 0.5) / vec2(sceneSz);

	float dL = texelFetch(uSceneDepthTex, spxL, 0).r;
	float dR = texelFetch(uSceneDepthTex, spxR, 0).r;
	float dD = texelFetch(uSceneDepthTex, spxD, 0).r;
	float dU = texelFetch(uSceneDepthTex, spxU, 0).r;

	vec3 pC = getViewPos(suv, rawD);
	vec3 pL = getViewPos(suvL, dL);
	vec3 pR = getViewPos(suvR, dR);
	vec3 pD = getViewPos(suvD, dD);
	vec3 pU = getViewPos(suvU, dU);

	float diffL = (dL < 0.99999) ? abs(pC.z - pL.z) : 1e20;
	float diffR = (dR < 0.99999) ? abs(pR.z - pC.z) : 1e20;
	float diffD = (dD < 0.99999) ? abs(pC.z - pD.z) : 1e20;
	float diffU = (dU < 0.99999) ? abs(pU.z - pC.z) : 1e20;

	vec3 dX = (diffR < diffL) ? (pR - pC) : (pC - pL);
	vec3 dY = (diffU < diffD) ? (pU - pC) : (pC - pD);
	float len2X = dot(dX, dX);
	float len2Y = dot(dY, dY);
	vec3 toCamView = (abs(uInvProj[2][3]) < 1e-5) ? vec3(0.0, 0.0, 1.0) : normalize(-pC);
	vec3 viewN = toCamView;
	if (len2X > 1e-16 && len2Y > 1e-16) {
		vec3 viewNRaw = cross(dX * inversesqrt(len2X), dY * inversesqrt(len2Y));
		float vnLen2 = dot(viewNRaw, viewNRaw);
		if (vnLen2 > 1e-8) {
			viewN = viewNRaw * inversesqrt(vnLen2);
		}
	}
	if (dot(viewN, toCamView) < 0.0) {
		viewN = -viewN;
	}

	vec3 worldPos = (uCamMatrix * vec4(pC, 1.0)).xyz;
	vec3 worldN = normalize(mat3(uCamMatrix) * viewN);
	float linearZ = max(-pC.z, 0.001);
	float camDist = length(uCamPos - worldPos);
	vec3 rayOrigin = worldPos + worldN * max(uNormalBias, camDist * 0.0005);

	vec2 baseJitter = vec2(
		fract(ignNoise(vec2(px)) + float(uFrameIdx & 255) * 0.61803398875),
		fract(ignNoise(vec2(px.yx) + vec2(17.3, 41.9)) + float(uFrameIdx & 255) * 0.7548776662)
	);

	// 1. Directional Light Shadow
	vec3 dirVis = vec3(1.0);
	if (uHasDirLight != 0 && camDist < uDirMaxDist) {
		vec3 L = normalize(uDirDirRadius.xyz);
		if (dot(worldN, L) < -0.20) {
			dirVis = vec3(0.0);
		} else {
			float angRad = uDirDirRadius.w;
			int spp = (angRad > 0.0001) ? clamp(uSamplesPerPixel, 1, 8) : 1;
			vec3 T, B;
			buildBasis(L, T, B);
			vec3 acc = vec3(0.0);
			for (int s = 0; s < 8; s++) {
				if (s >= spp) break;
				vec3 rd = L;
				if (angRad > 0.0001) {
					vec2 d = sampleConcentricDisk(r2Sample(s, baseJitter)) * angRad;
					rd = normalize(L + T * d.x + B * d.y);
				}
				acc += traceShadowRay(rayOrigin + rd * uRayBias, rd, uDirMaxDist, uDirCullMask);
			}
			dirVis = acc / float(spp);
		}
	}
	imageStore(uOutDirShadow, px, vec4(dirVis, linearZ));

	if (uDirOnly != 0) return;

	// 2. Local Omni & Spot Lights Packed 4-per-Tile in 2D Grid
	int totalTiles = uTilesX * uTilesY;
	for (int t = 0; t < totalTiles; t++) {
		vec4 tileVis = vec4(1.0);
		for (int c = 0; c < 4; c++) {
			int li = t * 4 + c;
			if (li >= uLocalCount) break;

			ShadowLight sl = localLights[li];
			int ltype = int(sl.params.x + 0.5);
			int shapeFlags = int(sl.params.z + 0.5);
			bool isTube = (shapeFlags & 2) != 0;
			float range = max(sl.posRange.w, 0.001);

			vec3 toLight = sl.posRange.xyz - worldPos;
			float dist = length(toLight);
			bool inBounds = (dist < range && dist > 0.0005);

			vec3 baseDir = vec3(0.0, 1.0, 0.0);
			float maxT = dist;

			if (inBounds) {
				if (ltype == 2 && isTube) {
					vec3 spotFwd = normalize(sl.dirRadius.xyz);
					float projZ = dot(worldPos - sl.posRange.xyz, spotFwd);
					if (projZ <= 0.0005 || projZ >= range) {
						inBounds = false;
					} else {
						baseDir = -spotFwd;
						maxT = projZ;
					}
				} else {
					baseDir = toLight / dist;
					if (ltype == 2) {
						vec3 spotFwd = normalize(sl.dirRadius.xyz);
						float scos = dot(-baseDir, spotFwd);
						bool isSquare = (shapeFlags & 1) != 0;
						float cutoffMargin = isSquare ? (sl.params.y * 0.65 - 0.05) : (sl.params.y - 0.05);
						if (scos < cutoffMargin) {
							inBounds = false;
						}
					}
				}
			}

			if (!inBounds) {
				tileVis[c] = 1.0;
				continue;
			}

			if (dot(worldN, baseDir) < -0.20) {
				tileVis[c] = 0.0;
				continue;
			}

			float softRad = sl.dirRadius.w;
			int spp = (softRad > 0.0001) ? clamp(uSamplesPerPixel, 1, 8) : 1;
			vec3 T, B;
			buildBasis(baseDir, T, B);
			float acc = 0.0;

			for (int s = 0; s < 8; s++) {
				if (s >= spp) break;
				vec3 rd = baseDir;
				float tMax = maxT;
				if (softRad > 0.0001) {
					vec2 d = sampleConcentricDisk(r2Sample(s + li * 3, baseJitter)) * softRad;
					if (ltype == 2 && isTube) {
						vec3 target = worldPos + baseDir * maxT + T * d.x + B * d.y;
						vec3 delta = target - rayOrigin;
						tMax = length(delta);
						rd = delta / max(tMax, 0.0001);
					} else {
						vec3 target = sl.posRange.xyz + T * d.x + B * d.y;
						vec3 delta = target - rayOrigin;
						tMax = length(delta);
						rd = delta / max(tMax, 0.0001);
					}
				}
				float rayLen = max(tMax - uRayBias, 0.001);
				vec3 v = traceShadowRay(rayOrigin + rd * uRayBias, rd, rayLen, sl.masks.x);
				acc += dot(v, vec3(0.2126, 0.7152, 0.0722));
			}

			tileVis[c] = clamp(acc / float(spp), 0.0, 1.0);
		}

		ivec2 dstPx = ivec2((t % uTilesX) * uTraceSize.x + px.x, (t / uTilesX) * uTraceSize.y + px.y);
		imageStore(uOutLocalShadows, dstPx, tileVis);
	}
}
)GLSL";

static const char *RTS_TEMPORAL_COMPUTE_GLSL = R"GLSL(
#version 430 core
layout (local_size_x = 8, local_size_y = 8, local_size_z = 1) in;

layout (rgba16f, binding = 0) writeonly uniform image2D uOutDirHist;
layout (rgba8, binding = 1) writeonly uniform image2D uOutLocalHist;
layout (r32f, binding = 2) writeonly uniform image2D uOutPrevDepth;

uniform sampler2D uCurDirTex;
uniform sampler2D uHistDirTex;
uniform sampler2D uCurLocalTex;
uniform sampler2D uHistLocalTex;
uniform sampler2D uSceneDepthTex;
uniform sampler2D uPrevDepthTex;

uniform mat4 uInvViewProj;
uniform mat4 uPrevViewProj;
uniform int uHistoryValid;
uniform float uBlend;
uniform int uDirOnly;
uniform int uTilesX;
uniform int uTilesY;
uniform ivec2 uTraceSize;

void main() {
	ivec2 px = ivec2(gl_GlobalInvocationID.xy);
	if (px.x >= uTraceSize.x || px.y >= uTraceSize.y) return;

	vec4 curDir = texelFetch(uCurDirTex, px, 0);
	float curLinZ = curDir.a;

	vec2 uv = (vec2(px) + 0.5) / vec2(uTraceSize);
	ivec2 sceneSz = textureSize(uSceneDepthTex, 0);
	ivec2 spx = clamp(ivec2(uv * vec2(sceneSz)), ivec2(0), sceneSz - 1);
	float rawD = texelFetch(uSceneDepthTex, spx, 0).r;
	imageStore(uOutPrevDepth, px, vec4(rawD, 0.0, 0.0, 0.0));

	bool reprojectValid = false;
	vec2 prevUv = vec2(0.0);

	if (uHistoryValid != 0 && curLinZ >= 0.0 && rawD < 0.99999) {
		vec4 wp = uInvViewProj * vec4(uv * 2.0 - 1.0, rawD * 2.0 - 1.0, 1.0);
		wp.xyz /= wp.w;

		vec4 prevClip = uPrevViewProj * vec4(wp.xyz, 1.0);
		if (prevClip.w > 0.001) {
			prevUv = (prevClip.xy / prevClip.w) * 0.5 + 0.5;
			if (prevUv.x >= 0.0 && prevUv.x <= 1.0 && prevUv.y >= 0.0 && prevUv.y <= 1.0) {
				float prevRawD = textureLod(uPrevDepthTex, prevUv, 0.0).r;
				if (prevRawD < 0.99999) {
					vec4 prevWp = inverse(uPrevViewProj) * vec4(prevUv * 2.0 - 1.0, prevRawD * 2.0 - 1.0, 1.0);
					prevWp.xyz /= prevWp.w;
					if (length(prevWp.xyz - wp.xyz) < max(0.15, curLinZ * 0.06)) {
						reprojectValid = true;
					}
				}
			}
		}
	}

	// 1. Directional Shadow Temporal
	vec3 outDirRGB = curDir.rgb;
	if (reprojectValid) {
		vec3 m1 = vec3(0.0);
		vec3 m2 = vec3(0.0);
		vec3 nMin = curDir.rgb;
		vec3 nMax = curDir.rgb;
		float cnt = 0.0;
		for (int dy = -1; dy <= 1; dy++) {
			for (int dx = -1; dx <= 1; dx++) {
				ivec2 np = clamp(px + ivec2(dx, dy), ivec2(0), uTraceSize - 1);
				vec4 s = texelFetch(uCurDirTex, np, 0);
				if (s.a >= 0.0) {
					m1 += s.rgb;
					m2 += s.rgb * s.rgb;
					nMin = min(nMin, s.rgb);
					nMax = max(nMax, s.rgb);
					cnt += 1.0;
				}
			}
		}
		if (cnt > 0.5) {
			vec3 mean = m1 / cnt;
			vec3 stddev = sqrt(max(m2 / cnt - mean * mean, vec3(0.0)));
			vec3 bMin = max(nMin - vec3(0.01), mean - stddev * 1.75 - vec3(0.01));
			vec3 bMax = min(nMax + vec3(0.01), mean + stddev * 1.75 + vec3(0.01));
			vec3 hist = clamp(textureLod(uHistDirTex, prevUv, 0.0).rgb, bMin, bMax);
			outDirRGB = mix(hist, curDir.rgb, clamp(uBlend, 0.02, 1.0));
		}
	}
	imageStore(uOutDirHist, px, vec4(outDirRGB, curLinZ));

	if (uDirOnly != 0) return;

	// 2. Local Lights Tile Grid Temporal
	int totalTiles = uTilesX * uTilesY;
	vec2 invGrid = vec2(1.0) / vec2(float(uTilesX), float(uTilesY));
	vec2 halfTexel = 0.5 / vec2(uTraceSize);
	vec2 clampedPrevLocal = clamp(prevUv, halfTexel, 1.0 - halfTexel);

	for (int t = 0; t < totalTiles; t++) {
		ivec2 tileOrigin = ivec2((t % uTilesX) * uTraceSize.x, (t / uTilesX) * uTraceSize.y);
		vec4 curL = texelFetch(uCurLocalTex, tileOrigin + px, 0);
		vec4 outL = curL;

		if (reprojectValid) {
			vec4 m1 = vec4(0.0);
			vec4 m2 = vec4(0.0);
			vec4 nMin = curL;
			vec4 nMax = curL;
			for (int dy = -1; dy <= 1; dy++) {
				for (int dx = -1; dx <= 1; dx++) {
					ivec2 np = clamp(px + ivec2(dx, dy), ivec2(0), uTraceSize - 1);
					vec4 s = texelFetch(uCurLocalTex, tileOrigin + np, 0);
					m1 += s;
					m2 += s * s;
					nMin = min(nMin, s);
					nMax = max(nMax, s);
				}
			}
			vec4 mean = m1 * (1.0 / 9.0);
			vec4 stddev = sqrt(max(m2 * (1.0 / 9.0) - mean * mean, vec4(0.0)));
			vec4 bMin = max(nMin - vec4(0.01), mean - stddev * 1.75 - vec4(0.01));
			vec4 bMax = min(nMax + vec4(0.01), mean + stddev * 1.75 + vec4(0.01));

			vec2 tileUv = (vec2(t % uTilesX, t / uTilesX) + clampedPrevLocal) * invGrid;
			vec4 histL = clamp(textureLod(uHistLocalTex, tileUv, 0.0), bMin, bMax);
			outL = mix(histL, curL, clamp(uBlend, 0.02, 1.0));
		}

		imageStore(uOutLocalHist, tileOrigin + px, clamp(outL, vec4(0.0), vec4(1.0)));
	}
}
)GLSL";

static const char *RTS_DENOISE_COMPUTE_GLSL = R"GLSL(
#version 430 core
layout (local_size_x = 8, local_size_y = 8, local_size_z = 1) in;

layout (rgba16f, binding = 0) writeonly uniform image2D uOutDir;
layout (rgba8, binding = 1) writeonly uniform image2D uOutLocal;

uniform sampler2D uSrcDirTex;
uniform sampler2D uSrcLocalTex;
uniform int uStepSize;
uniform int uDirOnly;
uniform int uTilesX;
uniform int uTilesY;
uniform ivec2 uTraceSize;

void main() {
	ivec2 px = ivec2(gl_GlobalInvocationID.xy);
	if (px.x >= uTraceSize.x || px.y >= uTraceSize.y) return;

	vec4 cDir = texelFetch(uSrcDirTex, px, 0);
	if (cDir.a < 0.0) {
		imageStore(uOutDir, px, cDir);
		if (uDirOnly == 0) {
			int totalTiles = uTilesX * uTilesY;
			for (int t = 0; t < totalTiles; t++) {
				ivec2 tileOrigin = ivec2((t % uTilesX) * uTraceSize.x, (t / uTilesX) * uTraceSize.y);
				imageStore(uOutLocal, tileOrigin + px, vec4(1.0));
			}
		}
		return;
	}

	float cZ = cDir.a;
	float sigmaZ = max(0.04, cZ * 0.025);
	const float kernel[3] = float[3](0.25, 0.5, 0.25);

	vec3 dirSum = cDir.rgb * 0.25;
	float wSum = 0.25;

	float weights[9];
	ivec2 nCoords[9];

	int idx = 0;
	for (int dy = -1; dy <= 1; dy++) {
		for (int dx = -1; dx <= 1; dx++) {
			ivec2 np = clamp(px + ivec2(dx, dy) * uStepSize, ivec2(0), uTraceSize - 1);
			nCoords[idx] = np;
			if (dx == 0 && dy == 0) {
				weights[idx] = 0.0;
				idx++;
				continue;
			}
			vec4 nDir = texelFetch(uSrcDirTex, np, 0);
			if (nDir.a < 0.0) {
				weights[idx] = 0.0;
				idx++;
				continue;
			}
			float dz = (cZ - nDir.a) / sigmaZ;
			float w = kernel[dx + 1] * kernel[dy + 1] * exp(-0.5 * dz * dz);
			weights[idx] = w;
			dirSum += nDir.rgb * w;
			wSum += w;
			idx++;
		}
	}

	imageStore(uOutDir, px, vec4(dirSum / max(wSum, 1e-5), cZ));

	if (uDirOnly != 0) return;

	int totalTiles = uTilesX * uTilesY;
	for (int t = 0; t < totalTiles; t++) {
		ivec2 tileOrigin = ivec2((t % uTilesX) * uTraceSize.x, (t / uTilesX) * uTraceSize.y);
		vec4 localSum = texelFetch(uSrcLocalTex, tileOrigin + px, 0) * 0.25;
		for (int k = 0; k < 9; k++) {
			float w = weights[k];
			if (w > 0.0) {
				localSum += texelFetch(uSrcLocalTex, tileOrigin + nCoords[k], 0) * w;
			}
		}
		imageStore(uOutLocal, tileOrigin + px, clamp(localSum / max(wSum, 1e-5), vec4(0.0), vec4(1.0)));
	}
}
)GLSL";

static void _camera_matrix_to_float16(const CameraMatrix &p_cm, float r_out[16]) {
	for (int c = 0; c < 4; c++) {
		for (int r = 0; r < 4; r++) {
			r_out[c * 4 + r] = (float)p_cm.matrix[c][r];
		}
	}
}

} // namespace

GL43RTShadows *GL43RTShadows::singleton = nullptr;

GL43RTShadows *GL43RTShadows::get_singleton() {
	if (!singleton) {
		singleton = memnew(GL43RTShadows);
	}
	return singleton;
}

void GL43RTShadows::register_project_settings() {
	if (!ProjectSettings::get_singleton()) {
		return;
	}

	GLOBAL_DEF("rendering/quality/ray_traced_shadows/enabled", false);
	GLOBAL_DEF("rendering/quality/ray_traced_shadows/editor_preview", true);

	GLOBAL_DEF("rendering/quality/ray_traced_shadows/resolution_scale", 1.0f);
	ProjectSettings::get_singleton()->set_custom_property_info("rendering/quality/ray_traced_shadows/resolution_scale", PropertyInfo(Variant::REAL, "rendering/quality/ray_traced_shadows/resolution_scale", PROPERTY_HINT_RANGE, "0.25,1.0,0.05"));

	GLOBAL_DEF("rendering/quality/ray_traced_shadows/samples_per_pixel", 1);
	ProjectSettings::get_singleton()->set_custom_property_info("rendering/quality/ray_traced_shadows/samples_per_pixel", PropertyInfo(Variant::INT, "rendering/quality/ray_traced_shadows/samples_per_pixel", PROPERTY_HINT_RANGE, "1,8,1"));

	GLOBAL_DEF("rendering/quality/ray_traced_shadows/soft_shadow_scale", 1.0f);
	ProjectSettings::get_singleton()->set_custom_property_info("rendering/quality/ray_traced_shadows/soft_shadow_scale", PropertyInfo(Variant::REAL, "rendering/quality/ray_traced_shadows/soft_shadow_scale", PROPERTY_HINT_RANGE, "0.0,4.0,0.05"));

	GLOBAL_DEF("rendering/quality/ray_traced_shadows/temporal_accumulation", true);
	GLOBAL_DEF("rendering/quality/ray_traced_shadows/temporal_blend", 0.18f);
	ProjectSettings::get_singleton()->set_custom_property_info("rendering/quality/ray_traced_shadows/temporal_blend", PropertyInfo(Variant::REAL, "rendering/quality/ray_traced_shadows/temporal_blend", PROPERTY_HINT_RANGE, "0.02,1.0,0.02"));

	GLOBAL_DEF("rendering/quality/ray_traced_shadows/spatial_denoise_passes", 2);
	ProjectSettings::get_singleton()->set_custom_property_info("rendering/quality/ray_traced_shadows/spatial_denoise_passes", PropertyInfo(Variant::INT, "rendering/quality/ray_traced_shadows/spatial_denoise_passes", PROPERTY_HINT_RANGE, "0,5,1"));

	GLOBAL_DEF("rendering/quality/ray_traced_shadows/alpha_shadow_transmission", true);
	GLOBAL_DEF("rendering/quality/ray_traced_shadows/respect_material_cull_mode", true);

	GLOBAL_DEF("rendering/quality/ray_traced_shadows/normal_bias", 0.005f);
	ProjectSettings::get_singleton()->set_custom_property_info("rendering/quality/ray_traced_shadows/normal_bias", PropertyInfo(Variant::REAL, "rendering/quality/ray_traced_shadows/normal_bias", PROPERTY_HINT_RANGE, "0.0005,0.05,0.0005"));

	GLOBAL_DEF("rendering/quality/ray_traced_shadows/ray_bias", 0.005f);
	ProjectSettings::get_singleton()->set_custom_property_info("rendering/quality/ray_traced_shadows/ray_bias", PropertyInfo(Variant::REAL, "rendering/quality/ray_traced_shadows/ray_bias", PROPERTY_HINT_RANGE, "0.0005,0.05,0.0005"));

	GLOBAL_DEF("rendering/quality/ray_traced_shadows/max_local_lights", 16);
	ProjectSettings::get_singleton()->set_custom_property_info("rendering/quality/ray_traced_shadows/max_local_lights", PropertyInfo(Variant::INT, "rendering/quality/ray_traced_shadows/max_local_lights", PROPERTY_HINT_ENUM, "4:4,8:8,12:12,16:16,24:24,32:32"));

	GLOBAL_DEF("rendering/quality/ray_traced_shadows/mesh_cull_distance", 80.0f);
	ProjectSettings::get_singleton()->set_custom_property_info("rendering/quality/ray_traced_shadows/mesh_cull_distance", PropertyInfo(Variant::REAL, "rendering/quality/ray_traced_shadows/mesh_cull_distance", PROPERTY_HINT_RANGE, "5.0,500.0,5.0"));

	GLOBAL_DEF("rendering/quality/ray_traced_shadows/mesh_cull_min_angle", 0.008f);
	ProjectSettings::get_singleton()->set_custom_property_info("rendering/quality/ray_traced_shadows/mesh_cull_min_angle", PropertyInfo(Variant::REAL, "rendering/quality/ray_traced_shadows/mesh_cull_min_angle", PROPERTY_HINT_RANGE, "0.0,0.1,0.002"));

	GLOBAL_DEF("rendering/quality/ray_traced_shadows/max_tlas_instances", 0);
	ProjectSettings::get_singleton()->set_custom_property_info("rendering/quality/ray_traced_shadows/max_tlas_instances", PropertyInfo(Variant::INT, "rendering/quality/ray_traced_shadows/max_tlas_instances", PROPERTY_HINT_RANGE, "0,8192,16"));

	GLOBAL_DEF("rendering/quality/ray_traced_shadows/blas_builds_per_frame", 0);
	ProjectSettings::get_singleton()->set_custom_property_info("rendering/quality/ray_traced_shadows/blas_builds_per_frame", PropertyInfo(Variant::INT, "rendering/quality/ray_traced_shadows/blas_builds_per_frame", PROPERTY_HINT_RANGE, "0,64,1"));

	GLOBAL_DEF("rendering/quality/ray_traced_shadows/skinned_meshes", true);
	GLOBAL_DEF("rendering/quality/ray_traced_shadows/mesh_simplification", false);
	GLOBAL_DEF("rendering/quality/ray_traced_shadows/mesh_simplification_ratio", 0.5f);
	ProjectSettings::get_singleton()->set_custom_property_info("rendering/quality/ray_traced_shadows/mesh_simplification_ratio", PropertyInfo(Variant::REAL, "rendering/quality/ray_traced_shadows/mesh_simplification_ratio", PROPERTY_HINT_RANGE, "0.1,1.0,0.05"));
}

GL43RTShadows::GL43RTShadows() {
	singleton = this;
}

GL43RTShadows::~GL43RTShadows() {
	finalize();
	if (singleton == this) {
		singleton = nullptr;
	}
}

void GL43RTShadows::_bind_methods() {
	ClassDB::bind_method(D_METHOD("_ensure_idle_connected"), &GL43RTShadows::_ensure_idle_connected);
	ClassDB::bind_method(D_METHOD("_on_idle_frame"), &GL43RTShadows::_on_idle_frame);
}

void GL43RTShadows::initialize() {
	if (!settings_registered) {
		register_project_settings();
		settings_registered = true;
	}
	if (!ClassDB::class_exists("GL43RTShadows")) {
		ClassDB::register_virtual_class<GL43RTShadows>();
	}
	sync_settings();
	initialized = true;
}

void GL43RTShadows::finalize() {
	if (idle_connected && SceneTree::get_singleton() && SceneTree::get_singleton()->is_connected("idle_frame", this, "_on_idle_frame")) {
		SceneTree::get_singleton()->disconnect("idle_frame", this, "_on_idle_frame");
		idle_connected = false;
	}
	_cleanup_gl_resources();
	initialized = false;
}

void GL43RTShadows::sync_settings() {
	ProjectSettings *ps = ProjectSettings::get_singleton();
	if (!ps) {
		return;
	}

	bool prev_enabled = enabled;
	float prev_scale = resolution_scale;
	bool prev_temp = temporal_accumulation;
	int prev_max_local = max_local_lights;
	bool prev_simpl = mesh_simplification;
	float prev_simpl_ratio = mesh_simplification_ratio;

	if (ps->has_setting("rendering/quality/ray_traced_shadows/enabled")) {
		enabled = bool(ps->get("rendering/quality/ray_traced_shadows/enabled"));
	}
	if (ps->has_setting("rendering/quality/ray_traced_shadows/editor_preview")) {
		editor_preview = bool(ps->get("rendering/quality/ray_traced_shadows/editor_preview"));
	}
	if (ps->has_setting("rendering/quality/ray_traced_shadows/resolution_scale")) {
		resolution_scale = CLAMP(float(ps->get("rendering/quality/ray_traced_shadows/resolution_scale")), 0.25f, 1.0f);
	}
	if (ps->has_setting("rendering/quality/ray_traced_shadows/samples_per_pixel")) {
		samples_per_pixel = CLAMP(int(ps->get("rendering/quality/ray_traced_shadows/samples_per_pixel")), 1, 8);
	}
	if (ps->has_setting("rendering/quality/ray_traced_shadows/soft_shadow_scale")) {
		soft_shadow_scale = CLAMP(float(ps->get("rendering/quality/ray_traced_shadows/soft_shadow_scale")), 0.0f, 4.0f);
	}
	if (ps->has_setting("rendering/quality/ray_traced_shadows/temporal_accumulation")) {
		temporal_accumulation = bool(ps->get("rendering/quality/ray_traced_shadows/temporal_accumulation"));
	}
	if (ps->has_setting("rendering/quality/ray_traced_shadows/temporal_blend")) {
		temporal_blend = CLAMP(float(ps->get("rendering/quality/ray_traced_shadows/temporal_blend")), 0.02f, 1.0f);
	}
	if (ps->has_setting("rendering/quality/ray_traced_shadows/spatial_denoise_passes")) {
		spatial_denoise_passes = CLAMP(int(ps->get("rendering/quality/ray_traced_shadows/spatial_denoise_passes")), 0, 5);
	}
	if (ps->has_setting("rendering/quality/ray_traced_shadows/alpha_shadow_transmission")) {
		alpha_shadow_transmission = bool(ps->get("rendering/quality/ray_traced_shadows/alpha_shadow_transmission"));
	}
	if (ps->has_setting("rendering/quality/ray_traced_shadows/respect_material_cull_mode")) {
		respect_material_cull_mode = bool(ps->get("rendering/quality/ray_traced_shadows/respect_material_cull_mode"));
	}
	if (ps->has_setting("rendering/quality/ray_traced_shadows/normal_bias")) {
		normal_bias = CLAMP(float(ps->get("rendering/quality/ray_traced_shadows/normal_bias")), 0.0005f, 0.05f);
	}
	if (ps->has_setting("rendering/quality/ray_traced_shadows/ray_bias")) {
		ray_bias = CLAMP(float(ps->get("rendering/quality/ray_traced_shadows/ray_bias")), 0.0005f, 0.05f);
	}
	if (ps->has_setting("rendering/quality/ray_traced_shadows/max_local_lights")) {
		max_local_lights = CLAMP(((int(ps->get("rendering/quality/ray_traced_shadows/max_local_lights")) + 3) / 4) * 4, 4, (int)MAX_LOCAL_LIGHTS);
	}
	if (ps->has_setting("rendering/quality/ray_traced_shadows/mesh_cull_distance")) {
		mesh_cull_distance = MAX(float(ps->get("rendering/quality/ray_traced_shadows/mesh_cull_distance")), 5.0f);
	}
	if (ps->has_setting("rendering/quality/ray_traced_shadows/mesh_cull_min_angle")) {
		mesh_cull_min_angle = CLAMP(float(ps->get("rendering/quality/ray_traced_shadows/mesh_cull_min_angle")), 0.0f, 0.1f);
	}
	if (ps->has_setting("rendering/quality/ray_traced_shadows/max_tlas_instances")) {
		max_tlas_instances = CLAMP(int(ps->get("rendering/quality/ray_traced_shadows/max_tlas_instances")), 0, 8192);
	}
	if (ps->has_setting("rendering/quality/ray_traced_shadows/blas_builds_per_frame")) {
		blas_builds_per_frame = CLAMP(int(ps->get("rendering/quality/ray_traced_shadows/blas_builds_per_frame")), 0, 64);
	}
	if (ps->has_setting("rendering/quality/ray_traced_shadows/skinned_meshes")) {
		skinned_meshes = bool(ps->get("rendering/quality/ray_traced_shadows/skinned_meshes"));
	}
	if (ps->has_setting("rendering/quality/ray_traced_shadows/mesh_simplification")) {
		mesh_simplification = bool(ps->get("rendering/quality/ray_traced_shadows/mesh_simplification"));
	}
	if (ps->has_setting("rendering/quality/ray_traced_shadows/mesh_simplification_ratio")) {
		mesh_simplification_ratio = CLAMP(float(ps->get("rendering/quality/ray_traced_shadows/mesh_simplification_ratio")), 0.1f, 1.0f);
	}

	if (prev_enabled != enabled || std::abs(prev_scale - resolution_scale) > 0.001f || prev_temp != temporal_accumulation || prev_max_local != max_local_lights) {
		reset_history();
	}
	if (prev_simpl != mesh_simplification || std::abs(prev_simpl_ratio - mesh_simplification_ratio) > 0.001f) {
		invalidate_geometry();
	}

	bool in_editor = Engine::get_singleton() && Engine::get_singleton()->is_editor_hint();
	bool separate_rt = (!in_editor && OS::get_singleton() && OS::get_singleton()->get_render_thread_mode() == OS::RENDER_SEPARATE_THREAD);
	if (is_active()) {
		if (separate_rt) {
			if (!idle_connected) {
				call_deferred("_ensure_idle_connected");
			}
		} else {
			collect_scene_snapshot();
		}
	} else {
		GL43EffectHelpers::release_rt_shader_init_owner(this);
	}
}

void GL43RTShadows::step_gl_init() {
	if (!is_active() || gl_ready || gl_failed) {
		return;
	}
	SharedGL43Context::ScopedScope gl43;
	if (gl43.is_active()) {
		_init_gl_resources();
	}
}

void GL43RTShadows::_ensure_idle_connected() {
	if (idle_connected || !SceneTree::get_singleton()) {
		return;
	}
	if (!SceneTree::get_singleton()->is_connected("idle_frame", this, "_on_idle_frame")) {
		SceneTree::get_singleton()->connect("idle_frame", this, "_on_idle_frame");
	}
	idle_connected = true;
}

void GL43RTShadows::_on_idle_frame() {
	if (!is_active()) {
		return;
	}
	collect_scene_snapshot();
}

bool GL43RTShadows::is_active() const {
	if (!enabled) {
		return false;
	}
	if (Engine::get_singleton() && Engine::get_singleton()->is_editor_hint() && !editor_preview) {
		return false;
	}
	if (!SharedGL43Context::get_singleton() || !SharedGL43Context::get_singleton()->is_available()) {
		return false;
	}
	return true;
}

void GL43RTShadows::invalidate_geometry() {
	MutexLock lock(scene_mutex);
	for (auto &kv : vp_states) {
		kv.second.raytracer.invalidate_blas_cache();
	}
}

void GL43RTShadows::reset_history() {
	MutexLock lock(scene_mutex);
	for (auto &kv : vp_states) {
		kv.second.hist.history_valid = false;
	}
}

GL43Raytracer::SimplificationConfig GL43RTShadows::_get_simplification_config() const {
	GL43Raytracer::SimplificationConfig cfg;
	cfg.enabled = mesh_simplification;
	cfg.mode = GL43Raytracer::SIMPLIFY_QEM;
	cfg.ratio = mesh_simplification_ratio;
	cfg.min_triangles = 128;
	cfg.max_error = 0.05f;
	cfg.preserve_seams = true;
	cfg.simplify_skinned = false;
	cfg.simplify_gbuffer = false;
	return cfg;
}

void GL43RTShadows::collect_scene_snapshot() {
	SceneTree *tree = SceneTree::get_singleton();
	if (!tree || !tree->get_root()) {
		return;
	}

	bool in_editor = Engine::get_singleton() && Engine::get_singleton()->is_editor_hint();
	Node *edited_scene = nullptr;
	Viewport *scene_root_vp = nullptr;
#ifdef TOOLS_ENABLED
	if (in_editor && EditorNode::get_singleton()) {
		edited_scene = EditorNode::get_singleton()->get_edited_scene();
		scene_root_vp = EditorNode::get_singleton()->get_scene_root();
	}
#endif

#ifdef MODULE_CSG_ENABLED
	struct CsgEntry {
		CSGShape *csg;
		Transform local_xf;
		Ref<Mesh> mesh;
	};
#endif

	struct WorldBucket {
		std::vector<MeshInstance *> meshes;
		std::vector<MultiMeshInstance *> multimeshes;
		std::vector<Ref<Mesh>> extra_meshes;
#ifdef MODULE_CSG_ENABLED
		std::vector<CsgEntry> csg_entries;
#endif
	};

	struct ActiveViewport {
		uint64_t rt_key = 0;
		World *world = nullptr;
		Vector3 cam_pos;
	};

	std::unordered_map<World *, WorldBucket> world_buckets;
	std::vector<ActiveViewport> active_vps;

	struct Collector {
		static void visit(Node *n, World *cur_world, Viewport *scene_root, Node *edited_root, bool editor,
				std::unordered_map<World *, WorldBucket> &out_buckets,
				std::vector<ActiveViewport> &out_vps) {
			if (Viewport *vp = Object::cast_to<Viewport>(n)) {
				Ref<World> vw = vp->find_world();
				cur_world = vw.ptr();
				if (cur_world != nullptr && vp->get_camera() != nullptr && vp->get_usage() == Viewport::USAGE_3D && GL43EffectHelpers::viewport_renders_effects(vp)) {
					Size2 sz = vp->get_size();
					bool include_vp = false;
					if (editor) {
						ViewportContainer *vc = Object::cast_to<ViewportContainer>(vp->get_parent());
						bool is_editor_vp = false;
						bool is_scene_sub_vp = false;
#ifdef TOOLS_ENABLED
						for (Node *p = vc ? vc->get_parent() : nullptr; p; p = p->get_parent()) {
							if (Object::cast_to<SpatialEditorViewport>(p)) {
								is_editor_vp = true;
								break;
							}
						}
						if (!is_editor_vp && vp != scene_root && edited_root && (vp == edited_root || edited_root->is_a_parent_of(vp))) {
							is_scene_sub_vp = true;
						}
#endif
						include_vp = ((is_editor_vp && vc && vc->is_visible_in_tree() && sz.x >= 16 && sz.y >= 16) ||
								(is_scene_sub_vp && vp->get_update_mode() != Viewport::UPDATE_DISABLED && sz.x >= 4 && sz.y >= 4));
					} else {
						include_vp = (vp->get_update_mode() != Viewport::UPDATE_DISABLED && sz.x >= 4 && sz.y >= 4);
					}

					if (include_vp && VisualServer::get_singleton()) {
						RID tex_rid = VisualServer::get_singleton()->viewport_get_texture(vp->get_viewport_rid(), VS::VIEWPORT_TEXTURE_BUFFER_COLOR);
						if (tex_rid.is_valid()) {
							out_vps.push_back({ (uint64_t)tex_rid.get_id(), cur_world, vp->get_camera()->get_camera_transform().origin });
						}
					}
				}
			} else if (cur_world != nullptr) {
				if (MeshInstance *mi = Object::cast_to<MeshInstance>(n)) {
					if (mi->is_visible_in_tree() && mi->get_mesh().is_valid() &&
							mi->get_cast_shadows_setting() != GeometryInstance::SHADOW_CASTING_SETTING_OFF) {
						out_buckets[cur_world].meshes.push_back(mi);
					}
				} else if (MultiMeshInstance *mmi = Object::cast_to<MultiMeshInstance>(n)) {
					if (mmi->is_visible_in_tree() && mmi->get_multimesh().is_valid() && mmi->get_multimesh()->get_mesh().is_valid() &&
							mmi->get_cast_shadows_setting() != GeometryInstance::SHADOW_CASTING_SETTING_OFF) {
						WorldBucket &wb = out_buckets[cur_world];
						wb.multimeshes.push_back(mmi);
						wb.extra_meshes.push_back(mmi->get_multimesh()->get_mesh());
					}
				}
#ifdef MODULE_CSG_ENABLED
				else if (CSGShape *csg = Object::cast_to<CSGShape>(n)) {
					if (csg->is_visible_in_tree() && csg->is_root_shape() &&
							csg->get_cast_shadows_setting() != GeometryInstance::SHADOW_CASTING_SETTING_OFF) {
						Array csg_meshes = csg->get_meshes();
						if (csg_meshes.size() >= 2) {
							Ref<Mesh> m = csg_meshes[1];
							if (m.is_valid()) {
								Transform lxf = csg_meshes[0];
								WorldBucket &wb = out_buckets[cur_world];
								wb.csg_entries.push_back({ csg, lxf, m });
								wb.extra_meshes.push_back(m);
							}
						}
					}
				}
#endif
			}
			for (int i = 0; i < n->get_child_count(); i++) {
				visit(n->get_child(i), cur_world, scene_root, edited_root, editor, out_buckets, out_vps);
			}
		}
	};

	Collector::visit(tree->get_root(), nullptr, scene_root_vp, edited_scene, in_editor, world_buckets, active_vps);

	MutexLock lock(scene_mutex);
	collect_counter++;

	auto push_surface_materials = [&](std::vector<GpuMaterial> &r_materials, const Ref<Mesh> &mesh, auto get_mat_fn) {
		int surf_count = MAX(1, mesh->get_surface_count());
		for (int s = 0; s < surf_count; s++) {
			GpuMaterial gm = {};
			gm.albedo_alpha[0] = 0.8f;
			gm.albedo_alpha[1] = 0.8f;
			gm.albedo_alpha[2] = 0.8f;
			gm.albedo_alpha[3] = 1.0f;
			gm.uv_scale_offset[0] = 1.0f;
			gm.uv_scale_offset[1] = 1.0f;
			gm.flags[0] = -1;
			gm.flags[1] = 0;
			gm.flags[2] = 0;
			gm.flags[3] = GL43EffectHelpers::float_to_int_bits(0.5f);

			Ref<Material> mat = get_mat_fn(s);
			Ref<SpatialMaterial> smat = mat;
			if (smat.is_valid()) {
				Color col_srgb = smat->get_albedo();
				Color col = col_srgb.to_linear();
				gm.albedo_alpha[0] = col.r;
				gm.albedo_alpha[1] = col.g;
				gm.albedo_alpha[2] = col.b;
				gm.albedo_alpha[3] = col_srgb.a;

				Vector3 uvs = smat->get_uv1_scale();
				Vector3 uvo = smat->get_uv1_offset();
				gm.uv_scale_offset[0] = (float)uvs.x;
				gm.uv_scale_offset[1] = (float)uvs.y;
				gm.uv_scale_offset[2] = (float)uvo.x;
				gm.uv_scale_offset[3] = (float)uvo.y;

				bool is_scissor = smat->get_flag(SpatialMaterial::FLAG_USE_ALPHA_SCISSOR);
				bool is_transparent = smat->get_feature(SpatialMaterial::FEATURE_TRANSPARENT);
				bool is_alpha_blend = smat->get_blend_mode() != SpatialMaterial::BLEND_MODE_MIX;
				int alpha_mode = is_scissor ? 1 : ((is_transparent || is_alpha_blend) ? 2 : 0);
				gm.flags[1] = alpha_mode;
				gm.flags[2] = CLAMP((int)smat->get_cull_mode(), 0, 2);
				gm.flags[3] = GL43EffectHelpers::float_to_int_bits(smat->get_alpha_scissor_threshold());

				if (alpha_shadow_transmission && alpha_mode != 0) {
					gm.flags[0] = tex_pool.register_layer(smat->get_texture(SpatialMaterial::TEXTURE_ALBEDO), true, 64);
				}
			}
			r_materials.push_back(gm);
		}
	};

	const GL43Raytracer::SimplificationConfig simpl_cfg = _get_simplification_config();

	for (const ActiveViewport &avp : active_vps) {
		ViewportState &vp_state = vp_states[avp.rt_key];
		vp_state.last_seen_collect = collect_counter;

		const WorldBucket &bucket = world_buckets[avp.world];
		vp_state.raytracer.rebuild_blas_cache(bucket.meshes, bucket.extra_meshes, simpl_cfg, blas_builds_per_frame);
		vp_state.raytracer.begin_frame_instances();
		vp_state.materials.clear();

		for (MeshInstance *mi : bucket.meshes) {
			Ref<Mesh> mesh = mi->get_mesh();
			uint32_t mid = mesh->get_rid().get_id();
			const GL43Raytracer::MeshBLAS *blas = vp_state.raytracer.get_blas(mid);
			if (!blas || (!skinned_meshes && blas->has_skin_weights)) {
				continue;
			}
			if (vp_state.raytracer.add_mesh_instance(
						mi,
						(int32_t)vp_state.materials.size(),
						avp.cam_pos,
						mesh_cull_distance,
						mesh_cull_min_angle,
						resolution_scale,
						skinned_meshes,
						true,
						false,
						0)) {
				push_surface_materials(vp_state.materials, mesh, [&](int s) { return mi->get_active_material(s); });
			}
		}

		for (MultiMeshInstance *mmi : bucket.multimeshes) {
			Ref<MultiMesh> mm = mmi->get_multimesh();
			Ref<Mesh> mesh = mm->get_mesh();
			uint32_t mid = mesh->get_rid().get_id();
			const GL43Raytracer::MeshBLAS *blas = vp_state.raytracer.get_blas(mid);
			if (!blas || (!skinned_meshes && blas->has_skin_weights)) {
				continue;
			}
			if (vp_state.raytracer.add_multimesh_instance(
						mmi,
						(int32_t)vp_state.materials.size(),
						avp.cam_pos,
						mesh_cull_distance,
						mesh_cull_min_angle,
						resolution_scale,
						true,
						false,
						0)) {
				Ref<Material> override_mat = mmi->get_material_override();
				push_surface_materials(vp_state.materials, mesh, [&](int s) {
					return override_mat.is_valid() ? override_mat : mesh->surface_get_material(s);
				});
			}
		}

#ifdef MODULE_CSG_ENABLED
		for (const CsgEntry &entry : bucket.csg_entries) {
			CSGShape *csg = entry.csg;
			Ref<Mesh> mesh = entry.mesh;
			uint32_t mid = mesh->get_rid().get_id();
			const GL43Raytracer::MeshBLAS *blas = vp_state.raytracer.get_blas(mid);
			if (!blas) continue;

			if (vp_state.raytracer.add_custom_mesh_instance(
						mesh,
						csg->get_global_transform() * entry.local_xf,
						csg->get_layer_mask(),
						csg->get_cast_shadows_setting(),
						(int32_t)vp_state.materials.size(),
						avp.cam_pos,
						mesh_cull_distance,
						mesh_cull_min_angle,
						resolution_scale,
						true,
						false,
						0)) {
				Ref<Material> override_mat = csg->get_material_override();
				push_surface_materials(vp_state.materials, mesh, [&](int s) {
					return override_mat.is_valid() ? override_mat : mesh->surface_get_material(s);
				});
			}
		}
#endif

		vp_state.raytracer.build_tlas(max_tlas_instances);
		vp_state.snapshot_valid = true;
	}

	for (auto &kv : vp_states) {
		if (kv.second.last_seen_collect != collect_counter) {
			kv.second.snapshot_valid = false;
		}
	}
}

bool GL43RTShadows::_init_gl_resources() {
	if (gl_ready) return true;
	if (gl_failed) return false;
	gl_thread_id = Thread::get_caller_id();

	if (!SharedGL43Context::get_singleton() || !SharedGL43Context::get_singleton()->is_available()) {
		gl_failed = true;
		GL43EffectHelpers::release_rt_shader_init_owner(this);
		return false;
	}

	if (!GL43EffectHelpers::acquire_rt_shader_init_slot(this)) {
		return false;
	}

	switch (gl_init_step) {
		case 0: {
			if (!tex_pool.init_gl("GL43RTShadows")) {
				gl_failed = true;
				GL43EffectHelpers::release_rt_shader_init_owner(this);
				return false;
			}
			uint8_t white[4] = { 255, 255, 255, 255 };
			glActiveTexture(GL_TEXTURE0);
			glGenTextures(1, &dummy_white_tex);
			glBindTexture(GL_TEXTURE_2D, dummy_white_tex);
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, white);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
			glBindTexture(GL_TEXTURE_2D, 0);

			glGenBuffers(1, &ssbo_materials);
			glGenBuffers(1, &ssbo_lights);

			String trace_src = String(RTS_TRACE_HEADER_GLSL) + GL43Raytracer::get_glsl_common() + RTS_TRACE_BODY_GLSL;
			trace_program = GL43EffectHelpers::link_compute_program(trace_src.utf8().get_data(), "GL43RTShadows", "Trace");
			if (!trace_program) {
				gl_failed = true;
				GL43EffectHelpers::release_rt_shader_init_owner(this);
				return false;
			}
			gl_init_step = 1;
			return false;
		}
		case 1: {
			temporal_program = GL43EffectHelpers::link_compute_program(RTS_TEMPORAL_COMPUTE_GLSL, "GL43RTShadows", "Temporal");
			if (!temporal_program) {
				gl_failed = true;
				GL43EffectHelpers::release_rt_shader_init_owner(this);
				return false;
			}
			gl_init_step = 2;
			return false;
		}
		case 2: {
			denoise_program = GL43EffectHelpers::link_compute_program(RTS_DENOISE_COMPUTE_GLSL, "GL43RTShadows", "Denoise");
			if (!denoise_program) {
				gl_failed = true;
				GL43EffectHelpers::release_rt_shader_init_owner(this);
				return false;
			}
			gl_init_step = 3;
			gl_ready = true;
			GL43EffectHelpers::release_rt_shader_init_owner(this);
			return true;
		}
	}
	return gl_ready;
}

void GL43RTShadows::_delete_rt_textures(RenderTargetHistory &r_hist) {
	uint32_t *texs[9] = {
		&r_hist.dir_work_a,
		&r_hist.dir_work_b,
		&r_hist.dir_hist[0],
		&r_hist.dir_hist[1],
		&r_hist.local_work_a,
		&r_hist.local_work_b,
		&r_hist.local_hist[0],
		&r_hist.local_hist[1],
		&r_hist.prev_linear_depth,
	};
	for (int i = 0; i < 9; i++) {
		if (*texs[i]) {
			GLuint t = (GLuint)(*texs[i]);
			glDeleteTextures(1, &t);
			*texs[i] = 0;
		}
	}
	r_hist.trace_w = 0;
	r_hist.trace_h = 0;
	r_hist.grid_w = 0;
	r_hist.grid_h = 0;
	r_hist.history_valid = false;
}

void GL43RTShadows::_cleanup_gl_resources() {
	GL43EffectHelpers::release_rt_shader_init_owner(this);
	if ((!gl_ready && gl_init_step == 0) || gl_thread_id != Thread::get_caller_id()) {
		return;
	}

	SharedGL43Context::ScopedScope gl43;
	if (!gl43.is_active()) {
		return;
	}

	tex_pool.cleanup_gl();

	for (auto &kv : vp_states) {
		kv.second.raytracer.cleanup_gl();
		_delete_rt_textures(kv.second.hist);
	}
	vp_states.clear();

	if (trace_program) { glDeleteProgram((GLuint)trace_program); trace_program = 0; }
	if (temporal_program) { glDeleteProgram((GLuint)temporal_program); temporal_program = 0; }
	if (denoise_program) { glDeleteProgram((GLuint)denoise_program); denoise_program = 0; }
	if (dummy_white_tex) { glDeleteTextures(1, &dummy_white_tex); dummy_white_tex = 0; }
	if (ssbo_materials) { glDeleteBuffers(1, &ssbo_materials); ssbo_materials = 0; }
	if (ssbo_lights) { glDeleteBuffers(1, &ssbo_lights); ssbo_lights = 0; }

	gl_ready = false;
	gl_failed = false;
	gl_init_step = 0;
}

void GL43RTShadows::_ensure_rt_textures(RenderTargetHistory &r_hist, int p_trace_w, int p_trace_h, int p_tiles_x, int p_tiles_y) {
	int gw = p_trace_w * p_tiles_x;
	int gh = p_trace_h * p_tiles_y;
	if (r_hist.trace_w == p_trace_w && r_hist.trace_h == p_trace_h && r_hist.grid_w == gw && r_hist.grid_h == gh && r_hist.dir_work_a != 0) {
		return;
	}

	r_hist.trace_w = p_trace_w;
	r_hist.trace_h = p_trace_h;
	r_hist.tiles_x = p_tiles_x;
	r_hist.tiles_y = p_tiles_y;
	r_hist.grid_w = gw;
	r_hist.grid_h = gh;
	r_hist.history_valid = false;
	r_hist.history_idx = 0;

	glActiveTexture(GL_TEXTURE0);
	GL43EffectHelpers::ensure_rgba16f_texture(r_hist.dir_work_a, p_trace_w, p_trace_h, GL_LINEAR);
	GL43EffectHelpers::ensure_rgba16f_texture(r_hist.dir_work_b, p_trace_w, p_trace_h, GL_LINEAR);
	GL43EffectHelpers::ensure_rgba16f_texture(r_hist.dir_hist[0], p_trace_w, p_trace_h, GL_LINEAR);
	GL43EffectHelpers::ensure_rgba16f_texture(r_hist.dir_hist[1], p_trace_w, p_trace_h, GL_LINEAR);

	auto ensure_rgba8 = [&](uint32_t &r_tex) {
		if (r_tex == 0) {
			GLuint t = 0;
			glGenTextures(1, &t);
			r_tex = (uint32_t)t;
		}
		glBindTexture(GL_TEXTURE_2D, (GLuint)r_tex);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, gw, gh, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	};

	ensure_rgba8(r_hist.local_work_a);
	ensure_rgba8(r_hist.local_work_b);
	ensure_rgba8(r_hist.local_hist[0]);
	ensure_rgba8(r_hist.local_hist[1]);

	if (r_hist.prev_linear_depth == 0) {
		GLuint t = 0;
		glGenTextures(1, &t);
		r_hist.prev_linear_depth = (uint32_t)t;
	}
	glBindTexture(GL_TEXTURE_2D, (GLuint)r_hist.prev_linear_depth);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_R32F, p_trace_w, p_trace_h, 0, GL_RED, GL_FLOAT, nullptr);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glBindTexture(GL_TEXTURE_2D, 0);
}

void GL43RTShadows::_prune_stale_viewports_gl() {
	for (auto it = vp_states.begin(); it != vp_states.end(); ) {
		if (!it->second.snapshot_valid && frame_counter - it->second.hist.last_seen_frame > 120ULL) {
			it->second.raytracer.cleanup_gl();
			_delete_rt_textures(it->second.hist);
			it = vp_states.erase(it);
		} else {
			++it;
		}
	}
}

GL43RTShadows::TraceResult GL43RTShadows::trace_scene(
		RasterizerStorageGLES3 *p_storage,
		uint64_t p_rt_key,
		uint32_t p_scene_depth_tex_id,
		int p_width,
		int p_height,
		const Transform &p_cam_transform,
		const CameraMatrix &p_cam_projection,
		const LightSpec *p_dir_light,
		const LightSpec *p_local_lights,
		int p_local_light_count) {

	TraceResult res;
	if (!is_active() || !p_storage || p_scene_depth_tex_id == 0 || p_width <= 0 || p_height <= 0) {
		return res;
	}

	MutexLock lock(scene_mutex);
	auto vp_it = vp_states.find(p_rt_key);
	if (vp_it == vp_states.end() || !vp_it->second.snapshot_valid) {
		return res;
	}

	SharedGL43Context::ScopedScope gl43;
	if (!gl43.is_active() || !_init_gl_resources()) {
		return res;
	}

	glDisable(GL_FRAMEBUFFER_SRGB);
	tex_pool.flush_blits(p_storage, 256, 64, false);

	ViewportState &vp_state = vp_it->second;
	frame_counter++;
	vp_state.raytracer.sync_gpu_buffers();
	bool has_tlas = vp_state.raytracer.has_tlas();

	int trace_w = MAX(16, (int)Math::round((float)p_width * resolution_scale));
	int trace_h = MAX(16, (int)Math::round((float)p_height * resolution_scale));
	int clamped_local_count = CLAMP(p_local_light_count, 0, max_local_lights);
	int num_tiles = MAX(1, (max_local_lights + 3) / 4);
	int tiles_x = (num_tiles <= 1) ? 1 : ((num_tiles <= 4) ? 2 : 4);
	int tiles_y = (num_tiles + tiles_x - 1) / tiles_x;

	RenderTargetHistory &hist = vp_state.hist;
	hist.last_seen_frame = frame_counter;
	_ensure_rt_textures(hist, trace_w, trace_h, tiles_x, tiles_y);
	_prune_stale_viewports_gl();

	std::vector<GpuLight> gpu_locals((size_t)clamped_local_count);
	bool any_soft = false;
	float dir_ang_rad = 0.0f;
	if (p_dir_light) {
		if (p_dir_light->light_size > 0.0001f) {
			dir_ang_rad = p_dir_light->light_size * soft_shadow_scale;
		} else {
			dir_ang_rad = p_dir_light->shadow_blur * 0.012f * soft_shadow_scale;
		}
		if (dir_ang_rad > 0.0001f) any_soft = true;
	}

	for (int i = 0; i < clamped_local_count; i++) {
		const LightSpec &ls = p_local_lights[i];
		GpuLight &gl = gpu_locals[i];
		gl.pos_range[0] = (float)ls.pos.x;
		gl.pos_range[1] = (float)ls.pos.y;
		gl.pos_range[2] = (float)ls.pos.z;
		gl.pos_range[3] = ls.range;
		gl.dir_radius[0] = (float)ls.dir.x;
		gl.dir_radius[1] = (float)ls.dir.y;
		gl.dir_radius[2] = (float)ls.dir.z;
		float rad = (ls.light_size > 0.0001f) ? (ls.light_size * soft_shadow_scale) : (ls.shadow_blur * 0.04f * soft_shadow_scale);
		gl.dir_radius[3] = rad;
		if (rad > 0.0001f) any_soft = true;

		int shape_flags = (ls.is_square ? 1 : 0) | (ls.is_tube ? 2 : 0);
		gl.params[0] = (float)ls.type;
		gl.params[1] = ls.spot_cos_cutoff;
		gl.params[2] = (float)shape_flags;
		gl.params[3] = (float)i;
		gl.masks[0] = ls.shadow_cull_mask;
	}

	GL43EffectHelpers::upload_ssbo(ssbo_materials, vp_state.materials.data(), vp_state.materials.size() * sizeof(GpuMaterial), sizeof(GpuMaterial));
	GL43EffectHelpers::upload_ssbo(ssbo_lights, gpu_locals.data(), gpu_locals.size() * sizeof(GpuLight), sizeof(GpuLight));

	vp_state.raytracer.bind_ssbos(0, 1, 2, 3, 4);
	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 5, (GLuint)ssbo_materials);
	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 6, (GLuint)ssbo_lights);

	CameraMatrix inv_proj = p_cam_projection.inverse();
	CameraMatrix view_mat(p_cam_transform.affine_inverse());
	CameraMatrix vp_mat = p_cam_projection * view_mat;
	CameraMatrix inv_vp_mat = vp_mat.inverse();

	float inv_proj_f[16], cam_mat_f[16], vp_f[16], inv_vp_f[16];
	_camera_matrix_to_float16(inv_proj, inv_proj_f);
	GL43EffectHelpers::transform_to_float16(p_cam_transform, cam_mat_f);
	_camera_matrix_to_float16(vp_mat, vp_f);
	_camera_matrix_to_float16(inv_vp_mat, inv_vp_f);

	SharedGL43Context *gl43_ctx = SharedGL43Context::get_singleton();
	GLuint gx = (GLuint)((trace_w + 7) / 8);
	GLuint gy = (GLuint)((trace_h + 7) / 8);

	// 1. Ray-Trace Shadows
	glUseProgram((GLuint)trace_program);
	gl43_ctx->bind_image_texture(0, hist.dir_work_a, 0, false, 0, GL_WRITE_ONLY, GL_RGBA16F);
	gl43_ctx->bind_image_texture(1, hist.local_work_a, 0, false, 0, GL_WRITE_ONLY, GL_RGBA8);

	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, (GLuint)p_scene_depth_tex_id);
	glUniform1i(glGetUniformLocation((GLuint)trace_program, "uSceneDepthTex"), 0);

	glActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D_ARRAY, (GLuint)tex_pool.get_tex_array());
	glUniform1i(glGetUniformLocation((GLuint)trace_program, "uTexArray"), 1);

	glUniformMatrix4fv(glGetUniformLocation((GLuint)trace_program, "uInvProj"), 1, GL_FALSE, inv_proj_f);
	glUniformMatrix4fv(glGetUniformLocation((GLuint)trace_program, "uCamMatrix"), 1, GL_FALSE, cam_mat_f);
	glUniform3f(glGetUniformLocation((GLuint)trace_program, "uCamPos"), (float)p_cam_transform.origin.x, (float)p_cam_transform.origin.y, (float)p_cam_transform.origin.z);

	glUniform1i(glGetUniformLocation((GLuint)trace_program, "uHasTLAS"), has_tlas ? 1 : 0);
	glUniform1i(glGetUniformLocation((GLuint)trace_program, "uRespectCullMode"), respect_material_cull_mode ? 1 : 0);
	glUniform1i(glGetUniformLocation((GLuint)trace_program, "uAlphaTransmission"), alpha_shadow_transmission ? 1 : 0);
	glUniform1f(glGetUniformLocation((GLuint)trace_program, "uNormalBias"), normal_bias);
	glUniform1f(glGetUniformLocation((GLuint)trace_program, "uRayBias"), ray_bias);
	glUniform1i(glGetUniformLocation((GLuint)trace_program, "uSamplesPerPixel"), samples_per_pixel);
	glUniform1i(glGetUniformLocation((GLuint)trace_program, "uFrameIdx"), (int)(frame_counter & 0x7FFFFFFF));
	glUniform1i(glGetUniformLocation((GLuint)trace_program, "uDirOnly"), 0);

	glUniform1i(glGetUniformLocation((GLuint)trace_program, "uHasDirLight"), p_dir_light ? 1 : 0);
	if (p_dir_light) {
		glUniform4f(glGetUniformLocation((GLuint)trace_program, "uDirDirRadius"),
				(float)p_dir_light->dir.x, (float)p_dir_light->dir.y, (float)p_dir_light->dir.z, dir_ang_rad);
		glUniform1f(glGetUniformLocation((GLuint)trace_program, "uDirMaxDist"), p_dir_light->max_distance);
		glUniform1ui(glGetUniformLocation((GLuint)trace_program, "uDirCullMask"), p_dir_light->shadow_cull_mask);
	}

	glUniform1i(glGetUniformLocation((GLuint)trace_program, "uLocalCount"), clamped_local_count);
	glUniform1i(glGetUniformLocation((GLuint)trace_program, "uTilesX"), tiles_x);
	glUniform1i(glGetUniformLocation((GLuint)trace_program, "uTilesY"), tiles_y);
	glUniform2i(glGetUniformLocation((GLuint)trace_program, "uTraceSize"), trace_w, trace_h);

	gl43_ctx->dispatch_compute(gx, gy, 1);
	gl43_ctx->memory_barrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT);

	uint32_t cur_dir = hist.dir_work_a;
	uint32_t cur_local = hist.local_work_a;

	// 2. Temporal Accumulation (skipped when shadows are completely sharp)
	if (temporal_accumulation && any_soft) {
		int write_idx = hist.history_idx;
		int read_idx = 1 - hist.history_idx;

		glUseProgram((GLuint)temporal_program);
		gl43_ctx->bind_image_texture(0, hist.dir_hist[write_idx], 0, false, 0, GL_WRITE_ONLY, GL_RGBA16F);
		gl43_ctx->bind_image_texture(1, hist.local_hist[write_idx], 0, false, 0, GL_WRITE_ONLY, GL_RGBA8);
		gl43_ctx->bind_image_texture(2, hist.prev_linear_depth, 0, false, 0, GL_WRITE_ONLY, GL_R32F);

		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, (GLuint)cur_dir);
		glUniform1i(glGetUniformLocation((GLuint)temporal_program, "uCurDirTex"), 0);

		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, (GLuint)(hist.history_valid ? hist.dir_hist[read_idx] : cur_dir));
		glUniform1i(glGetUniformLocation((GLuint)temporal_program, "uHistDirTex"), 1);

		glActiveTexture(GL_TEXTURE2);
		glBindTexture(GL_TEXTURE_2D, (GLuint)cur_local);
		glUniform1i(glGetUniformLocation((GLuint)temporal_program, "uCurLocalTex"), 2);

		glActiveTexture(GL_TEXTURE3);
		glBindTexture(GL_TEXTURE_2D, (GLuint)(hist.history_valid ? hist.local_hist[read_idx] : cur_local));
		glUniform1i(glGetUniformLocation((GLuint)temporal_program, "uHistLocalTex"), 3);

		glActiveTexture(GL_TEXTURE4);
		glBindTexture(GL_TEXTURE_2D, (GLuint)p_scene_depth_tex_id);
		glUniform1i(glGetUniformLocation((GLuint)temporal_program, "uSceneDepthTex"), 4);

		glActiveTexture(GL_TEXTURE5);
		glBindTexture(GL_TEXTURE_2D, (GLuint)hist.prev_linear_depth);
		glUniform1i(glGetUniformLocation((GLuint)temporal_program, "uPrevDepthTex"), 5);

		glUniformMatrix4fv(glGetUniformLocation((GLuint)temporal_program, "uInvViewProj"), 1, GL_FALSE, inv_vp_f);
		glUniformMatrix4fv(glGetUniformLocation((GLuint)temporal_program, "uPrevViewProj"), 1, GL_FALSE, hist.prev_vp_mat);
		glUniform1i(glGetUniformLocation((GLuint)temporal_program, "uHistoryValid"), hist.history_valid ? 1 : 0);
		glUniform1f(glGetUniformLocation((GLuint)temporal_program, "uBlend"), temporal_blend);
		glUniform1i(glGetUniformLocation((GLuint)temporal_program, "uDirOnly"), 0);
		glUniform1i(glGetUniformLocation((GLuint)temporal_program, "uTilesX"), tiles_x);
		glUniform1i(glGetUniformLocation((GLuint)temporal_program, "uTilesY"), tiles_y);
		glUniform2i(glGetUniformLocation((GLuint)temporal_program, "uTraceSize"), trace_w, trace_h);

		gl43_ctx->dispatch_compute(gx, gy, 1);
		gl43_ctx->memory_barrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT);

		cur_dir = hist.dir_hist[write_idx];
		cur_local = hist.local_hist[write_idx];
		hist.history_idx = read_idx;
		hist.history_valid = true;
		std::memcpy(hist.prev_vp_mat, vp_f, sizeof(hist.prev_vp_mat));
	} else {
		hist.history_valid = false;
	}

	// 3. Edge-Aware A-Trous Spatial Denoise (skipped when shadows are completely sharp)
	if (spatial_denoise_passes > 0 && any_soft) {
		glUseProgram((GLuint)denoise_program);
		glUniform1i(glGetUniformLocation((GLuint)denoise_program, "uDirOnly"), 0);
		glUniform1i(glGetUniformLocation((GLuint)denoise_program, "uTilesX"), tiles_x);
		glUniform1i(glGetUniformLocation((GLuint)denoise_program, "uTilesY"), tiles_y);
		glUniform2i(glGetUniformLocation((GLuint)denoise_program, "uTraceSize"), trace_w, trace_h);

		for (int p = 0; p < spatial_denoise_passes; p++) {
			uint32_t dst_dir = (cur_dir == hist.dir_work_b) ? hist.dir_work_a : hist.dir_work_b;
			uint32_t dst_local = (cur_local == hist.local_work_b) ? hist.local_work_a : hist.local_work_b;

			gl43_ctx->bind_image_texture(0, dst_dir, 0, false, 0, GL_WRITE_ONLY, GL_RGBA16F);
			gl43_ctx->bind_image_texture(1, dst_local, 0, false, 0, GL_WRITE_ONLY, GL_RGBA8);

			glActiveTexture(GL_TEXTURE0);
			glBindTexture(GL_TEXTURE_2D, (GLuint)cur_dir);
			glUniform1i(glGetUniformLocation((GLuint)denoise_program, "uSrcDirTex"), 0);

			glActiveTexture(GL_TEXTURE1);
			glBindTexture(GL_TEXTURE_2D, (GLuint)cur_local);
			glUniform1i(glGetUniformLocation((GLuint)denoise_program, "uSrcLocalTex"), 1);

			glUniform1i(glGetUniformLocation((GLuint)denoise_program, "uStepSize"), 1 << p);

			gl43_ctx->dispatch_compute(gx, gy, 1);
			gl43_ctx->memory_barrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT);

			cur_dir = dst_dir;
			cur_local = dst_local;
		}
	}

	vp_state.raytracer.unbind_ssbos(0, 1, 2, 3, 4);
	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 5, 0);
	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 6, 0);
	glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
	gl43_ctx->bind_image_texture(0, 0, 0, false, 0, GL_READ_ONLY, GL_RGBA8);
	gl43_ctx->bind_image_texture(1, 0, 0, false, 0, GL_READ_ONLY, GL_RGBA8);
	gl43_ctx->bind_image_texture(2, 0, 0, false, 0, GL_READ_ONLY, GL_R32F);
	for (int u = 0; u < 6; u++) {
		glActiveTexture(GL_TEXTURE0 + u);
		glBindTexture(GL_TEXTURE_2D, 0);
		glBindTexture(GL_TEXTURE_2D_ARRAY, 0);
	}
	glActiveTexture(GL_TEXTURE0);
	glUseProgram(0);

	res.valid = true;
	res.dir_tex_id = cur_dir;
	res.local_tex_id = cur_local;
	res.trace_w = trace_w;
	res.trace_h = trace_h;
	res.tiles_x = tiles_x;
	res.tiles_y = tiles_y;
	res.grid_w = hist.grid_w;
	res.grid_h = hist.grid_h;
	return res;
}

GL43RTShadows::TraceResult GL43RTShadows::trace_directional_only(
		RasterizerStorageGLES3 *p_storage,
		uint64_t p_rt_key,
		uint32_t p_scene_depth_tex_id,
		int p_width,
		int p_height,
		const Transform &p_cam_transform,
		const CameraMatrix &p_cam_projection,
		const LightSpec &p_dir_light) {

	TraceResult res;
	if (!is_active() || !p_storage || p_scene_depth_tex_id == 0 || p_width <= 0 || p_height <= 0) {
		return res;
	}

	MutexLock lock(scene_mutex);
	auto vp_it = vp_states.find(p_rt_key);
	if (vp_it == vp_states.end() || !vp_it->second.snapshot_valid) {
		return res;
	}

	SharedGL43Context::ScopedScope gl43;
	if (!gl43.is_active() || !_init_gl_resources()) {
		return res;
	}

	glDisable(GL_FRAMEBUFFER_SRGB);

	ViewportState &vp_state = vp_it->second;
	int trace_w = MAX(16, (int)Math::round((float)p_width * resolution_scale));
	int trace_h = MAX(16, (int)Math::round((float)p_height * resolution_scale));
	int num_tiles = MAX(1, (max_local_lights + 3) / 4);
	int tiles_x = (num_tiles <= 1) ? 1 : ((num_tiles <= 4) ? 2 : 4);
	int tiles_y = (num_tiles + tiles_x - 1) / tiles_x;

	RenderTargetHistory &hist = vp_state.hist;
	hist.last_seen_frame = frame_counter;
	_ensure_rt_textures(hist, trace_w, trace_h, tiles_x, tiles_y);

	float dir_ang_rad = (p_dir_light.light_size > 0.0001f)
			? (p_dir_light.light_size * soft_shadow_scale)
			: (p_dir_light.shadow_blur * 0.012f * soft_shadow_scale);

	GL43EffectHelpers::upload_ssbo(ssbo_materials, vp_state.materials.data(), vp_state.materials.size() * sizeof(GpuMaterial), sizeof(GpuMaterial));
	vp_state.raytracer.bind_ssbos(0, 1, 2, 3, 4);
	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 5, (GLuint)ssbo_materials);

	CameraMatrix inv_proj = p_cam_projection.inverse();
	float inv_proj_f[16], cam_mat_f[16];
	_camera_matrix_to_float16(inv_proj, inv_proj_f);
	GL43EffectHelpers::transform_to_float16(p_cam_transform, cam_mat_f);

	SharedGL43Context *gl43_ctx = SharedGL43Context::get_singleton();
	GLuint gx = (GLuint)((trace_w + 7) / 8);
	GLuint gy = (GLuint)((trace_h + 7) / 8);

	glUseProgram((GLuint)trace_program);
	gl43_ctx->bind_image_texture(0, hist.dir_work_a, 0, false, 0, GL_WRITE_ONLY, GL_RGBA16F);

	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, (GLuint)p_scene_depth_tex_id);
	glUniform1i(glGetUniformLocation((GLuint)trace_program, "uSceneDepthTex"), 0);

	glActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D_ARRAY, (GLuint)tex_pool.get_tex_array());
	glUniform1i(glGetUniformLocation((GLuint)trace_program, "uTexArray"), 1);

	glUniformMatrix4fv(glGetUniformLocation((GLuint)trace_program, "uInvProj"), 1, GL_FALSE, inv_proj_f);
	glUniformMatrix4fv(glGetUniformLocation((GLuint)trace_program, "uCamMatrix"), 1, GL_FALSE, cam_mat_f);
	glUniform3f(glGetUniformLocation((GLuint)trace_program, "uCamPos"), (float)p_cam_transform.origin.x, (float)p_cam_transform.origin.y, (float)p_cam_transform.origin.z);

	glUniform1i(glGetUniformLocation((GLuint)trace_program, "uHasTLAS"), vp_state.raytracer.has_tlas() ? 1 : 0);
	glUniform1i(glGetUniformLocation((GLuint)trace_program, "uRespectCullMode"), respect_material_cull_mode ? 1 : 0);
	glUniform1i(glGetUniformLocation((GLuint)trace_program, "uAlphaTransmission"), alpha_shadow_transmission ? 1 : 0);
	glUniform1f(glGetUniformLocation((GLuint)trace_program, "uNormalBias"), normal_bias);
	glUniform1f(glGetUniformLocation((GLuint)trace_program, "uRayBias"), ray_bias);
	glUniform1i(glGetUniformLocation((GLuint)trace_program, "uSamplesPerPixel"), samples_per_pixel);
	glUniform1i(glGetUniformLocation((GLuint)trace_program, "uFrameIdx"), (int)(frame_counter & 0x7FFFFFFF));
	glUniform1i(glGetUniformLocation((GLuint)trace_program, "uDirOnly"), 1);

	glUniform1i(glGetUniformLocation((GLuint)trace_program, "uHasDirLight"), 1);
	glUniform4f(glGetUniformLocation((GLuint)trace_program, "uDirDirRadius"),
			(float)p_dir_light.dir.x, (float)p_dir_light.dir.y, (float)p_dir_light.dir.z, dir_ang_rad);
	glUniform1f(glGetUniformLocation((GLuint)trace_program, "uDirMaxDist"), p_dir_light.max_distance);
	glUniform1ui(glGetUniformLocation((GLuint)trace_program, "uDirCullMask"), p_dir_light.shadow_cull_mask);

	glUniform1i(glGetUniformLocation((GLuint)trace_program, "uLocalCount"), 0);
	glUniform1i(glGetUniformLocation((GLuint)trace_program, "uTilesX"), tiles_x);
	glUniform1i(glGetUniformLocation((GLuint)trace_program, "uTilesY"), tiles_y);
	glUniform2i(glGetUniformLocation((GLuint)trace_program, "uTraceSize"), trace_w, trace_h);

	gl43_ctx->dispatch_compute(gx, gy, 1);
	gl43_ctx->memory_barrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT);

	uint32_t cur_dir = hist.dir_work_a;
	if (spatial_denoise_passes > 0 && dir_ang_rad > 0.0001f) {
		glUseProgram((GLuint)denoise_program);
		glUniform1i(glGetUniformLocation((GLuint)denoise_program, "uDirOnly"), 1);
		glUniform1i(glGetUniformLocation((GLuint)denoise_program, "uTilesX"), tiles_x);
		glUniform1i(glGetUniformLocation((GLuint)denoise_program, "uTilesY"), tiles_y);
		glUniform2i(glGetUniformLocation((GLuint)denoise_program, "uTraceSize"), trace_w, trace_h);

		for (int p = 0; p < spatial_denoise_passes; p++) {
			uint32_t dst_dir = (cur_dir == hist.dir_work_b) ? hist.dir_work_a : hist.dir_work_b;
			gl43_ctx->bind_image_texture(0, dst_dir, 0, false, 0, GL_WRITE_ONLY, GL_RGBA16F);
			glActiveTexture(GL_TEXTURE0);
			glBindTexture(GL_TEXTURE_2D, (GLuint)cur_dir);
			glUniform1i(glGetUniformLocation((GLuint)denoise_program, "uSrcDirTex"), 0);
			glUniform1i(glGetUniformLocation((GLuint)denoise_program, "uStepSize"), 1 << p);

			gl43_ctx->dispatch_compute(gx, gy, 1);
			gl43_ctx->memory_barrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT);
			cur_dir = dst_dir;
		}
	}

	vp_state.raytracer.unbind_ssbos(0, 1, 2, 3, 4);
	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 5, 0);
	glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
	gl43_ctx->bind_image_texture(0, 0, 0, false, 0, GL_READ_ONLY, GL_RGBA8);
	for (int u = 0; u < 2; u++) {
		glActiveTexture(GL_TEXTURE0 + u);
		glBindTexture(GL_TEXTURE_2D, 0);
		glBindTexture(GL_TEXTURE_2D_ARRAY, 0);
	}
	glActiveTexture(GL_TEXTURE0);
	glUseProgram(0);

	res.valid = true;
	res.dir_tex_id = cur_dir;
	res.local_tex_id = hist.local_work_a;
	res.trace_w = trace_w;
	res.trace_h = trace_h;
	res.tiles_x = tiles_x;
	res.tiles_y = tiles_y;
	res.grid_w = hist.grid_w;
	res.grid_h = hist.grid_h;
	return res;
}
