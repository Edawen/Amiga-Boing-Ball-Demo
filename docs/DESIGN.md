# Design

Edward Teach Computing — Copyright © 2026 Edward Teach Computing. All rights reserved.

v0.1.0 establishes a reviewable stage for a future Amiga Boing demonstration. A white cube room and fine gray measurement grid make scale and perspective visible. A red temporary sphere establishes the intended visual subject. One open side lets a fixed camera look into the room without clipping.

The stage is intentionally static. The sphere is suspended above the floor to make a soft shadow legible; it does not bounce, collide, or simulate physics. Procedural material avoids texture import and keeps grid spacing tied to room dimensions. Existing MCP tests remain independent.

See [scene construction](SCENE_CONSTRUCTION.md) for exact coordinates and [architecture](ARCHITECTURE.md) for ownership.
