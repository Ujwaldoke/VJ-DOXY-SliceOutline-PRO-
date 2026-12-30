# VJ_DOXY Slice Border FX PRO

FFGL effect plugin for Resolume Arena, Windows x64.

## Controls
- Border preset index 0–14: Solid, Dot, Dot Dash, Fire, Dash, Double, Pulse, Block, Neon, Wave, Bars, Chevron, Scanline, Segments, Glitch.
- Animation preset index 0–14: Static, Pulse, Chase, Flow, Breathe, Scan, Strobe, Rotate-like phase, Wave, Sweep, Flicker, March, Ripple, Drift, Noise.
- Thickness, Glow, RGB colour, Opacity, Animation Speed, Pattern Spacing, Dot Size, Rainbow Colour.
- Input Edge Emphasis highlights the four edges of the incoming FFGL texture.

## Important limitation
FFGL effect plugins receive the input texture, not Resolume Arena's internal slice layout or slice identifiers. Therefore Input Edge Emphasis operates on the input texture boundary; it does not enumerate or detect individual Arena slices. Test the effect in Arena 7.29 after installation.

## Build
GitHub Actions workflow: **Build VJ_DOXY Slice Border FX PRO (Windows x64)**.
Download artifact: **VJ_DOXY_SliceBorderFX_PRO-Windows-x64**.
