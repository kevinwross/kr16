# Portable UI

This directory holds the windowed debugger's layout, state, hit testing,
painting and help. It must stay portable: no `windows.h`, no `SDL3.h`, no
`RECT`/`HDC`/`COLORREF`, and no assumption that `wchar_t` is UTF-16.

Rules:

- Public strings are UTF-8 (`std::string`/`std::string_view`).
- Coordinates are logical pixels; the backend handles DPI scaling.
- The UI talks to the engine through `kr16::DebugSession`, not `Cpu`,
  `Machine` or `Container`.
- Drawing goes through `kr16::ui::Canvas`; platform services through
  `kr16::ui::Window`.
- The UI does not own OS timers, file handles, fonts or windows.

The session boundary, the portable layout and painting, the text field, the
help table, and both backends are implemented. `app.cpp` holds the state, hit
testing, and painting; `run_win32.cpp` and `run_sdl.cpp` are the two entry
points.
