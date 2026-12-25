// Copyright (c) 2026 Felix Tsipis
// SPDX-License-Identifier: MIT

#include "branching_model.hpp"
#include "test_support.hpp"

#include <array>
#include <cstddef>
#include <optional>

namespace {

using hsm_test::branching::Id;
using hsm_test::branching::Model;
using hsm_test::branching::Node;
using hsm_test::branching::nodes;

template<std::size_t N>
void check_invalid_model(const hsm::Topology<Id, N>& model)
{
    HSM_CHECK(!model.valid());
    HSM_CHECK(!model.root());
    HSM_CHECK(!model.parent(Id::Root));
    HSM_CHECK(!model.initial_child(Id::Root));
    HSM_CHECK(!model.initial_leaf(Id::Root));
    HSM_CHECK(!model.within(Id::Root, Id::Root));
    HSM_CHECK(!model.external_boundary(Id::Root, Id::Root));
}

void root_and_default_leaves()
{
    const Model model{nodes};
    HSM_CHECK(model.valid());
    HSM_CHECK(model.root() == Id::Root);
    HSM_CHECK(!model.parent(Id::Root));
    HSM_CHECK(model.parent(Id::Paused) == Id::Session);
    HSM_CHECK(model.parent(Id::Service) == Id::Offline);
    HSM_CHECK(model.initial_child(Id::Root) == Id::Online);
    HSM_CHECK(model.initial_child(Id::Session) == Id::Recording);
    HSM_CHECK(!model.initial_child(Id::Paused));
    HSM_CHECK(model.initial_leaf(Id::Root) == Id::Idle);
    HSM_CHECK(model.initial_leaf(Id::Session) == Id::Recording);
    HSM_CHECK(model.initial_leaf(Id::Offline) == Id::Standby);
    HSM_CHECK(model.initial_leaf(Id::Service) == Id::Service);
}

void ancestry_and_invalid_ids()
{
    const Model model{nodes};
    const auto negative = static_cast<Id>(-1);
    HSM_CHECK(Model::contains(Id::Root));
    HSM_CHECK(Model::contains(Id::Service));
    HSM_CHECK(model.within(Id::Paused, Id::Paused));
    HSM_CHECK(model.within(Id::Paused, Id::Online));
    HSM_CHECK(model.within(Id::Paused, Id::Root));
    HSM_CHECK(!model.within(Id::Online, Id::Paused));
    HSM_CHECK(!model.within(Id::Paused, Id::Offline));
    for (const Id invalid : {negative, Id::Count}) {
        HSM_CHECK(!Model::contains(invalid));
        HSM_CHECK(!model.parent(invalid));
        HSM_CHECK(!model.initial_child(invalid));
        HSM_CHECK(!model.initial_leaf(invalid));
        HSM_CHECK(!model.within(Id::Paused, invalid));
        HSM_CHECK(!model.within(invalid, Id::Root));
    }
}

void external_boundaries()
{
    const Model model{nodes};
    HSM_CHECK(model.external_boundary(Id::Recording, Id::Paused) == Id::Session);
    HSM_CHECK(model.external_boundary(Id::Paused, Id::Service) == Id::Root);
    HSM_CHECK(model.external_boundary(Id::Service, Id::Paused) == Id::Root);
    HSM_CHECK(model.external_boundary(Id::Session, Id::Paused) == Id::Online);
    HSM_CHECK(model.external_boundary(Id::Paused, Id::Session) == Id::Online);
    HSM_CHECK(model.external_boundary(Id::Paused, Id::Paused) == Id::Session);
    HSM_CHECK(model.external_boundary(Id::Session, Id::Session) == Id::Online);
    HSM_CHECK(!model.external_boundary(Id::Root, Id::Paused));
    HSM_CHECK(!model.external_boundary(Id::Paused, Id::Root));
}

void single_state_tree()
{
    const hsm::Topology model{std::array{Node{}}};
    HSM_CHECK(model.valid());
    HSM_CHECK(model.root() == Id::Root);
    HSM_CHECK(model.initial_leaf(Id::Root) == Id::Root);
    HSM_CHECK(model.within(Id::Root, Id::Root));
    HSM_CHECK(!model.parent(Id::Root));
    HSM_CHECK(!model.initial_child(Id::Root));
    HSM_CHECK(!model.external_boundary(Id::Root, Id::Root));
}

void reject_multiple_roots()
{
    check_invalid_model(hsm::Topology{std::array{Node{}, Node{}}});
}

void reject_missing_root()
{
    const hsm::Topology model{std::array{Node{Id::Online, Id::Online}, Node{Id::Root, Id::Root}}};
    check_invalid_model(model);
}

void reject_bad_parent()
{
    auto malformed = nodes;
    for (const Id invalid : {static_cast<Id>(-1), Id::Count}) {
        malformed[static_cast<std::size_t>(Id::Paused)].parent = invalid;
        check_invalid_model(Model{malformed});
    }
}

void reject_bad_default_child()
{
    auto malformed = nodes;
    for (const Id invalid : {Id::Paused, Id::Service, Id::Count}) {
        malformed[static_cast<std::size_t>(Id::Online)].initial_child = invalid;
        check_invalid_model(Model{malformed});
    }
}

void reject_composite_without_default()
{
    auto malformed = nodes;
    malformed[static_cast<std::size_t>(Id::Session)].initial_child.reset();
    check_invalid_model(Model{malformed});
}

void reject_disconnected_cycle()
{
    const hsm::Topology model{std::array{Node{}, // Root is valid in isolation.
                                         Node{Id::Idle, Id::Idle}, Node{Id::Online, Id::Online}}};
    check_invalid_model(model);
}

} // namespace

int main(int argc, char** argv)
{
    return hsm_test::run(argc, argv,
                         {HSM_TEST_CASE(root_and_default_leaves),
                          HSM_TEST_CASE(ancestry_and_invalid_ids),
                          HSM_TEST_CASE(external_boundaries), HSM_TEST_CASE(single_state_tree),
                          HSM_TEST_CASE(reject_multiple_roots), HSM_TEST_CASE(reject_missing_root),
                          HSM_TEST_CASE(reject_bad_parent), HSM_TEST_CASE(reject_bad_default_child),
                          HSM_TEST_CASE(reject_composite_without_default),
                          HSM_TEST_CASE(reject_disconnected_cycle)});
}
