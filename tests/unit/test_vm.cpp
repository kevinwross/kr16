#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include <doctest/doctest.h>

#include "kr16/assembler.hpp"
#include "kr16/vm.hpp"

namespace {

std::string write_raw(const std::string& source) {
    static int counter = 0;
    kr16::AsmOptions options;
    options.raw = true;
    options.base = 0x0100;
    const auto assembled = kr16::assemble_text(source, options);
    REQUIRE(assembled.ok);
    const auto path = std::filesystem::current_path() /
                      ("kr16_vm_test_" + std::to_string(counter++) + ".bin");
    std::ofstream output(path, std::ios::binary);
    output.write(reinterpret_cast<const char*>(assembled.raw.data()),
                 static_cast<std::streamsize>(assembled.raw.size()));
    output.close();
    return path.string();
}

// A `krc --dump-symbols`-shaped listing for the fault report.
std::string write_symbols(const std::string& text) {
    static int counter = 0;
    const auto path = std::filesystem::current_path() /
                      ("kr16_vm_test_" + std::to_string(counter++) + ".sym");
    std::ofstream output(path);
    output << text;
    output.close();
    return path.string();
}

}  // namespace

TEST_CASE("VM runs a raw program and returns HLT value") {
    const auto path = write_raw(
        ".text\n"
        "  MOV R0, #7\n"
        "  HLT\n");
    kr16::VmOptions options;
    options.raw = true;
    options.base = 0x0100;
    const auto result = kr16::run_vm(path, options);
    std::filesystem::remove(path);
    INFO(result.error);
    REQUIRE(result.ok);
    CHECK(result.exit_code == 7);
    CHECK(result.instructions == 3);  // embedded BIOS JMP, MOV, HLT
    CHECK(result.cycles > 0);
}

TEST_CASE("VM captures console output") {
    const auto path = write_raw(
        ".text\n"
        "  MOV R1, #0xF000\n"
        "  MOV R0, #72\n"
        "  STB [R1], R0\n"
        "  HLT\n");
    kr16::VmOptions options;
    options.raw = true;
    options.base = 0x0100;
    const auto result = kr16::run_vm(path, options);
    std::filesystem::remove(path);
    REQUIRE(result.ok);
    REQUIRE(result.output.size() == 1);
    CHECK(result.output[0] == 'H');
}

TEST_CASE("VM builds argc/argv and sets R1/R2") {
    const auto path = write_raw(
        ".text\n"
        "  MOV R0, R1\n"
        "  HLT\n");
    kr16::VmOptions options;
    options.raw = true;
    options.base = 0x0100;
    options.program_args = {"x"};
    const auto result = kr16::run_vm(path, options);
    std::filesystem::remove(path);
    REQUIRE(result.ok);
    CHECK(result.exit_code == 2);
}

TEST_CASE("VM enforces max cycles") {
    const auto path = write_raw(
        ".text\n"
        "loop:\n"
        "  BRA loop\n");
    kr16::VmOptions options;
    options.raw = true;
    options.base = 0x0100;
    options.max_cycles = 10;
    const auto result = kr16::run_vm(path, options);
    std::filesystem::remove(path);
    REQUIRE(result.ok);
    CHECK(result.timed_out);
    CHECK(result.exit_code == 124);
    CHECK(result.cycles >= 10);
}

TEST_CASE("VM reports a framed fault with labels") {
    const auto path = write_raw(
        ".text\n"
        ".global _start\n"
        "_start:\n"
        "  CALL f\n"
        "  MOV R0, #0\n"
        "  HLT\n"
        "f:\n"
        "  PUSH R4\n"
        "  MOV R4, SP\n"
        "  MOV R0, #1\n"
        "  MOV R1, #0\n"
        "  DIV R0, R1\n"
        "  MOV SP, R4\n"
        "  POP R4\n"
        "  RET\n");
    const auto symbols = write_symbols(
        "function _start 0x0100-0x0108 frame=4 type=i32\n"
        "function f 0x0108-0x0118 frame=2 type=i32\n");
    kr16::VmOptions options;
    options.raw = true;
    options.base = 0x0100;
    options.symbols_path = symbols;
    const auto result = kr16::run_vm(path, options);
    std::filesystem::remove(path);
    std::filesystem::remove(symbols);
    INFO(result.fault.text);
    REQUIRE(result.ok);
    CHECK(result.exit_code == 1);
    CHECK(result.error == "unhandled exception 2");
    REQUIRE(result.fault.valid);
    CHECK(result.fault.vector == 2);
    CHECK(result.fault.pc == 0x0110);
    CHECK(result.fault.trap == 0xFFFF);
    CHECK(result.fault.r0 == 1);
    CHECK(result.fault.r1 == 0);
    REQUIRE(result.fault.frames.size() == 2);
    CHECK(result.fault.frames[0].pc == 0x0110);
    CHECK(result.fault.frames[0].label == "f+0x0008");
    CHECK(result.fault.frames[1].pc == 0x0104);
    CHECK(result.fault.frames[1].label == "_start+0x0004");
    CHECK(result.fault.text.find("trap 2 (divide by zero) at 0x0110  f+0x0008") !=
          std::string::npos);
    CHECK(result.fault.text.find("#1 0x0104  _start+0x0004") != std::string::npos);
}

TEST_CASE("VM scans the stack when the faulting function has no frame") {
    const auto path = write_raw(
        ".text\n"
        ".global _start\n"
        "_start:\n"
        "  CALL g\n"
        "  MOV R0, #0\n"
        "  HLT\n"
        "g:\n"
        "  MOV R0, #1\n"
        "  MOV R1, #0\n"
        "  DIV R0, R1\n"
        "  RET\n");
    const auto symbols = write_symbols(
        "function _start 0x0100-0x0108 frame=4 type=i32\n"
        "function g 0x0108-0x0112 frame=0 type=i32\n");
    kr16::VmOptions options;
    options.raw = true;
    options.base = 0x0100;
    options.symbols_path = symbols;
    const auto result = kr16::run_vm(path, options);
    std::filesystem::remove(path);
    std::filesystem::remove(symbols);
    INFO(result.fault.text);
    REQUIRE(result.ok);
    REQUIRE(result.fault.valid);
    CHECK(result.fault.pc == 0x010C);
    CHECK(result.fault.fp == 0);
    REQUIRE(result.fault.frames.size() == 1);
    REQUIRE_FALSE(result.fault.candidates.empty());
    CHECK(result.fault.candidates.front().address == 0x0104);
    CHECK(result.fault.candidates.front().label == "_start+0x0004");
    CHECK(result.fault.text.find("scan from sp=0x") != std::string::npos);
    CHECK(result.fault.text.find("(candidate)") != std::string::npos);
}
