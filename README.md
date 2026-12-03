<p align="center">
  <a href="https://github.com/lineanilt/godot/tags">
    <img src="fork_icon.svg" width="256" alt="Godot Engine logo">
  </a>
</p>

This is a **fork of Godot 3.x** that adds a bunch of new features and merges some PRs. It can be a (one-way) drop-in replacement for vanilla 3.x.
- Export tooltips. `## Like this.` (35716)
- NodePath export hints. (39155 - the bastards closed the PR.)
- Shadow dither. (53967 - I added onto this with some other stuff.)
- GTAO. (53886 - This has some haloing.)
- 16-bit shadowmaps. (57430)
- ViewportTexture G-Buffer access. (38926 - Slightly buggy. I'd suggest disabling and reenabling the G-Buffer at scene launch.)
	- The Normal texture's alpha has the roughness of materials.
	- If you're not using it, you can strip the Subsurface Scattering shader of its functions so its G-Buffer texture can be, say, a custom float pass.
- PCF25. (54355)
- NPOT shadowmaps. (54042 - This doesn't work on shadow atlases.)
- BakedLightmap shadowmasks. (68702)
- Non-uniform light scaling. (self - shadows break when this is enabled though. I think it's the UVs, but I might be wrong.)
- Hard shadows are actually hard. (self)
- Square light mode. OmniLight shadows still render in a sphere for some reason. (self)
- Per-light shadow blur. This goes well with shader dither. (self)
- (self) Some new shader built-ins. Namely:
	- `CUSTOM_PASS_DATA` (vec4).
	- `CUSTOM_TEXTURE` to view `CUSTOM_PASS_DATA` (sampler2D). 16-bit.
  	- `MATERIAL_ID`.
	- `SLN_TEXTURE`. "Shadows", "Lighting", "Normal". 32-bit.
  		- R: Shadow
  	 	- G: Light
  	  	- B: Packed Normals (octahedral, view-space)
  	  	- A: Material ID
	- `textureGather`. Requires OpenGL 4.0 or ES 3.1.
	- `DIRECTIONAL_SHADOWMAP`/`SHADOW_ATLAS` (sampler2DShadow - `light()`)
		- `PSSM_OFFSET`
		- `SHADOW_COORDS`
- Shader language: `group_uniforms`, uniform `struct` support, uniform arrays (vec3, vec4, struct).
- GDScript: `export_group`, `export_category`
- Parallel shader compilation support (GL4.5).
- Some contact shadow improvements. (self)
- Light projectors. (self)
	- This uses a `sampler2DArray`-based system. It has a 'Base Size' property in the project settings; every Projector texture is automatically resized to it (this doesn't affect the resource itself).
 	- You can set the filters (shader, resize) in the settings.
  	- This is also available for DirectionalLights.
- Depth texture can be accessed in CanvasItems. Make sure you have a proper 3D viewport, though. (self)
- `shadow_cull_mask` per light. (self)
- Bunch of RT-based features, using OpenGL 4.3. (self)
	- RTAO.
		- BakedRTAO - multithreaded and uses SIMD, namely SSE2 and AVX.
		- LocalRTAO - set a local RTAO volume's settings like Radius.
	- RTReflections.
		- This unfortunately doesn't work well with custom shaders.
	- RTGI.
		- This is a bit noisy and jittery on low settings.
	- RT shadows.
		- Might not work well with vertex shaders or tessellation.
		- Supports soft-shadows.
- TAA, uses OpenGL 4.3. (self)
	- Might not work well with vertex shaders or tessellation.
- MotionBlur, also uses OpenGL 4.3. (self)
	- This runs per-object!
	- Might not work well with vertex shaders or tessellation.
- Volumetrics, once again uses OpenGL 4.3. (self)
	- BakedFogVolume - bakes to a 3D texture.
	- LocalFogVolume.
- GLSLShader. (self)
	- Essentially raw GLSL as a shader.
	- Read its doc for more details.
- GL43Server. (self)
	- User-side server for OpenGL 4.3 functions for things like compute shaders and image2D.
- Tessellation. OpenGL 4.3. Again. (self)

I probably missed some but still.

Prebuilts are Mono.

The main point of this fork is that it's, well, Godot 3 and not Godot 4.
People sticking to Godot 3 may have a lot of reasons for it, but for me personally, it's:
- The switch to Vulkan.
- The direction of where Godot is headed.
- The sheer ignorance of Godot Foundation.
- The fact that Godot is creating an "Asset Store" that has _monetised_ assets.
- Stability.

And I made this fork because I wanted new features without switching major engine versions.
I also wanted to stay on OpenGL, and I wanted the lightness of Godot 3.
Read Flaws for more details.

#### License
MPL2.0. Godot and its PRs were MIT.

Games you export with Godot are not automatically MPL or MIT.

Basically:
- Modifications you make to this fork are under MPL.
- None of your game's code or assets or just anything to be simple are MPL.

### Building
You can just build this like you would a vanilla Godot 3.x version.
Though I just use this:
```bash
# Editor
scons -j4 platform=x11 target=release_debug use_llvm=yes linker=lld use_ccache=yes module_mono_enabled=yes mono_glue=yes mono_static=yes copy_mono_root=yes
# Exports
scons -j4 platform=x11 tools=no target=release_debug use_llvm=yes linker=lld use_ccache=yes module_mono_enabled=yes mono_glue=yes mono_static=yes copy_mono_root=yes
scons -j4 platform=x11 tools=no target=release use_llvm=yes linker=lld use_ccache=yes module_mono_enabled=yes mono_glue=yes mono_static=yes copy_mono_root=yes
# Windows
scons platform=windows tools=no target=release -j4 use_ccache=yes module_mono_enabled=yes mono_glue=yes bits=64 mono_prefix="/path/to/windows_mono" mono_static=yes copy_mono_root=yes

# Stripping
strip bin/godot.x11.opt.64.llvm.mono bin/godot.x11.opt.debug.64.llvm.mono bin/godot.x11.opt.tools.64.llvm.mono bin/godot.windows.opt.64.mono.exe
```
(Linux)
You'll have to download BCLs though.
You can get it here: `https://github.com/godotengine/godot-mono-builds/releases`

### Contributing
You don't _need_ to contribute, but it would be appreciated if you did.
This fork is mostly just for stylised games.
If your PR looks sick and works well, I might merge it.

###### *Side note, don't bother creating a PR for the official repo's 3.x branch. It is effectively dead and the only commits you'll see there are from @lawnjelly (<3) doing minor bugfixes. Your PRs won't get noticed and they literally close ones that \*they\* ignored because the OP was 'inactive'. Literally just explore the 3.x milestone's PR list and you'll see.*

### Usage
Editor: Releases page -> Download -> Extract -> Run.

Templates (Linux): Extract to ~/.local/share/godot/templates/3.7.dev.mono/

Templates (Windows): Extract to Your User/AppData/Roaming/Godot/templates/3.7.dev.mono/

You'll have to rename the template executables accordingly though:
Linux Release: `linux_x11_64_release`
Windows Release: `windows_64_release.exe`

For Mono templates, you also have to download BCLs. Get it from [here](https://github.com/godotengine/godot-mono-builds/releases/tag/release-ae49eba). (don't worry, this is vanilla behavior)

For Windows:
- Download BCL (win32 - this is not 32-bit).
- Extract the BCL, and inside `net_4_x-win32`, copy its contents.
- At your Templates path, create these folders if you haven't: `bcl`, and inside that, `windows`.
- Paste the contents inside `windows`.
- Test an export in the Editor.
- After exporting, copy `mono-2.0-sgen.dll` from a runtime on the previous link or one that's already in your templates folder into your game export.

Please make sure your export templates are the same version as your editor.

---
To decode the normals in `SLN_TEXTURE.b`, you can use these helpers:
```glsl
vec2 unpack_normal_2d(float p) {
    float y = floor(p / 4096.0);
    float x = mod(p, 4096.0);
    return vec2(x, y) / 4095.0;
}

vec2 oct_wrap(vec2 v) {
    return (1.0 - abs(v.yx)) * mix(vec2(-1.0), vec2(1.0), step(vec2(0.0), v));
}

vec3 decode_normal_oct(vec2 uv) {
    // Remap [0, 1] range back to [-1, 1]
    vec2 f = uv * 2.0 - 1.0;

    // Z is derived from the Manhattan distance (L1 norm) on the octahedron
    vec3 n = vec3(f.x, f.y, 1.0 - abs(f.x) - abs(f.y));

    // If z is negative, unwrap the reflected octahedral corners
    if (n.z < 0.0) {
        n.xy = oct_wrap(n.xy);
    }

    return normalize(n);
}
```
And in-script, you can call them like this:
```glsl
void fragment() {
    float packed_normal = texture(SLN_TEXTURE, SCREEN_UV).b;

    vec2 oct_uv = unpack_normal_2d(packed_normal);
    vec3 normal = decode_normal_oct(oct_uv);

    ALBEDO = normal * 0.5 + 0.5;
}
```


### Flaws
- GLES2 doesn't have the new features. Well, most of them.
- This would not work on mobile drivers or GPUs that don't support OpenGL 4.3.
- On 16-texunit GPUs, you only have 3 samplers available for `spatial` shaders. I'd recommend texture packing or `sampler2DArray`s. I mean, that's what you should be doing in vanilla Godot 3 anyway, not just because of the limitations, but for performance. **Keep in mind that on most drivers, if you aren't using, say, `SCREEN_TEXTURE`, `DEPTH_TEXTURE`, and so on, you have additional samplers available. Unused textures are often just removed.**
- Shaders using `textureGather` would fail on older GPU drivers that do not support OpenGL 4 extensions.
- It's a bit janky since it was mostly made for _me_. I decided to publish it because, well, not a lot of Godot 3 forks.
- Because of the previous point, a lot of my additions are AI generated. It is relatively stable, however. The reason I use AI is because I don't code in C++, nor am I basically a mathmetician suited to understand this stuff. I'm mostly a designer, not a low-level programmer.
- Grabbing the depth, screen or new buffer textures would put your material on the alpha pipeline. This is a vanilla Godot 3 issue.

Unless you're targeting _really_ old hardware that does not support GL3.3 or GL4.x (which is like... GPUs older than 2009), these aren't exactly major issues.
Even Ivy Bridge supports GL4.2 (with 4.6 extensions) on Linux (4.0 on Windows).

And as for mobile, well, it compiles, but it wouldn't _compile shaders_ due to MRTs. Mobile also isn't the scope of this engine.

### Minimum requirements
**CPU:** Ivy Bridge (2012) or newer; preferably quad-core or higher.

**RAM:** 6GB system RAM, 2GB VRAM.

**GPU:** Intel HD Graphics 2500 (Mesa) or any GPU with GL4.3 support.

**RAM:** 4GB system RAM, 2GB VRAM.

**GPU:** Intel HD Graphics 4000 (Mesa) or any GPU with GL3.3/GL4.3 support.

**glibc:** 2.35 (Linux)

## Original README
---
# Godot Engine

## 2D and 3D cross-platform game engine

**[Godot Engine](https://godotengine.org) is a feature-packed, cross-platform
game engine to create 2D and 3D games from a unified interface.** It provides a
comprehensive set of [common tools](https://godotengine.org/features), so that users can focus on making games
without having to reinvent the wheel. Games can be exported with one click to a
number of platforms, including the major desktop platforms (Linux, macOS,
Windows), mobile platforms (Android, iOS), as well as Web-based platforms
(HTML5) and
[consoles](https://docs.godotengine.org/en/latest/tutorials/platform/consoles.html).

## Free, open source and community-driven

Godot is completely free and open source under the very permissive [MIT license](https://godotengine.org/license).
No strings attached, no royalties, nothing. The users' games are theirs, down
to the last line of engine code. Godot's development is fully independent and
community-driven, empowering users to help shape their engine to match their
expectations. It is supported by the [Software Freedom Conservancy](https://sfconservancy.org/)
not-for-profit.

Before being open sourced in [February 2014](https://github.com/godotengine/godot/commit/0b806ee0fc9097fa7bda7ac0109191c9c5e0a1ac),
Godot had been developed by [Juan Linietsky](https://github.com/reduz) and
[Ariel Manzur](https://github.com/punto-) (both still maintaining the project) for several
years as an in-house engine, used to publish several work-for-hire titles.

![Screenshot of a 3D scene in the Godot Engine editor](https://raw.githubusercontent.com/godotengine/godot-design/master/screenshots/editor_tps_demo_1920x1080.jpg)

## Getting the engine

### Binary downloads

Official binaries for the Godot editor and the export templates can be found
[on the homepage](https://godotengine.org/download).

### Compiling from source

[See the official docs](https://docs.godotengine.org/en/latest/development/compiling/)
for compilation instructions for every supported platform.

## Community and contributing

Godot is not only an engine but an ever-growing community of users and engine
developers. The main community channels are listed [on the homepage](https://godotengine.org/community).

The best way to get in touch with the core engine developers is to join the
[Godot Contributors Chat](https://chat.godotengine.org).

To get started contributing to the project, see the [contributing guide](CONTRIBUTING.md).

## Documentation and demos

The official documentation is hosted on [ReadTheDocs](https://docs.godotengine.org).
It is maintained by the Godot community in its own [GitHub repository](https://github.com/godotengine/godot-docs).

The [class reference](https://docs.godotengine.org/en/latest/classes/)
is also accessible from the Godot editor.

We also maintain official demos in their own [GitHub repository](https://github.com/godotengine/godot-demo-projects)
as well as a list of [awesome Godot community resources](https://github.com/godotengine/awesome-godot).

There are also a number of other
[learning resources](https://docs.godotengine.org/en/latest/community/tutorials.html)
provided by the community, such as text and video tutorials, demos, etc.
Consult the [community channels](https://godotengine.org/community)
for more information.

[![Actions Build Status](https://github.com/godotengine/godot/workflows/Godot/badge.svg?branch=master)](https://github.com/godotengine/godot/actions)
[![Code Triagers Badge](https://www.codetriage.com/godotengine/godot/badges/users.svg)](https://www.codetriage.com/godotengine/godot)
[![Translate on Weblate](https://hosted.weblate.org/widgets/godot-engine/-/godot/svg-badge.svg)](https://hosted.weblate.org/engage/godot-engine/?utm_source=widget)
[![TODOs](https://badgen.net/https/api.tickgit.com/badgen/github.com/godotengine/godot)](https://www.tickgit.com/browse?repo=github.com/godotengine/godot)
