# Checkerboard material

Edward Teach Computing — Copyright © 2026 Edward Teach Computing. All rights reserved.

M_BoingBall_Checkerboard uses the sphere's mesh UVs. U is longitude and V is pole-to-pole latitude. The shader computes latitude bands as `clamp(floor(CheckerDivisions / 2 + 0.5), 1, 32)` and uses twice that count in longitude. The default yields 12 longitude cells and six latitude bands. Even longitude counts keep the parity periodic at U = 0/1.

Each axis uses floor parity to set the sign of its checker wave. The wave magnitude rises from zero at the nearest integer boundary to one in the cell interior using a clamped half-`fwidth` transition. The color weight is `0.5 - 0.5 * longitudeWave * latitudeWave`. At either exact boundary one wave is zero and the two colors blend equally. Dedicated close-ups show the wedges converging at both poles and a normal checker boundary on the longitude seam.

RedColor, WhiteColor and CheckerDivisions feed the custom node. Roughness and Specular connect directly to their corresponding material inputs.

The rotation test changed only the PIE instance and visually confirmed that the pattern follows the sphere. Stopping PIE restored the editor scene's static pose.
