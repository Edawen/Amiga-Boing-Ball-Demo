# Ball rotation

Edward Teach Computing. Copyright © 2026 Edward Teach Computing. All rights reserved.

The default world-space angular velocity is `(0.9, 1.7, 0.45)` radians per second. Its magnitude is the rotation speed and the normalized vector is the rotation axis. For elapsed simulation time `t` and angular speed `w`, compute the quaternion with vector part `axis*sin(w*t/2)` and scalar part `cos(w*t/2)`. Reduce the half-angle by a full period before evaluating sine and cosine. This preserves quaternion sign through complete rotations and avoids large trigonometric arguments.

The subsystem composes that rotation with the original mesh orientation. The sphere rotates about its centered mesh pivot, so the checkerboard follows the UVs attached to the mesh. The same accumulated simulation time drives position and orientation consistently across frame rates and stalls. Contacts leave angular velocity constant. There is no angular damping or tangential friction model. Each gameplay session restarts the spin from its original orientation.
