# AVE-X and Simply Upscaled outlines

Gabut Edition keeps the 2.1 renderer. In Render settings, select Realistic and choose one of the six AVE-X presets, or enable AVE-X on a custom Realistic preset. Expand AVE-X for performance, occlusion, shadow, indirect light, reflection, depth of field and smoothing controls. Use the subsurface scattering section for transmission and highlight controls.

## Camera effects

Add an Outline camera effect. The default uses Gabut's original outer and inner radii. Turn on Simply Upscaled to use 16 circular depth and normal samples. The two styles keep separate colors. For SU, the displayed depth threshold and fade are scaled by 1,000. Blend modes are Normal, Add, Screen, Multiply and Overlay. Quick preview only has depth. Use Standard or Realistic to include surface normals and emissive masking. Camera effects can be deferred until the last sample.

Depth of field has an AVE-X bokeh strength control. The glow switch chooses whether glow passes through the depth-of-field filter. For a reflection probe, enable reflections and skysphere reflections, then select a visible custom sphere background. The Low and performance presets omit indirect lighting and reflections to reduce cost.

## Implementation and attribution

Rendering algorithms and presets adapted from [YogaindoCR / Mine-imator Simply Upscaled, master](https://github.com/YogaindoCR/Mine-imator-2.0.2-Simply-Upscaled-Build/tree/b4f076e7ce306686f22a467c33d9221355a6ca63). See shader_high_outline, the high-quality EX shaders, shader_bilateral_blur, shader_SMAA_Antialiasing and Data/Render. Credit to YogaindoCR and the Simply Upscaled contributors.

The implementation uses the 2.1 linear depth, normal and emissive buffers, shadow cascades, screen-space tracing, material response and HDR pipeline. It preserves native 2.1 controls, uses a bounded ray budget and converts performance settings to 2.1 units. Rendering can differ from 2.0.2. The AA option follows SU's single-pass contrast and directional smoothing algorithm. The preset files change Realistic settings without replacing project assets or global color grading.

## BLUDS hardware information and viewport timing

The Realistic renderer's BLUDS panel reports the graphics API and device, CPU information exposed by the platform, and system memory. On Windows with Direct3D 11 it also queries the current local-memory budget and usage through DXGI. Values the active backend cannot report are shown as unavailable. The optional five-second measurement samples the current viewport workload using asynchronous D3D11 timestamp queries; it does not raise scene complexity or stress hardware. It is scene- and resolution-dependent, and does not yet drive an automatic preset recommendation. OpenGL GPU timing is not currently exposed by this panel.

## Visual regression checks

1. Open a project saved before the update. Check Outer, Inner and Color on a frame with outlines. Switch to SU, change color, save, reopen and switch back. The original color and widths should remain unchanged.
2. Compare a cube, a sloping plane, overlapping geometry and an emissive surface against transparency. Test both normal edge states, all five blends, radius zero, 720p and 2160p. Confirm the SU pass preserves alpha.
3. Compare a rough metallic sphere with a rotated sphere background and with the probe disabled. Check glow before and after depth of field and exercise both denoising passes with indirect blur disabled.
4. Compare still, playback and export. Check Standard and Quick after switching away from Realistic. Test preset edits, undo and redo, project reload and preset export/import.
