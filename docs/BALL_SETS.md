# Ball Sets

Choose Ball Set in the preset controls to load, create, duplicate, rename, update or export a named collection. Directly loading Factory Original restores the authored sphere and uses the established single-ball path. Legacy linked demonstrations keep their own named Ball and Material. Checkerboard, Metallic, Beach and Ornaments are protected examples. Duplicate any factory to edit its copy. The alpha.3 implementation accepts up to 64 instances per set. The acceptance checklist tracks the measured limit.

Each instance has a stable identity and a distinct display name. It starts from a named Ball. You can select a different named Ball Material or inherit the Ball's material. Diameter, mass or density, position, velocity, orientation and angular velocity can all inherit or use an explicit value. Mass and density are alternate ways of specifying the instance's mass. Physical values follow the units in [Ball definitions](BALL_DEFINITIONS.md).

Use Manual to inherit or set each starting position. Use Grid to generate positions for instances with blank position fields. A position entered in Grid pins that instance. Apply validates every sphere together before changing the demonstration. See [Ball placement](BALL_PLACEMENT.md).

A linked demonstration stores the selected Ball Set ID and resolves it each time it loads. A named set can in turn reference named Balls and Materials. Export includes those custom dependencies. Make Independent and Export Working embed the effective physical and visual values, including placed coordinates, in an independent demonstration. A set's display rows retain their order during saving and export. Simulation consumes resolved rows in ascending identity order.


## Factory sets

Factory Original uses the authored 243.84 cm sphere at (0, 0, 400) cm with mass 1 kg, velocity (400, 220, 1200) cm/s and angular velocity (0.9, 1.7, 0.45) rad/s. Checkerboard, Metallic and Beach each use the first three rows below. Checkerboard inherits Original Checkerboard for all rows. Metallic assigns Chrome, Gold and Silver in row order. Beach assigns Beach Ball to each row.

Ornaments uses all six rows and Glossy Ornament with red, green, gold, blue, purple and silver colors in row order. Those linear RGB values are (0.48, 0.008, 0.028), (0.008, 0.36, 0.08), (0.83, 0.44, 0.013), (0.035, 0.20, 0.74), (0.56, 0.11, 0.46) and (0.87, 0.89, 0.93). All six rows inherit 1 kg mass and zero initial orientation.

| Instance ID | Diameter (cm) | Initial position (cm) | Velocity (cm/s) | Angular velocity (rad/s) |
| ---: | ---: | --- | --- | --- |
| 1 | 160 | (0, -300, 330) | (320, 340, 760) | (0.9, 1.7, 0.45) |
| 2 | 180 | (0, 0, 520) | (210, 205, 796) | (1.2, 1.4, 0.65) |
| 3 | 200 | (0, 300, 350) | (100, 70, 832) | (1.5, 1.1, 0.85) |
| 4 | 220 | (300, -300, 500) | (-10, -65, 868) | (1.8, 0.8, 1.05) |
| 5 | 240 | (300, 0, 260) | (-120, -200, 904) | (2.1, 0.5, 1.25) |
| 6 | 260 | (300, 300, 530) | (-230, -335, 940) | (2.4, 0.2, 1.45) |

The representative four-ball qualification fixture uses distinct masses of 1.5, 2.3, 3.1 and 3.9 kg and diameters of 156, 172, 188 and 204 cm. It combines Chrome, Gold, Silver and Original Checkerboard. The [fixture source](../tools/boing_alpha3_trials.py) records its complete configuration.
