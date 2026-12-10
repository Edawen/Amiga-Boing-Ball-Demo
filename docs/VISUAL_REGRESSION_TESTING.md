# Visual regression testing

Visual captures two fixed poses at 1920 × 1080 and 3840 × 2160. Both use the accepted centered camera, initial sphere center at `(0, 0, 400)` cm, identity simulation orientation, authored Ultra exposure and 100% primary and secondary scale. The capture harness waits for 150 rendered frames and another 0.5 seconds before sampling. The benchmark request and actual viewport, camera and console observations remain in the run.

The comparison reads the verified v0.7.0 archive's 1080p gameplay still and 4K Ultra still. Slate window trim is cropped without resizing scene pixels. The analyzer measures absolute 8-bit RGB differences across the whole frame and separate ball, floor and wall rectangles. Each region must have mean absolute difference at or below 2.5 code values and P99 at or below 12. The approved 4K comparison had a 0.273-code whole-frame mean and P99 of 2. The margins allow ordinary temporal settling and small capture-to-capture variation while flagging substantial localized changes.

The run retains both screenshots, references, amplified difference images and region values even if a threshold fails. A reviewer examines checkerboard alignment, full composition, ball bounds, shadows and reflection correspondence. A static image comparison provides no temporal-motion acceptance; the separately authorized v0.4.0 shadow waivers keep their original evidence and status.

Record manual review for the two exact image hashes before promotion. See [release acceptance](RELEASE_ACCEPTANCE_GATE.md).
