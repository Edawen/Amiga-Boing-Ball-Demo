# Lighting presets

A Lighting preset selects the original authored lighting or an ordered custom arrangement. The protected Factory Original uses the map's lights. Festive uses a warm key with red and green rim lights. Studio uses a neutral key, a cool fill and a spot rim. Loading Lighting preserves the selected Room and Ball Set.

Custom arrangements allow up to eight identified lights and at most one Sky. Disabled lights keep their settings and identity in the arrangement. Enabled lights render as movable lights, with shadow contribution controlled per light and by the global Dynamic Shadows setting. When auditioning an arrangement, apply it to keep the preview or discard it to restore the working lighting.

| Light | Behavior | Intensity units and limit |
| --- | --- | --- |
| Point | Omnidirectional local emitter with a source radius | 0–100,000 lumens |
| Spot | Local emitter with source radius and inner and outer cone limits | 0–100,000 lumens |
| Rect | Local rectangular emitter with independent width and height | 0–100,000 lumens |
| Directional | Parallel light along its orientation | 0–100,000 lux |
| Sky | Ambient illumination using a neutral cubemap | 0–20 multiplier |

World position accepts −20,000 to 20,000 cm per axis and pitch, yaw and roll accept −360° to 360°. Colors are linear with channels in the range 0–1. Temperature, when enabled, accepts 1,000–15,000 K. Local attenuation radius accepts 1–15,000 cm. Point and Spot source radius accepts 0–2,500 cm. Rect width and height accept 1–5,000 cm. Spot cone angles are half-angles in degrees. The outer angle must be 1–89°, and the inner angle must be within zero and the outer angle.

Lighting records retain their stable positive light IDs, names, enable and shadow states, and type-specific values. The runtime validates the whole arrangement before replacing the scene. [Library schema](preset-library.schema.json)
