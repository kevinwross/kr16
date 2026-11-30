# Deferred Features

This file records work that is intentionally outside the current teaching
subset so the implemented behavior is not mistaken for full C99 or a complete
release.

## Host and VM

- Full POSIX file API. The sandbox implements
  `SYS_OPEN`/`SYS_CLOSE`/`SYS_READ`/`SYS_WRITE`/`SYS_SEEK`/`SYS_STAT`,
  directory and namespace services, and buffered `fopen`/`fread`/`fwrite`/
  `fclose` with `fprintf`, `ungetc`, `setvbuf`, and standard streams.
- Remaining stdio gap: `freopen` on the standard streams. `printf`/`fprintf`
  formatting, `fscanf`, `freopen` on ordinary streams, `tmpfile`, buffered
  stdin, `setvbuf`, and `ungetc` are implemented.
- BIOS RAM loading, embedded release BIOS selection, and linker scripts.
- Real-time pacing accuracy and the full interactive monitor.
- DAP threaded console coordination and live VSIX marketplace publishing.
  The DAP TCP server, memory/disassembly/evaluate views, function-entry
  breakpoints, basic VS Code extension, and VSIX packaging exist.
- Windows ARM64 builds; Linux ARM64 is built and tested by the ARM64 tester.

## C language and runtime

- Pragma semantics beyond accepting and ignoring directives.
- Function-pointer arithmetic (equality/null and calls with stack arguments are supported).
- Full libc: the complete `printf` family, broader `errno` coverage, and
  broader string/stdio coverage.
- Floating point is explicitly out of scope; see [ADR 0004](decisions/0004-no-floating-point.md).
- Locale, signals, `setjmp`/`longjmp`, and wide characters.

## Release engineering

- Marketplace publishing and code signing require repository secrets
  (`VSCE_PAT`, `WINDOWS_PFX_BASE64`). The release workflow publishes and signs
  when they are present; the Windows installer and ARM64 AppImage are built
  unconditionally.

These items remain tracked in [implementation.md](../implementation.md) and the
design specification [kr16-plan.md](../kr16-plan.md).


