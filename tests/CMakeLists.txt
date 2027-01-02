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

add_hsm_test_suite(tree_structure
    inactive_branch_must_validate
    invalid_options
    single_leaf
    invalid_links_and_freeze
    parallel_arity
    deep_and_wide
)

add_hsm_test_suite(tree_flat
    self_and_targetless
    reject_invalid_targets
    busy_during_callbacks
)

add_hsm_test_suite(tree_hierarchy
    external_target_is_ancestor
    local_target_inside_parallel
    parent_exit
    local_and_external
    nested_target_from_outside
)

add_hsm_test_suite(tree_parallel
    shutdown_snapshot_and_restart
    snapshot_and_order
    mixed_reactions_and_fallback
    conflicting_exit_is_atomic
    invalid_peer_cancels_step
    nested_regions
    paused_camera_with_storage
    guards_read_previous_configuration
)

add_hsm_test_suite(tree_history
    most_recent_exit_wins
    depth_and_clearing
    simultaneous_restore
    same_step_reentry
    failed_plan_preserves_saved_branch
)

add_hsm_test_suite(tree_broadcast
    queued_order
    overflow_and_cycle
)

add_hsm_test_suite(tree_qualification
    exhaustive_flat
    allocation_free_execution
)
