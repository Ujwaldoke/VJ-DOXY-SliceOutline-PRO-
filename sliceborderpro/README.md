# VJ_DOXY Slice Border FX PRO

FFGL effect plugin for Resolume Arena, Windows x64.

## Border styles (0–14)
0 Solid, 1 Dot, 2 Dot Dash, 3 Fire, 4 Dot + Line, 5 Pulse Line,
6 Block, 7 Neon, 8 Wave, 9 Bars, 10 Chevron, 11 Scanline,
12 Segments, 13 Chase Blocks, 14 Glitch.

## Animation styles (0–14)
0 Static, 1 Pulse, 2 Chase, 3 Flow, 4 Breathe, 5 Scan,
6 Strobe, 7 Orbit, 8 Wave, 9 Sweep, 10 Flicker,
11 March, 12 Ripple, 13 Drift, 14 Noise.

## Controls
Border preset, animation preset, thickness, glow, RGB colour, opacity,
animation speed, pattern spacing, dot size, rainbow colour and input-edge emphasis.
Preset controls are normalized FFGL sliders; the shader snaps them to 15 discrete styles.

## Important limitation
FFGL effect plugins receive the input texture, not Resolume Arena's internal
slice layout or slice identifiers. Input Edge Emphasis highlights the four
edges of the incoming texture; it does not enumerate or independently detect
Arena composition slices. Runtime verification in Resolume Arena 7.29 remains
necessary.

## Build
GitHub Actions workflow: **Build VJ_DOXY Slice Border FX PRO (Windows x64)**.
Artifact: **VJ_DOXY_SliceBorderFX_PRO-Windows-x64**.
