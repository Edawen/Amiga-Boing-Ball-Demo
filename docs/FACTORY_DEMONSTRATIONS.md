# Factory demonstrations

Open **F1 → Demonstration** and load a protected preset by name. Loading a linked demonstration applies all of its selected components together. Duplicate it before editing its links or local settings. Make Independent freezes the current effective component values into the copy.

| Demonstration | Composition |
| --- | --- |
| Modern Original | The accepted single checkerboard sphere, original grid room and authored lighting, original camera, physics and audio, and Ultra rendering. |
| Classic Amiga | One original red-and-white sphere, Classic Grid, a front camera with a 4:3 profile, side-to-side motion, centered impact audio and reflections off. |
| Color Spectrum | Six solid red, orange, yellow, green, blue and violet spheres with staggered starting positions, a neutral solid room, Studio lighting and Auto Frame. |
| Christmas Ornaments | Six individually colored and sized glossy ornaments, Garland Room, Festive lighting, a gentler audio mix, Ornament Motion and Auto Frame. |
| Metallic Showcase | Chrome, gold and silver spheres in Reflective Studio, with Studio lighting and Auto Frame. |
| Physics Laboratory | Three spheres with different diameters and masses, elastic restitution, a Wide camera and runtime diagnostics. |

## Reusing Christmas components

**Ornaments** is a reusable six-ball set. **Garland Room** assigns **Festive Tile** to the floor and **Evergreen Grid** to the ceiling and walls. The room recommends Ornaments. Loading Garland Room alone preserves the active balls and checks their current starting positions against the new room dimensions. **Festive** lighting, **Ornament Motion**, **Ornament Bounce** and **Auto Frame** can also be loaded or linked independently.

To share an editable version, duplicate Christmas Ornaments with a new name, then export the duplicate to a new JSON path. Import the bundle on another alpha.5 installation and load the imported demonstration by name. The linked copy refers to the protected factory components shipped with the application. A bundle also carries any custom component dependencies used by the exported demonstration. Choose Make Independent on your copy before exporting if you want the effective values embedded in the demonstration.

The themes use project-owned procedural materials, scene components and synthesized audio assets. See the [ball set guide](BALL_SETS.md), [lighting guide](LIGHTING_PRESETS.md), [Classic Amiga guide](CLASSIC_AMIGA_MODE.md) and [audio provenance](SOUND_SYNTHESIS.md).
