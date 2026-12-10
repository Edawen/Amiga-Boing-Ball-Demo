# Amiga Boing v1.1.0-alpha.1 — Preset Architecture and Interface Foundation

Implement the first milestone of the approved v1.1.0 master development plan.

## Deliverables

Create:

- docs/V110_MASTER_DESIGN.md
- docs/V110_FEATURE_MATRIX.md
- docs/V110_DEVELOPMENT_ROADMAP.md
- docs/PRESET_ARCHITECTURE.md
- docs/PRESET_JSON_SCHEMA.md
- docs/PRESET_MIGRATION.md
- docs/PRESET_IMPORT_EXPORT.md
- docs/V110_ALPHA1_ACCEPTANCE_CHECKLIST.md

Define a machine-readable JSON schema for the user preset library.

Inspect the existing v1.0.0 settings and runtime architecture before selecting final class names, storage locations and serialization facilities.

## Implementation scope

Implement the preset library, validation, factory defaults, user-default selection, linked demonstrations, independent snapshots, import/export, migration, atomic persistence and categorized interface foundation.

Connect the existing v1.0.0 controls to the applicable new profile categories.

Provide the immutable Modern Original demonstration using the exact accepted v1.0.0 configuration.

Create test fixtures for future categories, but do not expose unsupported functionality as operational.

Do not display controls that appear functional when their underlying implementation is absent.

## Verification

Add behavioral regression tests for the actual production preset-management implementation.

Include:

- JSON round trips.
- Factory default protection.
- User-default assignment.
- Stable identifiers.
- Duplicate-name handling.
- Dependency validation.
- Linked demonstration behavior.
- Independent snapshot behavior.
- Referenced preset deletion protection.
- Import conflict handling.
- Transactional import rejection.
- Atomic saving.
- Backup recovery.
- Concurrent modification detection.
- Missing and malformed JSON.
- v1.0.0 migration.
- Unsaved-change protection.

Retain all existing qualification tests.

Verify the original single-ball numerical reference and accepted default appearance.

Perform actual Unreal compilation and runtime verification.

Verify the categorized interface at 1080p and 4K.

## Restrictions

Do not implement:

- Multi-ball physics.
- New sphere geometry.
- Variable room geometry.
- Additional light types.
- New reflection algorithms.
- Advanced camera modes.
- New audio profiles.
- Educational overlays.
- Integrated benchmarking.
- Screensaver operation.
- Android support.

These belong to later milestones.

## Packaging

Create:

releases/Amiga-Boing-v1.1.0-alpha.1.zip

Follow the existing acceptance and packaging standards.

Report all implemented functionality, design decisions, test results, outstanding limitations, acceptance checklist totals, archive file count, byte size and SHA-256 checksum.

Pause for independent alpha.1 review.

Do not begin alpha.2.