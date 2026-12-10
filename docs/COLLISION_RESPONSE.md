# Collision response

The multi-ball solver models smooth rigid spheres of independent radius and mass in a fixed rectangular room. Translational state uses centimeters, seconds, and kilograms. Each sphere keeps its own angular velocity in radians per second. The solver evaluates the corresponding axis-angle quaternion from fixed-step time. Smooth normal impulses exert no friction or torque, so a sphere's spin remains independent of its translational contacts.

For a sphere pair, the contact normal points from B into A. If `u = (vA - vB) · n` is negative before an isolated impact, the impulse magnitude is

```text
j = -(1 + e) u / (1/mA + 1/mB)
vA' = vA + n j/mA
vB' = vB - n j/mB
```

Pair restitution `e` is the lesser of the two configured values. For a room face the normal points inward, the wall has zero inverse mass, and restitution comes from the approaching sphere. Pair impulses conserve linear momentum and preserve tangential velocity. An isolated elastic impact conserves translational kinetic energy. An isolated inelastic impact removes `½ μ (1 - e²) u²`, where `μ` is the reduced mass.

The solver measures pre-batch approach speed and achieved post-batch separation speed. Each observed impact carries simulation time, ordered ball IDs or a wall face, contact point, inward normal, normal impulse, and sequence number. Boundary counters belong to the impacted sphere and pair counters increment on both spheres. Quiet support forces and contact impulses that transmit load across already touching neighbors do not originate impact observations. The threshold for a reported approach is `1e-4` cm/s. Inelastic outgoing rebound speeds of `0.1` cm/s or less enter the quiet contact model, limiting gravity-driven bounce accumulation. Elastic contacts keep a `1e-4` cm/s numerical threshold.

The coupled solver preserves the isolated law and constrains simultaneous outcomes to avoid adding kinetic energy. Its restitution and support rules are described in [simultaneous contacts](SIMULTANEOUS_CONTACTS.md).
