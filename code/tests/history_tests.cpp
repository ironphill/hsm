// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#include "branching_model.hpp"
#include "test_support.hpp"

#include "hsm/history.hpp"

#include <cstddef>

namespace {

using hsm::HistoryEntry;
using hsm::HistoryScope;
using hsm_test::branching::Id;
using hsm_test::branching::nodes;

void defaults_and_fallback()
{
    const hsm::History history{nodes};
    HSM_CHECK(history.valid());
    HSM_CHECK(history.topology().root() == Id::Root);
    HSM_CHECK(history.resolve(Id::Online, HistoryEntry::Initial) == Id::Idle);
    HSM_CHECK(history.resolve(Id::Online, HistoryEntry::Initial, Id::Paused) == Id::Idle);
    for (const auto entry : {HistoryEntry::Shallow, HistoryEntry::Deep}) {
        HSM_CHECK(history.resolve(Id::Online, entry) == Id::Idle);
        HSM_CHECK(history.resolve(Id::Online, entry, Id::Paused) == Id::Paused);
        HSM_CHECK(history.resolve(Id::Online, entry, Id::Session) == Id::Recording);
    }
}

void shallow_and_deep_entry()
{
    hsm::History history{nodes};
    HSM_CHECK(history.record_exits(Id::Paused, Id::Root));
    HSM_CHECK(history.resolve(Id::Online, HistoryEntry::Initial) == Id::Idle);
    HSM_CHECK(history.resolve(Id::Online, HistoryEntry::Shallow) == Id::Recording);
    HSM_CHECK(history.resolve(Id::Online, HistoryEntry::Deep) == Id::Paused);
    HSM_CHECK(history.resolve(Id::Online, HistoryEntry::Deep, Id::Idle) == Id::Paused);
}

void retained_composite_preserves_history()
{
    hsm::History history{nodes};
    HSM_CHECK(history.record_exits(Id::Paused, Id::Online));
    HSM_CHECK(history.resolve(Id::Session, HistoryEntry::Deep) == Id::Paused);
    HSM_CHECK(history.resolve(Id::Online, HistoryEntry::Deep) == Id::Idle);

    HSM_CHECK(history.record_exits(Id::Recording, Id::Session));
    HSM_CHECK(history.record_exits(Id::Recording, Id::Recording));
    HSM_CHECK(history.resolve(Id::Session, HistoryEntry::Deep) == Id::Paused);
    HSM_CHECK(history.resolve(Id::Online, HistoryEntry::Deep) == Id::Idle);
}

void latest_exit_replaces_old_branch()
{
    hsm::History history{nodes};
    HSM_CHECK(history.record_exits(Id::Paused, Id::Root));
    HSM_CHECK(history.resolve(Id::Online, HistoryEntry::Deep) == Id::Paused);
    HSM_CHECK(history.record_exits(Id::Idle, Id::Root));
    HSM_CHECK(history.resolve(Id::Online, HistoryEntry::Shallow) == Id::Idle);
    HSM_CHECK(history.resolve(Id::Online, HistoryEntry::Deep) == Id::Idle);
    HSM_CHECK(history.resolve(Id::Session, HistoryEntry::Deep) == Id::Paused);

    HSM_CHECK(history.record_exits(Id::Recording, Id::Root));
    HSM_CHECK(history.resolve(Id::Online, HistoryEntry::Deep) == Id::Recording);
}

void clear_one_slot()
{
    hsm::History history{nodes};
    HSM_CHECK(history.record_exits(Id::Paused, Id::Root));
    HSM_CHECK(history.clear(Id::Online));
    HSM_CHECK(history.resolve(Id::Online, HistoryEntry::Deep) == Id::Idle);
    HSM_CHECK(history.resolve(Id::Session, HistoryEntry::Deep) == Id::Paused);
}

void clear_subtree()
{
    hsm::History history{nodes};
    HSM_CHECK(history.record_exits(Id::Paused, Id::Root));
    HSM_CHECK(history.record_exits(Id::Service, Id::Root));
    HSM_CHECK(history.clear(Id::Online, HistoryScope::Subtree));
    HSM_CHECK(history.resolve(Id::Online, HistoryEntry::Deep) == Id::Idle);
    HSM_CHECK(history.resolve(Id::Session, HistoryEntry::Deep) == Id::Recording);
    HSM_CHECK(history.resolve(Id::Offline, HistoryEntry::Deep) == Id::Service);
}

void invalid_requests_preserve_history()
{
    hsm::History history{nodes};
    HSM_CHECK(history.record_exits(Id::Paused, Id::Root));
    HSM_CHECK(!history.record_exits(Id::Session));
    HSM_CHECK(!history.record_exits(Id::Count));
    HSM_CHECK(!history.record_exits(Id::Recording, Id::Offline));
    HSM_CHECK(!history.record_exits(Id::Recording, Id::Count));
    HSM_CHECK(!history.resolve(Id::Count, HistoryEntry::Deep));
    HSM_CHECK(!history.resolve(Id::Online, HistoryEntry::Deep, Id::Online));
    HSM_CHECK(!history.resolve(Id::Online, HistoryEntry::Deep, Id::Service));
    HSM_CHECK(!history.resolve(Id::Online, HistoryEntry::Deep, Id::Count));
    HSM_CHECK(!history.clear(Id::Count, HistoryScope::Subtree));
    HSM_CHECK(history.resolve(Id::Online, HistoryEntry::Deep) == Id::Paused);
    HSM_CHECK(history.resolve(Id::Session, HistoryEntry::Deep) == Id::Paused);
}

void root_exit_records_history()
{
    hsm::History history{nodes};
    HSM_CHECK(history.record_exits(Id::Paused));
    HSM_CHECK(history.resolve(Id::Root, HistoryEntry::Shallow) == Id::Idle);
    HSM_CHECK(history.resolve(Id::Root, HistoryEntry::Deep) == Id::Paused);

    HSM_CHECK(history.record_exits(Id::Service, Id::Root));
    HSM_CHECK(history.resolve(Id::Root, HistoryEntry::Deep) == Id::Paused);
    HSM_CHECK(history.resolve(Id::Offline, HistoryEntry::Deep) == Id::Service);
}

void invalid_topology_rejects_operations()
{
    auto malformed = nodes;
    malformed[static_cast<std::size_t>(Id::Paused)].parent.reset();
    hsm::History history{malformed};
    HSM_CHECK(!history.valid());
    HSM_CHECK(!history.record_exits(Id::Paused));
    HSM_CHECK(!history.resolve(Id::Online, HistoryEntry::Initial));
    HSM_CHECK(!history.resolve(Id::Online, HistoryEntry::Deep));
    HSM_CHECK(!history.clear(Id::Online, HistoryScope::Subtree));
}

} // namespace

int main(int argc, char** argv)
{
    return hsm_test::run(argc, argv, {
        HSM_TEST_CASE(defaults_and_fallback),
        HSM_TEST_CASE(shallow_and_deep_entry),
        HSM_TEST_CASE(retained_composite_preserves_history),
        HSM_TEST_CASE(latest_exit_replaces_old_branch),
        HSM_TEST_CASE(clear_one_slot),
        HSM_TEST_CASE(clear_subtree),
        HSM_TEST_CASE(invalid_requests_preserve_history),
        HSM_TEST_CASE(root_exit_records_history),
        HSM_TEST_CASE(invalid_topology_rejects_operations)
    });
}
