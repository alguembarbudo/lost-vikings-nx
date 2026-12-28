# Port baseline audit — 2026-12-28

## Scope

This audit covers the public `alguembarbudo/lost-vikings-nx` repository only. It does not cover `lost-vikings-2-nx`, SNESRecomp, or the separate Builder and patch-catalog repositories.

## Audited baseline

- Default branch: `main`.
- Audited commit: `103ec2aefc4e29e18a0a3d5826f0d1ebdb18b6a3` (merged PR #14, 2026-12-21).
- Public Switch build is enforced by `Makefile.switch` with `PUBLIC_BUILD=1`; attempts to select the private variant are rejected.
- The Builder-facing build profile is `NOGENCODE=1 switch-nogen`.
- The repository contains the v2 SDL runtime, Switch shims, local co-op/network modules, input recording/replay, content/data tools, and tests.
- The only submodule declared in `.gitmodules` is `src/adlmidi`.

## Confirmed recent behavior

PR #14 is merged into the audited `main`. Its change description records:
- right stick only moves the native inventory cursor;
- Plus pauses while the native inventory is open;
- Plus exits the attract demo through the title script's action input.

The PR description records testing on real Switch hardware and in Eden. This audit did not independently repeat those tests.

## CI coverage

The workflow `.github/workflows/build.yml` currently has:
1. portable unit tests for generated VM declarations, call-order audit, DATA.DAT diagnostics, reference data, scenario runner, and content tools;
2. a devkitPro container build of the Switch NOGENCODE NRO.

The workflow explicitly leaves HEADLESS smoke tests and scenario replays out of CI because they require user-supplied `DATA.DAT` and generated static EXE images. Those remain local validation tasks.

## Validation boundary

No Switch build, runtime session, or test command was executed as part of this remote source audit. A green CI run, if present, would prove only the jobs in the workflow; it would not prove gameplay behavior on hardware.

## Work priorities

1. Preserve the public/private build boundary and never merge the private emulator variant into public `main`.
2. Keep the Builder-facing NOGENCODE profile independently buildable.
3. Reconcile patch-base identity between this port and the separate Builder/patch ecosystem; compatibility changes must preserve existing v1 manifests while introducing commit-based identity only through an explicitly versioned contract.
4. Expand automated coverage for Switch-specific input routing and state transitions where they can be tested without proprietary game data.
5. Keep hardware/emulator evidence distinct from compilation results in the development log.

## Evidence references

- Main baseline: `103ec2aefc4e29e18a0a3d5826f0d1ebdb18b6a3`
- Merged input/inventory behavior: PR #14
- Build workflow: `.github/workflows/build.yml`
- Switch build configuration: `Makefile.switch`
- Builder integration contract: README section “Relação com o Lost Vikings NX Builder”
