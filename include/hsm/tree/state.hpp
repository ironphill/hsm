// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#pragma once

#include "hsm/tree/reaction.hpp"

#include <cstddef>
#include <memory>
#include <vector>

namespace hsm::tree {

// Non-owning links. Keep all nodes alive at stable addresses through stop().
// Only the root owns execution storage. Preparation freezes the whole tree.
template<class Event>
class State {
public:
    // Names the application reaction type associated with this state.
    using Reaction = hsm::tree::Reaction<Event>;

    // Reports whether preparation succeeded and the state involved in failure.
    struct ValidationResult {
        // Identifies the validation result.
        ValidationError error;

        // Points to the state associated with a validation error.
        const State* node;

        // Tests whether preparation completed without an error.
        explicit operator bool() const noexcept { return error == ValidationError::None; }
    };

    // Constructs a state with the selected composition mode.
    explicit State(Composition mode = Composition::Exclusive) noexcept : _mode(mode) {}

    // Destroys the state and any derived application resources.
    virtual ~State() = default;

    // Copy construction is disabled because each state owns its tree position.
    State(const State&) = delete;

    // Copy assignment is disabled because each state owns its tree position.
    State& operator=(const State&) = delete;

    // Move construction is disabled because state addresses and links are stable.
    State(State&&) = delete;

    // Move assignment is disabled because state addresses and links are stable.
    State& operator=(State&&) = delete;

    // Adds a direct, unique child to this state.
    bool add_child(State& child) {
        if (_runtime || child._runtime || child._parent)
            return false;
        for (auto* p = this; p; p = p->_parent) {
            if (p == &child)
                return false;
        }
        _children.push_back(&child);
        child._parent = this;
        return true;
    }

    // Sets the initial child for an exclusive state.
    bool set_initial(State& child) noexcept {
        if (_runtime || _mode != Composition::Exclusive || child._parent != this)
            return false;
        _initial = &child;
        return true;
    }

    // Validates and freezes the complete tree using an iterative depth-first walk.
    ValidationResult prepare() {
        if (_parent)
            return {ValidationError::NotRoot, this};
        if (_runtime)
            return {ValidationError::AlreadyPrepared, this};
        auto data = std::make_unique<Runtime>();
        struct Frame {
            // Points to the state represented by this traversal frame.
            State* node;

            // Tracks the next child to visit.
            std::size_t next;

            // Identifies this state's slot in the runtime data.
            std::size_t index;
        };
        std::vector<Frame> stack{{this, 0, 0}};
        while (!stack.empty()) {
            auto& frame = stack.back();
            State* node = frame.node;
            if (frame.next == 0) {
                if (node->_mode == Composition::Parallel) {
                    if (node->_children.size() < 2)
                        return {ValidationError::TooFewRegions, node};
                } else if (node->_mode == Composition::Exclusive) {
                    if (!node->_children.empty() && !node->_initial)
                        return {ValidationError::MissingInitial, node};
                } else
                    return {ValidationError::InvalidComposition, node};
                data->slots.emplace_back(node);
            }
            if (frame.next < node->_children.size()) {
                auto* child = node->_children[frame.next++];
                stack.push_back({child, 0, data->slots.size()});
            } else {
                data->slots[frame.index].end = data->slots.size();
                data->postorder.push_back(frame.index);
                stack.pop_back();
            }
        }
        _owner = std::move(data);
        for (std::size_t i = 0; i < _owner->slots.size(); ++i) {
            auto* node = _owner->slots[i].node;
            node->_index = i;
            node->_runtime = _owner.get();
        }
        return {ValidationError::None, nullptr};
    }

    // Returns this state's mutable parent, or null for the root.
    State* parent() noexcept { return _parent; }

    // Returns this state's immutable parent, or null for the root.
    const State* parent() const noexcept { return _parent; }

    // Reports whether this state is active in the current configuration.
    bool is_active() const noexcept { return _runtime && slot().current.active; }

    // Returns the active child of an exclusive state, or null for other states.
    const State* active_child() const noexcept {
        return is_active() ? slot().current.child : nullptr;
    }

    // Visits each active leaf contained by this state.
    template<class Visitor>
    void for_each_active_leaf(Visitor&& visit) const {
        if (!is_active())
            return;
        for (auto i = _index; i < slot().end; ++i) {
            const auto& s = _runtime->slots[i];
            if (s.current.active && s.node->_children.empty())
                visit(static_cast<const State&>(*s.node));
        }
    }

    // Clears saved history for this state or for its complete subtree.
    bool clear_history(HistoryScope scope = HistoryScope::ThisState) noexcept {
        if (!_runtime || _runtime->busy ||
            (scope != HistoryScope::ThisState && scope != HistoryScope::Subtree))
            return false;
        const auto end = scope == HistoryScope::ThisState ? _index + 1 : slot().end;
        for (auto i = _index; i < end; ++i)
            _runtime->slots[i].history = nullptr;
        return true;
    }

    // Starts the prepared state tree with the requested entry mode.
    bool start(HistoryEntry entry = HistoryEntry::Initial) noexcept {
        if (!_owner || _owner->busy || is_active() || !valid_entry(entry))
            return false;
        Busy guard{*_owner};
        reset_plan();
        enter_branch(*this, *this, entry);
        publish();
        return true;
    }

    // Stops the prepared state tree and exits its active configuration.
    bool stop() noexcept {
        if (!_owner || _owner->busy || !is_active())
            return false;
        Busy guard{*_owner};
        reset_plan();
        for (auto& s : _owner->slots) {
            if (s.current.active)
                s.exit();
        }
        run_exits();
        publish();
        return true;
    }

    // Dispatches an event and applies its validated transition, if accepted.
    DispatchResult dispatch(const Event& event) noexcept {
        if (!_owner || _owner->busy || !is_active())
            return DispatchResult::InactiveOrBusy;
        Busy guard{*_owner};
        reset_plan();
        bool transitions = false;
        // Each child reports acceptance to its parent, never to its siblings.
        for (auto i : _owner->postorder) {
            auto& s = _owner->slots[i];
            if (!s.current.active)
                continue;
            if (!s.consumed) {
                s.decision = s.node->handle(event);
                s.consumed = s.decision._accepted;
                transitions |= s.decision._target != nullptr;
            }
            if (s.consumed && s.node->_parent)
                s.node->_parent->slot().consumed = true;
        }
        if (!slot().consumed)
            return DispatchResult::Unhandled;
        if (transitions) {
            for (auto& s : _owner->slots) {
                if (s.decision._target && !s.node->find_boundary())
                    return DispatchResult::InvalidTransition;
            }
            for (auto& s : _owner->slots) {
                if (s.decision._target && !s.node->plan_transition())
                    return DispatchResult::Conflict;
            }
            run_exits();
        }
        for (auto& s : _owner->slots) {
            if (s.decision._target)
                s.node->on_transition(event, *s.decision._target);
            else if (s.decision._accepted)
                s.node->on_handled(event);
        }
        if (!transitions)
            return DispatchResult::Handled;
        publish();
        return DispatchResult::Transitioned;
    }

protected:
    // Handles an event without accepting it by default.
    virtual Reaction handle(const Event&) const noexcept { return Reaction::unhandled(); }

    // Runs application logic after this state becomes active.
    virtual void on_entry() noexcept {}

    // Runs application logic after this state becomes inactive.
    virtual void on_exit() noexcept {}

    // Runs application logic when this state consumes an event.
    virtual void on_handled(const Event&) noexcept {}

    // Runs application logic when this state initiates a transition.
    virtual void on_transition(const Event&, const State&) noexcept {}

private:
    // Stores the selected child and active status for one state slot.
    struct Configuration {
        // Identifies the active child of an exclusive state.
        State* child = nullptr;

        // Reports whether this state is active.
        bool active = false;
    };

    // Stores the mutable runtime state associated with one tree node.
    struct Slot {
        // Constructs a slot for the supplied tree node.
        explicit Slot(State* state) : node(state) {}

        // Points to the tree node represented by this slot.
        State* node;

        // Stores the exclusive end of this node's subtree in preorder.
        std::size_t end = 0; // Exclusive end of this subtree in preorder.

        // Stores the currently published configuration.
        Configuration current;

        // An exclusive node saves its child. A parallel node saves itself as a validity marker.
        // Stores the retained child or parallel-region history marker.
        State* history = nullptr;

        // Stages the configuration to publish after dispatch.
        Configuration next;

        // Stages the history marker used when entering.
        State* staged_history = nullptr;

        // Records the transition boundary selected for this slot.
        State* boundary = nullptr;

        // Stores the reaction selected for this slot.
        Reaction decision = Reaction::unhandled();

        // Stores the history entry mode selected when entering.
        HistoryEntry entry = HistoryEntry::Initial;

        // Reports whether this slot has consumed the event.
        bool consumed = false;

        // Reports whether this slot is staged for entry.
        bool entering = false;

        // Reports whether this slot is staged for exit.
        bool exiting = false;

        // Stages this slot and any retained history for exit.
        void exit() noexcept {
            exiting = true;
            if (!node->_children.empty())
                staged_history = current.child ? current.child : node;
            next = {};
        }
    };

    // Owns the runtime storage shared by a prepared state tree.
    struct Runtime {
        // Stores one slot for every node in the prepared tree.
        std::vector<Slot> slots;

        // Stores slots in postorder for event dispatch.
        std::vector<std::size_t> postorder;

        // Prevents reentrant calls while callbacks or dispatch are active.
        bool busy = false;
    };

    // Sets the runtime busy flag and clears it automatically on scope exit.
    struct Busy {
        // References the runtime guarded from reentrant calls.
        Runtime& data;

        // Marks the runtime busy.
        explicit Busy(Runtime& runtime) noexcept : data(runtime) { data.busy = true; }

        // Marks the runtime available again.
        ~Busy() { data.busy = false; }
    };

    // Returns the runtime slot for this state.
    Slot& slot() noexcept { return _runtime->slots[_index]; }

    // Returns the immutable runtime slot for this state.
    const Slot& slot() const noexcept { return _runtime->slots[_index]; }

    // Reports whether another state belongs to this state's subtree.
    bool contains(const State& other) const noexcept {
        return _index <= other._index && other._index < slot().end;
    }

    // Reports whether a history entry mode is valid for this state.
    bool valid_entry(HistoryEntry mode) const noexcept {
        return mode == HistoryEntry::Initial ||
               (!_children.empty() &&
                (mode == HistoryEntry::Shallow || mode == HistoryEntry::Deep));
    }

    // Resets staged planning state before each dispatch or lifecycle operation.
    void reset_plan() noexcept {
        for (auto& s : _owner->slots) {
            s.next = s.current;
            s.staged_history = s.history;
            s.decision = Reaction::unhandled();
            s.consumed = s.entering = s.exiting = false;
            s.entry = HistoryEntry::Initial;
        }
    }

    // The boundary is retained. External transitions start at the source's parent
    // and skip the target itself so that ancestor and self targets reenter.
    // Finds and validates the boundary for this state slot's transition.
    bool find_boundary() noexcept {
        auto& s = slot();
        const auto& target = *s.decision._target;
        if (target._runtime != _runtime || !target.valid_entry(s.decision._entry))
            return false;
        if (s.decision._kind == TransitionKind::Local) {
            s.boundary = this;
            return _mode == Composition::Exclusive && &target != this && contains(target);
        }
        if (s.decision._kind != TransitionKind::External)
            return false;
        State* branch = this;
        for (auto* p = _parent; p; p = p->_parent) {
            if (p != &target && p->contains(target)) {
                if (p->_mode == Composition::Parallel && !branch->contains(target))
                    return false;
                s.boundary = p;
                return true;
            }
            branch = p;
        }
        s.boundary = nullptr;
        return true;
    }

    // Plans a validated transition into the transition target.
    bool plan_transition() noexcept {
        const auto& s = slot();
        auto* boundary = s.boundary;
        auto* target = _runtime->slots[s.decision._target->_index].node;
        auto* incoming = target;
        while (incoming->_parent != boundary)
            incoming = incoming->_parent;

        // A retained AND node replaces just the one region. For a retained OR
        // node the outgoing and incoming children can be different.
        auto* outgoing = incoming;
        if (boundary && boundary->_mode == Composition::Exclusive) {
            outgoing = boundary->slot().current.child;
            boundary->slot().next.child = incoming;
        }
        for (auto i = outgoing->_index; i < outgoing->slot().end; ++i) {
            auto& old = _runtime->slots[i];
            if (!old.current.active)
                continue;
            if (old.exiting || (old.node != this && old.decision._accepted))
                return false;
            old.exit();
        }
        enter_branch(*incoming, *target, s.decision._entry);
        return true;
    }

    // Preselect the explicit path, then fill defaults or history top-down.
    // A preorder scan skips inactive branches and uses no recursive calls.
    // Stages the entry path and selected history restoration.
    void enter_branch(State& incoming, State& target, HistoryEntry mode) noexcept {
        for (auto* node = &target; node != &incoming; node = node->_parent) {
            auto* p = node->_parent;
            if (p->_mode == Composition::Exclusive)
                p->slot().next.child = node;
        }
        incoming.slot().entering = true;
        for (auto i = incoming._index; i < incoming.slot().end; ++i) {
            auto& s = _runtime->slots[i];
            if (!s.entering)
                continue;
            s.next.active = true;
            if (s.node->_children.empty())
                continue;
            if (s.node == &target)
                s.entry = mode;
            const bool restore = s.entry != HistoryEntry::Initial && s.staged_history;
            const auto descend = restore && s.entry == HistoryEntry::Deep ? HistoryEntry::Deep
                                                                          : HistoryEntry::Initial;
            if (s.node->_mode == Composition::Exclusive && !s.next.child)
                s.next.child = restore ? s.staged_history : s.node->_initial;
            for (auto* child : s.node->_children) {
                if (!s.next.child || s.next.child == child) {
                    child->slot().entering = true;
                    child->slot().entry = descend;
                }
            }
        }
    }

    // Runs exit callbacks for all states staged to exit.
    void run_exits() noexcept {
        const auto& slots = _owner->slots;
        for (auto it = slots.rbegin(); it != slots.rend(); ++it)
            if (it->exiting)
                it->node->on_exit();
    }

    // Publishes staged configuration and history, then runs entry callbacks.
    void publish() noexcept {
        for (auto& s : _owner->slots) {
            s.history = s.staged_history;
            s.current = s.next;
        }
        for (const auto& s : _owner->slots)
            if (s.entering)
                s.node->on_entry();
    }

    // Stores the state-tree composition mode.
    Composition _mode;

    // Points to the direct parent state, or is null for the root.
    State* _parent = nullptr;

    // Points to the explicitly selected initial child.
    State* _initial = nullptr;

    // Stores direct child pointers in registration order.
    std::vector<State*> _children;

    // Stores this state's slot index in the prepared runtime.
    std::size_t _index = 0;

    // Points to shared runtime storage while this state is prepared.
    Runtime* _runtime = nullptr;

    // Owns runtime storage for a root state.
    std::unique_ptr<Runtime> _owner;
};

} // namespace hsm::tree
