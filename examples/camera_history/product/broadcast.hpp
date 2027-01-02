// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "hsm/tree/state.hpp"
#include <array>
#include <optional>

namespace camera {
// Application-owned FIFO. Reentrant dispatch is never required. Reset the
// queue before a new session, including after a failed broadcast.
template<class Event, std::size_t Capacity = 4>
class Broadcast {
    static_assert(Capacity > 0);

public:
    using Result = hsm::tree::DispatchResult;

    void reset() noexcept {
        _first = _count = 0;
        _failed = false;
    }
    bool post(Event event) noexcept {
        if (_failed || _count == Capacity) {
            _failed = true;
            return false;
        }
        _events[(_first + _count++) % Capacity] = event;
        return true;
    }

    std::optional<Result> send(hsm::tree::State<Event>& root, Event event) noexcept {
        if (_failed)
            return std::nullopt;
        const auto result = root.dispatch(event);
        if (result == Result::InactiveOrBusy || result == Result::Conflict ||
            result == Result::InvalidTransition)
            return result;
        constexpr std::size_t limit = 16;
        for (std::size_t n = 0; !_failed && _count; ++n) {
            if (n == limit) {
                _failed = true;
                break;
            }
            const auto next = _events[_first];
            _first = (_first + 1) % Capacity;
            --_count;
            const auto status = root.dispatch(next);
            if (status == Result::InactiveOrBusy || status == Result::Conflict ||
                status == Result::InvalidTransition)
                _failed = true;
        }
        if (_failed)
            return std::nullopt;
        return result;
    }

private:
    std::array<Event, Capacity> _events{};
    std::size_t _first = 0, _count = 0;
    bool _failed = false;
};
} // namespace camera
