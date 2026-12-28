# Public port baseline audit — 2026-12-28

## Scope

This audit covers the public `alguembarbudo/lost-vikings-nx` repository only. It does not cover `lost-vikings-2-nx`, SNESRecomp, or the separate Builder and patch-catalog repositories.

## Audited baseline

- Default branch: `main`.
- Audited source baseline: `103ec2aefc4e29e18a0a3d5826f0d1ebdb18b6a3` (merged PR #14, 2026-12-21).
- Public Switch build is enforced by `Makefile.switch` with `PUBLIC_BUILD=1`; attempts to select the private variant are rejected.
- The Builder-facing build profile is `NOGENCODE=1 switch-nogen`.
- The repository contains the v2 SDL runtime, Switch shims, local co-op/network modules, input recording/replay, content/data tools, and tests.
- The only submodule declared in `.gitmodules` is `src/adlmidi`.

## Confirmed recent behavior

PR #14 is merged into the audited baseline. Its change description records:
- right stick only moves the native inventory cursor;
- Plus pauses while the native inventory is open;
- Plus exits the attract demo through the title script's action input.

The PR description records testing on real Switch hardware and in Eden. This audit did not independently repeat those tests.

## CI coverage at the audited baseline

The original workflow had portable unit tests and a devkitPro NOGENCODE Switch build. It did not separately build the generated-executor profile. PR #16 subsequently added independent jobs for both generated-code and NOGENCODE Switch builds; the user reported all three checks (unit tests, generated build, NOGENCODE build) passing on GitHub Actions on 2026-12-28.

HEADLESS smoke tests and scenario replays remain outside CI because they require user-supplied `DATA.DAT` and generated static EXE images. These remain local validation tasks.

## Validation boundary

This audit was documentation-only. It did not execute a Switch build, runtime session, or test command. Green CI proves only the jobs it runs; it does not prove gameplay behavior on hardware or emulator.

## Engineering priorities

1. Preserve the public/private build boundary and never merge the private emulator variant into public `main`.
2. Keep the Builder-facing NOGENCODE profile independently buildable.
3. Reconcile patch-base identity between this port and the separate Builder/patch ecosystem, preserving v1 manifests while introducing commit-based identity only through an explicitly versioned contract.
4. Expand automated coverage for Switch-specific input routing and state transitions where they can be tested without proprietary game data.
5. Keep hardware/emulator evidence distinct from compilation results in the development log.

## Evidence references

- Source baseline: `103ec2aefc4e29e18a0a3d5826f0d1ebdb18b6a3`
- Merged input/inventory behavior: PR #14
- Dual build CI: PR #16
- Build workflow: `.github/workflows/build.yml`
- Switch build configuration: `Makefile.switch`
- Builder integration contract: README section “Relação com o Lost Vikings NX Builder”
