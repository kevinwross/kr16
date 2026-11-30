# AGENTS.local.md — kr16

Project-local notes for agents working in this repository. The general rules live in the
user-global `~/.dsh/AGENTS.md` and the DevTemplate baseline; this file holds only what is
true of kr16.

## Family build guide

`../KRCompiler/docs/kr-build-instructions.md` is the family build and gate guide
(`../krcompiler/docs/kr-build-instructions.md` in a WSL mirror): how the six trees
are configured and built, the preset names that exist, the gate flags, the
prefixes they install into, which test images the build generates rather than
tracks, and the clean-build procedure. Read it before configuring a build or
running the family gate; it is the entry point for a session that starts one, and
this file carries only what is specific to this repository.

## Build (Windows)

**Developer PowerShell for VS 18** is the preferred shell. It puts all of the
MSVC tools on `PATH` and sets `INCLUDE`, `LIB`, and the Windows SDK. Start it
from the Start menu, or initialize any PowerShell with

    & "$env:ProgramFiles\Microsoft Visual Studio\18\Community\Common7\Tools\Launch-VsDevShell.ps1" -VsInstallationPath "$env:ProgramFiles\Microsoft Visual Studio\18\Community" -Arch amd64 -HostArch amd64 -SkipAutomaticLocation

A plain PowerShell starts `cl.exe` but fails with
`fatal error C1083: Cannot open include file: 'filesystem'`.

From the repository root, in that shell:

    cmake --preset windows-ninja-debug -DKR16_KRC_PREFIX=..\build\family-prefix
    cmake --build --preset windows-ninja-debug
    ctest --preset windows-ninja-debug -j ([Environment]::ProcessorCount) --output-on-failure

`KR16_KRC_PREFIX` must name the installed `krc-toolchain` package; the family
checkout keeps it at `../build/family-prefix`. CMake and Ninja are installed
with Visual Studio; if either does not resolve, its directory is under
`Common7\IDE\CommonExtensions\Microsoft\CMake\`.

The debug suite registers 68 rows; `kr16.cforu.over-budget` skips under
`builtin` by design. `scripts/gate-windows.ps1` runs the same three steps for
the family gate, asserts the 62 rows, and resolves MSVC through `vcvarsall`
itself, so it does not need an initialized shell.

## Branches

- `main` is the integration branch. `adopt-krc` was merged into `main` at merge commit
  `f50f239` (2026-11-21) and is kept on the remote for history: do not build, test or
  push to it, and do not delete it.
- The ARM64 tester polls `main` only and appends to `docs/arm64-test-log.md`. That file is
  append-only; a merge or rebase that conflicts keeps both sets of entries in timestamp
  order, and no entry is ever dropped.
- Never force-push `main`.

## Toolchains

- `KR16_TOOLCHAIN` selects the producer behind `kr16 build`: `builtin` (the default) or
  `krc`. The krc path is pinned by `KR16_KRC_PIN`, located by `KR16_KRC_PREFIX`, and a
  program that includes a system header also needs `KR16_KRC_SYSROOT`.
- That mode links the dynamic CRT because the package is built with it, while the
  `builtin` mode keeps the static CRT so the shipped binary needs no redistributable.
  A package of the same configuration is required
  ([why](../krcompiler/docs/toolchain-embedding.md)): Debug builds take
  `KR16_KRC_PREFIX=C:/Users/kevin/krc-debug`, Release builds `C:/Users/kevin/krc`.
- Both toolchains include the package's headers and neither links it in `builtin`
  mode: `kr16`'s listing is rendered by the inline `krc::listing` from
  `krc/listing.h`, so the two paths print the same bytes for the same statements
  while `builtin` still ships against the static CRT. `find_package(krc-toolchain)`
  therefore runs in both modes, and `krc::toolchain` is linked only under `krc`.
- Both toolchains must stay green. Run the suite once per toolchain, on Windows and WSL;
  the README's "Toolchain selection" section has the commands.
- C-for-U is accepted as over budget for the krc toolchain by decision 6
  (2026-11-21T06:32:35-08:00); `kr16.cforu.over-budget` records the wall and skips under
  `builtin`. Do not trim `resources/fileio.c` or relax that test to change the result.
  KRCompiler 4.17, 16-bit codegen density, is the tracked work that would reopen it.

## Stage B

- Flipping the default to `krc` and deleting `src/cc`, `src/asm` and `src/link` need the
  second approval and the one-release window from the plan. Do not start stage B from a
  working session.

## WSL builds

A WSL build runs on an ext4 mirror, never on `/mnt/c`. A build under the mount carries
mount paths in its debug data and its file timestamps are too coarse for incremental
work, so the mirror is refreshed with the family tool and the gate runs from there:

    sh ../krcompiler/scripts/kr-mirror.sh kr16
    cd ~/mirrors/kr16 && cmake --preset linux-gcc-debug && ctest --preset linux-gcc-debug

A gate that supports it does this itself when it is started from a `/mnt/c` path: it
prints the mirror it used and re-executes there, and `--in-place` opts out for the
rare case where a mount build is intended. Editing happens on Windows; the mirror is
disposable and is never committed.

## Environment

Recorded 2026-11-27 on the development machine:

- Visual Studio 2026 (18.0) Community, MSVC 14.52.37025, Windows x64.
- CMake 3.25 or newer and Ninja, installed with Visual Studio.
- `kr16 version` prints
  `kr16 1.0.0 (ISA 1, container 1, host ABI 1, debug 1)`.
- `windows-ninja-debug` registers 62 tests and runs in about 50 s; one row
  (`kr16.cforu.over-budget`) skips under `builtin` by design.

## Definition of done

A change is done when `ctest --preset windows-ninja-debug` passes its 62 rows
with `kr16.cforu.over-budget` skipped under `builtin`, and the same suite passes
on the WSL mirror under `linux-gcc-debug`. A change that touches the toolchain or
packaging also runs the `krc` mode and the release preset. No new warning, no
skipped test without an owner and a reason, and every document that states the
changed behavior is updated in the same change.
