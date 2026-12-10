# Preset architecture

`FBoingPresetLibrary` owns names, stable IDs, user defaults, working values, graph validation and file transactions. The world subsystem applies valid preferences through the existing playback, rendering and audio paths. The seven reusable runtime components are Physics, Audio, Rendering, Camera, Visualization, Ball and Ball Material. Complete demonstrations additionally retain playback rate, interface settings and shortcuts. Five other component categories remain reserved for future milestones.

Factory IDs are synthesized by the application. Preset files never define a factory record. Modern Original is the immutable complete baseline. Load Default resolves the user override for the visible category or the factory fallback. Loading a preset requires no change to the category default. Launch restores the last applied working configuration.

## Compose and update

Create Linked and Edit Linked Components present named choices for every operational category. The same category registry drives validation and the selectors. Changing a user's default does not rewire a saved demonstration. The editor shows component differences from working. A newly linked demonstration requires selected components to match working values. Select a different named preset, save a new component from working, confirm an update to the existing shared component or capture an independent working snapshot. The multiple component selectors are drafts until Save Linked or Save Links Only. Explicit shared component edits and creations are committed when acknowledged.

Save Linked Demonstration Settings saves playback rate, UI scale, opacity and shortcuts. Its component references continue to provide the other fields. Edit Linked Components changes the references without changing the locally owned settings. Update From Working edits a standalone component or snapshot. The update action rejects linked demonstrations. Make Independent freezes the linked demonstration's currently resolved values and clears its references. Save Working as New creates a separate independent snapshot of working values.

## Working values and drafts

The working configuration persists when the app applies preferences. Pending fields remain in the Slate controls until Apply. Closing or collapsing F1 retains the fields. An applied edit can differ from a saved named record, whose data changes only on explicit save.

Loading a preset or factory state prompts before overwriting pending fields or changed working values. Apply commits valid fields to working and keeps the current demonstration active. Save a named snapshot to reuse those edits before loading another preset. Discard Changes continues the load. Cancel leaves fields and records unchanged.

The game viewport's close request handles the Windows close button and Alt+F4. Exit uses the same decision. Apply commits valid drafts and exits. Discard exits with the last applied working values. Cancel stays in the game. PIE is owned by the editor. Windows forced termination, crashes and system paths that bypass the viewport callback cannot reliably present a prompt.

Alpha.2 activates reusable Ball and Ball Material records. A Ball stores a required named material ID and resolves that material when loaded directly. A linked demonstration resolves its Physics profile, Ball and explicitly selected Material in that order. A named Ball supplies its own starting velocity and angular velocity. With the factory ball, those values continue to come from Physics. An independent snapshot freezes both resolved values. Import plans remap material IDs inside newly imported balls and report affected linked demonstrations across both direct and transitive references.
