// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "hsm/region_types.hpp"

#include <cstddef>
#include <optional>
#include <tuple>
#include <type_traits>
#include <utility>

namespace hsm {

// Composes two or more orthogonal regions with one active leaf per region.
// All regions select transitions from the same snapshot before actions run.
template<class Event, class Context, class... States>
class OrthogonalProduct {
    static_assert(sizeof...(States) >= 2, "An AND state needs two or more regions");
    static_assert((std::is_enum_v<States> && ...), "Use enum state identifiers");

public:
    using Configuration = std::tuple<States...>;

    // Configures a region's initial leaf and its selection, exit, effect,
    // and entry callbacks.
    template<class State>
    struct Region {
        Region() = default;
        Region(const Region&) = default;
        Region(Region&&) = default;
        Region& operator=(const Region&) = default;
        Region& operator=(Region&&) = default;
        ~Region() = default;

        using Select = RegionDecision<State> (*)(State, const Configuration&, const Event&,
                                                 const Context&) noexcept;
        using Lifecycle = void (*)(State, const RegionTransition<State>*, Context&) noexcept;
        using Effect = void (*)(State, const Event&, const RegionDecision<State>&,
                                Context&) noexcept;

        State initial_leaf;
        Select select = nullptr;
        Lifecycle exit = nullptr;
        Effect effect = nullptr;
        Lifecycle enter = nullptr;
    };

    // Region descriptors are copied. The application owns the context.
    explicit OrthogonalProduct(Context& context, Region<States>... regions) noexcept
        : _context(context), _regions(regions...) {}

    OrthogonalProduct(const OrthogonalProduct&) = delete;
    OrthogonalProduct(OrthogonalProduct&&) = delete;
    OrthogonalProduct& operator=(const OrthogonalProduct&) = delete;
    OrthogonalProduct& operator=(OrthogonalProduct&&) = delete;
    ~OrthogonalProduct() = default;

    // Enter the defaults without using the saved tuple.
    bool start() noexcept { return start_with(default_configuration()); }

    // Restore the saved basic configuration for an enclosing H* entry.
    bool start_from_history() noexcept {
        return start_with(_saved.value_or(default_configuration()));
    }

    // Copy the most recent configuration recorded on exit.
    std::optional<Configuration> saved_configuration() const noexcept { return _saved; }

    // Forget the saved tuple. A subsequent stop can record another one.
    bool clear_history() noexcept {
        if (_busy) {
            return false;
        }
        _saved.reset();
        return true;
    }

    // Exit all active regions in reverse declaration order.
    bool stop() noexcept {
        if (!_active || _busy) {
            return false;
        }
        _busy = true;
        for_each_reverse(
            [this](auto i) {
                const auto& region = std::get<i>(_regions);
                if (region.exit) {
                    region.exit(std::get<i>(*_active), nullptr, _context);
                }
            },
            Indices{});
        _saved = _active;
        _active.reset();
        _busy = false;
        return true;
    }

    // Return a copy of the configuration, if the AND state is active.
    std::optional<Configuration> configuration() const noexcept { return _active; }

    // Select first, then exit, run effects, publish the tuple and enter.
    DispatchResult dispatch(const Event& event) noexcept {
        if (!_active || _busy) {
            return DispatchResult::InactiveOrBusy;
        }
        _busy = true;
        const Configuration before = *_active;
        auto next = before;
        std::tuple<RegionDecision<States>...> decisions;
        bool handled = false;

        for_each(
            [&](auto i) {
                const auto& region = std::get<i>(_regions);
                auto& decision = std::get<i>(decisions);
                if (region.select) {
                    decision = region.select(std::get<i>(before), before, event, _context);
                }
                if (decision.transition) {
                    std::get<i>(next) = decision.transition->next_leaf;
                }
                handled = handled || decision.consumed || decision.transition.has_value();
            },
            Indices{});

        for_each_reverse(
            [&](auto i) {
                const auto& region = std::get<i>(_regions);
                const auto& decision = std::get<i>(decisions);
                if (region.exit && decision.transition) {
                    region.exit(std::get<i>(before), &*decision.transition, _context);
                }
            },
            Indices{});

        for_each(
            [&](auto i) {
                const auto& region = std::get<i>(_regions);
                const auto& decision = std::get<i>(decisions);
                if (region.effect && (decision.consumed || decision.transition)) {
                    region.effect(std::get<i>(before), event, decision, _context);
                }
            },
            Indices{});

        _active = next;
        for_each(
            [&](auto i) {
                const auto& region = std::get<i>(_regions);
                const auto& decision = std::get<i>(decisions);
                if (region.enter && decision.transition) {
                    region.enter(std::get<i>(next), &*decision.transition, _context);
                }
            },
            Indices{});

        _busy = false;
        return handled ? DispatchResult::Handled : DispatchResult::Unhandled;
    }

private:
    using Indices = std::index_sequence_for<States...>;

    // Assemble one initial leaf from each region descriptor.
    Configuration default_configuration() const noexcept {
        return std::apply(
            [](const auto&... region) { return Configuration{region.initial_leaf...}; }, _regions);
    }

    // Publish a starting configuration before entering its regions.
    bool start_with(Configuration configuration) noexcept {
        if (_active || _busy) {
            return false;
        }
        _busy = true;
        _active = configuration;
        for_each(
            [this](auto i) {
                const auto& region = std::get<i>(_regions);
                if (region.enter) {
                    region.enter(std::get<i>(*_active), nullptr, _context);
                }
            },
            Indices{});
        _busy = false;
        return true;
    }

    // Visit tuple indices in declaration order.
    template<class F, std::size_t... I>
    static void for_each(F&& fn, std::index_sequence<I...>) noexcept {
        (fn(std::integral_constant<std::size_t, I>{}), ...);
    }

    // Reverse region order for exits.
    template<class F, std::size_t... I>
    static void for_each_reverse(F&& fn, std::index_sequence<I...>) noexcept {
        (fn(std::integral_constant<std::size_t, sizeof...(I) - 1 - I>{}), ...);
    }

    Context& _context;
    std::tuple<Region<States>...> _regions;
    std::optional<Configuration> _active;
    std::optional<Configuration> _saved;
    bool _busy = false;
};

} // namespace hsm
