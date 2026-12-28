# Port ↔ Builder patch-base identity contract (audit, 2026-12-28)

## Scope

This document records the public port side of the compatibility contract with the separate Lost Vikings NX Builder and patch catalog. It is an audit and integration note; it does not change Builder schemas, patch application, or game code.

## Port identity

- A port source snapshot is identified by its Git commit SHA (the immutable source revision).
- The Builder must apply patches against an isolated copy of that snapshot and retain the exact base revision in build provenance.
- A manifest SHA-256 identifies the serialized manifest bytes. It is useful for integrity and legacy compatibility, but it is not interchangeable with a source commit identity: metadata serialization or optional fields can change the manifest hash without changing the source files.

## Existing compatibility rules confirmed in the Builder audit

- Source manifest v1 already has `source.git_commit`, but it can be absent or null in exported snapshots. Do not assume v1 always has a usable commit.
- Patch v1 uses `base_source_manifest_sha256`. Preserve its legacy exact-match rule; tolerate only an optional UTF-8 BOM as an encoding difference, not arbitrary metadata or file changes.
- Patch v2 uses `base_port_commit` as the source revision identity and adds `base_sha256` to `replace` operations for per-file precondition checking.
- A v2 commit mismatch remains a hard incompatibility even if touched file contents happen to match. File-level hashes are conflict detection, not permission to apply a patch to an unrelated revision.

## Recommended integration behavior

1. Capture the port commit SHA before preparing the Builder workspace; record it in the source manifest when the schema supports it.
2. Keep v1 import/apply behavior unchanged for older manifests and patches.
3. For v2, require a concrete base commit and validate every operation's declared file preconditions before modifying the workspace.
4. Fail closed on missing required v2 identity, commit mismatch, changed replacement base, or an `add` target that already exists.
5. Record base commit, patch schema version, patch IDs, and final workspace tree/hash in build provenance.
6. Never rewrite the source checkout to make a patch pass; apply in a disposable working copy and report conflicts.

## Port repository boundary

The port remains independently buildable with devkitPro. Builder compatibility belongs to the Builder and patch ecosystem; this document only describes the source-revision guarantee the port can provide. No Builder code or patch catalog is copied into this repository.

## Validation status

- Static contract audit only; no patch was applied and no game-data build/runtime test was run here.
- Builder-side test and CI status are tracked in the separate `alguembarbudo/LostVikingsNXBuilder` repository.
- This note does not claim the Builder's pending CI setup issue is resolved.
