# Multi-ball architecture

The world keeps the qualified single-sphere playback bridge for Modern Original and legacy working configurations. An applied Ball Set uses the independent C++ solver and the same 120 Hz cadence. The multi-ball clock advances at most 30 fixed steps each frame and carries pending simulated time into later frames. Invalid frame input, more than two seconds of pending time, or a rejected solver step pauses playback and records the failure. A reset clears the backlog.

The preset library validates the complete set before persistence. The world first builds a scratch solver and hidden presentation actors. On successful persistence it swaps both into the active scene and removes the old actors. Each new actor uses the original static sphere mesh at the solver's diameter. Custom materials use a dedicated material instance per component. Collision is disabled on presentation actors because the native solver owns contact.

Physical IDs determine solver order. The presentation list can reorder independently. Pose presentation uses each ball's solved position, the integrated spin quaternion and the configured initial orientation. World teardown removes transient spheres and stops active audio voices.

The original and Wide camera frame the envelope using the smallest center inset and largest silhouette radius. The analytical floor projection applies only on the original single-sphere path. Ball Sets use the renderer's scene reflections.

Native contacts carry one observation per physical pair, with both stable IDs and the contact position. Pair impacts reuse the original wall sound. The established boundary formats, simultaneous-group voice policy and six-voice bound still apply. Logs report unique pair counts, bounds and overlap samples, clock rejection counters and position error.
