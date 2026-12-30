//! remixfx effect.id      = liberty_look
//! remixfx effect.name    = Liberty Look
//! remixfx effect.domain  = display
//! remixfx effect.enabled = true
//! remixfx param.strength = float 1.0 [0..20] step 0.001
//! remixfx param.strength.tooltip = 0 is the picture without this effect.
//! remixfx param.power = float 1.72 [0..20] step 0.001
//! remixfx param.power.tooltip = Contrast of the light: 2.2 times the gamma of the game for this hour, weather and place.
//! remixfx param.dark = float 0.066 [0..20] step 0.001
//! remixfx param.dark.tooltip = How bright light of the brightness 1 is, compared with ray tracing.
//! remixfx param.amount = float 0.65 [0..20] step 0.001
//! remixfx param.amount.tooltip = How far the light goes towards the game without ray tracing.
//! remixfx param.red = float 1.0 [0..20] step 0.001
//! remixfx param.red.tooltip = Tint of the game.
//! remixfx param.green = float 1.0 [0..20] step 0.001
//! remixfx param.blue = float 1.0 [0..20] step 0.001
//! remixfx param.colour = float 1.0 [0..20] step 0.001
//! remixfx param.colour.tooltip = Colourfulness of the game.
//! remixfx param.skyShown = float 0.42 [0..20] step 0.001
//! remixfx param.skyShown.tooltip = Brightness of the sky for this look, compared with ray tracing.
//! remixfx param.skyContrast = float 2.5 [0..20] step 0.001
//! remixfx param.skyContrast.tooltip = Contrast of clouds and sun.
//! remixfx param.skyMiddle = float 1.5 [0..20] step 0.001
//! remixfx param.skyMiddle.tooltip = Usual brightness of the ray-traced sky for this look, after the exposure.
//! remixfx param.peak = float 6.0 [0..20] step 0.001
//! remixfx param.peak.tooltip = Light above this keeps its full brightness.
//! remixfx param.sunX = float 0.0 [-1..1] step 0.001
//! remixfx param.sunY = float 0.0 [-1..1] step 0.001
//! remixfx param.sunZ = float 0.0 [-1..1] step 0.001
//! remixfx param.sun = float 0.0 [0..50] step 0.01
//! remixfx param.sun.tooltip = Brightness of the sun disc after the exposure. 0 when the sky hides it.
//! remixfx param.glow = float 2.0 [0..10] step 0.01
//! remixfx param.glow.tooltip = Brightness of the halo around the sun.
//! remixfx param.disc = float 2.0 [0.1..10] step 0.01
//! remixfx param.disc.tooltip = Half of the width of the sun, in degrees.
//! remixfx param.haze = float 0.12 [0..2] step 0.001
//! remixfx param.shadowRed = float 1.0 [0..5] step 0.001
//! remixfx param.shadowGreen = float 1.0 [0..5] step 0.001
//! remixfx param.shadowBlue = float 1.0 [0..5] step 0.001
//! remixfx param.shadowBlue.tooltip = The colour that the game gives to the shadows.
//! remixfx param.hazeLight = float 0.4 [0..5] step 0.001
//! remixfx param.hazeLight.tooltip = Brightness of the haze far away, before the change.
//! remixfx param.hazeShown = float 0.4 [0..5] step 0.001
//! remixfx param.hazeShown.tooltip = Brightness of the haze far away, after the change.
//! remixfx param.lampColour = float 1.0 [1..3] step 0.001
//! remixfx param.lampColour.tooltip = Colourfulness of lamps at night.
//! remixfx param.wet = float 0.0 [0..1] step 0.001
//! remixfx param.wet.tooltip = How wet the ground is.
//! remixfx param.fogRed = float 0.0 [0..2000] step 0.001
//! remixfx param.fogGreen = float 0.0 [0..2000] step 0.001
//! remixfx param.fogBlue = float 0.0 [0..2000] step 0.001
//! remixfx param.fogStart = float 30.0 [0..2000] step 0.001
//! remixfx param.fogLength = float 60.0 [0..2000] step 0.001
//! remixfx param.fogHides = float 0.0 [0..2000] step 0.001
//! remixfx param.fogHides.tooltip = How much of the things far away the fog of the game hides.
//! remixfx texture.values = rgba32f size 15 2 persist
//! remixfx texture.wanted = rgba16f div 2
//! remixfx texture.colours = rgba16f div 2
//! remixfx texture.kinds = rgba8 div 2
//! remixfx texture.glass = rgba8 div 2
//! remixfx texture.usual = rgba16f size 720 34
//! remixfx texture.around = rgba16f size 720 34
//! remixfx texture.gains = rgba16f div 1 persist
//! remixfx pass.fade = entry fade once write values
//! remixfx pass.prepare = entry prepare over wanted read values write wanted write colours write kinds write glass
//! remixfx pass.collect = entry collect over usual read wanted read kinds read glass write usual
//! remixfx pass.spread = entry spread over around read usual write around
//! remixfx pass.main = entry main over output read values read wanted read colours read kinds read glass read around write output write gains
//! remixfx param.thick = float 0.0 [0..1] step 0.001
//! remixfx param.thick.tooltip = 1 in thick fog, where things far away change like the sky.
//! remixfx param.skyRed = float 1.0 [0..5] step 0.001
//! remixfx param.skyGreen = float 1.0 [0..5] step 0.001
//! remixfx param.skyBlue = float 1.0 [0..5] step 0.001
//! remixfx param.skyBlue.tooltip = What the colour of the ray-traced sky needs to look like the sky of the game.
//! remixfx param.usualExposure = float 1.0 [0..20] step 0.001
//! remixfx param.usualExposure.tooltip = The exposure on an open street at this hour and in this weather.
//! remixfx param.ground = float 1.0 [0..5] step 0.001
//! remixfx param.ground.tooltip = How bright everything but the sky is. The eye adjustment makes dusk and dawn as bright as the day, the game does not.
//! remixfx param.shade = float 1.0 [0..5] step 0.001
//! remixfx param.shade.tooltip = The same for the shade, and at night for everything away from the lamps.
//! remixfx param.skyOwnRed = float 1.0 [0..5] step 0.001
//! remixfx param.skyOwnBlue = float 1.0 [0..5] step 0.001
//! remixfx param.cloudColour = float 1.0 [0..8] step 0.001
//! remixfx param.cloudColour.tooltip = How much more the clouds differ in colour from the sky around them.
//! remixfx param.skySteady = float 0.0 [0..1] step 0.001
//! remixfx param.skySteady.tooltip = Takes out that the denoiser follows a sky that becomes darker or brighter only slowly.
//! remixfx param.lampMixed = float 0.0 [0..1] step 0.001
//! remixfx param.lampMixed.tooltip = How much grey light is mixed with the light of the lamps, on wet and foggy nights.
//! remixfx param.darkPartsRed = float 1.0 [0..20] step 0.001
//! remixfx param.darkPartsGreen = float 1.0 [0..20] step 0.001
//! remixfx param.darkPartsBlue = float 1.0 [0..20] step 0.001
//! remixfx param.darkPartsBlue.tooltip = The colour that the player has chosen for the dark parts of the picture.
//! remixfx param.brightPartsRed = float 1.0 [0..20] step 0.001
//! remixfx param.brightPartsGreen = float 1.0 [0..20] step 0.001
//! remixfx param.brightPartsBlue = float 1.0 [0..20] step 0.001
//! remixfx param.brightPartsBlue.tooltip = The colour that the player has chosen for the bright parts of the picture.
//! remixfx param.colourStrength = float 1.0 [0..3] step 0.001
//! remixfx param.colourStrength.tooltip = 0 is black and white, 1 changes nothing.
//! remixfx param.haze.tooltip = Haze that the visible sun puts over everything near it.

// How much a surface faces up: 1 for the ground. The height of the world is negative in the normals
float facesUp(int2 at) {
  const uint both = PackedNormal.Load(int3(at, 0));
  const float2 flat = max(float2(int2(int(both << 16) >> 16, int(both) >> 16)) / 32767.0f, -1.0f);
  const float up = 1.0f - abs(flat.x) - abs(flat.y);
  const float2 sides = up >= 0.0f ? flat : (1.0f - abs(flat.yx)) * float2(flat.x >= 0.0f ? 1.0f : -1.0f, flat.y >= 0.0f ? 1.0f : -1.0f);
  return -up / max(length(float3(sides, up)), 0.0001f);
}

// Gives the ray-traced light of GTA IV the contrast that the game has without ray tracing. The game raises its light to a
// power when it shows it, but not its textures. So we separate the light from the colour of the surfaces and change only the light.
// Copyright (C) 2026 João Ricardo Lourenço. GNU General Public License, version 3.
struct RemixFxArgs { uint2 imageSize; float2 invImageSize; uint2 dispatchSize; float timeSeconds; uint frameIndex; uint passIndex; uint padding; };
struct RemixFxParameters { float4 values[256]; uint valueCount; };
layout(binding = 0) Sampler2D<float4> InputColor;
layout(binding = 1) RWTexture2D<float4> OutputColor;
[[vk::binding(2)]] Texture2D<float> LinearDepth;
[[vk::binding(3)]] Texture2D<float2> Motion; // from this frame to the one before, in points of the depth picture
[[vk::binding(4)]] Texture2D<uint> PackedNormal; // in the world, as two signed 16-bit numbers
[[vk::binding(5)]] Texture2D<float4> Albedo;
[[vk::binding(9)]] Texture2D<float> RayWidth; // at the surface
[[vk::binding(11)]] RWTexture1D<float> Exposure;
struct RemixFxFrameData { // without the fields at the end
  float4x4 worldToView;
  float4x4 viewToWorld;
  float4x4 viewToProjection;
  float4x4 projectionToView;
  float4x4 viewToProjectionJittered;
  float4x4 jitteredMatrices[6];
  float4x4 previousWorldToView;
  float4x4 otherMatrices[8];
  uint2 outputSize, renderSize;
  float2 invRenderSize;
  float nearPlane, meterToWorldScale;
  uint cameraFlags, availableInputs;
  float linearDepthMissValue, deltaTimeSeconds;
  float manualFocusDistance, autoFocusOffset; // for depth of field, which is off. Our mod sends us its values in them, see take
};
[[vk::binding(13)]] ConstantBuffer<RemixFxFrameData> remixFxFrame;
[[vk::binding(18)]] ConstantBuffer<RemixFxParameters> remixFxParams;
layout(push_constant) ConstantBuffer<RemixFxArgs> cb;
static const float3 LUMINANCE = float3(0.2126f, 0.7152f, 0.0722f);
static const float SKY_DEPTH = 20000.0f;
static const int SAMPLES = 32;
// Points in a circle, in a spiral, and how much each of them counts
static const float3 CIRCLE[SAMPLES] = {float3(0.125000f, 0.000000f, 0.976835f), float3(-0.159645f, 0.146248f, 0.932102f), float3(0.024434f, -0.278438f, 0.889418f), float3(0.201225f, 0.262457f, 0.848689f), float3(-0.369268f, -0.065313f, 0.809825f), float3(0.349799f, -0.222521f, 0.772740f), float3(-0.116994f, 0.435244f, 0.737354f), float3(-0.223145f, -0.429629f, 0.703588f), float3(0.484120f, 0.176786f, 0.671368f), float3(-0.503635f, 0.207910f, 0.640624f), float3(0.242772f, -0.518832f, 0.611288f), float3(0.179435f, 0.571995f, 0.583295f), float3(-0.540769f, -0.313359f, 0.556584f), float3(0.634364f, -0.139491f, 0.531096f), float3(-0.387121f, 0.550693f, 0.506775f), float3(-0.089473f, -0.690195f, 0.483568f), float3(0.549096f, 0.462730f, 0.461424f), float3(-0.738877f, 0.030596f, 0.440294f), float3(0.538924f, -0.536364f, 0.420132f), float3(-0.036010f, 0.779794f, 0.400892f), float3(-0.512857f, -0.614494f, 0.382534f), float3(0.812367f, 0.109247f, 0.365017f), float3(-0.688277f, 0.478958f, 0.348301f), float3(0.188024f, -0.836075f, 0.332351f), float3(0.435092f, 0.759157f, 0.317132f), float3(-0.850470f, -0.271248f, 0.302609f), float3(0.826070f, -0.381750f, 0.288752f), float3(-0.357814f, 0.855187f, 0.275529f), float3(-0.319488f, -0.888005f, 0.262912f), float3(0.849950f, 0.446609f, 0.250872f), float3(-0.944011f, 0.248936f, 0.239384f), float3(0.536512f, -0.834583f, 0.228422f)};
static const float AREA = 0.012f; // radius, as a part of the picture height
// The tone mapping of RTX, measured: light after the exposure, and what it becomes on the screen (1.0 is 203 nits)
static const uint STEPS = 16;
static const float LIGHT[STEPS] = {-6.2146081f, -4.8283137f, -3.4420194f, -2.7488722f, -2.0557250f, -1.5936138f, -1.1315281f, -0.6694307f, -0.2073317f, 0.2547662f, 0.7168637f, 1.1789626f, 1.6410606f, 2.1031581f, 2.5652562f, 3.2584034f}; // as logarithms
static const float SCREEN[STEPS] = {-6.4063741f, -4.9588496f, -3.5329703f, -2.8152958f, -2.1128991f, -1.6425708f, -1.1916523f, -0.7547375f, -0.3313762f, 0.0620467f, 0.4041556f, 0.7065756f, 0.9517741f, 1.1383479f, 1.2737875f, 1.4020496f};
float follow(float x, float from[STEPS], float to[STEPS]) {
  const float l = log(max(x, 1e-7f));
  uint i = 0;
  while (i + 2 < STEPS && l > from[i + 1]) i++;
  return exp(lerp(to[i], to[i + 1], min((l - from[i]) / (from[i + 1] - from[i]), 1.6f)));
}
float brightness(float3 c) { return max(dot(c, LUMINANCE), 1e-7f); }
float3 toLight(float3 c) { const float b = max(dot(c, LUMINANCE), 1e-7f); return c / b * follow(b, SCREEN, LIGHT); }
float3 toScreen(float3 c) { const float b = max(dot(c, LUMINANCE), 1e-7f); return c / b * follow(b, LIGHT, SCREEN); }
[[vk::binding(32 + REMIXFX_TEX_values)]] Texture2D<float4> Values; // the parameters, then the time and a marker, then the camera. The second row has the parameters that we move to
[[vk::binding(48 + REMIXFX_TEX_values)]] RWTexture2D<float4> ValuesOut;
// What the change needs from each point of the picture. We calculate it once for each point, and main reads it many times.
[[vk::binding(32 + REMIXFX_TEX_wanted)]] Texture2D<float4> Wanted;   // the change, the light, the part of sky, and the brightness
[[vk::binding(48 + REMIXFX_TEX_wanted)]] RWTexture2D<float4> WantedOut;
[[vk::binding(32 + REMIXFX_TEX_colours)]] Texture2D<float4> Colours; // red and blue as we see them, and of the surface. Their brightness is 1
[[vk::binding(48 + REMIXFX_TEX_colours)]] RWTexture2D<float4> ColoursOut;
[[vk::binding(32 + REMIXFX_TEX_kinds)]] Texture2D<float4> Kinds;     // fog, far away, the part of sky, and whether it is ground
[[vk::binding(48 + REMIXFX_TEX_kinds)]] RWTexture2D<float4> KindsOut;
[[vk::binding(32 + REMIXFX_TEX_glass)]] Texture2D<float4> Glass;     // how much of it does not show its paint: behind glass, and on the ground
[[vk::binding(48 + REMIXFX_TEX_glass)]] RWTexture2D<float4> GlassOut;
[[vk::binding(32 + REMIXFX_TEX_usual)]] Texture2D<float4> Usual;     // the change and the light that each brightness has in each part of the picture, and how often it is there
[[vk::binding(48 + REMIXFX_TEX_usual)]] RWTexture2D<float4> UsualOut;
[[vk::binding(32 + REMIXFX_TEX_around)]] Texture2D<float4> Around;   // the same with the parts around it
[[vk::binding(48 + REMIXFX_TEX_around)]] RWTexture2D<float4> AroundOut;
[[vk::binding(48 + REMIXFX_TEX_gains)]] RWTexture2D<float4> GainsOut; // how much we changed each pixel, as a logarithm, and the mean of its own brightness over the last frames
// The width of a ray grows with the distance. In RTX Remix it starts again at zero where the ray passes through a window, but not in
// smoke, mist or steam. So where the ray is much too narrow for its distance, we see the surface through glass. The same is true for a
// surface that we see as a reflection, for example in shiny car paint.
bool behindGlass(int2 at, int2 size, float depth) {
  const float2 screen = (float2(at) + 0.5f) / float2(size) * float2(2.0f, -2.0f) + float2(-1.0f, 1.0f);
  const float4 towards = mul(remixFxFrame.projectionToView, float4(screen, 0.5f, 1.0f));
  const float4 middle = mul(remixFxFrame.projectionToView, float4(0.0f, 0.0f, 0.5f, 1.0f));
  const float4 above = mul(remixFxFrame.projectionToView, float4(0.0f, 2.0f / float(size.y), 0.5f, 1.0f)); // one point higher
  const float pointAngle = abs(above.y / above.w - middle.y / middle.w) / abs(middle.z / middle.w);
  const float away = depth * length(towards.xyz) / max(abs(towards.z), 0.000001f);
  return RayWidth.Load(int3(at, 0)) < 0.25f * away * pointAngle; // without glass the factor is 0.47
}
bool cameraStands() {
  float most = 0.0f;
  for (int row = 0; row < 4; row++) {
    const float4 change = abs(remixFxFrame.worldToView[row] - remixFxFrame.previousWorldToView[row]);
    most = max(most, max(max(change.x, change.y), max(change.z, change.w * 0.05f)));
  }
  return most < 0.00002f;
}
// The points are those of the depth picture, or fewer when it is larger than our textures
uint2 pointCount(uint2 size) { return min(size, max(cb.imageSize / 2, uint2(1, 1))); }
float3 withGreen(float2 redAndBlue) { return float3(redAndBlue.x, (1.0f - LUMINANCE.r * redAndBlue.x - LUMINANCE.b * redAndBlue.y) / LUMINANCE.g, redAndBlue.y); }
static const int2 PARTS = int2(60, 34); // of the picture, in Usual and Around. They are there once for each step of the brightness, side by side
static const int LEVELS = 12;
static const float DARKEST = -7.0f, LEVEL = 0.8f; // as logarithms
static const uint USED = 13;
static const float WRITTEN = 77.0f;
float p(uint i) { return Values.Load(int3(i / 4, 0, 0))[i % 4]; }

// At night the full contrast makes the surroundings of a lamp nearly black, so then we use a part of it. The brightness of the sky in
// the table says how dark the hour is: about 1 at sunset, and 0.03 at night.
static const float AT_NIGHT = 0.75f;
float contrastPart() { return lerp(AT_NIGHT, 1.0f, smoothstep(log(0.05f), log(0.5f), log(max(p(10), 1e-6f)))); }
// Surfaces: the light gets the contrast of the game. Very bright light, such as lamps and reflections, stays as it is.
float surfaceChange(float level) {
  return min(log(p(2)) + (p(1) - 1.0f) * level, 0.0f) * p(3) * contrastPart() * (1.0f - 0.8f * smoothstep(log(p(11)), log(p(11) * 6.0f), level));
}
// The sky: its usual brightness comes from the table of the game
// The table has the brightness before the exposure, because the exposure is different in each place.
float exposure() { return clamp(Exposure[0], 0.02f, 20.0f); }
// The eye adjustment lightens a picture that is mostly in the shade, and a sunny road in it would become white. We take back
// what goes clearly beyond the usual exposure.
float tooOpen() { return -max(log(exposure() / (1.2f * max(p(36), 0.05f))), 0.0f); }
// How bright a surface is next to the ray-traced picture. The light before the exposure says whether it is in the shade.
float surfaceStrength(float level) { return lerp(log(max(p(38), 0.01f)), log(max(p(37), 0.01f)), smoothstep(log(1.6f), log(4.5f), level - log(exposure()) + 0.8f * p(25))); } // wet ground mirrors a part of the light away, so it counts as lit earlier
float skyUsual() { return p(10) * exposure(); }
// While the hour makes the sky darker, the denoiser shows it too bright for some seconds. The contrast of the clouds would make
// that much stronger, so we count from the mean brightness of the sky in this frame, and take most of the difference out.
float skyLate() { const float4 state = Values.Load(int3(USED, 0, 0)); return state.w > 0.5f ? clamp(state.z, -1.5f, 1.5f) * p(42) : 0.0f; }
float skyChange(float level) { const float late = skyLate(); return log(p(8) / skyUsual()) - 0.85f * late + (p(9) - 1.0f) * clamp(level - log(skyUsual()) - late, -1.2f, 1.0f); }
// The brightness that a pixel may have at most: what is darker than the sky before the change stays darker than the sky
float highest(float level) {
  const float overSky = level - log(skyUsual());
  return log(p(8)) + overSky * (overSky < 0.0f ? 0.35f : 1.0f);
}

// Remix gives us new parameters only when it loads the effect, and that makes the game stutter. So our mod sends each value in a
// number of the frame data: the number of the parameter plus one in the upper bits, and the value in the lower 17 bits, in even
// steps of its size.
void take(float sent) {
  const uint all = uint(max(sent, 0.0f) + 0.5f), number = all >> 17;
  if (number == 0 || number > USED * 4) return;
  const float size = (float(all & 0x1FFFF) - 65536.0f) / 65535.0f;
  const float value = sign(size) * (exp2(abs(size) * 21.0f) - 1.0f) / 1024.0f;
  float4 four = ValuesOut[uint2((number - 1) / 4, 1)];
  four[(number - 1) % 4] = value;
  ValuesOut[uint2((number - 1) / 4, 1)] = four;
}

// We receive the values in steps. Here they move gradually, also when the filter is switched on or off in a room. After a cut to
// another place they take effect at once. The filter goes away quickly, because a room is dark and the filter for outside makes it
// nearly black.
[shader("compute")]
[numthreads(1, 1, 1)]
void fade(uint2 id : SV_DispatchThreadID) {
  const float4 state = ValuesOut[uint2(USED, 0)];
  const float passed = cb.timeSeconds - state.x;
  const bool valid = state.y == WRITTEN && passed >= 0.0f && passed < 5.0f;
  const float4 cameraBefore = ValuesOut[uint2(USED + 1, 0)]; // its place, and the time of the last cut
  const float3 camera = mul(remixFxFrame.viewToWorld, float4(0.0f, 0.0f, 0.0f, 1.0f)).xyz;
  const bool isCut = valid && distance(camera, cameraBefore.xyz) > max(5.0f, 120.0f * passed); // metres, more than any car drives
  const float lastCut = isCut ? cb.timeSeconds : valid ? cameraBefore.w : -1000.0f;
  ValuesOut[uint2(USED + 1, 0)] = float4(camera, lastCut);
  if (state.y != WRITTEN) for (uint i = 0; i < USED; i++) ValuesOut[uint2(i, 1)] = remixFxParams.values[i];
  take(remixFxFrame.manualFocusDistance);
  take(remixFxFrame.autoFocusOffset);
  const bool goesAway = ValuesOut[uint2(0, 1)].x < ValuesOut[uint2(0, 0)].x - 0.005f; // the strength
  // The new values arrive a few frames after the cut
  const float part = valid && cb.timeSeconds - lastCut > 1.0f ? 1.0f - exp(-passed / (goesAway ? 0.12f : 0.7f)) : 1.0f;
  for (uint i = 0; i < USED; i++) ValuesOut[uint2(i, 0)] = lerp(ValuesOut[uint2(i, 0)], ValuesOut[uint2(i, 1)], part);
  // The mean brightness of the sky in this frame
  uint2 size;
  Albedo.GetDimensions(size.x, size.y);
  float count = 0.0f, total = 0.0f;
  for (int row = 0; row < 16; row++) for (int column = 0; column < 28; column++) {
    const float2 there = (float2(column, row) + 0.5f) / float2(28.0f, 16.0f);
    if (abs(LinearDepth.Load(int3(int2(there * float2(size)), 0))) <= SKY_DEPTH) continue;
    count += 1.0f;
    total += log(brightness(toLight(max(InputColor.SampleLevel(there, 0.0f).rgb, 0.0f))));
  }
  // How far it is from the usual brightness. Between houses only a few points show the sky, and their number changes with every
  // movement of the camera. So we remember the value and move it slowly, the fewer points the slower. Without any sky it stays.
  // Only after a cut to another place the sky counts at once.
  const float usual = log(max(ValuesOut[uint2(2, 0)].z, 1e-6f) * exposure()); // skyMiddle, the brightness of the table
  const float late = clamp(total / max(count, 1.0f) - usual, -1.5f, 1.5f);
  const bool isNew = !valid || cb.timeSeconds - lastCut < 1.0f;
  const float remembered = valid && abs(state.z) <= 1.5f ? state.z : 0.0f; // false for a value that is no number
  const float smoothed = isNew && count > 20.0f ? late : lerp(remembered, late, (1.0f - exp(-min(passed, 0.1f) / 1.2f)) * saturate(count / 40.0f));
  ValuesOut[uint2(USED, 0)] = float4(cb.timeSeconds, WRITTEN, smoothed, 1.0f);
}

[shader("compute")]
[numthreads(8, 8, 1)]
void prepare(uint2 number : SV_DispatchThreadID) {
  uint2 size;
  Albedo.GetDimensions(size.x, size.y);
  const uint2 points = pointCount(size);
  if (any(number >= points)) return;
  const int2 at = clamp(int2((float2(number) + 0.5f) / float2(points) * float2(size)), int2(2, 2), int2(size) - 3);
  // The surfaces and distances shift a little in every frame, for the upscaler, while the picture is steady. For a single point, a
  // thin bright line would be light in one frame and dark in the next, and with it the light that we calculate. So we take the
  // mean of both over the same small area. Light changes slowly along a surface, so nothing gets less sharp.
  const float4 ahead = float4(0.0f, 0.0f, remixFxFrame.viewToProjection[3][2] < 0.0f ? -1.0f : 1.0f, 1.0f);
  const float4 shifted = mul(remixFxFrame.viewToProjectionJittered, ahead), steady = mul(remixFxFrame.viewToProjection, ahead);
  const float2 shift = (shifted.xy / shifted.w - steady.xy / steady.w) * float2(0.5f, -0.5f) * float2(size); // in points
  float3 colourSum = 0.0f, seenSum = 0.0f;
  float distanceSum = 0.0f, surfaces = 0.0f, skies = 0.0f, covered = 0.0f;
  for (int down = -2; down <= 2; down++) for (int across = -2; across <= 2; across++) {
    const int2 there = clamp(at + int2(across, down), int2(0, 0), int2(size) - 1);
    const float2 from = max(2.6f - abs(float2(across, down) - shift), 0.0f);
    const float weight = from.x * from.y, away = abs(LinearDepth.Load(int3(there, 0)));
    if (away > SKY_DEPTH) { skies += weight; continue; }
    surfaces += weight;
    distanceSum += weight * away;
    if (behindGlass(there, int2(size), away)) covered += weight;
    colourSum += weight * Albedo.Load(int3(there, 0)).rgb;
    seenSum += weight * max(InputColor.SampleLevel((float2(there) + 0.5f) / float2(size), 0.0f).rgb, 0.0f);
  }
  const bool isSky = skies > surfaces;
  const float depth = distanceSum / max(surfaces, 1.0f);
  const float value = log(brightness(toLight(max(InputColor.SampleLevel((float2(at) + 0.5f) / float2(size), 0.0f).rgb, 0.0f))));
  const float fogThere = isSky ? 1.0f : 1.0f - exp(-max(depth - p(29), 0.0f) / max(p(30), 1.0f));
  float3 wanted, surfaceSeen = 1.0f, surfaceOwn = 1.0f;
  if (isSky) wanted = float3(skyChange(value), value, 1.0f);
  else {
    const float3 seen = toLight(seenSum / surfaces);
    const float all = brightness(seen);
    const float haze = min(p(22) * exposure() * (1.0f - exp(-max(depth - 30.0f, 0.0f) / 300.0f)), all * 0.95f);
    const float3 surfaceColour = colourSum / surfaces;
    const float rest = all - haze, lightThere = log(rest / max(brightness(surfaceColour), 0.03f)) + p(25) * 0.5f * log(max(brightness(surfaceColour), 0.03f) / 0.08f); // wet ground reflects the sky, whatever its own colour is
    const float after = haze * p(23) / max(p(22) * exposure(), 1e-4f) + rest * exp(surfaceChange(lightThere + tooOpen()) + tooOpen() + surfaceStrength(lightThere));
    // In thick fog we mostly see the mist in front of a surface, whatever the colour of the surface is. The ray-traced mist already
    // has the right brightness next to the sky, so it changes like the sky.
    const float misty = p(32) * smoothstep(12.0f, 45.0f, depth);
    wanted = float3(lerp(log(after / all), log(p(8) / skyUsual()), misty), lerp(lightThere, log(all), misty), 0.8f * haze / all * (1.0f - p(32))); // haze has the colour of the sky
    surfaceSeen = seen / brightness(seen);
    surfaceOwn = lerp((surfaceColour + 0.02f) / brightness(surfaceColour + 0.02f), 1.0f.xxx, misty);
  }
  WantedOut[number] = float4(wanted, value);
  ColoursOut[number] = float4(surfaceSeen.rb, surfaceOwn.rb);
  const float ground = isSky ? 0.0f : smoothstep(0.70f, 0.90f, 0.2f * (facesUp(at) + facesUp(at + int2(2, 0)) + facesUp(at - int2(2, 0)) + facesUp(at + int2(0, 2)) + facesUp(at - int2(0, 2))));
  // The ground reflects the sky and the lamps, most of all when it is wet, and a dark stain on it reflects as much as the rest. With
  // its paint, the stain would seem to be in stronger light and would become a white patch
  GlassOut[number] = isSky ? 0.0f : max(covered / max(surfaces, 0.001f), ground);
  KindsOut[number] = float4(fogThere, smoothstep(50.0f, 160.0f, depth), skies / (skies + surfaces), ground);
}

// Glass reflects light in front of a surface, but RTX gives us the paint behind it as if nothing were there. When a window reflects
// the sky, the paint of a person behind it would leave a dark shape. So there we do not use the paint at all: such a point gets the
// change that points of the same brightness around it get. The ground gets its change in the same way.
[shader("compute")]
[numthreads(8, 8, 1)]
void collect(uint2 number : SV_DispatchThreadID) {
  const int2 part = int2(number.x % PARTS.x, number.y);
  const int step = int(number.x) / PARTS.x;
  if (step >= LEVELS || part.y >= PARTS.y) return;
  uint2 size;
  Albedo.GetDimensions(size.x, size.y);
  const uint2 points = pointCount(size);
  float4 sums = 0.0f;
  for (int down = 0; down < 8; down++) for (int across = 0; across < 8; across++) {
    const int3 at = int3(int2((float2(part) + (float2(across, down) + 0.5f) / 8.0f) / float2(PARTS) * float2(points)), 0);
    if (Kinds.Load(at).z > 0.02f) continue; // the sky
    const float4 there = Wanted.Load(at);
    const float near = max(1.0f - abs((there.w - DARKEST) / LEVEL - float(step)), 0.0f);
    if (near <= 0.0f) continue;
    sums += near * float4(there.x, there.y, 1.0f, 0.0f);
  }
  UsualOut[number] = sums / 64.0f;
}

[shader("compute")]
[numthreads(8, 8, 1)]
void spread(uint2 number : SV_DispatchThreadID) {
  const int2 part = int2(number.x % PARTS.x, number.y);
  const int step = int(number.x) / PARTS.x;
  if (step >= LEVELS || part.y >= PARTS.y) return;
  float4 sums = 0.0f;
  for (int other = max(step - 2, 0); other <= min(step + 2, LEVELS - 1); other++) {
    const int apart = abs(other - step);
    const float similar = apart == 0 ? 1.0f : apart == 1 ? 0.05f : 0.002f;
    for (int v = -10; v <= 10; v++) for (int u = -10; u <= 10; u++) {
      const int2 at = part + int2(u, v);
      if (any(at < 0) || any(at >= PARTS)) continue;
      const float away = float(u * u + v * v);
      sums += similar * (exp(-away / 8.0f) + 0.01f * exp(-away / 60.0f)) * Usual.Load(int3(at.x + other * PARTS.x, at.y, 0));
    }
  }
  AroundOut[number] = float4(sums.xy / max(sums.z, 0.0000001f), sums.z, 0.0f);
}

// The change and the light of this brightness in this part of the picture, and in z whether we know them
float3 usualFor(float2 uv, float level) {
  const float2 place = uv * float2(PARTS) - 0.5f;
  const int2 corner = int2(floor(place));
  const float2 part = place - float2(corner);
  const float height = clamp((level - DARKEST) / LEVEL, 0.0f, float(LEVELS) - 1.001f);
  const int below = int(height);
  float3 sum = 0.0f;
  for (int up = 0; up < 2; up++) for (int down = 0; down < 2; down++) for (int across = 0; across < 2; across++) {
    const float2 weight = lerp(1.0f - part, part, float2(across, down));
    const int2 at = clamp(corner + int2(across, down), int2(0, 0), PARTS - 1);
    const float4 there = Around.Load(int3(at.x + (below + up) * PARTS.x, at.y, 0));
    const float counts = weight.x * weight.y * (up == 1 ? height - float(below) : 1.0f - (height - float(below))) * (there.z > 0.00001f ? 1.0f : 0.0f);
    sum += counts * float3(there.xy, 1.0f);
  }
  return float3(sum.xy / max(sum.z, 0.0001f), saturate(sum.z * 2.0f));
}

// Grey surfaces show the colour of the light best. White light that a wet yellow line reflects would seem to be blue light, so
// strongly coloured parts of the ground hardly count where there are others.
float trust(float3 own) {
  const float coloured = 1.0f - min(own.r, min(own.g, own.b)) / max(own.r, max(own.g, own.b));
  return lerp(1.0f, 0.001f, smoothstep(0.2f, 0.45f, coloured));
}

// Makes the bumps of the ground clearer, but only those of medium size. The finest grain stays as it is, because it changes
// from picture to picture while the camera moves.
static const float BUMPS = 0.35f; // how much stronger the bumps get
float groundBumps(float2 uv) {
  uint2 size;
  Albedo.GetDimensions(size.x, size.y);
  const uint2 points = pointCount(size);
  const float ground = Kinds.Load(int3(clamp(int2(uv * float2(points)), int2(0, 0), int2(points) - 1), 0)).w;
  if (ground < 0.01f) return 1.0f;
  float near = brightness(max(InputColor.SampleLevel(uv, 0.0f).rgb, 0.0f)), wide = 0.0f;
  for (int i = 0; i < 8; i++) {
    const float angle = 0.7854f * float(i);
    near += brightness(max(InputColor.SampleLevel(uv + float2(cos(angle), sin(angle)) * 1.8f * cb.invImageSize, 0.0f).rgb, 0.0f));
  }
  for (int k = 0; k < 16; k++) {
    const float angle = 2.39996f * float(k), radius = 2.2f * sqrt(float(k) + 1.5f);
    wide += brightness(max(InputColor.SampleLevel(uv + float2(cos(angle), sin(angle)) * radius * cb.invImageSize, 0.0f).rgb, 0.0f));
  }
  const float bump = log((near / 9.0f + 0.0005f) / (wide / 16.0f + 0.0005f));
  return exp(ground * BUMPS * 0.4f * tanh(bump / 0.4f)); // a soft limit, so that borders get no bright edge
}

// The colours that the player has chosen. They also apply where the rest of the filter is off.
float3 chosenColours(float3 shown) {
  const float3 dark = float3(p(44), p(45), p(46)), bright = float3(p(47), p(48), p(49));
  const float strength = p(50);
  if (all(abs(dark - 1.0f) < 0.002f) && all(abs(bright - 1.0f) < 0.002f) && abs(strength - 1.0f) < 0.002f) return shown;
  const float seen = brightness(max(shown, 0.0f));
  const float part = smoothstep(log(0.02f), log(0.4f), log(seen)); // from 4 to 80 nits
  return max(lerp(seen.xxx, shown, strength), 0.0f) * lerp(dark, bright, part);
}

// Fog, far away and the part of sky at a place in the picture, smooth between the points
float3 kindAt(float2 uv, uint2 points) {
  const float2 place = uv * float2(points) - 0.5f;
  const int2 corner = int2(floor(place));
  const float2 part = place - float2(corner);
  float3 sum = 0.0f;
  for (int down = 0; down < 2; down++) for (int across = 0; across < 2; across++) {
    const float2 weight = lerp(1.0f - part, part, float2(across, down));
    sum += weight.x * weight.y * Kinds.Load(int3(clamp(corner + int2(across, down), int2(0, 0), int2(points) - 1), 0)).xyz;
  }
  return sum;
}

// How much of a place in the picture does not show its paint, because it is on the ground or behind glass, smooth between the points
float glassAt(float2 uv, uint2 points) {
  const float2 place = uv * float2(points) - 0.5f;
  const int2 corner = int2(floor(place));
  const float2 part = place - float2(corner);
  float sum = 0.0f;
  for (int down = 0; down < 2; down++) for (int across = 0; across < 2; across++) {
    const float2 weight = lerp(1.0f - part, part, float2(across, down));
    sum += weight.x * weight.y * Glass.Load(int3(clamp(corner + int2(across, down), int2(0, 0), int2(points) - 1), 0)).x;
  }
  return sum;
}

// How much a point of the area counts for a pixel at another distance. Something near us and the water far behind it can be
// equally bright, and without this the water would get a dark band around everything that stands in front of it.
// Next to the sky every point counts, because the distance is too coarse for cables.
float sameDistance(float3 here, float3 there) {
  const float differs = abs(here.x - there.x) + abs(here.y - there.y);
  const float besideSky = smoothstep(0.0f, 0.02f, max(here.z, there.z));
  return lerp(max(exp(-8.0f * differs), 0.01f), 1.0f, besideSky);
}

[shader("compute")]
[numthreads(8, 8, 1)]
void main(uint2 pixel : SV_DispatchThreadID) {
  if (any(pixel >= cb.imageSize)) return;
  const float2 uv = (float2(pixel) + 0.5f) * cb.invImageSize;
  float4 source = InputColor.SampleLevel(uv, 0.0f);
  const float bumps = groundBumps(uv);
  source.rgb *= bumps;
  const float3 colour = toLight(max(source.rgb, 0.0f));
  const float own = log(brightness(colour));
  uint2 size;
  Albedo.GetDimensions(size.x, size.y);
  const uint2 points = pointCount(size);
  // The change follows from the light, the distance and the sky in an area around the pixel. Albedo and depth are too coarse for
  // cables and do not contain rain, so we never use them for a single pixel. We fit a line through the area: which change belongs
  // to which brightness. The picture itself is clean, so everything that is smooth in it stays smooth.
  float sum = 0.0f, x = 0.0f, xx = 0.0f;
  float3 y = 0.0f, xy = 0.0f; // the change, the light and the part of sky
  float far = 0.0f; // the part of the area that is far away
  float fog = 0.0f, fogWithValue = 0.0f; // the fog of the game, which grows with the distance
  float solid = 0.0f; // the part of the area that is certainly not sky
  float skySum = 0.0f, skyMean = 0.0f;
  float bars = 0.0f, objects = 0.0f, objectsChange = 0.0f, everything = 0.0f; // how much of the area is a mixture, and the change of the objects in it
  float3 seenColour = 1e-4f, ownColour = 1e-4f; // of the surfaces: as we see them, and without light
  const float ground = Kinds.Load(int3(clamp(int2(uv * float2(points)), int2(0, 0), int2(points) - 1), 0)).w;
  const float3 kindHere = kindAt(uv, points);
  const float glass = glassAt(uv, points) * (1.0f - smoothstep(0.0f, 0.02f, kindHere.z));
  const float3 usual = glass > 0.001f ? usualFor(uv, own) : 0.0f;
  for (int i = 0; i < SAMPLES; i++) {
    const float2 there = uv + CIRCLE[i].xy * AREA * float2(cb.invImageSize.x / cb.invImageSize.y, 1.0f);
    const int2 at = clamp(int2(there * float2(points)), int2(2, 2), int2(points) - 3);
    const float4 wantedThere = Wanted.Load(int3(at, 0)), coloursThere = Colours.Load(int3(at, 0)), kindThere = Kinds.Load(int3(at, 0));
    const float3 wanted = wantedThere.xyz;
    const float value = wantedThere.w, fogThere = kindThere.x;
    const bool isSky = wanted.z > 0.99f, mixed = kindThere.z > 0.02f && kindThere.z < 0.98f; // of a thin object and the sky
    bars += CIRCLE[i].z * 4.0f * kindThere.z * (1.0f - kindThere.z);
    if (!isSky) { const float part = CIRCLE[i].z * (1.02f - kindThere.z); objects += part; objectsChange += part * wanted.x; }
    everything += CIRCLE[i].z;
    // The two sides of the edge of a window do not mix
    const float near = sameDistance(kindHere, kindThere.xyz) * max(1.0f - abs(glass - Glass.Load(int3(at, 0)).x), 0.01f);
    const float counts = near * (isSky ? 0.0f : mixed ? 0.01f : 1.0f);
    const float3 ownThere = withGreen(coloursThere.zw);
    const float trusted = counts * lerp(1.0f, trust(ownThere), ground);
    const float3 surfacesSeen = trusted * withGreen(coloursThere.xy), surfacesOwn = trusted * ownThere;
    const float weight = (mixed ? (isSky ? 0.3f : 0.01f) : 1.0f) * CIRCLE[i].z * near * exp(-0.8f * abs(value - own));
    far += weight * kindThere.y;
    fog += weight * fogThere; fogWithValue += weight * fogThere * value;
    seenColour += surfacesSeen;
    ownColour += surfacesOwn;
    solid += isSky ? 0.0f : weight;
    if (isSky) { const float even = (mixed ? 0.001f : 1.0f) * CIRCLE[i].z; skySum += even; skyMean += even * value; }
    sum += weight; x += weight * value; xx += weight * value * value; y += weight * wanted; xy += weight * value * wanted;
  }
  // Inside a wide line there are only coloured points, so we also look further away
  for (int r = 0; r < 12; r++) {
    const float angle = 0.5236f * float(r), reach = (r & 1) == 0 ? 1.7f : 2.8f;
    const float2 there = uv + float2(cos(angle), sin(angle)) * reach * AREA * float2(cb.invImageSize.x / cb.invImageSize.y, 1.0f);
    const int2 at = clamp(int2(there * float2(points)), int2(2, 2), int2(points) - 3);
    const float4 kindThere = Kinds.Load(int3(at, 0));
    if (ground < 0.01f || kindThere.z > 0.02f) continue;
    const float4 coloursThere = Colours.Load(int3(at, 0));
    const float3 ownThere = withGreen(coloursThere.zw);
    const float trusted = 0.25f * ground * kindThere.w * trust(ownThere);
    seenColour += trusted * withGreen(coloursThere.xy);
    ownColour += trusted * ownThere;
  }
  x /= sum; y /= sum; far /= sum;
  solid = smoothstep(0.03f, 0.35f, solid / sum);
  const float spread = max(xx / sum - x * x, 0.0f);
  const float3 slope = (xy / sum - x * y) / (spread + 0.04f);
  // The contrast follows the mean brightness of the pixel and its neighbours. For the pixel alone, it would make every small change
  // of brightness at a border stronger, and thin lines would flicker.
  float3 around = source.rgb;
  for (int j = 0; j < 4; j++) around += bumps * InputColor.SampleLevel(uv + (float2(j & 1, j >> 1) * 2.0f - 1.0f) * 1.5f * cb.invImageSize, 0.0f).rgb;
  const float from = clamp(log(brightness(toLight(max(around * 0.2f, 0.0f)))) - x, -3.0f, 3.0f);
  // More contrast in the smallest detail would make cables wider, because their half covered edge pixels would become dark
  float change = y.x + clamp(slope.x, -0.75f, 0.9f * (1.0f - saturate(y.z * 3.0f))) * from;
  change = lerp(change, usual.x, glass * usual.z);
  // In the sky only the sky counts, so that cables and cranes leave no trace around them. A thin object stays as much darker
  // than the sky as it is in the ray-traced picture.
  if (skySum > 0.0001f) change = lerp(skyChange(skyMean / skySum), change, solid);
  // Between the bars of a railing every point is a mixture of bar and sky, and differs from frame to frame. There the brightness of
  // the pixel itself says what it is, because the picture is steady.
  const float railing = smoothstep(0.12f, 0.35f, bars / everything);
  const float likeSky = smoothstep(-1.3f, -0.35f, own - log(skyUsual()) - skyLate());
  // Where the bars are too thin to be seen as objects, they stay as much darker than the sky as they are in the picture
  const float objectChange = lerp(skyChange(own), objectsChange / max(objects, 0.0001f), smoothstep(0.0f, 0.15f, objects / everything));
  change = lerp(change, lerp(objectChange, skyChange(own), likeSky), railing);
  // A soft minimum of both, so that nothing changes suddenly
  const float limit = highest(own) - own;
  const float limited = -log(exp(-4.0f * clamp(change, -9.0f, 9.0f)) + exp(-4.0f * clamp(limit, -9.0f, 9.0f))) / 4.0f;
  change = lerp(change, limited, far * (1.0f - p(32)) * solid); // only far away, where mist and haze are in front. Pavement and people keep their light
  const float level = lerp(y.y + clamp(slope.y, 0.0f, 1.5f) * from, usual.y, glass * usual.z);
  const float sky = lerp(saturate(y.z + slope.z * from), likeSky, railing);
  fog /= sum;
  fog = saturate(fog + clamp((fogWithValue / sum - x * fog) / (spread + 0.04f), -0.6f, 0.6f) * from);
  float3 result = colour * exp(clamp(change, -9.0f, 3.0f));
  // The game has one colour for the sunlit side and another one for the shadows
  const float bright = brightness(result);
  const float3 pure = clamp(result / bright, 0.02f, 8.0f);
  const float lit = smoothstep(log(0.45f), log(2.4f), level);
  const float3 sunSide = float3(p(4), p(5), p(6)), shade = float3(p(19), p(20), p(21));
  const float3 surface = lerp(lerp(sunSide, shade, 0.9f), sunSide, lit);
  const float3 skyTint = float3(p(33), p(34), p(35));
  // Lamps have a strongly coloured light, the sun and the sky have not. The game raises the light to a power, which makes the
  // light of lamps much deeper. The colour of the surfaces stays. In lamp light the shadows do not get the colour of the sky.
  float3 lightColour = clamp(seenColour / ownColour, 0.05f, 8.0f);
  lightColour /= brightness(lightColour);
  const float strongest = max(lightColour.r, max(lightColour.g, lightColour.b)), weakest = min(lightColour.r, min(lightColour.g, lightColour.b));
  // A warm surface behind grey haze also seems to be in blue light. So blue or green light counts as a lamp only where the
  // surface really looks blue or green.
  const float3 seenHere = seenColour / brightness(seenColour);
  const float coldLight = smoothstep(1.0f, 1.15f, min(lightColour.g, lightColour.b) / lightColour.r);
  const float looksCold = smoothstep(1.05f, 1.35f, max(seenHere.g, seenHere.b) / max(seenHere.r, 0.02f));
  // On wet and foggy nights only strong light counts as the light of a lamp, because weak light there comes from everywhere
  const float strong = smoothstep(log(0.4f), log(1.2f), level);
  // Grey light in rain and mist makes the light of the lamps paler, so there a weaker warm colour already counts as a lamp
  const float paler = p(43) * smoothstep(1.15f, 1.5f, lightColour.r / max(lightColour.b, 0.05f)) * strong;
  const float lamp = smoothstep(lerp(0.42f, 0.20f, paler), lerp(0.62f, 0.40f, paler), 1.0f - weakest / strongest) * (1.0f - sky) * lerp(1.0f, looksCold, coldLight) * lerp(1.0f, strong, p(43));
  // A cold tint of the game, for example on cloudy evenings, lies on the lamps too and takes their orange away
  const float cold = smoothstep(1.3f, 3.0f, sunSide.b / max(sunSide.r, 0.05f));
  float3 deeper = pow(lightColour, (p(24) - 1.0f) * (1.0f + 0.9f * paler) * lamp * (1.0f - cold));
  // Light that is already red, such as the light of a traffic light or a tail light, does not become redder
  const float redness = lightColour.r / max(lightColour.g, 0.05f), wantedRedness = redness * deeper.r / max(deeper.g, 0.05f);
  deeper.r *= min(1.0f, max(redness * 0.8f, 1.9f) / max(wantedRedness, 0.05f));
  const float3 lampSide = lerp(1.0f.xxx, sunSide, 0.5f + 0.5f * cold);
  // The clouds of the game are whiter than the sky around them. The ray-traced sky has the same difference, but much weaker.
  const float3 skyOwn = float3(p(39), 1.0f, p(40)) / brightness(float3(p(39), 1.0f, p(40)));
  const float3 cloudy = skyOwn * pow(clamp(pure / skyOwn, 0.85f, 1.18f), p(41)) * (pure / skyOwn) / clamp(pure / skyOwn, 0.85f, 1.18f);
  float3 tinted = lerp(pure * deeper * lerp(surface, lampSide, lamp), cloudy * skyTint, sky);
  tinted /= brightness(tinted);
  tinted = max(lerp(1.0f.xxx, tinted, lerp(p(7), 1.0f, sky)), 0.0f);
  // The ground in the light of a lamp keeps most of its ray-traced brightness there
  const float kept = 0.8f * paler * lamp;
  result = bright * exp(-min(change, 0.0f) * kept) * tinted / brightness(tinted);
  // The fog of the game: its colour comes from the table, and the sky already has its brightness from there
  result = lerp(result, brightness(result) * float3(p(26), p(27), p(28)) / max(brightness(float3(p(26), p(27), p(28))), 1e-5f), 0.5f * p(32) * fog * (1.0f - sky));
  const float fogPart = fog * (1.0f - sky);
  result = result * (1.0f - fogPart * p(31)) + fogPart * float3(p(26), p(27), p(28));
  // The sun. The ray-traced sky has only a faint spot there, so we draw the disc and its glow at the place where the game has it.
  // Clouds in front of it are darker than the sky around them and take away a part of it.
  const float3 sunDirection = float3(p(12), p(13), p(14));
  if (p(15) > 0.0f && dot(sunDirection, sunDirection) > 0.5f) {
    const float2 screen = uv * float2(2.0f, -2.0f) + float2(-1.0f, 1.0f);
    const float4 seen = mul(remixFxFrame.projectionToView, float4(screen, 0.5f, 1.0f));
    const float3 towards = normalize(mul(remixFxFrame.viewToWorld, float4(seen.xyz / seen.w, 0.0f)).xyz);
    const float away = degrees(acos(clamp(dot(towards, normalize(sunDirection)), -1.0f, 1.0f)));
    // How much of the sun can be seen? Without this the haze would shine through walls.
    const float4 sunView = mul(remixFxFrame.worldToView, float4(normalize(sunDirection), 0.0f));
    const float4 sunScreen = mul(remixFxFrame.viewToProjection, float4(sunView.xyz, 1.0f));
    float seenPart = 0.0f;
    if (sunScreen.w > 0.0f) {
      const float2 middle = sunScreen.xy / sunScreen.w * float2(0.5f, -0.5f) + 0.5f;
      for (int sy = -1; sy <= 1; sy++) for (int sx = -1; sx <= 1; sx++) {
        const float2 there = middle + float2(sx, sy) * float2(0.012f, 0.021f);
        if (all(there > 0.0f) && all(there < 1.0f) && abs(LinearDepth.Load(int3(int2(there * float2(size)), 0))) > SKY_DEPTH) seenPart += 1.0f / 9.0f;
      }
    }
    const float clear = saturate(exp((level - log(skyUsual())) * 2.0f)); // 1 in the open sky, less behind clouds
    const float disc = 1.0f - smoothstep(p(17) * 0.8f, p(17) * 1.12f, away);
    const float3 white = float3(1.05f, 1.0f, 0.90f), warm = float3(1.16f, 0.98f, 0.76f);
    const float open = sky * (abs(LinearDepth.Load(int3(int2(uv * float2(size)), 0))) > SKY_DEPTH ? 1.0f : 0.25f) * saturate(exp((own - x) * 2.0f));
    result += open * clear * (p(15) * disc * white + p(16) * exp(-away / 1.7f) * warm);
    result *= 1.0f + sky * 0.35f * saturate(p(16)) * exp(-away / 9.0f);
    // The sky of the game is brighter and more pink towards the sun
    const float towardsSun = sky * saturate(p(16)) * exp(-away / 30.0f);
    result *= lerp(1.0f.xxx, float3(1.90f, 1.66f, 1.70f), towardsSun);
    result += seenPart * saturate(p(16)) * p(18) * exp(-away / 7.0f) * float3(1.25f, 0.95f, 0.82f);
  }
  // The surfaces and distances shift a little in every frame, so our change does too. While the camera stands still, each pixel that
  // does not move keeps most of its change from the frame before. When the camera moves we use nothing from before, because
  // everything that moves would leave a trail.
  float mean = own;
  float3 gain = clamp(log((result + 1e-4f) / (colour + 1e-4f)), -12.0f, 12.0f);
  const float2 moved = Motion.Load(int3(int2(uv * float2(size)), 0));
  if (cameraStands() && dot(moved, moved) < 0.0025f) {
    const float4 before = GainsOut[pixel];
    if (!any(isnan(before)) && !any(isinf(before))) {
      // Light that moves changes the brightness away from its mean, and then the old change does not count
      const float differs = (before.w - own) / 0.18f;
      const float kept = 0.93f * exp(-differs * differs);
      gain = lerp(gain, before.rgb, kept);
      mean = lerp(own, before.w, kept);
    }
  }
  GainsOut[pixel] = float4(gain, mean);
  result = max((colour + 1e-4f) * exp(gain) - 1e-4f, 0.0f);
  OutputColor[pixel] = float4(chosenColours(lerp(source.rgb, toScreen(result), p(0))), source.a);
}
