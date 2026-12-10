# Analytical collision audio events

Edward Teach Computing. Copyright © 2026 Edward Teach Computing. All rights reserved.

Each axis solver observes the same accepted impact-time root already used for collision response. The event records elapsed simulation seconds, a run-local monotonically increasing index, face, sphere center, surface contact point, and incoming and effective outgoing normal-speed magnitudes in cm/s. The six face IDs match the impact counters in order: −X, +X, front (−Y), back (+Y), floor and ceiling.

The observer records the breakpoints already solved for each axis. After all axes succeed, it evaluates the other two coordinates on their corresponding ballistic segments at the event offset. The contact point is the sphere center displaced by one radius toward the impacted face. Rejected intervals expose an empty batch. Observation does not alter position integration, restitution, rotation, or the counters.

The solver exposes all contacts, even coincident planes at a corner. The audio policy combines eligible contacts within 0.1 microsecond of the first contact in a group in the published batch, using the loudest incoming normal speed. A floor sample wins exact ties. Separated impacts retain their own voices. Sequence indices prevent a replayed buffer from repeating sound. The first newly solved impact after reset starts at index 1.

A real-time render update can contain several fixed steps. Simulation timestamps remain on the 120 Hz simulation clock, with within-step analytical precision. Unreal submits the selected voices at update time, then its audio mixer and the output endpoint add buffering delay. A paused single-step follows the same path and only sounds a newly crossed plane.
