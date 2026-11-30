# Platform Layer

All host-specific APIs belong here. The rest of the codebase must remain
portable and must not include Windows/POSIX headers directly.

The platform layer holds the socket and terminal services, and the Win32 and
SDL3 window backends under `ui/`. Console and keyboard I/O stay behind
`Machine`; the DAP listener uses `socket.cpp`.
