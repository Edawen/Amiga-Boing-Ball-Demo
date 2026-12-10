# Material parameters

Use the Material section to load a named appearance, edit it, preview the sphere in the current scene and apply it to working settings. Discard restores the applied appearance. To reuse your values, save a named Ball Material in Presets. Before saving a Ball, load the exact named material it should reference. An independent demonstration can embed the working material directly.

- Enter sRGB colors as six hexadecimal digits with an optional leading #. Internal and JSON colors are linear RGB. An unchanged color field retains its exact linear value.
- Choose Solid, Checkerboard or Beach Ball. Checkerboard longitude divisions are even integers from 2 to 64. Latitude divisions are integers from 2 to 64.
- Beach colors are individually editable for 2–12 panels. Two caps take separate colors and a common angular radius from 0° to 45°. Zero disables the colored caps.
- Metallic, roughness, specular, clear-coat amount and clear-coat roughness accept 0–1. Emissive accepts 0–4 and multiplies the patterned base color.

For ornament examples, duplicate Glossy Ornament and save four independent custom presets. Use #E51D46 for bright red and #168D55 for green at the factory metallic and coat values. Try #F9C55C for gold and #C9D6E2 for silver with metallic raised to 0.85. These examples are independent material recipes for the current single sphere.

The [ornament library examples](examples/ornament-materials.json) can be merged into the preset library without replacing its current working values or defaults.
