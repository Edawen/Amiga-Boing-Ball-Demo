# Camera composition

Edward Teach Computing. Copyright (c) 2026 Edward Teach Computing. All rights reserved.

A fixed, level camera is aligned with the center of the room opening at Z = 609.6 cm. The 18 mm lens and 16:9 filmback give a horizontal FOV near 66.85 degrees. The existing runtime fit keeps the whole sphere in view by retreating the camera only as far as needed.

The ball centers occupy X and Y from -487.68 to +487.68 cm and Z from 121.92 to 1097.28 cm. For each side plane the signed center distance is linear over that box, so its minimum occurs at one of eight corners. Subtracting the radius gives clearance for the complete sphere. The runtime adds a 2 cm margin to that radius.

| Camera study | Aperture width at mid-height |
| --- | ---: |
| Accepted 18 mm, pitch -6 degrees | 53.9% |
| Centered level 18 mm | 59.7% |
| Centered 15 mm, pitch -2 degrees | 59.3% |
| Centered 12 mm, pitch -2 degrees | 60.3% |
| Centered level 10 mm | 61.8% |

The computation uses the geometric front opening at Y = -609.6 cm. A wide lens increases perspective distortion and crops more of the front lip for little extra width beyond the centered 18 mm composition. The ball occupies a near-square vertical and horizontal envelope inside the widescreen image. The neutral surround uses the side margins without moving the collision planes or cropping the sphere.
