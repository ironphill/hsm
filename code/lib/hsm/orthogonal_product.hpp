// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include <cstddef>
#include <optional>
#include <tuple>
#include <type_traits>
#include <utility>

namespace hsm {

enum class DispatchResult { InactiveOrBusy, Unhandled, Handled };

enum class TransitionKind { External, Local };

template<class State>
struct RegionTransition {
    RegionTransition() = default;
    RegionTransition(const RegionTransition&) = default;
    RegionTransition(RegionTransition&&) = default;
    RegionTransition& operator=(const RegionTransition&) = default;
    RegionTransition& operator=(RegionTransition&&) = default;
    ~RegionTransition() = default;

    State declaring_source;
    State declared_target;
    State next_leaf;
    TransitionKind kind = TransitionKind::External;
};

template<class State>
struct RegionDecision {
    RegionDecision() = default;
    RegionDecision(const RegionDecision&) = default;
    RegionDecision(RegionDecision&&) = default;
    RegionDecision& operator=(const RegionDecision&) = default;
    RegionDecision& operator=(RegionDecision&&) = default;
    ~RegionDecision() = default;

    bool consumed = false;
    std::optional<RegionTransition<State>> transition;
};

// Steps are selected against one snapshot and executed serially.
template<class Event, class Context, class... States>
class OrthogonalProduct {
    static_assert(sizeof...(States) >= 2, "An AND state needs two or more regions");
    static_assert((std::is_enum_v<States> && ...), "Use enum state identifiers");

public:
    using Configuration = std::tuple<States...>;

    template<class State>
    struct Region {
        Region() = default;
        Region(const Region&) = default;
        Region(Region&&) = default;
        Region& operator=(const Region&) = default;
        Region& operator=(Region&&) = default;
        ~Region() = default;

        using Select = RegionDecision<State> (*)(
            State, const Configuration&, const Event&, const Context&) noexcept;
        using Lifecycle = void (*)(
            State, const RegionTransition<State>*, Context&) noexcept;
        using Effect = void (*)(
            State, const Event&, const RegionDecision<State>&, Context&) noexcept;

        State initial_leaf;
        Select select = nullptr;
        Lifecycle exit = nullptr;
        Effect effect = nullptr;
        Lifecycle enter = nullptr;
    };

    // Region descriptors are copied. The application owns the context.
    explicit OrthogonalProduct(Context& context, Region<States>... regions) noexcept
        : context_(context), regions_(regions...)
    {
    }

    OrthogonalProduct(const OrthogonalProduct&) = delete;
    OrthogonalProduct(OrthogonalProduct&&) = delete;
    OrthogonalProduct& operator=(const OrthogonalProduct&) = delete;
    OrthogonalProduct& operator=(OrthogonalProduct&&) = delete;
    ~OrthogonalProduct() = default;

    // Enter the defaults without using the saved tuple.
    bool start() noexcept
    {
        return start_with(default_configuration());
    }

    // Restore the saved basic configuration for an enclosing H* entry.
    bool start_from_history() noexcept
    {
        return start_with(saved_.value_or(default_configuration()));
    }

    // Copy the most recent configuration recorded on exit.
    std::optional<Configuration> saved_configuration() const noexcept
    {
        return saved_;
    }

    // Forget the saved tuple. A subsequent stop can record another one.
    bool clear_history() noexcept
    {
        if (busy_) {
            return false;
        }
        saved_.reset();
        return true;
    }

    // Exit all active regions in reverse declaration order.
    bool stop() noexcept
    {
        if (!active_ || busy_) {
            return false;
        }
        busy_ = true;
        for_each_reverse([this](auto i) {
            const auto& region = std::get<i>(regions_);
            if (region.exit) {
                region.exit(std::get<i>(*active_), nullptr, context_);
            }
        }, Indices{});
        saved_ = active_;
        active_.reset();
        busy_ = false;
        return true;
    }

    // Return a copy of the configuration, if the AND state is active.
    std::optional<Configuration> configuration() const noexcept
    {
        return active_;
    }

    // Select first, then exit, run effects, publish the tuple and enter.
    DispatchResult dispatch(const Event& event) noexcept
    {
        if (!active_ || busy_) {
            return DispatchResult::InactiveOrBusy;
        }
        busy_ = true;
        const Configuration before = *active_;
        auto next = before;
        std::tuple<RegionDecision<States>...> decisions;
        bool handled = false;

        for_each([&](auto i) {
            const auto& region = std::get<i>(regions_);
            auto& decision = std::get<i>(decisions);
            if (region.select) {
                decision = region.select(std::get<i>(before), before, event, context_);
            }
            if (decision.transition) {
                std::get<i>(next) = decision.transition->next_leaf;
            }
            handled = handled || decision.consumed || decision.transition.has_value();
        }, Indices{});

        for_each_reverse([&](auto i) {
            const auto& region = std::get<i>(regions_);
            const auto& decision = std::get<i>(decisions);
            if (region.exit && decision.transition) {
                region.exit(std::get<i>(before), &*decision.transition, context_);
            }
        }, Indices{});

        for_each([&](auto i) {
            const auto& region = std::get<i>(regions_);
            const auto& decision = std::get<i>(decisions);
            if (region.effect && (decision.consumed || decision.transition)) {
                region.effect(std::get<i>(before), event, decision, context_);
            }
        }, Indices{});

        active_ = next;
        for_each([&](auto i) {
            const auto& region = std::get<i>(regions_);
            const auto& decision = std::get<i>(decisions);
            if (region.enter && decision.transition) {
                region.enter(std::get<i>(next), &*decision.transition, context_);
            }
        }, Indices{});

        busy_ = false;
        return handled ? DispatchResult::Handled : DispatchResult::Unhandled;
    }

private:
    using Indices = std::index_sequence_for<States...>;

    // Assemble one initial leaf from each region descriptor.
    Configuration default_configuration() const noexcept
    {
        return std::apply([](const auto&... region) {
            return Configuration{region.initial_leaf...};
        }, regions_);
    }

    // Publish a starting configuration before entering its regions.
    bool start_with(Configuration configuration) noexcept
    {
        if (active_ || busy_) {
            return false;
        }
        busy_ = true;
        active_ = configuration;
        for_each([this](auto i) {
            const auto& region = std::get<i>(regions_);
            if (region.enter) {
                region.enter(std::get<i>(*active_), nullptr, context_);
            }
        }, Indices{});
        busy_ = false;
        return true;
    }

    // Visit tuple indices in declaration order.
    template<class F, std::size_t... I>
    static void for_each(F&& fn, std::index_sequence<I...>) noexcept
    {
        (fn(std::integral_constant<std::size_t, I>{}), ...);
    }

    // Reverse region order for exits.
    template<class F, std::size_t... I>
    static void for_each_reverse(F&& fn, std::index_sequence<I...>) noexcept
    {
        (fn(std::integral_constant<std::size_t, sizeof...(I) - 1 - I>{}), ...);
    }

    Context& context_;
    std::tuple<Region<States>...> regions_;
    std::optional<Configuration> active_;
    std::optional<Configuration> saved_;
    bool busy_ = false;
};

} // namespace hsm

