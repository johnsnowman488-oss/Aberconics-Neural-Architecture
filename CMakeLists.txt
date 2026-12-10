cmake_minimum_required(VERSION 3.16)
project(aberconics_neural_architecture LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(ana_memory src/ana_memory.cpp)
add_library(ana_relational src/ana_relational.cpp)
add_library(ana_neural src/ana_neural.cpp)
add_library(ana_semantic src/ana_semantic.cpp)
add_library(ana_world src/ana_world.cpp)
add_library(ana_hlg_context src/ana_hlg_context.cpp)
add_library(ana_hlg_derivation src/ana_hlg_derivation.cpp)
add_library(ana_task src/ana_task.cpp)
target_include_directories(ana_memory PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include> $<INSTALL_INTERFACE:include>)
target_include_directories(ana_relational PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include> $<INSTALL_INTERFACE:include>)
target_include_directories(ana_neural PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include> $<INSTALL_INTERFACE:include>)
target_include_directories(ana_semantic PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include> $<INSTALL_INTERFACE:include>)
target_include_directories(ana_world PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include> $<INSTALL_INTERFACE:include>)
target_include_directories(ana_hlg_context PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include> $<INSTALL_INTERFACE:include>)
target_link_libraries(ana_hlg_context PUBLIC ana_world)
target_compile_options(ana_hlg_context PRIVATE -Wall -Wextra -Wpedantic)
target_include_directories(ana_hlg_derivation PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include> $<INSTALL_INTERFACE:include>)
target_link_libraries(ana_hlg_derivation PUBLIC ana_hlg_context)
target_compile_options(ana_hlg_derivation PRIVATE -Wall -Wextra -Wpedantic)
target_include_directories(ana_task PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include> $<INSTALL_INTERFACE:include>)
target_link_libraries(ana_task PUBLIC ana_world)
target_link_libraries(ana_semantic PUBLIC ana_relational ana_neural)
foreach(target ana_memory ana_relational ana_neural ana_semantic ana_world ana_task)
  target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
endforeach()

enable_testing()
add_executable(ana_numerical_tests tests/numerical_tests.cpp)
target_link_libraries(ana_numerical_tests PRIVATE ana_memory)
add_test(NAME ANA_Stage_A COMMAND ana_numerical_tests A ${CMAKE_BINARY_DIR}/stage_a.csv)
add_test(NAME ANA_Stage_B COMMAND ana_numerical_tests B ${CMAKE_BINARY_DIR}/stage_b.csv)
add_executable(ana_extended_numerical_tests tests/extended_numerical_tests.cpp)
target_link_libraries(ana_extended_numerical_tests PRIVATE ana_memory)
add_test(NAME ANA_Stage_B2 COMMAND ana_extended_numerical_tests B2 ${CMAKE_BINARY_DIR}/stage_b2.csv)
add_test(NAME ANA_Stage_C COMMAND ana_extended_numerical_tests C ${CMAKE_BINARY_DIR}/stage_c.csv)
add_executable(ana_stage_d_dynamics tests/stage_d_dynamics.cpp)
target_link_libraries(ana_stage_d_dynamics PRIVATE ana_memory)
add_test(NAME ANA_Stage_D_Dynamics COMMAND ana_stage_d_dynamics ${CMAKE_BINARY_DIR}/stage_d_dynamics.csv)
add_executable(ana_stage_d_resources tests/stage_d_resources.cpp)
target_link_libraries(ana_stage_d_resources PRIVATE ana_memory)
add_test(NAME ANA_Stage_D_Resources COMMAND ana_stage_d_resources ${CMAKE_BINARY_DIR}/stage_d_resources.csv)
add_executable(ana_stage_d1 tests/stage_d1.cpp)
target_link_libraries(ana_stage_d1 PRIVATE ana_memory)
add_test(NAME ANA_Stage_D1_Spectral COMMAND ana_stage_d1 spectral ${CMAKE_BINARY_DIR}/stage_d1_spectral.csv)
add_test(NAME ANA_Stage_D1_Trajectory COMMAND ana_stage_d1 trajectory ${CMAKE_BINARY_DIR}/stage_d1_trajectory.csv)
add_test(NAME ANA_Stage_D1_Refinement COMMAND ana_stage_d1 refine ${CMAKE_BINARY_DIR}/stage_d1_refinement.csv)
add_executable(ana_soe_fit_tests tests/soe_fit_tests.cpp)
target_include_directories(ana_soe_fit_tests PRIVATE include)
add_test(NAME ANA_SOE_Fit COMMAND ana_soe_fit_tests ${CMAKE_BINARY_DIR}/soe_fit.csv)
add_executable(ana_negative_feedback_extended tests/negative_feedback_extended.cpp)
target_link_libraries(ana_negative_feedback_extended PRIVATE ana_memory)
add_test(NAME ANA_Negative_Feedback_Extended COMMAND ana_negative_feedback_extended ${CMAKE_BINARY_DIR}/negative_feedback_extended.csv)
add_executable(ana_negative_feedback_spectral tests/negative_feedback_spectral.cpp)
target_link_libraries(ana_negative_feedback_spectral PRIVATE ana_memory)
add_test(NAME ANA_Negative_Feedback_Spectral COMMAND ana_negative_feedback_spectral ${CMAKE_BINARY_DIR}/negative_feedback_spectral.csv)

add_executable(ana_relational_tests tests/relational_tests.cpp)
target_link_libraries(ana_relational_tests PRIVATE ana_relational)
add_test(NAME ANA_Relational_Contracts COMMAND ana_relational_tests)
add_executable(ana_neural_tests tests/neural_tests.cpp)
target_link_libraries(ana_neural_tests PRIVATE ana_neural)
add_test(NAME ANA_Neural_Contracts COMMAND ana_neural_tests)
add_executable(ana_semantic_encoding_tests tests/semantic_encoding_tests.cpp)
target_link_libraries(ana_semantic_encoding_tests PRIVATE ana_semantic)
add_test(NAME ANA_Semantic_Relation_Encoding COMMAND ana_semantic_encoding_tests)
add_executable(ana_semantic_projection_experiment tests/semantic_projection_experiment.cpp)
target_link_libraries(ana_semantic_projection_experiment PRIVATE ana_semantic)
add_test(NAME ANA_Semantic_Projection_Experiment COMMAND ana_semantic_projection_experiment ${CMAKE_BINARY_DIR}/ana_semantic_projection_experiment.csv)

add_executable(ana_world_model_tests tests/world_model_tests.cpp)
target_link_libraries(ana_world_model_tests PRIVATE ana_world)
add_test(NAME ANA_World_Model_Contracts COMMAND ana_world_model_tests)

# ANA-0.7 WP-17A: canonical evidence/assertion/revision references and lineage.
add_executable(ana_hlg_evidence_graph_tests tests/hlg_evidence_graph_tests.cpp)
target_link_libraries(ana_hlg_evidence_graph_tests PRIVATE ana_hlg_context)
add_test(NAME ANA_WP17A_Evidence_Graph COMMAND ana_hlg_evidence_graph_tests)
add_executable(ana_hlg_context_derivation_tests tests/hlg_context_derivation_tests.cpp)
target_link_libraries(ana_hlg_context_derivation_tests PRIVATE ana_hlg_derivation)
add_test(NAME ANA_WP17B_Context_Derivation COMMAND ana_hlg_context_derivation_tests)

add_executable(ana_task_contract_tests tests/task_contract_tests.cpp)
target_link_libraries(ana_task_contract_tests PRIVATE ana_task)
add_test(NAME ANA_Task_Evidence_Contracts COMMAND ana_task_contract_tests)

add_library(ana_temporal src/ana_temporal.cpp)
target_include_directories(ana_temporal PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include> $<INSTALL_INTERFACE:include>)
target_link_libraries(ana_temporal PUBLIC ana_memory)
target_compile_options(ana_temporal PRIVATE -Wall -Wextra -Wpedantic)
add_library(ana_orchestrator src/ana_orchestrator.cpp)
target_include_directories(ana_orchestrator PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include> $<INSTALL_INTERFACE:include>)
target_link_libraries(ana_orchestrator PUBLIC ana_temporal ana_relational ana_neural ana_semantic)
target_compile_options(ana_orchestrator PRIVATE -Wall -Wextra -Wpedantic)
add_executable(ana_runtime_tests tests/runtime_tests.cpp)
target_link_libraries(ana_runtime_tests PRIVATE ana_orchestrator)
add_test(NAME ANA_Runtime_Contracts COMMAND ana_runtime_tests)

add_library(ana_checkpoint src/ana_checkpoint.cpp)
target_include_directories(ana_checkpoint PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include> $<INSTALL_INTERFACE:include>)
target_link_libraries(ana_checkpoint PUBLIC ana_orchestrator)
target_compile_options(ana_checkpoint PRIVATE -Wall -Wextra -Wpedantic)

add_executable(ana_temporal_adapter_tests tests/temporal_adapter_tests.cpp)
target_link_libraries(ana_temporal_adapter_tests PRIVATE ana_temporal)
add_test(NAME ANA_SOE_Adapter_Regression COMMAND ana_temporal_adapter_tests)
target_link_libraries(ana_runtime_tests PRIVATE ana_checkpoint)
add_executable(ana_semantic_runtime_tests tests/semantic_runtime_tests.cpp)
target_link_libraries(ana_semantic_runtime_tests PRIVATE ana_checkpoint)
add_test(NAME ANA_Semantic_Aware_Runtime COMMAND ana_semantic_runtime_tests)

add_executable(ana_ablation_tests tests/ablation_tests.cpp)
target_link_libraries(ana_ablation_tests PRIVATE ana_orchestrator)
add_test(NAME ANA_Seven_Condition_Ablation COMMAND ana_ablation_tests)
add_executable(ana_resource_probe tests/resource_probe.cpp)
target_link_libraries(ana_resource_probe PRIVATE ana_temporal ana_relational)
install(TARGETS ana_memory ana_relational ana_neural ana_semantic ana_world ana_hlg_context ana_hlg_derivation ana_task ana_temporal ana_orchestrator ana_checkpoint
        EXPORT ANAArchitectureTargets
        ARCHIVE DESTINATION lib LIBRARY DESTINATION lib RUNTIME DESTINATION bin)
install(DIRECTORY include/ DESTINATION include)
install(EXPORT ANAArchitectureTargets NAMESPACE ANA:: DESTINATION lib/cmake/ANAArchitecture)

# Capture build provenance at configure time; "unknown" is rejected by RunContext::capture.
execute_process(COMMAND git rev-parse --verify HEAD
  WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
  OUTPUT_VARIABLE ANA_GIT_REVISION OUTPUT_STRIP_TRAILING_WHITESPACE
  ERROR_QUIET)
if(NOT ANA_GIT_REVISION)
  set(ANA_GIT_REVISION "unknown")
endif()
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE "unspecified")
endif()

# ANA-0.6 WP-09: embedded experiment runner and deterministic hand-fixture smoke.
add_library(ana_experiment_runner
  src/ana_experiment.cpp
  src/ana_experiment_config.cpp
  src/ana_experiment_environment.cpp)
target_include_directories(ana_experiment_runner PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>)
target_compile_options(ana_experiment_runner PRIVATE -Wall -Wextra -Wpedantic)
target_compile_definitions(ana_experiment_runner PRIVATE
  ANA_SOURCE_REVISION=\"${ANA_GIT_REVISION}\"
  ANA_BUILD_TYPE=\"${CMAKE_BUILD_TYPE}\"
  ANA_COMPILER_ID=\"${CMAKE_CXX_COMPILER_ID}\"
  ANA_COMPILER_VERSION=\"${CMAKE_CXX_COMPILER_VERSION}\"
  ANA_CMAKE_VERSION=\"${CMAKE_VERSION}\"
  ANA_PLATFORM=\"${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}\")

add_executable(ana_experiment_runner_tests tests/experiment_runner_tests.cpp)
target_link_libraries(ana_experiment_runner_tests PRIVATE ana_experiment_runner)
add_test(NAME ANA_Experiment_Runner_Lifecycle
  COMMAND ana_experiment_runner_tests ${CMAKE_BINARY_DIR}/experiment-runner-test)

add_executable(ana_experiment_smoke apps/ana_experiment_smoke.cpp)
target_link_libraries(ana_experiment_smoke PRIVATE ana_experiment_runner)
install(TARGETS ana_experiment_runner EXPORT ANAArchitectureTargets
  ARCHIVE DESTINATION lib LIBRARY DESTINATION lib RUNTIME DESTINATION bin)

# ANA-0.6 WP-10-C: deterministic F1-F3 task generators and independent oracle.
add_library(ana_task_generators src/ana_task_generators.cpp)
target_include_directories(ana_task_generators PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>)
target_link_libraries(ana_task_generators PUBLIC ana_task)
target_compile_options(ana_task_generators PRIVATE -Wall -Wextra -Wpedantic)

# ANA-0.6 WP-13: strict typed portable dataset/task/evidence/ground-truth codecs.
add_library(ana_portable src/ana_portable.cpp)
target_include_directories(ana_portable PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>)
target_link_libraries(ana_portable PUBLIC ana_task)
target_compile_options(ana_portable PRIVATE -Wall -Wextra -Wpedantic)
add_executable(ana_portable_codec_tests tests/portable_codec_tests.cpp)
target_link_libraries(ana_portable_codec_tests PRIVATE ana_portable ana_task_generators)
add_test(NAME ANA_Typed_Portable_Codecs COMMAND ana_portable_codec_tests)
install(TARGETS ana_portable EXPORT ANAArchitectureTargets
  ARCHIVE DESTINATION lib LIBRARY DESTINATION lib RUNTIME DESTINATION bin)
add_executable(ana_task_generator_tests tests/task_generator_tests.cpp)
target_link_libraries(ana_task_generator_tests PRIVATE ana_task_generators)
add_test(NAME ANA_Task_Generators_Oracle COMMAND ana_task_generator_tests)
install(TARGETS ana_task_generators EXPORT ANAArchitectureTargets
  ARCHIVE DESTINATION lib LIBRARY DESTINATION lib RUNTIME DESTINATION bin)

# ANA-0.7 WP-21: deterministic developmental curriculum manifest and retention metrics.
add_library(ana_curriculum src/ana_curriculum.cpp)
target_include_directories(ana_curriculum PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>)
target_link_libraries(ana_curriculum PUBLIC ana_task)
target_compile_options(ana_curriculum PRIVATE -Wall -Wextra -Wpedantic)
install(TARGETS ana_curriculum EXPORT ANAArchitectureTargets
  ARCHIVE DESTINATION lib LIBRARY DESTINATION lib RUNTIME DESTINATION bin)
add_executable(ana_developmental_curriculum_tests tests/developmental_curriculum_tests.cpp)
target_link_libraries(ana_developmental_curriculum_tests PRIVATE ana_curriculum ana_task_generators)
add_test(NAME ANA_WP21_Curriculum_Readiness COMMAND ana_developmental_curriculum_tests)
add_executable(ana_wp21_structural_transfer_tests tests/wp21_structural_transfer_tests.cpp)
target_link_libraries(ana_wp21_structural_transfer_tests PRIVATE ana_task_generators)
add_test(NAME ANA_WP21_Structural_Transfer COMMAND ana_wp21_structural_transfer_tests)
add_executable(ana_wp21_learning_disabled_sequence_tests tests/wp21_learning_disabled_sequence_tests.cpp)
target_link_libraries(ana_wp21_learning_disabled_sequence_tests PRIVATE
  ana_checkpoint ana_task_generators ana_semantic ana_curriculum)
add_test(NAME ANA_WP21_LearningDisabled_Sequence COMMAND ana_wp21_learning_disabled_sequence_tests)

# ANA-0.6 WP-10-D: combined temporal-relational-revision F4 generator and oracle.
add_executable(ana_task_f4_generator_tests tests/task_f4_generator_tests.cpp)
target_link_libraries(ana_task_f4_generator_tests PRIVATE ana_task_generators)
add_test(NAME ANA_Task_F4_Combined_Oracle COMMAND ana_task_f4_generator_tests)

# ANA-0.6 integrated WP-11/WP-12/WP-13 protocol layer.
add_library(ana_protocol src/ana_protocol.cpp)

# ANA-0.7 WP-18A: append-only experience identity, prediction barrier and learner projection.
add_library(ana_experience src/ana_experience.cpp)
target_include_directories(ana_experience PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>)
target_link_libraries(ana_experience PUBLIC ana_protocol)
target_compile_options(ana_experience PRIVATE -Wall -Wextra -Wpedantic)
add_executable(ana_experience_lifecycle_tests tests/experience_lifecycle_tests.cpp)
target_link_libraries(ana_experience_lifecycle_tests PRIVATE ana_experience ana_task_generators)
add_test(NAME ANA_WP18A_Experience_Lifecycle COMMAND ana_experience_lifecycle_tests)

# ANA-0.7 WP-16: exact, immutable SOE state snapshots and content-addressed references.
add_library(ana_history src/ana_history.cpp)
target_include_directories(ana_history PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>)
target_link_libraries(ana_history PUBLIC ana_temporal ana_protocol ana_experience ana_orchestrator)
target_compile_options(ana_history PRIVATE -Wall -Wextra -Wpedantic)
add_executable(ana_history_snapshot_tests tests/history_snapshot_tests.cpp)
target_link_libraries(ana_history_snapshot_tests PRIVATE ana_history)
add_test(NAME ANA_WP16_Exact_SOE_Snapshots COMMAND ana_history_snapshot_tests)
target_link_libraries(ana_runtime_tests PRIVATE ana_history)
target_link_libraries(ana_checkpoint PUBLIC ana_history)
install(TARGETS ana_history EXPORT ANAArchitectureTargets
  ARCHIVE DESTINATION lib LIBRARY DESTINATION lib RUNTIME DESTINATION bin)
install(TARGETS ana_experience EXPORT ANAArchitectureTargets
  ARCHIVE DESTINATION lib LIBRARY DESTINATION lib RUNTIME DESTINATION bin)

# ANA-0.7 WP-18B: append-only binding of WP-16/WP-17 references to committed experiences.
add_library(ana_experience_integration src/ana_experience_integration.cpp)
target_include_directories(ana_experience_integration PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>)
target_link_libraries(ana_experience_integration PUBLIC ana_experience ana_history ana_hlg_derivation)
target_compile_options(ana_experience_integration PRIVATE -Wall -Wextra -Wpedantic)
add_executable(ana_experience_integration_tests tests/experience_integration_tests.cpp)
target_link_libraries(ana_experience_integration_tests PRIVATE
  ana_experience_integration ana_task_generators)
add_test(NAME ANA_WP18B_Experience_Integration COMMAND ana_experience_integration_tests)

add_executable(ana_wp21_experience_lifecycle_tests tests/wp21_experience_lifecycle_tests.cpp)
target_link_libraries(ana_wp21_experience_lifecycle_tests PRIVATE ana_experience_integration ana_task_generators)
add_test(NAME ANA_WP21_Experience_Lifecycle COMMAND ana_wp21_experience_lifecycle_tests)
install(TARGETS ana_experience_integration EXPORT ANAArchitectureTargets
  ARCHIVE DESTINATION lib LIBRARY DESTINATION lib RUNTIME DESTINATION bin)
target_include_directories(ana_protocol PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>)
target_link_libraries(ana_protocol PUBLIC ana_task ana_portable)
target_link_libraries(ana_runtime_tests PRIVATE ana_protocol)
target_link_libraries(ana_checkpoint PUBLIC ana_protocol)
target_sources(ana_experiment_runner PRIVATE src/ana_experiment_scheduler.cpp)
target_link_libraries(ana_experiment_runner PUBLIC
  ana_checkpoint ana_task_generators ana_portable ana_protocol)

# ANA-0.7 WP-20: immutable SHA-256 developmental checkpoint manifests and payload store.
add_executable(ana_developmental_checkpoint_tests tests/developmental_checkpoint_tests.cpp)
target_link_libraries(ana_developmental_checkpoint_tests PRIVATE ana_checkpoint ana_protocol ana_history ana_experience_integration ana_task_generators)
add_test(NAME ANA_WP20_Developmental_Checkpoint_Store COMMAND ana_developmental_checkpoint_tests ${CMAKE_BINARY_DIR}/wp20-checkpoint-test)

# ANA-0.7 WP-19B: bounded trainable task-output readout and isolated candidate checkpoint; C++17 regression gate; verify bounded update receipt schema, batch limits and final docs head.
# WP-19B: isolated readout updates, live WP-18 selection and frozen Validation receipts (one pass, no parameter mutation; correctness remains diagnostic).
add_library(ana_learning src/ana_learning.cpp src/ana_learning_selection.cpp src/ana_learning_validation.cpp)
target_include_directories(ana_learning PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>)
target_link_libraries(ana_learning PUBLIC ana_checkpoint ana_neural ana_experience ana_experience_integration ana_curriculum ana_portable ana_protocol)
target_compile_options(ana_learning PRIVATE -Wall -Wextra -Wpedantic)
install(TARGETS ana_learning EXPORT ANAArchitectureTargets
  ARCHIVE DESTINATION lib LIBRARY DESTINATION lib RUNTIME DESTINATION bin)
add_executable(ana_wp19b_readout_checkpoint_tests tests/wp19b_readout_checkpoint_tests.cpp)
target_link_libraries(ana_wp19b_readout_checkpoint_tests PRIVATE ana_learning)
add_test(NAME ANA_WP19B_Readout_Update_Checkpoint
  COMMAND ana_wp19b_readout_checkpoint_tests ${CMAKE_BINARY_DIR}/wp19b-readout-checkpoint-test)
add_executable(ana_wp19b_live_selector_tests tests/wp19b_live_selector_tests.cpp)
target_link_libraries(ana_wp19b_live_selector_tests PRIVATE ana_learning ana_task_generators)
add_test(NAME ANA_WP19B_Live_Development_Selector COMMAND ana_wp19b_live_selector_tests ${CMAKE_BINARY_DIR}/wp19b-live-selector-test)
add_executable(ana_experiment_checkpoint_tests tests/experiment_checkpoint_tests.cpp)
target_link_libraries(ana_experiment_checkpoint_tests PRIVATE ana_experiment_runner)
add_test(NAME ANA_WP20_Production_Scheduler_Continuation
  COMMAND ana_experiment_checkpoint_tests ${CMAKE_BINARY_DIR}/wp20-scheduler-test)
target_compile_options(ana_protocol PRIVATE -Wall -Wextra -Wpedantic)
add_executable(ana_protocol_layer_tests tests/protocol_layer_tests.cpp)
target_link_libraries(ana_protocol_layer_tests PRIVATE ana_protocol ana_task_generators)
add_test(NAME ANA_Protocol_WP11_WP12_WP13 COMMAND ana_protocol_layer_tests ${CMAKE_BINARY_DIR}/protocol-test-output)
install(TARGETS ana_protocol EXPORT ANAArchitectureTargets
  ARCHIVE DESTINATION lib LIBRARY DESTINATION lib RUNTIME DESTINATION bin)


# ANA-0.6 WP-14: isolated, task-family and registered-condition resource campaign.
# WP-14 smoke accounting is intentionally kept separate from the larger manual scaling profile.
# The full dispatch executes orthogonal one-factor sweeps in isolated processes.
find_package(Threads REQUIRED)
add_executable(ana_resource_campaign tests/resource_campaign.cpp)
target_link_libraries(ana_resource_campaign PRIVATE
  ana_task_generators ana_protocol ana_temporal ana_relational ana_neural ana_portable Threads::Threads)
add_test(NAME ANA_Resource_Campaign_Smoke
  COMMAND ana_resource_campaign f4_combined full_learning_disabled_ana baseline small
          ${CMAKE_BINARY_DIR}/ana-resource-smoke.csv)
