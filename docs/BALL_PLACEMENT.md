# Ball placement

Alpha.3 uses a 1,219.2 cm cube with a centered XY plane and a floor at Z = 0. A sphere's center must be at least its radius inside every face. A pair of spheres can start in exact contact. Starting overlap rejects the entire set.

Manual placement uses the instance's position override when supplied and the Ball's starting position otherwise. The complete set is checked after all physical overrides have resolved, so increasing a diameter can invalidate a previously acceptable layout.

Grid placement validates pinned centers first. For each remaining instance in stable ID order, it enumerates a centered grid sized for that sphere. The seed and instance ID select the starting column and scan direction. The search fills lower layers first, checks clearance against the already placed spheres and allows a 0.01 cm gap between adjacent cells of the same grid. A 32-cell limit per axis bounds the search. The same set, seed and room produce the same coordinates regardless of display order. Changing the seed can select a different layout.

Grid is a deterministic search over candidate positions. A manually specified layout may fit when the search exhausts its candidates. When any sphere cannot be placed, Apply keeps the previous working configuration and scene. Independent demonstrations embed the resulting centers, so loading one reproduces its layout without rerunning the grid search.
