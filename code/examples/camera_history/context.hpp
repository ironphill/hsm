#pragma once

namespace examples::camera_history {

struct Context {
    Context() = default;
    Context(const Context&) = default;
    Context(Context&&) = default;
    Context& operator=(const Context&) = default;
    Context& operator=(Context&&) = default;
    ~Context() = default;
};

} // namespace examples::camera_history
