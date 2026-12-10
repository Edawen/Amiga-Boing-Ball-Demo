# Global illumination

Edward Teach Computing. Copyright (c) 2026 Edward Teach Computing. All rights reserved.

The workstation uses Windows DX12 and shader model 6 with an RTX 4090 and reports DXR tier 1.1. The unchanged baseline renderer supports hardware and software Lumen, virtual shadow maps, TSR and Path Tracing. Lumen starts with screen-space traces and fills missing hits through the selected scene representation. Hardware Lumen uses triangles while software Lumen uses mesh and global distance fields. These representations affect reflected hit coverage and diffuse bounce.

The volume owns exposure and scene-local Lumen gathering and reflection quality. A controlled EV100 keeps neutral surfaces and checkerboard red comparable across configurations. The real-time mode is evaluated with the saved Boing light actors. The Path Tracer is an offline comparison whose progressive accumulation and convergence are separate from the real-time performance results.

The corrected v0.4.0 candidate keeps Lumen final gather 4, scene lighting 2, and reflection quality 2. The controlled 4K Lumen diffuse enabled/disabled comparison showed a smaller side/back wall gap in the indirect contribution with the revised light balance. Visible indirect light fills corners in both profiles. Sampled color bleeding near the sphere was below ordinary visibility. The diagnostic uses display-referred values, which include tone mapping and fallback behavior when diffuse Lumen is disabled.

See [rendering benchmarks](RENDERING_BENCHMARKS.md) for workstation timing and matched image observations. [Epic Lumen technical details](https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-technical-details-in-unreal-engine?application_version=5.8)
