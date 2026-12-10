# Room materials

Room Materials are reusable appearances. A Room assigns them separately to the floor, ceiling, back, left and right or embeds a local override. The working Surface Material controls edit the active appearance. Named factory materials can be duplicated for editing.

| Pattern | Appearance |
| --- | --- |
| Original Grid | A primary base color with a measurement grid |
| Checkerboard | Alternating primary and secondary colors with independent physical cell dimensions |
| Solid | A single primary color |

Checkerboard and Solid can optionally overlay the measurement grid. Grid spacing is the center-to-center line distance. Grid width is the full stroke thickness. Cell dimensions and grid spacing accept 5–5000 cm. Grid width accepts 0.01 cm through half the spacing. The original grid uses 60.96 cm spacing and 4.63296 cm full stroke width. Colors are stored as linear RGBA in the range 0–1. The opaque shader uses RGB.

Metallic, roughness, specular and reflection strength each accept 0–1. Metallic changes the balance between diffuse and metallic response, roughness broadens highlights, and specular controls dielectric highlight strength. The floor reflection strength works with the global Floor Reflection setting on custom rooms. Changing the strength on a wall does not enable the floor reflection on that wall.

The protected materials are Original Grid, Red and White Checks, Black and White Checks, and Solid Color. Reflective Studio uses an embedded polished grid floor combined with the Solid Color material on its other surfaces. [Room definitions](ROOM_DEFINITIONS.md)

The custom material is generated at `/Game/Boing/Materials/Room/M_BoingRoomSurface`. It uses world-space projection and pixel coverage filtering. [Pattern mathematics](ROOM_PATTERN_MATHEMATICS.md)

The material editor accepts exact numeric values and synchronized sliders for metallic, roughness, specular and floor reflection. It offers six direct sRGB swatches and a hex field for each editable color. A named surface assignment can be retained intact or explicitly converted to a local override.
