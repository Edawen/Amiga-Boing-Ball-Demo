# Ball geometry

Edward Teach Computing — Copyright © 2026 Edward Teach Computing. All rights reserved.

`SM_BoingBall_UV128` replaces the earlier Engine sphere duplicate. The generator uses 128 longitude segments and 64 latitude segments, with 63 interior rings and two shared pole positions. Two triangles tessellate each interior quad and each pole uses a fan. The source therefore contains 8,066 distinct positions and 16,128 triangles. Unreal reported **8,383 LOD0 render vertices and 16,128 triangles**, versus 559 and 960 for the historical mesh.

Positions are 50 cm radial offsets from the origin. Radial unit normals yield smooth shading. U wraps at a shared meridian with distinct U=0 and U=1 texture coordinates. Per-wedge pole UVs place U midway between neighboring ring vertices. The exporter and importer are in `tools/`.

Unreal reported mesh bounds centered at (0, 0, 0), with 50 cm extents. Uniform actor scale 2.4384 preserves the 243.84 cm diameter at (0, 0, 400) cm.
