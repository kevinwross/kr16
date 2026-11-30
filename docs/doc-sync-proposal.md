# Formal documentation sync proposal

**Status: approved and applied 2026-11-27.** This file is kept as the record of
what changed in the four formal documents.

Two corrections were made during application after checking the compiler:
`#error` and `#line` are implemented (items 2.5 and 2.11), and `--realtime` is
accepted but does not pace execution (item 2.12).

Prepared 2026-11-27 against `main` at `24e158a`. Verified with
`windows-ninja-debug`: 62 CTest rows, 61 passed, `kr16.cforu.over-budget`
skipped by design, `kr16 version` prints
`kr16 1.0.0 (ISA 1, container 1, host ABI 1, debug 1)`.

These four documents are approval-gated. Each item below quotes the current
text and the proposed replacement. Approve all, approve a subset, or amend.

---

## 1. `kr16-plan.md` — design history header

This document stays design history; only its header should stop claiming the
system is unimplemented.

**Old (lines 1-12):**

```text
# KR16 Virtual Computer — Design Plan

**Status:** Draft — CPU architecture proposed; assembler, compiler, linker, VM, and DAP pending
**Last updated:** 2026-10-27
...
> This is a living design document. Section 5 defines the CPU in detail.
> Sections 6–10 are placeholders for the next design rounds. Nothing here
> has been implemented yet. Exact opcode assignments in Section 5.6 are
> provisional until the ISA is frozen.
```

**New:**

```text
# KR16 Virtual Computer — Design Plan

**Status:** Design history. The implementation is complete; `kr16-final-plan.md`
describes what exists.
**Last updated:** 2026-11-27
...
> This document records the original design intent. Sections 6–10 were written
> as design rounds; the as-built description, including every place the code
> departed from this plan, is in [`kr16-final-plan.md`](kr16-final-plan.md).
> `docs/isa.md` is normative for encodings.
```

No other change: the body remains the record of intent.

---

## 2. `kr16-final-plan.md` — the as-built description

### 2.1 Header

**Old:**

```text
- Verified against: source at commit `a6384b4` (2026-10-29)
```

**New:**

```text
- Verified against: source at commit `24e158a` (2026-11-27)
```

### 2.2 Section 4 repository map — presets, resources, ADRs

**Old:**

```text
CMakePresets.json         windows-vs2026, windows-ninja(-release),
                          linux-gcc(-release,-sanitize), linux-clang(-release),
                          linux-arm64-cross
```

```text
  embed_libc.py           regenerates the embedded copy
```

```text
  decisions/              ADR 0001 (16-bit long), 0002 (heap), 0003 (relaxation)
```

**New:**

```text
CMakePresets.json         windows-ninja(-debug,-release),
                          windows-msvc(-debug,-release),
                          linux-gcc(-debug,-release,-sanitize),
                          linux-clang-debug, linux-arm64-release
```

```text
  embed_libc.cmake        regenerates the embedded copy at build time
```

```text
  decisions/              ADR 0001 (16-bit long, superseded), 0002 (heap),
                          0003 (relaxation), 0004 (no floating point),
                          0005 (32-bit long)
```

### 2.3 Section 5.3 data model — `long` is 32-bit

**Old:**

```text
- `int`, `size_t`, `enum`, and pointers are 2 bytes; `long` is a documented
  **16-bit alias** (ADR 0001); `char` is unsigned.
```

**New:**

```text
- `int`, `size_t`, `enum`, and pointers are 2 bytes; `long` and `long long` are
  **32-bit** with 4-byte storage (ADR 0005); `char` is unsigned.
```

### 2.4 Section 6.3 — the linker gained `-r` and `--gc-all`

Add two rows to the options table after `--strip`:

```text
| `-r` | produce a relocatable object |
| `--gc-all` | drop whole input objects unreachable from the entry symbol |
```

### 2.5 Section 7.1 and 7.6 — 32-bit `long`, function pointers

**Old (7.1):**

```text
Data model: 16-bit `int`/`long`/pointers, unsigned `char`, 2-byte alignment.
```

**New:**

```text
Data model: 16-bit `int` and pointers, 32-bit `long` (ADR 0005), unsigned
`char`, 2-byte alignment.
```

**Old (7.6):**

```text
No function pointers, no floating point, no 32-bit `long`, no variadic macro
definitions, no `#error`/`#line`/pragmas, and an unresolvable `#include` is
dropped silently (turning unknown names into 0). `-D`/`-U` are accepted but not
applied. See §14.
```

**New:**

```text
No floating point, no variadic macro definitions, no `#error`/`#line`/pragmas,
and an unresolvable `#include` is dropped silently (turning unknown names into
0). `-D`/`-U` are accepted but not applied. See §14.
```

### 2.6 Section 8.2 — `fileio.c` is buffered

**Old:**

```text
A C file compiled by `kr16 cc` and linked after `libc.s`. It implements the
`SYS` wrappers (`sys_open`, `sys_read`, …), a 16-byte host-call block, an
8-entry `FILE` table, and an unbuffered `fopen`/`fclose`/`fread`/`fwrite`/
`fgetc`/`fputc`/`fgets`/`fputs`/`fseek`/`ftell`/`rewind`/`fflush`/`feof`/
`ferror`/`clearerr`/`remove`/`rename` layer.
```

**New:**

```text
A C file compiled by `kr16 cc` and linked after `libc.s`. It implements the
`SYS` wrappers (`sys_open`, `sys_read`, …), a 16-byte host-call block, an
8-entry `FILE` table with a 64-byte buffer and the three standard streams, and a
buffered `fopen`/`fclose`/`fread`/`fwrite`/`fgetc`/`fputc`/`fgets`/`fputs`/
`fseek`/`ftell`/`rewind`/`fflush`/`feof`/`ferror`/`clearerr`/`remove`/`rename`
layer, plus `printf`/`fprintf`/`fscanf`/`freopen`/`tmpfile`/`setvbuf`/`ungetc`.
```

The "8-entry `FILE` table" stays: `KR16_FILE_MAX` is 8.

### 2.7 Section 9.1 — VM options

Add after `--input`:

```text
| `--inputfile path` | feed a file, then read stdin when it is exhausted |
| `--console` | use stdin and stdout as the guest console |
| `--max-steps n` | alias for `--max-cycles` |
```

### 2.8 Section 13.1 — suite facts

**Old:**

```text
| Golden | `tests/golden` | checked-in `exec_min.kr16` and `rel_min.o` plus a generator |
```

```text
Current totals: **141 doctest cases / 3,446 assertions**, plus **46 CTest
tests**. Labels in use: `unit`, `cli`, `smoke`, `integration`.
```

**New:**

```text
| Golden | `tests/golden` | `generate.cpp` emits `exec_min.kr16` and `rel_min.o` into `<build>/golden` at build time |
```

```text
The `windows-ninja-debug` suite registers **62 CTest rows**; one
(`kr16.cforu.over-budget`) skips under `builtin` by design. Labels in use:
`unit`, `cli`, `smoke`, `integration`, `policy`.
```

### 2.9 Section 13.3 — no hosted CI

**Old:** the whole `### 13.3 CI (`.github/workflows/ci.yml`)` section and its
four-row table.

**New:**

```text
### 13.3 Local gates

There is no hosted CI. `.github/workflows` was removed on 2026-11-23 and
`tests/release_check.cmake` fails `kr16.release.policy` if it returns. The
gates run on Windows under Developer PowerShell for VS 18, in the WSL ext4
mirror (`linux-gcc-debug`), and on the ARM64 tester; see
`docs/arm64-tester.md`.
```

### 2.10 Section 13.4 — packaging and presets

**Old (release bullet):**

```text
- **Release** (`.github/workflows/release.yml`, on a tag): builds Windows x64,
  AppImages for Linux x64 and ARM64, and the VS Code VSIX; writes
  `SHA256SUMS`; then publishes all four assets with `gh release create`.
- **1.0.0** is published with the Windows zip, VS Code VSIX, and `SHA256SUMS`;
  the tagged workflow now produces the same asset set.
```

**New:**

```text
- **Release** is assembled locally: `scripts/package.ps1` writes the Windows
  zip and `SHA256SUMS`, `packaging/linux/package-appimage.sh` writes each
  AppImage on its own host, and the VSIX is packaged with `vsce` before a
  hand-written `gh release create`.
- **1.0.0** is published with the Windows zip, VS Code VSIX, and `SHA256SUMS`.
```

**Old (presets paragraph):**

```text
Build presets: `windows-vs2026`, `windows-ninja`, `windows-ninja-release`,
`linux-gcc`, `linux-gcc-release`, `linux-gcc-sanitize`, `linux-clang`,
`linux-clang-release`, `linux-arm64-cross`.
```

**New:**

```text
Build presets: `windows-ninja-debug`, `windows-ninja-release`,
`windows-msvc-debug`, `windows-msvc-release`, `linux-gcc-debug`,
`linux-gcc-release`, `linux-gcc-sanitize`, `linux-clang-debug`,
`linux-arm64-release`.
```

### 2.11 Section 14 — implemented and deferred

**Old (stdio bullet):**

```text
- Remaining stdio work: `fscanf`, `freopen`, `tmpfile`, and interactive stdin
  buffering.
```

**New:**

```text
- Remaining stdio work: `freopen` on the standard streams and interactive
  stdin buffering.
```

**Old (language bullets):**

```text
- Function pointers, floating point, `setjmp`/`longjmp`, signals, locale, wide
  characters.
- True 32-bit `long` (16-bit alias by ADR 0001).
```

**New:**

```text
- Floating point, `setjmp`/`longjmp`, signals, locale, wide characters.
```

**Old (linker bullet):**

```text
- Linker: `--gc-all`, relocatable `-r` links, weak/common symbols, linker
  scripts, embedded release BIOS selection, BIOS RAM loading.
```

**New:**

```text
- Linker: linker scripts, embedded release BIOS selection, BIOS RAM loading.
```

### 2.12 Section 15 — remaining stdio claim

**Old:**

```text
Buffered stdio and the `printf`/`fprintf` formatter are in place;
`fscanf`, `freopen`, and `tmpfile` remain deferred.
```

**New:**

```text
Buffered stdio, the `printf`/`fprintf` formatter, `fscanf`, `freopen` on
ordinary streams, and `tmpfile` are in place; `freopen` on the standard streams
remains deferred.
```

---

## 3. `docs/isa.md`

### 3.1 Section 8 — the implemented `SYS` set

**Old:**

```text
An invalid block returns `EFAULT`; an
unimplemented service returns `ENOSYS`. v1 implements `SYS_VERSION`; other
services are reserved.
```

**New:**

```text
An invalid block returns `EFAULT`; an unknown service returns `ENOSYS`. v1
implements `SYS_VERSION`, `SYS_OPEN`, `SYS_CLOSE`, `SYS_READ`, `SYS_WRITE`,
`SYS_SEEK`, `SYS_STAT`, `SYS_UNLINK`, `SYS_RENAME`, `SYS_MKDIR`, `SYS_READDIR`,
`SYS_TIME`, `SYS_RANDOM`, and `SYS_FSINFO`; numbers 14 and above are reserved.
```

### 3.2 Section 8 — `WAIT` implementation note

**Old:**

```text
`WAIT` suspends instruction execution until an interrupt source is pending.
If I=1, the interrupt is taken; if I=0, execution resumes at the next
instruction. The VM continues to advance the timer while waiting.
```

**New (append one sentence):**

```text
The v1 VM does not suspend on `WAIT`: it charges one cycle and continues to the
next instruction (`src/cpu/cpu.cpp`).
```

### 3.3 Section 13 — cycle rows for `BRK` and `WAIT`

**Old:**

```text
| 16-bit `BRK` | 4 |
```

```text
| `WAIT` | 1 to enter; cycles advance while waiting |
```

**New:**

```text
| 16-bit `BRK` | 4 architectural; 7 in the v1 VM (shared exception entry) |
```

```text
| `WAIT` | 1; the v1 VM continues to the next instruction |
```

### 3.4 Section 16 — `WAIT` status

**Old:**

```text
`ROL`/`ROR` are not part of v1. `WAIT` is implemented in v1.
```

**New:**

```text
`ROL`/`ROR` are not part of v1. `WAIT` assembles and decodes; the v1 VM treats
it as a one-cycle no-op.
```

---

## 4. `systemservices.md`

### 4.1 Status and history

**Old:**

```text
Status: **normative interface; implementation is incremental**

This document defines the C-facing interface to KR16 host services. The
instruction is now named `SYS` (previously `SYSCALL`).
```

**New:**

```text
Status: **normative interface; all fourteen services implemented**

This document defines the C-facing interface to KR16 host services. The
instruction is `SYS`.
```

### 4.2 Section 2 — the wrappers exist

**Old:**

```text
The header currently contains declarations and
ABI types; the `sys_*` wrappers will be supplied as each host service is
implemented.
```

**New:**

```text
The header contains the declarations and ABI types; the `sys_*` wrappers are in
`resources/fileio.c`, which `kr16 build` compiles and links.
```

### 4.3 Section 3.2 — which failure returns which code

**Old:**

```text
The block itself must be
2-byte aligned and must not cross `0xEFFF`. Invalid blocks or pointers return
`SYS_EFAULT`.
```

**New:**

```text
The block itself must be
2-byte aligned and must not cross `0xEFFF`. An invalid block returns
`SYS_EFAULT`. A buffer that fails the guest-memory range check returns
`SYS_EINVAL` from `SYS_READ`, `SYS_WRITE`, and `SYS_READDIR`, and `SYS_EFAULT`
from `SYS_STAT` and `SYS_FSINFO`.
```

### 4.4 Section 4.1 — capability bits

**Old:**

```text
Currently bit 4 is set by the VM; the file, time, random, and fsinfo bits are
reported only when their services are implemented.
```

**New:**

```text
Bit 4 is always set, as are bits 2 and 3. Bits 0, 1, and 5 are set unless
`--no-host-fs` disables host file services.
```

### 4.5 Section 4.10 and 6 — directory limits

**Old (4.10):**

```text
Creates one directory inside the sandbox. Parent directories must exist.
Directory depth is limited to 16.
```

**New:**

```text
Creates one directory inside the sandbox. Parent directories must exist. Depth
is bounded only by the 255-byte guest path limit.
```

**Old (6):**

```text
- Limits: 16 open files, 4096-byte transfers, 255-byte paths, directory depth
  16, 1024 entries per directory.
```

**New:**

```text
- Limits: 16 open files, 4096-byte transfers, 255-byte paths, 59-byte
  directory entry names. Depth is bounded by the path limit; entries per
  directory are not capped by the host layer.
```

### 4.6 Section 4.12 — `SYS_TIME` is not deterministic

**Old:**

```text
Returns **milliseconds since VM start**. This is monotonic and deterministic
for tests; it is not a wall-clock service in ABI version 1.
```

**New:**

```text
Returns **milliseconds since host services were created**, measured on a
monotonic host clock. It is monotonic but not deterministic across runs; it is
not a wall-clock service in ABI version 1.
```

### 4.7 Section 8 — implementation status

**Old:**

```text
5. C libc stdio wrappers (`fopen`, `fclose`, `fread`, `fwrite`, `fseek`,
   `ftell`, `fgetc`, `fputc`, `fgets`, `fputs`, `remove`, `rename`):
   implemented as an unbuffered subset.
6. Remaining: buffered stdio, `fprintf`/`fscanf`, directory/stat convenience
   functions in libc, standard streams, and the full POSIX wrapper surface.
```

**New:**

```text
5. C libc stdio wrappers (`fopen`, `fclose`, `fread`, `fwrite`, `fseek`,
   `ftell`, `fgetc`, `fputc`, `fgets`, `fputs`, `remove`, `rename`, `fprintf`,
   `fscanf`, `freopen` on ordinary streams, `tmpfile`, `setvbuf`, `ungetc`)
   run over a buffered `FILE` with a 64-byte buffer; `stdin`, `stdout`, and
   `stderr` are the standard streams.
6. Remaining: `freopen` on the standard streams, directory/stat convenience
   functions in libc, and the full POSIX wrapper surface.
```

### 4.8 Section 7.2 — the example uses an unsupported construct

The example passes `&(struct sys_close_args){...}`, a compound literal the
compiler does not accept, then warns about it. Make the example portable:
declare `struct sys_close_args close_args;`, set `close_args.fd`, pass
`&close_args` in both calls, and delete the caveat paragraph.

---

## Not proposed

- `kr16-plan.md` body: it is the design record.
- `RELEASE_NOTES-1.0.0.md`: a historical release artifact, not a description of
  the current tree.
- `RELEASE_NOTES-0.1.0.md` and the handoff notes: historical.
