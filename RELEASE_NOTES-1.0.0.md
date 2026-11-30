# KR16 1.0.0 — Teaching Toolchain Release

This is the 1.0 release of the KR16 16-bit teaching computer and toolchain.

## Included

- 16-bit CPU core, memory map, console, keyboard, Timer 0, interrupts
- Container/CRC format, debug objects, line/type/variable/frame metadata
- Two-pass assembler with macros, conditionals, `.crt0`, and listings
- Linker with first-page layout, relocations, map/strip options
- VM with argv, embedded BIOS, trace/statistics, host calls, and terminal I/O
- Teaching C subset, `stdarg.h`, built-in headers, and `-I` paths
- Libc: `putchar`, `puts`, `getchar`, `printf` subset, `strlen`, `strcpy`,
  `strcat`, `strcmp`, `memset`, `memcpy`, `atoi`, `abs`, `malloc`, `calloc`,
  `realloc`, `free`, `exit`
- Buffered stdio over the sandboxed `SYS` services: `fopen`, `fread`, `fwrite`,
  `fclose`, `fprintf`, `fscanf`, `freopen`, `tmpfile`, the standard streams
- DAP server, live VS Code extension, locals/globals, multi-frame stack walk
- Windows and Linux packages, deterministic archives, and local test gates

## Language Scope

KR16 1.0 is a **teaching-subset release**, not a strict ISO C99 implementation.

- `long` and `long long` are 32-bit types with 4-byte storage (ADR 0005).
- Structs/unions, by-value parameters/returns, aggregate initializers,
  typedefs, enums, variadic functions, and function pointers are supported.
- `#line` is supported. Pragma semantics, floating point, and the full `printf`
  family remain deferred.

See `docs/decisions/0005-32-bit-long.md` and `docs/deferred.md`.

## Verification

The release is gated on Windows Debug/Release, Linux GCC/Clang Debug and
sanitizer runs, the doctest/CTest suites, the DAP smoke test, and the VS Code
host test.
