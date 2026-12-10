# Camera framing

Original uses the authored camera and composition. Wide moves the camera 475 cm back along the same optical axis. Front, Left Side and Right Side look directly into the room. Overhead looks down with an orthographic projection. Orbit starts at an oblique angle. Automatic Fit starts with a nominally small distance and uses the calculated distance to show the complete movement envelope.

## Set up a view

- Orbit adjusts pitch and yaw around the aim point. Pan moves the aim point along the camera's right and up axes. The profile stores pan as a world-space offset so it stays in place as the camera rotates.
- Dolly changes the camera distance in perspective and the view width in orthographic. Perspective FOV changes the horizontal field of view. Envelope-framed views calculate a minimum distance or width, so a closer dolly or narrower lens can reach the framing limit.
- Use Inspection for an absolute camera position or for a deliberate crop. Follow Ball is an inspection view that aims at the selected ball's current center plus the saved target and pan offsets. The same stable instance ID applies across pause and reset. When it cannot be resolved, the view fits the room envelope until the target can be resolved again.
- Classic Amiga uses a centered 4:3 filmback crop and a constrained view rectangle. On widescreen output the resulting side mattes surround the undistorted 4:3 scene. Other advanced profiles use the current viewport shape.

The display opens room faces on the camera side of the room as needed. Opening a face changes presentation visibility. Ball collisions still use the original solver planes. Returning to Original or Wide restores authored presentation visibility.

## How envelope fit works

The room extends from `-Width / 2` to `+Width / 2` along X, `-Depth / 2` to `+Depth / 2` along Y and from floor to ceiling along Z. A ball of radius `r` can move its center inside the box inset by `r` from every face.

The fitter tests the corners of that inset box at the smallest and largest active radii. The worst clearance from each plane occurs at a corner, since the plane equation is linear in the center coordinates. Each corner changes linearly with the radius. The worst clearance over the radius interval is therefore at an endpoint. The calculation includes 2 cm of extra clearance.

In perspective, the solver retreats along the optical axis until each sphere clears the horizontal, vertical and near planes. The horizontal half-angle is derived from FOV and the vertical half-angle uses the effective aspect ratio. In orthographic, the solver expands the width until both transverse axes fit. It sets near and far depth clearance explicitly so automatic plane adjustments cannot move the framing.

## Reuse a camera profile

Select a protected camera from the Camera category as a starting point. Duplicate the camera to save edits as a reusable preset. A complete demonstration can reference a shared camera or carry an independent camera snapshot.

Version 5 stores camera projection, framing mode, inspection and 4:3 flags, absolute inspection position, angles, aim and pan offsets, distance, FOV, orthographic width, near clip, sensitivity and stable follow ID. Coordinates, distances and clip values are in centimeters. Angles are in degrees in pitch, yaw and roll order. The follow ID is encoded as a decimal string so the complete unsigned integer survives a JSON round trip. Legacy Original and Wide selections migrate to their authored-view profiles.

The `Boing.Camera.ProfileData`, `Boing.Camera.Envelope` and `Boing.Camera.FollowAndGestures` Unreal automation tests exercise the production profile and framing functions. See the [Alpha.5 acceptance checklist](V110_ALPHA5_ACCEPTANCE_CHECKLIST.md) for executed test and runtime evidence.
