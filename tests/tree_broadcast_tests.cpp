// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#include "../examples/camera_product/broadcast.hpp"
#include "tree_probe.hpp"
namespace {
using namespace tree_test;
struct Listener final : Node {
    camera::Broadcast<int>& queue;
    int id;
    Log& log;
    Listener(camera::Broadcast<int>& q, int n, Log& trace) : queue(q), id(n), log(trace) {}
    Reaction handle(const int& event) const noexcept override {
        return (event == 0 || event == id || event == 9) ? Reaction::handled()
                                                         : Reaction::unhandled();
    }
    void on_handled(const int& event) noexcept override {
        log.add(10 * event + id);
        if (event == 0)
            queue.post(3 - id);
        if (event == 9 && id == 1)
            queue.post(9);
    }
};

void queued_order() {
    Log log;
    Node root{Composition::Parallel};
    camera::Broadcast<int> queue;
    Listener first(queue, 1, log), second(queue, 2, log);
    HSM_CHECK(root.add_child(first) && root.add_child(second));
    start(root);
    HSM_CHECK(queue.send(root, 0) == Result::Handled && log.matches({1, 2, 22, 11}));
    HSM_CHECK(queue.post(1) && root.stop());
    queue.reset();
    HSM_CHECK(root.start() && queue.send(root, 3) == Result::Unhandled &&
              log.matches({1, 2, 22, 11}));
    HSM_CHECK(root.stop());
}

void overflow_and_cycle() {
    Log log;
    camera::Broadcast<int> queue;
    Listener root(queue, 1, log);
    start(root);
    for (int i = 0; i < 4; ++i)
        HSM_CHECK(queue.post(1));
    HSM_CHECK(!queue.post(1) && !queue.send(root, 1) && log.matches({}));
    queue.reset();
    HSM_CHECK(!queue.send(root, 9) && !queue.send(root, 1));
    queue.reset();
    HSM_CHECK(queue.send(root, 1) == Result::Handled && root.stop());
}
} // namespace

int main(int argc, char** argv) {
    return hsm_test::run(argc, argv,
                         {HSM_TEST_CASE(queued_order), HSM_TEST_CASE(overflow_and_cycle)});
}
