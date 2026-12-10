# Room definitions

A Room preset stores width, depth and height in centimeters. X and Y are centered on the origin and Z starts at the floor. The five visible surfaces use the following interior planes.

| Surface | Interior plane | Pattern axes |
| --- | --- | --- |
| Floor | Z = 0 | X, Y |
| Ceiling | Z = height | X, Y |
| Back | Y = depth / 2 | X, Z |
| Left | X = −width / 2 | Y, Z |
| Right | X = width / 2 | Y, Z |

The camera looks into the opening on the negative-Y side. The analytical solver still treats that side as a collision boundary. Custom geometry uses the same dimensions as the solver, with the thickness of the five rendered faces outside the interior. Each axis accepts 400–5000 cm. Application also checks sphere radius and placement against the proposed bounds, and checks camera framing before reconstructing and resetting the simulation.

The Room editor changes the working dimensions and the five surface assignments. A surface can reference a named Room Material or store a local embedded material. Apply to All Surfaces copies the selected assignment to all five faces. A named Room Material remains reusable across rooms. An independent demonstration carries its own resolved surfaces so it remains portable.

A Room can recommend a Ball Set. Loading the Room preserves the working ball selection. Loading its recommendation is a separate action and still checks fit. A linked Demonstration explicitly selects its Room, Room Material, Lighting and Ball Set alongside its other components.

| Protected Room | Surfaces and dimensions |
| --- | --- |
| Factory Original | 1219.2 cm on every axis with the original grid and authored rendering path |
| Red and White Checks | Original dimensions with red and white checked surfaces |
| Black and White Checks | Original dimensions with black and white checked surfaces |
| Solid Color | Original dimensions with blue-gray solid surfaces |
| Reflective Studio | 1500 × 1450 × 1320 cm, solid walls and ceiling, and an embedded reflective grid floor. Recommends Metallic Ball Set. |

The JSON Room stores the five assignments in floor, ceiling, back, left and right order. Empty assignment IDs select embedded values. An empty recommendation means no Ball Set recommendation. Library version 4 adds Room, Room Material, Lighting, and five resolved surface values. Older libraries start with Factory Original scene values. [Library schema](preset-library.schema.json)
