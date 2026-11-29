add_executable(kr16_tests
  test_main.cpp
  unit/test_version.cpp
  unit/test_cli.cpp
  unit/test_build.cpp
  unit/test_container.cpp
  unit/test_debug_objects.cpp
  unit/test_container_fixtures.cpp
  unit/test_instruction.cpp
  unit/test_cpu.cpp
  unit/test_assembler.cpp
  unit/test_disassembler.cpp
  unit/test_machine.cpp
  unit/test_vm.cpp
  unit/test_process.cpp
  unit/test_linker.cpp
  unit/test_debug_info.cpp
  unit/test_debug_session.cpp
  unit/test_ui.cpp
  unit/test_compiler.cpp
  unit/test_host.cpp
  unit/test_dap.cpp
  unit/test_resources.cpp
  unit/test_shell.cpp
)
target_include_directories(kr16_tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../third_party"
)
target_compile_definitions(kr16_tests PRIVATE
  KR16_SOURCE_DIR="${CMAKE_SOURCE_DIR}"
)
if(KRG_TOOLCHAIN STREQUAL "krc")
  target_compile_definitions(kr16_tests PRIVATE KR16_TOOLCHAIN_KRC=1)
endif()
if(KR16_KDBG)
  target_compile_definitions(kr16_tests PRIVATE KR16_KDBG=1)
endif()

# The golden containers are build output: generate them rather than tracking
# them, so a clean tree has every input it needs.
set(KR16_GOLDEN_DIR "${CMAKE_BINARY_DIR}/golden")
add_executable(kr16_golden_gen EXCLUDE_FROM_ALL golden/generate.cpp)
add_custom_command(
  OUTPUT "${KR16_GOLDEN_DIR}/exec_min.kr16" "${KR16_GOLDEN_DIR}/rel_min.o"
  COMMAND ${CMAKE_COMMAND} -E make_directory "${KR16_GOLDEN_DIR}"
  COMMAND kr16_golden_gen "${KR16_GOLDEN_DIR}"
  DEPENDS kr16_golden_gen
  COMMENT "Generating the kr16 golden containers"
  VERBATIM)
add_custom_target(kr16_goldens ALL
  DEPENDS "${KR16_GOLDEN_DIR}/exec_min.kr16" "${KR16_GOLDEN_DIR}/rel_min.o")
add_dependencies(kr16_tests kr16_goldens)
target_compile_definitions(kr16_tests PRIVATE KR16_GOLDEN_DIR="${KR16_GOLDEN_DIR}")
target_link_libraries(kr16_golden_gen PRIVATE kr16_core)
target_link_libraries(kr16_tests PRIVATE kr16_core)
if(MSVC)
  # doctest intentionally specializes std::tuple for its stringification.
  target_compile_options(kr16_tests PRIVATE /wd5285)
endif()

add_test(NAME kr16.unit COMMAND kr16_tests)
set_tests_properties(kr16.unit PROPERTIES LABELS "unit;smoke")

add_test(NAME kr16.help COMMAND kr16 help)
set_tests_properties(kr16.help PROPERTIES LABELS "unit;cli")

add_test(NAME kr16.unknown COMMAND kr16 nope)
set_tests_properties(kr16.unknown PROPERTIES LABELS "unit;cli" WILL_FAIL TRUE)

add_test(NAME kr16.version COMMAND kr16 version)
set_tests_properties(kr16.version PROPERTIES LABELS "unit;smoke")

add_test(NAME kr16.as.raw
  COMMAND kr16 as "${CMAKE_CURRENT_SOURCE_DIR}/integration/asm_min.s"
    -o "${CMAKE_CURRENT_BINARY_DIR}/asm_min.bin" --raw --base 0x100
)
set_tests_properties(kr16.as.raw PROPERTIES LABELS "integration")

add_test(NAME kr16.dis.raw
  COMMAND kr16 dis "${CMAKE_CURRENT_BINARY_DIR}/asm_min.bin"
    --raw --base 0x100
)
set_tests_properties(kr16.dis.raw PROPERTIES LABELS "integration"
  DEPENDS kr16.as.raw)

add_test(NAME kr16.as.object
  COMMAND kr16 as "${CMAKE_CURRENT_SOURCE_DIR}/integration/asm_min.s"
    -o "${CMAKE_CURRENT_BINARY_DIR}/asm_min.o"
)
set_tests_properties(kr16.as.object PROPERTIES LABELS "integration")

add_test(NAME kr16.dis.object
  COMMAND kr16 dis "${CMAKE_CURRENT_BINARY_DIR}/asm_min.o"
)
set_tests_properties(kr16.dis.object PROPERTIES LABELS "integration"
  DEPENDS kr16.as.object)

add_test(NAME kr16.as.listing
  COMMAND kr16 as "${CMAKE_CURRENT_SOURCE_DIR}/integration/asm_min.s"
    -o "${CMAKE_CURRENT_BINARY_DIR}/asm_min_listed.o"
    -l "${CMAKE_CURRENT_BINARY_DIR}/asm_min.lst"
)
set_tests_properties(kr16.as.listing PROPERTIES LABELS "integration")

add_test(NAME kr16.as.vm
  COMMAND kr16 as "${CMAKE_CURRENT_SOURCE_DIR}/integration/vm_hello.s"
    -o "${CMAKE_CURRENT_BINARY_DIR}/vm_hello.bin" --raw --base 0x100
)
set_tests_properties(kr16.as.vm PROPERTIES LABELS "integration")

add_test(NAME kr16.vm.raw
  COMMAND kr16 vm "${CMAKE_CURRENT_BINARY_DIR}/vm_hello.bin"
    --raw --base 0x100 --stats
)
set_tests_properties(kr16.vm.raw PROPERTIES LABELS "integration"
  DEPENDS kr16.as.vm)

# The family's --max-steps spelling is accepted here as an alias for
# --max-cycles, and a zero budget runs until the guest halts.
add_test(NAME kr16.vm.max_steps_zero
  COMMAND kr16 vm "${CMAKE_CURRENT_BINARY_DIR}/vm_hello.bin"
    --raw --base 0x100 --max-steps 0
)
set_tests_properties(kr16.vm.max_steps_zero PROPERTIES LABELS "integration"
  DEPENDS kr16.as.vm)

# The fault report: vector and instruction, the FP chain, and the stack scan.
# KR16 has no faulting address or access width, so the header names the PC.
add_test(NAME kr16.as.trap_div0
  COMMAND kr16 as "${CMAKE_CURRENT_SOURCE_DIR}/integration/trap_div0.s"
    -o "${CMAKE_CURRENT_BINARY_DIR}/trap_div0.bin" --raw --base 0x100
)
set_tests_properties(kr16.as.trap_div0 PROPERTIES LABELS "integration")

add_test(NAME kr16.vm.trap_report
  COMMAND kr16 vm "${CMAKE_CURRENT_BINARY_DIR}/trap_div0.bin"
    --raw --base 0x100 --symbols "${CMAKE_CURRENT_SOURCE_DIR}/integration/trap_div0.sym"
)
set_tests_properties(kr16.vm.trap_report PROPERTIES LABELS "integration"
  DEPENDS kr16.as.trap_div0
  PASS_REGULAR_EXPRESSION "trap 2 \\(divide by zero\\) at 0x0110  f\\+0x0008")

add_test(NAME kr16.vm.trap_label
  COMMAND kr16 vm "${CMAKE_CURRENT_BINARY_DIR}/trap_div0.bin"
    --raw --base 0x100 --symbols "${CMAKE_CURRENT_SOURCE_DIR}/integration/trap_div0.sym"
)
set_tests_properties(kr16.vm.trap_label PROPERTIES LABELS "integration"
  DEPENDS kr16.as.trap_div0
  PASS_REGULAR_EXPRESSION "#1 0x0104  _start\\+0x0004")

add_test(NAME kr16.vm.trap_nosymbols
  COMMAND kr16 vm "${CMAKE_CURRENT_BINARY_DIR}/trap_div0.bin" --raw --base 0x100
)
set_tests_properties(kr16.vm.trap_nosymbols PROPERTIES LABELS "integration"
  DEPENDS kr16.as.trap_div0
  PASS_REGULAR_EXPRESSION "trap 2 \\(divide by zero\\) at 0x0110")

add_test(NAME kr16.as.trap_frameless
  COMMAND kr16 as "${CMAKE_CURRENT_SOURCE_DIR}/integration/trap_frameless.s"
    -o "${CMAKE_CURRENT_BINARY_DIR}/trap_frameless.bin" --raw --base 0x100
)
set_tests_properties(kr16.as.trap_frameless PROPERTIES LABELS "integration")

add_test(NAME kr16.vm.trap_frameless
  COMMAND kr16 vm "${CMAKE_CURRENT_BINARY_DIR}/trap_frameless.bin"
    --raw --base 0x100
    --symbols "${CMAKE_CURRENT_SOURCE_DIR}/integration/trap_frameless.sym"
)
set_tests_properties(kr16.vm.trap_frameless PROPERTIES LABELS "integration"
  DEPENDS kr16.as.trap_frameless
  PASS_REGULAR_EXPRESSION "scan from sp=0x[0-9A-F]+")

add_test(NAME kr16.size.object
  COMMAND kr16 size "${CMAKE_CURRENT_BINARY_DIR}/asm_min.o"
)
set_tests_properties(kr16.size.object PROPERTIES LABELS "integration"
  DEPENDS kr16.as.object)

add_test(NAME kr16.as.bios
  COMMAND kr16 as "${CMAKE_SOURCE_DIR}/resources/bios.s"
    -o "${CMAKE_CURRENT_BINARY_DIR}/bios.bin" --raw --base 0xF100
)
set_tests_properties(kr16.as.bios PROPERTIES LABELS "integration")

find_program(KR16_PWSH NAMES pwsh powershell)
if(KR16_PWSH)
  add_test(NAME kr16.resources.manifest
    COMMAND ${KR16_PWSH} -NoProfile -ExecutionPolicy Bypass
      -File "${CMAKE_SOURCE_DIR}/scripts/bootstrap-check.ps1"
  )
  set_tests_properties(kr16.resources.manifest PROPERTIES
    LABELS "policy" WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
endif()

if(WIN32 AND KR16_PWSH)
  add_test(NAME kr16.installer
    COMMAND ${KR16_PWSH} -NoProfile -ExecutionPolicy Bypass
      -File "${CMAKE_CURRENT_SOURCE_DIR}/installer.ps1"
      -SourceExe $<TARGET_FILE:kr16>
      -InstallScript "${CMAKE_SOURCE_DIR}/packaging/windows/install.ps1"
      -UninstallScript "${CMAKE_SOURCE_DIR}/packaging/windows/uninstall.ps1"
  )
  set_tests_properties(kr16.installer PROPERTIES LABELS "integration")
endif()

add_test(NAME kr16.vm.bios
  COMMAND kr16 vm "${CMAKE_CURRENT_BINARY_DIR}/vm_hello.bin"
    --raw --base 0x100 --bios "${CMAKE_CURRENT_BINARY_DIR}/bios.bin"
)
set_tests_properties(kr16.vm.bios PROPERTIES LABELS "integration"
  DEPENDS "kr16.as.vm;kr16.as.bios")

add_test(NAME kr16.as.link_lib
  COMMAND kr16 as "${CMAKE_CURRENT_SOURCE_DIR}/integration/link_lib.s"
    -o "${CMAKE_CURRENT_BINARY_DIR}/link_lib.o"
)
set_tests_properties(kr16.as.link_lib PROPERTIES LABELS "integration")

add_test(NAME kr16.as.link_main
  COMMAND kr16 as "${CMAKE_CURRENT_SOURCE_DIR}/integration/link_main.s"
    -o "${CMAKE_CURRENT_BINARY_DIR}/link_main.o"
)
set_tests_properties(kr16.as.link_main PROPERTIES LABELS "integration")

add_test(NAME kr16.ld.link
  COMMAND kr16 ld "${CMAKE_CURRENT_BINARY_DIR}/link_lib.o"
    "${CMAKE_CURRENT_BINARY_DIR}/link_main.o"
    -o "${CMAKE_CURRENT_BINARY_DIR}/link.kr16"
)
set_tests_properties(kr16.ld.link PROPERTIES LABELS "integration"
  DEPENDS "kr16.as.link_lib;kr16.as.link_main")

add_test(NAME kr16.vm.kr16
  COMMAND kr16 vm "${CMAKE_CURRENT_BINARY_DIR}/link.kr16"
)
set_tests_properties(kr16.vm.kr16 PROPERTIES LABELS "integration"
  DEPENDS kr16.ld.link)

add_test(NAME kr16.cc.hello
  COMMAND kr16 cc "${CMAKE_CURRENT_SOURCE_DIR}/integration/hello.c"
    -S -o "${CMAKE_CURRENT_BINARY_DIR}/hello.s"
)
set_tests_properties(kr16.cc.hello PROPERTIES LABELS "integration")

add_test(NAME kr16.as.hello
  COMMAND kr16 as "${CMAKE_CURRENT_BINARY_DIR}/hello.s"
    -o "${CMAKE_CURRENT_BINARY_DIR}/hello.o"
)
set_tests_properties(kr16.as.hello PROPERTIES LABELS "integration"
  DEPENDS kr16.cc.hello)

add_test(NAME kr16.as.libc
  COMMAND kr16 as "${CMAKE_SOURCE_DIR}/resources/libc.s"
    -o "${CMAKE_CURRENT_BINARY_DIR}/libc.o"
)
set_tests_properties(kr16.as.libc PROPERTIES LABELS "integration")

add_test(NAME kr16.ld.hello
  COMMAND kr16 ld "${CMAKE_CURRENT_BINARY_DIR}/libc.o"
    "${CMAKE_CURRENT_BINARY_DIR}/hello.o"
    -o "${CMAKE_CURRENT_BINARY_DIR}/hello.kr16"
)
set_tests_properties(kr16.ld.hello PROPERTIES LABELS "integration"
  DEPENDS "kr16.as.libc;kr16.as.hello")

add_test(NAME kr16.vm.hello
  COMMAND kr16 vm "${CMAKE_CURRENT_BINARY_DIR}/hello.kr16"
)
set_tests_properties(kr16.vm.hello PROPERTIES LABELS "integration"
  DEPENDS kr16.ld.hello PASS_REGULAR_EXPRESSION "Hello, KR16!")

# C-for-U under the built-in compiler: it fits, so the five checks below run.
# Under krc it does not fit; decision 6 (2026-11-21) accepts that for stage A and
# the single negative test after this block records the wall instead.
if(NOT KRG_TOOLCHAIN STREQUAL "krc")
add_test(NAME kr16.cc.cforu
  COMMAND kr16 build --no-debug
    "${CMAKE_CURRENT_SOURCE_DIR}/kevin/C-for-U.c"
    -o "${CMAKE_CURRENT_BINARY_DIR}/C-for-U.kr16"
)
set_tests_properties(kr16.cc.cforu PROPERTIES LABELS "integration" RESOURCE_LOCK cforu)

file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/cforu-sandbox")
configure_file("${CMAKE_CURRENT_SOURCE_DIR}/kevin/C-for-U-input.c"
               "${CMAKE_CURRENT_BINARY_DIR}/cforu-sandbox/C-for-U-input.c"
               COPYONLY)

add_test(NAME kr16.vm.cforu
  COMMAND kr16 vm "${CMAKE_CURRENT_BINARY_DIR}/C-for-U.kr16"
    --fs-root "${CMAKE_CURRENT_BINARY_DIR}/cforu-sandbox"
    "C-for-U-input.c"
)
set_tests_properties(kr16.vm.cforu PROPERTIES LABELS "integration"
  RESOURCE_LOCK cforu
  DEPENDS kr16.cc.cforu
  FAIL_REGULAR_EXPRESSION "C-for-U error")

add_test(NAME kr16.cforu.explicit_output
  COMMAND ${CMAKE_COMMAND}
    "-DKR16=$<TARGET_FILE:kr16>"
    "-DCFORU_KEX=${CMAKE_CURRENT_BINARY_DIR}/C-for-U.kr16"
    "-DCFORU_ROOT=${CMAKE_CURRENT_BINARY_DIR}/cforu-sandbox"
    "-DCFORU_INPUT=C-for-U-input.c"
    "-DCFORU_OUTPUT=C-for-U-output.s"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/cforu_output_check.cmake"
)
set_tests_properties(kr16.cforu.explicit_output PROPERTIES LABELS "integration"
  RESOURCE_LOCK cforu
  DEPENDS kr16.cc.cforu)

add_test(NAME kr16.cforu.generated
  COMMAND ${CMAKE_COMMAND}
    "-DKR16=$<TARGET_FILE:kr16>"
    "-DCFORU_KEX=${CMAKE_CURRENT_BINARY_DIR}/C-for-U.kr16"
    "-DCFORU_ROOT=${CMAKE_CURRENT_BINARY_DIR}/cforu-sandbox"
    "-DCFORU_INPUT=C-for-U-input.c"
    "-DGENDIR=${CMAKE_CURRENT_BINARY_DIR}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/cforu_check.cmake"
)
set_tests_properties(kr16.cforu.generated PROPERTIES LABELS "integration"
  RESOURCE_LOCK cforu
  DEPENDS kr16.cc.cforu)


add_test(NAME kr16.cforu.cycles
  COMMAND ${CMAKE_COMMAND}
    "-DKR16=$<TARGET_FILE:kr16>"
    "-DCFORU_KEX=${CMAKE_CURRENT_BINARY_DIR}/C-for-U.kr16"
    "-DCFORU_ROOT=${CMAKE_CURRENT_BINARY_DIR}/cforu-sandbox"
    "-DCFORU_INPUT=C-for-U-input.c"
    "-DCFORU_MAX_CYCLES=1200000"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/cforu_cycles.cmake"
)
set_tests_properties(kr16.cforu.cycles PROPERTIES LABELS "integration"
  RESOURCE_LOCK cforu
  DEPENDS kr16.cc.cforu)
endif()

# The wall itself, registered under both toolchains. Under krc the build must
# fail at the linker with the overflow diagnostic; under builtin it succeeds and
# the case skips, with that as the printed reason.
add_test(NAME kr16.cforu.over-budget
  COMMAND ${CMAKE_COMMAND}
    "-DKR16=$<TARGET_FILE:kr16>"
    "-DSOURCE=${CMAKE_CURRENT_SOURCE_DIR}/kevin/C-for-U.c"
    "-DOUTPUT=${CMAKE_CURRENT_BINARY_DIR}/C-for-U.kr16"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/cforu_over_budget.cmake"
)
set_tests_properties(kr16.cforu.over-budget PROPERTIES
  LABELS "integration"
  RESOURCE_LOCK cforu
  SKIP_REGULAR_EXPRESSION "skip: the build succeeded")
# Heap allocator: the checker is a test-only object, linked explicitly so the
# runtime itself stays small.
add_test(NAME kr16.as.heapcheck
  COMMAND kr16 as "${CMAKE_SOURCE_DIR}/tests/support/heapcheck.s"
    -o "${CMAKE_CURRENT_BINARY_DIR}/heapcheck.o"
)
set_tests_properties(kr16.as.heapcheck PROPERTIES LABELS "integration")

add_test(NAME kr16.cc.heap
  COMMAND kr16 cc "${CMAKE_CURRENT_SOURCE_DIR}/integration/heap.c"
    -S -o "${CMAKE_CURRENT_BINARY_DIR}/heap.s"
)
set_tests_properties(kr16.cc.heap PROPERTIES LABELS "integration")

add_test(NAME kr16.as.heap
  COMMAND kr16 as "${CMAKE_CURRENT_BINARY_DIR}/heap.s"
    -o "${CMAKE_CURRENT_BINARY_DIR}/heap.o"
)
set_tests_properties(kr16.as.heap PROPERTIES LABELS "integration"
  DEPENDS kr16.cc.heap)

add_test(NAME kr16.cc.runtime_fileio
  COMMAND kr16 cc "${CMAKE_SOURCE_DIR}/resources/fileio.c" -c
    -I "${CMAKE_SOURCE_DIR}/include"
    -o "${CMAKE_CURRENT_BINARY_DIR}/fileio-runtime.o"
)
set_tests_properties(kr16.cc.runtime_fileio PROPERTIES LABELS "integration")

add_test(NAME kr16.ld.heap
  COMMAND kr16 ld "${CMAKE_CURRENT_BINARY_DIR}/heapcheck.o"
    "${CMAKE_CURRENT_BINARY_DIR}/libc.o"
    "${CMAKE_CURRENT_BINARY_DIR}/fileio-runtime.o"
    "${CMAKE_CURRENT_BINARY_DIR}/heap.o"
    -o "${CMAKE_CURRENT_BINARY_DIR}/heap.kr16"
)
set_tests_properties(kr16.ld.heap PROPERTIES LABELS "integration"
  DEPENDS "kr16.as.heapcheck;kr16.as.libc;kr16.as.heap;kr16.cc.runtime_fileio")

add_test(NAME kr16.vm.heap
  COMMAND kr16 vm "${CMAKE_CURRENT_BINARY_DIR}/heap.kr16"
)
set_tests_properties(kr16.vm.heap PROPERTIES LABELS "integration"
  DEPENDS kr16.ld.heap PASS_REGULAR_EXPRESSION "heap ok")

# Randomised churn: malloc/free over 32 slots with the invariant checker after
# every operation, seeded so failures reproduce.
add_test(NAME kr16.as.heap_stress
  COMMAND kr16 as "${CMAKE_SOURCE_DIR}/tests/support/heap_stress.s"
    -o "${CMAKE_CURRENT_BINARY_DIR}/heap_stress.o"
)
set_tests_properties(kr16.as.heap_stress PROPERTIES LABELS "integration")

add_test(NAME kr16.ld.heap_stress
  COMMAND kr16 ld "${CMAKE_CURRENT_BINARY_DIR}/heapcheck.o"
    "${CMAKE_CURRENT_BINARY_DIR}/libc.o"
    "${CMAKE_CURRENT_BINARY_DIR}/heap_stress.o"
    -o "${CMAKE_CURRENT_BINARY_DIR}/heap_stress.kr16"
)
set_tests_properties(kr16.ld.heap_stress PROPERTIES LABELS "integration"
  DEPENDS "kr16.as.heapcheck;kr16.as.libc;kr16.as.heap_stress")

add_test(NAME kr16.vm.heap_stress
  COMMAND kr16 vm "${CMAKE_CURRENT_BINARY_DIR}/heap_stress.kr16"
)
set_tests_properties(kr16.vm.heap_stress PROPERTIES LABELS "integration"
  DEPENDS kr16.ld.heap_stress PASS_REGULAR_EXPRESSION "OK")

# `build` writes intermediates beside its input, so build a copy in the
# binary tree instead of polluting tests/integration.
configure_file("${CMAKE_CURRENT_SOURCE_DIR}/integration/hello.c"
               "${CMAKE_CURRENT_BINARY_DIR}/build_hello.c" COPYONLY)

add_test(NAME kr16.build.hello
  COMMAND kr16 build "${CMAKE_CURRENT_BINARY_DIR}/build_hello.c"
    -o "${CMAKE_CURRENT_BINARY_DIR}/built_hello.kr16"
    --listing=${CMAKE_CURRENT_BINARY_DIR}/built_hello.lst
)
set_tests_properties(kr16.build.hello PROPERTIES LABELS "integration")

add_test(NAME kr16.vm.built_hello
  COMMAND kr16 vm "${CMAKE_CURRENT_BINARY_DIR}/built_hello.kr16"
)
set_tests_properties(kr16.vm.built_hello PROPERTIES LABELS "integration"
  DEPENDS kr16.build.hello PASS_REGULAR_EXPRESSION "Hello, KR16!")

add_test(NAME kr16.build.run
  COMMAND kr16 build "${CMAKE_CURRENT_BINARY_DIR}/build_hello.c"
    -o "${CMAKE_CURRENT_BINARY_DIR}/run_hello.kr16" --run
)
set_tests_properties(kr16.build.run PROPERTIES LABELS "integration"
  PASS_REGULAR_EXPRESSION "Hello, KR16!")

configure_file("${CMAKE_CURRENT_SOURCE_DIR}/integration/printf_hex.c"
               "${CMAKE_CURRENT_BINARY_DIR}/build_printf_hex.c" COPYONLY)

add_test(NAME kr16.build.printf_hex
  COMMAND kr16 build "${CMAKE_CURRENT_BINARY_DIR}/build_printf_hex.c"
    -o "${CMAKE_CURRENT_BINARY_DIR}/printf_hex.kr16"
)
set_tests_properties(kr16.build.printf_hex PROPERTIES LABELS "integration")

add_test(NAME kr16.vm.printf_hex
  COMMAND kr16 vm "${CMAKE_CURRENT_BINARY_DIR}/printf_hex.kr16"
)
set_tests_properties(kr16.vm.printf_hex PROPERTIES LABELS "integration"
  DEPENDS kr16.build.printf_hex
  PASS_REGULAR_EXPRESSION "0 1 f 10 ff fff 1234 ffff -> 255=ff hex Z")

configure_file("${CMAKE_CURRENT_SOURCE_DIR}/kevin/fileio.c"
               "${CMAKE_CURRENT_BINARY_DIR}/fileio.c" COPYONLY)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/fileio-sandbox")

add_test(NAME kr16.fileio.build
  COMMAND kr16 build "${CMAKE_CURRENT_BINARY_DIR}/fileio.c"
    -o "${CMAKE_CURRENT_BINARY_DIR}/fileio.kr16"
)
set_tests_properties(kr16.fileio.build PROPERTIES LABELS "integration")

add_test(NAME kr16.fileio.run
  COMMAND kr16 vm "${CMAKE_CURRENT_BINARY_DIR}/fileio.kr16"
    --fs-root "${CMAKE_CURRENT_BINARY_DIR}/fileio-sandbox"
)
set_tests_properties(kr16.fileio.run PROPERTIES LABELS "integration"
  DEPENDS kr16.fileio.build)

configure_file("${CMAKE_CURRENT_SOURCE_DIR}/integration/stdio_buffered.c"
               "${CMAKE_CURRENT_BINARY_DIR}/stdio_buffered.c" COPYONLY)

add_test(NAME kr16.stdio.build
  COMMAND kr16 build "${CMAKE_CURRENT_BINARY_DIR}/stdio_buffered.c"
    -o "${CMAKE_CURRENT_BINARY_DIR}/stdio_buffered.kr16"
)
set_tests_properties(kr16.stdio.build PROPERTIES LABELS "integration")

add_test(NAME kr16.stdio.run
  COMMAND kr16 vm "${CMAKE_CURRENT_BINARY_DIR}/stdio_buffered.kr16"
    --fs-root "${CMAKE_CURRENT_BINARY_DIR}/fileio-sandbox"
)
set_tests_properties(kr16.stdio.run PROPERTIES LABELS "integration"
  DEPENDS kr16.stdio.build PASS_REGULAR_EXPRESSION "stdio ok")

configure_file("${CMAKE_CURRENT_SOURCE_DIR}/kevin/sysfile.c"
               "${CMAKE_CURRENT_BINARY_DIR}/sysfile.c" COPYONLY)

add_test(NAME kr16.sysfile.build
  COMMAND kr16 build "${CMAKE_CURRENT_BINARY_DIR}/sysfile.c"
    -o "${CMAKE_CURRENT_BINARY_DIR}/sysfile.kr16"
)
set_tests_properties(kr16.sysfile.build PROPERTIES LABELS "integration")

add_test(NAME kr16.sysfile.run
  COMMAND kr16 vm "${CMAKE_CURRENT_BINARY_DIR}/sysfile.kr16"
    --fs-root "${CMAKE_CURRENT_BINARY_DIR}/fileio-sandbox"
)
set_tests_properties(kr16.sysfile.run PROPERTIES LABELS "integration"
  DEPENDS kr16.sysfile.build)

configure_file("${CMAKE_CURRENT_SOURCE_DIR}/kevin/args.c"
               "${CMAKE_CURRENT_BINARY_DIR}/args.c" COPYONLY)

add_test(NAME kr16.args.build
  COMMAND kr16 build "${CMAKE_CURRENT_BINARY_DIR}/args.c"
    -o "${CMAKE_CURRENT_BINARY_DIR}/args.kr16"
)
set_tests_properties(kr16.args.build PROPERTIES LABELS "integration")

add_test(NAME kr16.args.run
  COMMAND kr16 vm "${CMAKE_CURRENT_BINARY_DIR}/args.kr16"
    one "two words" "C:\\Users\\kevin"
)
set_tests_properties(kr16.args.run PROPERTIES LABELS "integration"
  DEPENDS kr16.args.build
  PASS_REGULAR_EXPRESSION "argv\\[3\\]=C:\\\\Users\\\\kevin")

find_program(KR16_NODE_EXECUTABLE node)
if(KR16_NODE_EXECUTABLE)
  add_test(NAME kr16.dap.smoke
    COMMAND "${KR16_NODE_EXECUTABLE}"
      "${CMAKE_SOURCE_DIR}/scripts/dap-smoke.js"
      "$<TARGET_FILE:kr16>"
      "${CMAKE_CURRENT_BINARY_DIR}/hello.kr16"
  )
  set_tests_properties(kr16.dap.smoke PROPERTIES LABELS "integration"
    DEPENDS kr16.ld.hello)
  if(KRG_TOOLCHAIN STREQUAL "krc")
    # The same check over an image the krc path built: no symbol table, so the
    # function breakpoint has to come from `.kdbg`.
    add_test(NAME kr16.dap.smoke.krc
      COMMAND "${KR16_NODE_EXECUTABLE}"
        "${CMAKE_SOURCE_DIR}/scripts/dap-smoke.js"
        "$<TARGET_FILE:kr16>"
        "${CMAKE_CURRENT_BINARY_DIR}/built_hello.kr16"
    )
    set_tests_properties(kr16.dap.smoke.krc PROPERTIES LABELS "integration"
      DEPENDS kr16.build.hello)
  endif()
endif()





add_test(NAME kr16.release.policy
  COMMAND ${CMAKE_COMMAND}
    "-DSOURCE_DIR=${CMAKE_SOURCE_DIR}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/release_check.cmake")
set_tests_properties(kr16.release.policy PROPERTIES LABELS "policy")

# Curriculum examples: hand-written assembly.
configure_file("${CMAKE_CURRENT_SOURCE_DIR}/../examples/sum_loop.s"
               "${CMAKE_CURRENT_BINARY_DIR}/sum_loop.s" COPYONLY)
configure_file("${CMAKE_CURRENT_SOURCE_DIR}/../examples/putchar.s"
               "${CMAKE_CURRENT_BINARY_DIR}/putchar.s" COPYONLY)

add_test(NAME kr16.example.sum_loop.build
  COMMAND kr16 build "${CMAKE_CURRENT_BINARY_DIR}/sum_loop.s"
    -o "${CMAKE_CURRENT_BINARY_DIR}/sum_loop.kr16")
set_tests_properties(kr16.example.sum_loop.build PROPERTIES LABELS "integration")

add_test(NAME kr16.example.sum_loop.run
  COMMAND ${CMAKE_COMMAND}
    "-DKR16=$<TARGET_FILE:kr16>"
    "-DIMAGE=${CMAKE_CURRENT_BINARY_DIR}/sum_loop.kr16"
    "-DEXPECTED=55"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/run_expected_exit.cmake")
set_tests_properties(kr16.example.sum_loop.run PROPERTIES LABELS "integration"
  DEPENDS kr16.example.sum_loop.build)

add_test(NAME kr16.example.putchar.build
  COMMAND kr16 build "${CMAKE_CURRENT_BINARY_DIR}/putchar.s"
    -o "${CMAKE_CURRENT_BINARY_DIR}/putchar.kr16")
set_tests_properties(kr16.example.putchar.build PROPERTIES LABELS "integration")

add_test(NAME kr16.example.putchar.run
  COMMAND kr16 vm "${CMAKE_CURRENT_BINARY_DIR}/putchar.kr16")
set_tests_properties(kr16.example.putchar.run PROPERTIES LABELS "integration"
  DEPENDS kr16.example.putchar.build PASS_REGULAR_EXPRESSION "KR16")

add_test(NAME kr16.embed.libc
  COMMAND ${CMAKE_COMMAND}
    "-DROOT=${CMAKE_SOURCE_DIR}"
    "-DCHECK=${CMAKE_SOURCE_DIR}/src/resources/embedded_libc.cpp"
    -P "${CMAKE_SOURCE_DIR}/resources/embed_libc.cmake")
set_tests_properties(kr16.embed.libc PROPERTIES LABELS "integration")