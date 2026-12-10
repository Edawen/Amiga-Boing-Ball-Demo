# Lighting

Edward Teach Computing — Copyright © 2026 Edward Teach Computing. All rights reserved.

The key RectLight uses intensity 5600, a 700 × 600 cm source and a 2800 cm attenuation radius. It casts the primary soft shadow. The fill uses intensity 3600, an 800 × 650 cm source and the same attenuation radius. It is centered at (0, −520, 800) cm, aims into the room at pitch −12° and yaw 90°, and has shadows disabled. This removes the strong off-axis fill patch observed in the material-only capture. SkyLight intensity is 0.9.

The post-process volume sets vignette and film grain to zero and overrides Lumen final gather and scene lighting quality to 3 and 2. Reduced key intensity and lower ball specular and red albedo helped preserve red saturation. The soft shadow retains some visible grain.

The camera uses an 18 mm focal length for a wider gameplay composition. The project renderer retains Lumen GI/reflections and virtual shadow maps. Grain and some uneven illumination remain documented review limitations rather than hidden claims of perfection.

In v0.3.0 the sphere mesh becomes movable only in the playing world. The stationary key light remains the primary shadow source, so the expected shadow follows the moving mesh. Confirm this in gameplay screenshots and live motion.

## v0.4.0

The higher key light aims through the room opening. The corrected candidate sets its 430 × 350 cm source to 7,000 lumens, its screen-space contact shadow to a 28 cm world-space reach, and the neutral fill to 2,100 lumens. SkyLight intensity is 0.72. The volume fixes exposure at EV100 6.25, uses Lumen final gather 4 and reflection quality 2, and reduces motion blur amount to 0.12. See [shadows and reflections](SHADOWS_AND_REFLECTIONS.md) for the floor shading and [rendering benchmarks](RENDERING_BENCHMARKS.md) for the matched comparisons.
