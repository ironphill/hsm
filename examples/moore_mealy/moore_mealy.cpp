// Copyright (c) 2027 Felix Tsipis
// SPDX-License-Identifier: MIT

#include "mealy/detector.hpp"
#include "moore/detector.hpp"

#include <cstdio>
#include <string_view>

namespace {
using namespace pattern;

bool accepted(Result result) {
    return result == Result::Transitioned || result == Result::Handled;
}

bool run(moore::Detector& moore_machine, mealy::Detector& mealy_machine, std::string_view input,
         bool trace) {
    if (!moore_machine.start())
        return false;
    if (!mealy_machine.start()) {
        moore_machine.stop();
        return false;
    }
    bool ok = !moore_machine.output() && !mealy_machine.output();
    if (trace) {
        std::puts("Step  Bit  Moore before -> after     Out    Mealy before -> after     Out");
        std::puts("   0   -                -> Idle        0                 -> Idle        -");
    }
    std::size_t matches = 0;
    for (std::size_t i = 0; ok && i < input.size(); ++i) {
        const Bit bit = input[i] == '1' ? Bit::One : Bit::Zero;
        const auto* left = moore_machine.state();
        const auto* right = mealy_machine.state();
        const auto moore_result = moore_machine.push(bit);
        const auto mealy_result = mealy_machine.push(bit);
        const bool moore_out = moore_machine.output();
        const bool mealy_out = mealy_machine.output();
        const bool expected = i >= 2 && input.substr(i - 2, 3) == "101";
        ok = accepted(moore_result) && accepted(mealy_result) && moore_out == expected &&
             mealy_out == expected;
        if (!ok)
            std::fprintf(stderr, "Mismatch for %.*s at bit %zu\n", static_cast<int>(input.size()),
                         input.data(), i + 1);
        matches += moore_out;
        if (trace)
            std::printf("%4zu   %c     %10s -> %-8s    %d       %10s -> %-8s    %d\n", i + 1,
                        input[i], left, moore_machine.state(), moore_out, right,
                        mealy_machine.state(), mealy_out);
    }
    if (trace)
        std::printf("Matches: %zu\n", matches);
    const bool stopped = moore_machine.stop();
    return mealy_machine.stop() && stopped && ok;
}
} // namespace

int main(int argc, char** argv) {
    pattern::moore::Detector moore;
    pattern::mealy::Detector mealy;
    if (!moore.prepare() || !mealy.prepare())
        return 1;
    const std::string_view input = argc > 1 ? argv[1] : "10110101";
    if (argc > 2 || input.find_first_not_of("01") != std::string_view::npos) {
        std::fputs("Usage: moore_mealy [binary-string]\n", stderr);
        return 2;
    }
    if (!run(moore, mealy, input, true))
        return 1;

    // Include empty, incomplete, repeated and overlapping inputs.
    char bits[10]{};
    for (unsigned n = 0; n <= sizeof(bits); ++n) {
        for (unsigned value = 0; value < (1u << n); ++value) {
            for (unsigned i = 0; i < n; ++i)
                bits[i] = (value & (1u << i)) ? '1' : '0';
            if (!run(moore, mealy, {bits, n}, false))
                return 1;
        }
    }
    return 0;
}
