# Collision detection

Edward Teach Computing. Copyright © 2026 Edward Teach Computing. All rights reserved.

For a sphere of radius `r`, move each room plane inward by `r` to find its center-contact plane. The default X and Y intervals are [−487.68, 487.68] cm. The Z interval is [121.92, 1097.28] cm. The opening at negative Y participates as a virtual plane and has no rendered surface.

For each face, use local signs so `v` and `a` point toward the plane and `d` measures remaining distance. Solve `d = v*t + a*t²/2` for the root with positive approach speed. When acceleration is zero and `v > 0`, the contact occurs at `d/v`. For an accelerated crossing, the impact speed is `sqrt(v² + 2*a*d)`. The solver uses `2*d/(v + impact_speed)` for outward motion to avoid the subtraction of nearly equal values. For inward velocity it uses `(impact_speed - v)/a`, which also describes the return to a plane after a bounce. A tangency at the apex has no incoming normal velocity.

The solver advances exactly to the earliest contact on an axis, sets that coordinate to the contact plane, and reflects its normal velocity with `v_after = -restitution * v_before`. It then advances through the remainder and can encounter additional contacts. Each axis evolves independently because the planes are axis-aligned, acceleration has a fixed direction and there is no tangential friction. Simultaneous corner impacts therefore reflect all participating axes without ordering effects.

The solver allows up to `1e-7 cm` of floating-point error before rejecting a step. It removes only that roundoff after free flight. A stationary sphere on the floor is supported against gravity. With inelastic restitution, a floor rebound below `1e-4 cm/s` transitions to support so a series of diminishing contacts terminates. Fully elastic motion has no such energy loss. The iteration limit is 4096 per axis per frame. If it is exhausted or a value leaves the numerical domain, the solver returns failure without committing a partial pose.
