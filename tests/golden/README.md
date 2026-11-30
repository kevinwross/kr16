# Golden Container Fixtures

The two containers are generated at build time, not tracked:

- `exec_min.kr16` — minimal EXEC container with `.text`, `.bss`, `.debug_str`,
  and a `main` symbol.
- `rel_min.o` — minimal REL container with an `ABS16` relocation.

The `kr16_goldens` target runs `kr16_golden_gen` into `<build>/golden` before
the test binary is built, and `kr16.unit` reads that directory through
`KR16_GOLDEN_DIR`. The generator takes the output directory as its only
argument:

```text
build/windows-ninja/tests/kr16_golden_gen.exe build/windows-ninja/golden
```

`generate.cpp` and this file are the only tracked files here. Running the
generator with no argument writes into `tests/golden`, which no test reads.

The fixtures are read by `tests/unit/test_container_fixtures.cpp`. Review any
change to `generate.cpp` carefully; changing a fixture means the container
layout changed.
