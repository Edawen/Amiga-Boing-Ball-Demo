# Room pattern mathematics

The custom room material projects world position onto two tangential axes. Floor and ceiling use XY, the back uses XZ, and the side walls use YZ. The shader selects those axes from the dominant absolute surface normal. Each opposing face uses the same axis directions and the world origin fixes the pattern phase. Translating a face perpendicular to itself during a resize preserves physical spacing and alignment.

For physical cell sizes `s_u` and `s_v`, the point `(u, v)` is in cells `i = floor(u / s_u)` and `j = floor(v / s_v)`. When `i + j` is even the primary color applies. When it is odd the secondary color applies. Floor-based indexing keeps the alternation consistent on the negative side of the origin.

The shader integrates a periodic signed square wave along each axis using a triangle primitive. Its footprint comes from `fwidth` in cell coordinates. The product of the two filtered axis weights gives the signed checker coverage. The color blend is `0.5 - 0.5 * weight.x * weight.y`. As cells cover less than a pixel, averaging the two colors reduces aliasing.

For grid spacing `S` and full stroke width `W`, centers lie at integer multiples of `S`. The per-axis stroke fills fraction `W / S` of a period. The grid averages stroke coverage over each pixel footprint and combines the two axes as `1 - (1 - coverage.x) * (1 - coverage.y)`. This avoids doubling the line strength where strokes cross.

The material generator is [boing_room_material.py](../tools/boing_room_material.py). The C++ coordinate and parity checks are in [BoingSceneDefinitionTests.cpp](../Source/Demo_Amiga_Boing/BoingSceneDefinitionTests.cpp).
