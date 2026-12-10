# Ball materials

The sphere uses an opaque physically based Unreal material with linear base color, metallic, roughness and specular. A separate generated clear-coat graph enables customization and inherits the scene renderer and lighting. Modern Original uses its existing authored checkerboard material and original analytical floor projection.

| Immutable factory | Linear primary color | Metallic | Roughness | Specular | Coat |
| --- | --- | ---: | ---: | ---: | ---: |
| Original Checkerboard | (0.38, 0.006, 0.008) | 0 | 0.58 | 0.12 | 0 |
| Chrome | (0.83, 0.84, 0.85) | 1 | 0.03 | 0.50 | 0 |
| Gold | (1, 0.71, 0.29) | 1 | 0.10 | 0.50 | 0 |
| Silver | (0.95, 0.93, 0.89) | 1 | 0.18 | 0.50 | 0 |
| Beach Ball | Six panel colors | 0 | 0.22 | 0.50 | 0 |
| Glossy Ornament | (0.48, 0.008, 0.028) | 0.32 | 0.20 | 0.50 | 0.78 |
| Matte Solid | (0.05, 0.24, 0.63) | 0 | 0.82 | 0.22 | 0 |

Factory emission is zero. The original secondary linear color is (0.92, 0.92, 0.88) with 12 longitude cells and six latitude bands. The Beach Ball has two white 12° caps. Duplicate a factory in Presets to obtain an editable copy. See the [parameter guide](MATERIAL_PARAMETERS.md) and [Beach Ball pattern](BEACH_BALL_PATTERN.md).

Only the authored checkerboard values use the floor's reflected-ray sphere approximation. Its pose, orientation and radius follow the actual sphere. Other surfaces rely on normal scene reflections where available. The custom sphere does not project an inaccurate checkerboard onto the floor. Available environment detail depends on Lumen's reflection scene, screen visibility and active rendering settings.
 
Polished metals with metallic at least 0.75 and roughness at most 0.22 request Lumen Hit Lighting for reflections in the current game world. The active hardware and engine settings determine whether that mode is available. The accepted scene's GI configuration stays in use. Switching back to the original material restores the authored ray-lighting policy.

Regenerate the graph by running the [material generation script](../tools/boing_ball_material.py) from Unreal Editor with editor Python available. It writes the dedicated M_BoingBallCustom asset. The source distribution includes that asset, and the Win64 cook includes its directory through the packaging settings.
