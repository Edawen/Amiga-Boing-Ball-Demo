# Energy and momentum

The legend uses kilograms, meters and seconds. It multiplies centimeter-based center height, radius, linear velocity and acceleration by 0.01. Angular velocity is already expressed in radians per second. Mass comes from the applied ball data, including its density-based mass when enabled.

| Quantity | Definition | Unit |
| --- | --- | --- |
| Translational kinetic energy | `K = m * dot(v, v) / 2` | J |
| Gravitational potential energy | `U = m * g * z` with positive downward `g` and floor at world `z=0` | J |
| Translational mechanical energy | `E = K + U` | J |
| Linear momentum | `p = m * v` | kg m/s |
| Rotational kinetic energy | `Krot = I * dot(ω, ω) / 2`, using the uniform solid-sphere estimate `I = (2/5) * m * r²` | J |

At rest on the floor a sphere center sits one radius above the gravitational datum. That offset is included consistently for differently sized spheres. The system total sums each sphere’s energies and adds momentum components with their signs intact.

Isolated elastic pair interactions conserve mechanical energy and equal-and-opposite pair impulses preserve system linear momentum over the interaction. External gravity changes system momentum between contacts and room boundaries can change it at impact. Inelastic contacts reduce the mechanical total. Simultaneous constraints can distribute measured impulses among connected bodies. The mathematical model uses frictionless normal impulses and independent angular rotation. The rotational readout models stored spin separately from this contact physics.
