# Educational visualization architecture

The world creates the educational presenter only when the resolved Visualization profile enables a feature. Modern Original resolves to None. A disabled presenter has zero line components, trajectory buffers, forecast work, and educational Slate widgets. Visualization owns presentation and metadata, while the existing single-ball and multi-ball playback objects own all numerical state.

The world passes a const playback view after observing a fixed-step advance or explicit Step. The presenter reads committed current state and new analytical contact events. A dedicated, noncolliding line-batch component submits the optional annotations without spawning actors per sample. Foreground annotation lines may pass in front of scene surfaces so they remain legible. Their position and direction are supplied by the solver. The lower-right viewport legend is hit-test-invisible, respects the existing opacity and scale preferences, and stays available when F1 is closed.

Sample collection uses simulation time. Geometry refresh is capped at 30 updates per real second. Text and prediction refresh at most four times per real second. Paused playback keeps the last stable presentation and lets an explicit Step update it. Reset, structural changes, demonstration replaces, and World teardown release stale presentation state. Geometry and text schedules use the world’s monotonic real clock independently of the solver’s fixed-step time.

None, Motion, Trajectories, Collision Analysis, Energy and Momentum, and Physics Laboratory are protected factory values. Duplicate a factory profile to customize its fields. Loading a linked demonstration resolves its named Visualization. A portable independent snapshot stores settings and the selected stable instance ID as an exact decimal string. Reordering instances preserves that ID. With a missing ID the legend displays the absent selection until the user picks another available ID or all balls.

See [trajectory visualization](TRAJECTORY_VISUALIZATION.md), [collision visualization](COLLISION_VISUALIZATION.md) and [physics telemetry](PHYSICS_TELEMETRY.md).
