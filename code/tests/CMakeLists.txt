# Copyright (c) 2026 Felix Tsipis
# SPDX-License-Identifier: MIT

function(add_hsm_test_suite suite)
    set(target hsm_test_${suite})
    add_executable(${target} ${suite}_tests.cpp)
    target_link_libraries(${target} PRIVATE hsm::hsm)

    foreach(test_case IN LISTS ARGN)
        set(test_name hsm.${suite}.${test_case})
        add_test(NAME ${test_name} COMMAND ${target} ${test_case})
        set_tests_properties(${test_name} PROPERTIES LABELS hsm-unit TIMEOUT 10)
    endforeach()
endfunction()

add_hsm_test_suite(event_result
    unhandled_default
    handled_has_no_target
    transition_metadata
)

add_hsm_test_suite(topology
    root_and_default_leaves
    ancestry_and_invalid_ids
    external_boundaries
    single_state_tree
    reject_multiple_roots
    reject_missing_root
    reject_bad_parent
    reject_bad_default_child
    reject_composite_without_default
    reject_disconnected_cycle
)

add_hsm_test_suite(flat_machine
    registry_uses_live_references
    start_stop_and_restart
    invalid_initial_ids
    handled_and_unhandled_events
    external_transition_order
    external_self_transition
    invalid_transitions_are_rejected
    reentrant_operations_are_rejected
)

add_hsm_test_suite(hierarchical_machine
    start_stop_and_restart
    rejects_invalid_model
    rejects_incomplete_registry
    leaf_can_handle_without_bubbling
    unhandled_event_bubbles_to_root
    parent_transition_exits_active_branch
    composite_target_enters_default_child
    sibling_transition_retains_common_parent
    external_self_transition
    external_composite_to_descendant
    local_transition_retains_declaring_composite
    local_transition_enters_nested_defaults
    invalid_local_transitions_are_rejected
    invalid_transition_preserves_active_path
    root_transition_reenters_root
    history_entry_restores_requested_depth
    history_entry_rejects_leaf_target
    shutdown_records_history
    reentrant_operations_are_rejected
)

add_hsm_test_suite(history
    defaults_and_fallback
    shallow_and_deep_entry
    retained_composite_preserves_history
    latest_exit_replaces_old_branch
    clear_one_slot
    clear_subtree
    invalid_requests_preserve_history
    root_exit_records_history
    invalid_topology_rejects_operations
)

add_hsm_test_suite(orthogonal_product
    start_stop_and_publication
    all_regions_read_one_snapshot
    one_region_changes
    consumed_without_transition
    unhandled_event_leaves_configuration_unchanged
    transition_metadata_and_implicit_handled
    optional_callbacks
    history_falls_back_to_defaults
    history_restores_full_tuple
    clear_history_preserves_active_configuration
    reentrant_operations_are_rejected
    three_regions_allow_repeated_state_types
)
