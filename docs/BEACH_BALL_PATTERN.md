# Beach Ball pattern

The existing UV sphere stores longitude as u ∈ [0, 1] and north-to-south latitude as v ∈ [0, 1]. Reducing u modulo 1 identifies the two seam endpoints. With n panels, panel i is floor(n·u). Neighbor indices wrap modulo n. At a panel boundary each side converges on the same mix of its two adjacent panel colors. Shader derivatives of the unwrapped U coordinate estimate the screen footprint and soften the boundary over at most half a panel. Panel count ranges from 2 to 12.

A cap angle c in degrees maps to the v interval c/180 at either pole. The shader blends around that boundary using the latitude pixel footprint. A zero angle disables the colored caps. In that case the last pixel footprint at each pole blends toward the mean panel color because longitude converges to an undefined value at the pole.

Texture coordinates belong to the mesh vertices, so the panel boundaries, longitude seam and caps turn with the sphere. The customizable checkerboard also uses object-relative UVs. Its independent longitude and latitude indices determine parity. An even longitude count closes the alternation at the seam. A signed wave on each axis tends to zero at boundaries, causing a half-color blend there.

The graph and HLSL are built by [boing_ball_material.py](../tools/boing_ball_material.py). There are no texture inputs for the patterns.
