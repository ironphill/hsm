// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#include "test_support.hpp"

#include "hsm/event_result.hpp"

namespace {

enum class Id { First, Second };
using Reply = hsm::objects::EventResult<Id>;
using hsm::HistoryEntry;
using hsm::objects::Outcome;
using hsm::objects::TransitionKind;

void unhandled_default()
{
    for (const Reply reply : {Reply{}, Reply::unhandled()}) {
        HSM_CHECK(reply.outcome == Outcome::Unhandled);
        HSM_CHECK(!reply.target);
        HSM_CHECK(reply.kind == TransitionKind::External);
        HSM_CHECK(reply.entry == HistoryEntry::Initial);
    }
}

void handled_has_no_target()
{
    const auto reply = Reply::handled();
    HSM_CHECK(reply.outcome == Outcome::Handled);
    HSM_CHECK(!reply.target);
    HSM_CHECK(reply.kind == TransitionKind::External);
    HSM_CHECK(reply.entry == HistoryEntry::Initial);
}

void transition_metadata()
{
    const auto ordinary = Reply::go(Id::First);
    HSM_CHECK(ordinary.outcome == Outcome::Transition);
    HSM_CHECK(ordinary.target == Id::First);
    HSM_CHECK(ordinary.kind == TransitionKind::External);
    HSM_CHECK(ordinary.entry == HistoryEntry::Initial);

    const auto history = Reply::go(Id::Second, TransitionKind::Local, HistoryEntry::Deep);
    HSM_CHECK(history.outcome == Outcome::Transition);
    HSM_CHECK(history.target == Id::Second);
    HSM_CHECK(history.kind == TransitionKind::Local);
    HSM_CHECK(history.entry == HistoryEntry::Deep);
}

} // namespace

int main(int argc, char** argv)
{
    return hsm_test::run(argc, argv,
                         {HSM_TEST_CASE(unhandled_default), HSM_TEST_CASE(handled_has_no_target),
                          HSM_TEST_CASE(transition_metadata)});
}
