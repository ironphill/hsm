// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#include "hsm/tree/state.hpp"
#include "test_support.hpp"

#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <limits>
#include <new>

// This executable only. Count ordinary C++ heap requests, including storage
// released during preparation. The test callbacks use fixed-capacity traces.
namespace allocations {
struct alignas(std::max_align_t) Header {
    std::size_t bytes;
};
std::size_t calls = 0, live = 0, peak = 0;
} // namespace allocations

void* operator new(std::size_t size) {
    using namespace allocations;
    if (size > std::numeric_limits<std::size_t>::max() - sizeof(Header))
        throw std::bad_alloc{};
    auto* raw = std::malloc(sizeof(Header) + size);
    if (!raw)
        throw std::bad_alloc{};
    auto* p = ::new (raw) Header{size};
    ++calls;
    live += size;
    if (live > peak)
        peak = live;
    return p + 1;
}
void operator delete(void* ptr) noexcept {
    if (!ptr)
        return;
    auto* p = static_cast<allocations::Header*>(ptr) - 1;
    allocations::live -= p->bytes;
    std::free(p);
}
void operator delete(void* ptr, std::size_t) noexcept {
    ::operator delete(ptr);
}
void* operator new[](std::size_t n) {
    return ::operator new(n);
}
void operator delete[](void* p) noexcept {
    ::operator delete(p);
}
void operator delete[](void* p, std::size_t) noexcept {
    ::operator delete(p);
}

namespace {
using namespace hsm::tree;
using Node = State<int>;
// Events 0, 1 and 2 model StartClip, FinishClip and FrameReady.
struct Camera final : Node {
    const Node* target = nullptr;
    int trigger = 0, frames = 0;
    Reaction handle(const int& event) const noexcept override {
        if (event == trigger)
            return Reaction::go(*target);
        return event == 2 && trigger == 1 ? Reaction::handled() : Reaction::unhandled();
    }
    void on_handled(const int&) noexcept override { ++frames; }
};

struct Flat {
    Node root;
    Camera preview, recording;
    Flat() {
        preview.target = &recording;
        recording.target = &preview;
        recording.trigger = 1;
        HSM_CHECK(root.add_child(preview) && root.add_child(recording) &&
                  root.set_initial(preview) && root.prepare());
    }
};

void exhaustive_flat() {
    Flat f;
    for (int sequence = 0; sequence < 729; ++sequence) {
        HSM_CHECK(f.root.start());
        bool recording = false;
        int frames = 0;
        f.recording.frames = 0;
        int digits = sequence;
        for (int step = 0; step < 6; ++step) {
            const int event = digits % 3;
            digits /= 3;
            auto expected = DispatchResult::Unhandled;
            if ((!recording && event == 0) || (recording && event == 1)) {
                recording = !recording;
                expected = DispatchResult::Transitioned;
            } else if (recording && event == 2) {
                ++frames;
                expected = DispatchResult::Handled;
            }
            const auto actual = f.root.dispatch(event);
            if (actual != expected || f.recording.is_active() != recording ||
                f.preview.is_active() == recording || f.recording.frames != frames ||
                f.root.active_child() != (recording ? &f.recording : &f.preview)) {
                std::fprintf(stderr, "Sequence %d, step %d\n", sequence, step);
                HSM_CHECK(false);
            }
        }
        HSM_CHECK(f.root.stop());
    }
}

struct BenchState final : Node {
    using Node::Node;
    const Node* destination = nullptr;
    Reaction handle(const int& e) const noexcept override {
        if (e == 1)
            return Reaction::handled();
        if (e == 2)
            return Reaction::go(*this);
        if (e == 3 && destination)
            return Reaction::go(*destination, TransitionKind::Local);
        if (e == 4 && destination)
            return Reaction::go(*destination);
        return Reaction::unhandled();
    }
};

void allocation_free_execution() {
    BenchState root{Composition::Parallel}, foreign;
    std::array<BenchState, 128> chain;
    std::array<BenchState, 64> peers;
    for (std::size_t i = 1; i < chain.size(); ++i)
        HSM_CHECK(chain[i - 1].add_child(chain[i]) && chain[i - 1].set_initial(chain[i]));
    HSM_CHECK(root.add_child(chain.front()));
    for (auto& peer : peers)
        HSM_CHECK(root.add_child(peer));
    HSM_CHECK(root.prepare());
    const auto before = allocations::calls;
    HSM_CHECK(root.start());
    HSM_CHECK(root.dispatch(0) == DispatchResult::Unhandled);
    HSM_CHECK(root.dispatch(1) == DispatchResult::Handled);
    HSM_CHECK(root.dispatch(2) == DispatchResult::Transitioned);
    chain.front().destination = &chain.back();
    HSM_CHECK(root.dispatch(3) == DispatchResult::Transitioned);
    peers.front().destination = &foreign;
    HSM_CHECK(root.dispatch(4) == DispatchResult::InvalidTransition);
    peers.front().destination = &root;
    HSM_CHECK(root.dispatch(4) == DispatchResult::Conflict);
    HSM_CHECK(root.stop() && root.start(hsm::HistoryEntry::Deep));
    HSM_CHECK(root.clear_history(hsm::HistoryScope::Subtree) && root.stop());
    HSM_CHECK(allocations::calls == before);
}

template<class F>
double time_ns(F op) {
    constexpr int iterations = 100000;
    using Clock = std::chrono::steady_clock;
    volatile int sink = 0;
    auto start = Clock::now();
    for (int i = 0; i < iterations; ++i)
        sink = static_cast<int>(op(i));
    const auto elapsed = Clock::now() - start;
    (void)sink;
    return std::chrono::duration<double, std::nano>(elapsed).count() / iterations;
}

template<std::size_t N>
void measure(const char* shape, std::size_t regions) {
    std::array<BenchState, N> nodes;
    BenchState root{regions > 1 ? Composition::Parallel : Composition::Exclusive};
    const auto base = allocations::live;
    allocations::peak = base;
    for (std::size_t i = 0; i < N; ++i) {
        const bool top = i % (N / regions) == 0;
        auto& parent = top ? root : nodes[i - 1];
        HSM_CHECK(parent.add_child(nodes[i]));
        if (!top || regions == 1) {
            HSM_CHECK(parent.set_initial(nodes[i]));
            parent.destination = &nodes[i];
        }
    }
    HSM_CHECK(root.prepare());
    const auto retained = allocations::live - base;
    const auto peak = allocations::peak - base;
    const auto cycle = time_ns([&](int) { return root.start() && root.stop(); });
    HSM_CHECK(root.start());
    const auto ignored = time_ns([&](int) { return root.dispatch(0); });
    const auto handled = time_ns([&](int) { return root.dispatch(1); });
    const auto external = time_ns([&](int) { return root.dispatch(2); });
    const auto local = time_ns([&](int) { return root.dispatch(3); });
    HSM_CHECK(root.stop());
    std::printf(
        "%s retained=%zu peak=%zu cycle=%.1f ignored=%.1f handled=%.1f external=%.1f local=%.1f\n",
        shape, retained, peak, cycle, ignored, handled, external, local);
}

void benchmark() {
    std::printf("sizeof(State<int>)=%zu, ns per operation over 100000 iterations\n", sizeof(Node));
    const auto base = allocations::live;
    allocations::peak = base;
    Flat f;
    const auto retained = allocations::live - base;
    const auto peak = allocations::peak - base;
    HSM_CHECK(f.root.start());
    const double tree = time_ns([&](int i) { return f.root.dispatch(i % 2); });
    HSM_CHECK(f.root.stop());
    std::printf("flat retained=%zu peak=%zu dispatch=%.1f\n", retained, peak, tree);
    measure<32>("chain32", 1);
    measure<4>("two", 2);
    measure<16>("eight", 8);
    measure<8>("nested", 2);
}
} // namespace

int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "benchmark") {
        benchmark();
        return 0;
    }
    return hsm_test::run(
        argc, argv, {HSM_TEST_CASE(exhaustive_flat), HSM_TEST_CASE(allocation_free_execution)});
}
