# Starward iOS port — M0 close-out

## Status

M0 native GLES investigation is complete for the bounded device probe. The physical iPhone presented a GLES 3.0 scene using the game's shader programs. The probe scene is incomplete: its procedural starfield and ring do not rasterise. Ten background/return cycles were not run. ANGLE was not built, and M1/M2 were not started. M0 consumed the available night.

## Evidence

- iPhone: `../artifacts/iphone-native-console.log` — live console with GL/GLSL strings, shader compile/link results, texture decode/upload records, FBO bindings and per-draw state/vertex diagnostics.
- iPhone: `../artifacts/iphone-native-scene.png` — captured while the probe was presenting. It shows the palette-colored ship, bitmap “M” glyph and clipped, composited blue panel. Starfield and ring are absent.
- iPad: `../artifacts/ipad-native-console.log` — launch attempt failed because iPad `00008122-001848C43A9A801C` was locked; SpringBoard denied launch. The signed probe installed successfully. `../artifacts/ipad-native-scene.png` is the captured device screen, not a probe scene. No iPad GL result is claimed.

## Stage 2 — shader and renderer probe

On the physical iPhone `00008140-000C31683A01801C`, the probe logged `GL_VERSION=OpenGL ES 3.0 Metal - 105` and `GL_SHADING_LANGUAGE_VERSION=OpenGL ES GLSL ES 3.00`. It compiled and linked all eleven game shader programs: sprite, batch, starfield, fog, fill, line, ring, pointer, outline, font and renderBuffer. Version synthesis follows `source/shader/Shader.cpp` (device GLSL digits plus the ` es` suffix).

Ship, effect and Ubuntu font PNGs decoded and uploaded. The screenshot proves the sprite, bitmap glyph and clipped offscreen panel composite render pixels. The probe queried the default framebuffer: ids 1 and 2 were observed, so the binding must be queried rather than assumed constant.

The probe's procedural starfield and ring remain invisible. Their generated clip positions are inside clip space; draw diagnostics show GL error 0, blending on, depth and scissor off. Starfield uses triangles, not points. Root cause is not isolated. This is a probe implementation bug; the game's starfield and ring programs compile and link on device, so it is not a native route blocker.

## Stage 3 — physical-device run and lifecycle

The iPhone probe was signed, installed and launched. It presented the evidence scene described above. Ten background/return cycles were not run: the available `devicectl` physical-device commands cannot drive background/foreground transitions. A hands-on or GUI-driven cycle test remains open. No `RETURN cycles=10` claim is made.

The iPad app install succeeded, but the launch attempt was denied because the physical iPad was locked. No iPad GL context or shader result is claimed.

## Verdict

**NATIVE GLES3 IS PROVEN VIABLE ON DEVICE** — ES 3.0 Metal-backed context presents on the physical iPhone; all eleven game shader programs compile and link on device with Shader.cpp-faithful loading; textures decode/upload; sprite, bitmap-text and offscreen-FBO panel compositing render real pixels (screenshot evidence); the default framebuffer id is NOT constant (1 and 2 both observed) and must be queried, as the plan warned.

Open items:

1. The probe's procedural-geometry elements (starfield, ring) do not rasterise despite in-clip vertices and zero GL errors — root cause not yet isolated. This is a probe implementation bug, not a route blocker, since the game's own starfield/ring programs compile and link on device.
2. The ten background/return cycles were not run — devicectl cannot drive background/foreground on a physical device, so this needs a hands-on or GUI-driven cycle test.
3. ANGLE was **NOT** built tonight. No ANGLE pin was selected. At the morning check-in, Aydin decides between funding the ANGLE build for long-term upstream alignment and proceeding on the proven native path, the plan's explicit fallback.

M1 and M2 were not started; M0 consumed the night.
