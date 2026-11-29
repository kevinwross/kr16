#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace kr16 {

struct VmOptions {
    bool raw = false;
    std::uint16_t base = 0x0100;
    std::string bios_path;
    std::string symbols_path;
    bool no_bios = false;
    std::uint64_t max_cycles = 0;
    bool headless = false;
    bool trace = false;
    bool stats = false;
    bool realtime = false;
    bool trace_syscalls = false;
    std::string fs_root = "sandbox";
    bool fs_root_explicit = false;
    bool fs_readonly = false;
    bool no_host_fs = false;
    std::uint32_t fs_quota = 5u * 1024u * 1024u;
    unsigned mhz = 1;
    std::string input_path;
    // Read a line from stdin when the guest reads the keyboard and the queue is
    // empty; console output is written through to stdout as it is produced.
    bool console = false;
    std::vector<std::string> program_args;
};

struct VmResult {
    bool ok = false;
    int exit_code = 0;
    std::uint64_t cycles = 0;
    std::uint64_t instructions = 0;
    bool timed_out = false;
    std::string output;
    std::string trace;
    std::string syscall_trace;
    std::string error;

    // A stop caused by an unhandled fault. `text` is the formatted report the CLI
    // prints; the fields exist so a caller can assert on the parts.
    struct FaultFrame {
        std::uint16_t pc = 0;
        std::string label;
    };
    struct FaultCandidate {
        std::uint16_t offset = 0;
        std::uint16_t address = 0;
        std::string label;
    };
    struct FaultReport {
        bool valid = false;
        std::uint16_t vector = 0;
        std::uint16_t pc = 0;
        std::uint16_t trap = 0xFFFF;
        std::uint16_t fp = 0;
        std::uint16_t sp = 0;
        std::uint16_t r0 = 0;
        std::uint16_t r1 = 0;
        std::uint16_t r2 = 0;
        std::uint16_t r3 = 0;
        std::vector<FaultFrame> frames;
        // Empty when the chain ended at a zero saved frame; otherwise the frame
        // pointer that could not be followed, already formatted for the report.
        std::string unwind_stop;
        std::vector<FaultCandidate> candidates;
        std::string text;
    };
    FaultReport fault;
};

VmResult run_vm(const std::string& program_path, const VmOptions& options);

}  // namespace kr16
