add_executable(test_linear_solvers
        solvers/test_linear_solvers.cpp
        solvers/test_linear_solvers_getters.cpp
        solvers/test_master_solver.cpp
        solvers/test_solver.cpp
        solvers/test_subproblem_solver.cpp
        solvers/test_solver_row_extractor.cpp
)

target_link_libraries(test_linear_solvers PRIVATE
        linear_solvers
        GTest::gtest_main
)

target_compile_definitions(test_linear_solvers PRIVATE
        TEST_DATA_DIR="${PROJECT_SOURCE_DIR}/tests/data"
)

add_test(NAME test_linear_solvers COMMAND test_linear_solvers)
set_property(TEST test_linear_solvers PROPERTY LABELS unit)

add_executable(test_interfaces
        utilities/interfaces/test_interfaces.cpp
)

target_link_libraries(test_interfaces PRIVATE
        interfaces
        GTest::gtest_main
)

add_test(NAME test_interfaces COMMAND test_interfaces)
set_property(TEST test_interfaces PROPERTY LABELS unit)

add_executable(test_benders_managers
        utilities/benders_managers_utilities/test_common.cpp
        utilities/common/test_uuid.cpp
        utilities/benders_managers_utilities/test_benders_structs_datas.cpp
        utilities/benders_managers_utilities/test_last_iteration.cpp
        benders_managers/test_benders_output_manager.cpp
        benders_managers/test_benders_master_manager.cpp
        benders_managers/test_benders_subproblems_manager.cpp
        benders_managers/test_benders_subproblems_manager_mpi.cpp
        benders_managers/test_benders_cuts_manager.cpp
        benders_managers/test_benders_loop.cpp
        utilities/benders_managers_utilities/test_subproblem_basis_cache.cpp
)

target_include_directories(test_benders_managers PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(test_benders_managers PRIVATE
        benders_managers
        GTest::gtest_main
)

target_compile_definitions(test_benders_managers PRIVATE
        TEST_DATA_DIR="${PROJECT_SOURCE_DIR}/tests/data"
)

add_test(NAME test_benders_managers COMMAND test_benders_managers)
set_property(TEST test_benders_managers PROPERTY LABELS unit)

add_executable(test_output
        utilities/output/test_json_writer.cpp
        utilities/output/test_void_writer.cpp
)

target_link_libraries(test_output PRIVATE
        output
        GTest::gtest_main
)

add_test(NAME test_output COMMAND test_output)
set_property(TEST test_output PROPERTY LABELS unit)

add_executable(test_logger
        utilities/logger/test_logger.cpp
        utilities/logger/test_math_logger.cpp
)

target_include_directories(test_logger PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(test_logger PRIVATE
        logger
        GTest::gtest_main
)

add_test(NAME test_logger COMMAND test_logger)
set_property(TEST test_logger PROPERTY LABELS unit)

add_executable(test_implementations
        implementations/test_benders_base.cpp
        implementations/test_benders_micro_iterations.cpp
)

target_include_directories(test_implementations PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(test_implementations PRIVATE
        implementations
        GTest::gtest_main
)

add_test(NAME test_implementations COMMAND test_implementations)
set_property(TEST test_implementations PROPERTY LABELS unit)

add_executable(test_options
        utilities/options/test_options_reader.cpp
        utilities/options/test_structure_reader.cpp
        utilities/options/test_weights_reader.cpp
        utilities/options/test_benders_options_manager.cpp
)

target_link_libraries(test_options PRIVATE
        options
        GTest::gtest_main
)

target_compile_definitions(test_options PRIVATE
        TEST_DATA_DIR="${PROJECT_SOURCE_DIR}/tests/data"
)

add_test(NAME test_options COMMAND test_options)
set_property(TEST test_options PROPERTY LABELS unit)

add_executable(test_benders_builder
        implementations/test_benders_builder.cpp
)

target_link_libraries(test_benders_builder PRIVATE
        benders_builder
        GTest::gtest_main
)

add_test(NAME test_benders_builder COMMAND test_benders_builder)
set_property(TEST test_benders_builder PROPERTY LABELS unit)

add_executable(test_benders_parallel_runner
        implementations/test_benders_parallel_runner.cpp
)

target_link_libraries(test_benders_parallel_runner PRIVATE
        benders_builder
        GTest::gtest_main
)

target_compile_definitions(test_benders_parallel_runner PRIVATE
        TEST_DATA_DIR="${PROJECT_SOURCE_DIR}/tests/data"
)

add_test(NAME test_benders_parallel_runner COMMAND test_benders_parallel_runner)
set_property(TEST test_benders_parallel_runner PROPERTY LABELS unit)

if(BUILD_MPI)
    add_executable(test_mpi_setup
            mpi/test_mpi_setup.cpp
    )

    target_link_libraries(test_mpi_setup PRIVATE
            benders_mpi
            GTest::gtest
    )

    add_mpi_test(test_mpi_setup 2)
endif()

if(BUILD_MPI)
    add_executable(test_mpi_serialization
            mpi/test_mpi_serialization.cpp
    )

    target_link_libraries(test_mpi_serialization PRIVATE
            benders_mpi
            GTest::gtest
    )

    add_mpi_test(test_mpi_serialization 2)
endif()

if(BUILD_MPI)
    add_executable(test_mpi_communication_strategy
            mpi/test_mpi_communication_strategy.cpp
    )

    target_link_libraries(test_mpi_communication_strategy PRIVATE
            benders_mpi
            GTest::gtest
    )

    add_mpi_test(test_mpi_communication_strategy 3)
endif()

if(BUILD_MPI)
    add_executable(test_benders_cuts_manager_mpi
            mpi/test_benders_cuts_manager_mpi.cpp
    )

    target_include_directories(test_benders_cuts_manager_mpi PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

    target_link_libraries(test_benders_cuts_manager_mpi PRIVATE
            benders_mpi
            GTest::gtest
    )

    target_compile_definitions(test_benders_cuts_manager_mpi PRIVATE
            TEST_DATA_DIR="${PROJECT_SOURCE_DIR}/tests/data"
    )

    add_mpi_test(test_benders_cuts_manager_mpi 2)
endif()

if(BUILD_MPI)
    add_executable(test_benders_parallel_runner_mpi
            mpi/test_benders_parallel_runner_mpi.cpp
    )

    target_link_libraries(test_benders_parallel_runner_mpi PRIVATE
            benders_builder
            GTest::gtest
    )

    target_compile_definitions(test_benders_parallel_runner_mpi PRIVATE
            TEST_DATA_DIR="${PROJECT_SOURCE_DIR}/tests/data"
    )

    # 2 processes: uneven split (2 + 1 subproblems)
    add_mpi_test(test_benders_parallel_runner_mpi 2)
endif()

if(BUILD_MPI)
    add_executable(test_benders_mpi
            mpi/test_benders_mpi.cpp
    )

    target_include_directories(test_benders_mpi PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

    target_link_libraries(test_benders_mpi PRIVATE
            benders_mpi
            GTest::gtest
    )

    target_compile_definitions(test_benders_mpi PRIVATE
            TEST_DATA_DIR="${PROJECT_SOURCE_DIR}/tests/data"
    )

    # 2 processes: uneven split (2 + 1 subproblems); 4: more processes than subproblems
    add_mpi_test(test_benders_mpi 2)
    add_mpi_test(test_benders_mpi 4)
endif()

# Plugin library of the micro-iterations tests, copied from xpansion: it returns the constraints
# listed in <sub>_master_<it>_micro_<micro_it>.txt of the input folder
add_library(dummy_micro_iterations_plugin SHARED
        plugin/DummyMicroIterationsPlugin.cpp
)

set_target_properties(dummy_micro_iterations_plugin PROPERTIES
        PREFIX ""
        WINDOWS_EXPORT_ALL_SYMBOLS ON
)

add_executable(test_plugin
        plugin/test_plugin.cpp
)

add_dependencies(test_plugin dummy_micro_iterations_plugin)

target_include_directories(test_plugin PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(test_plugin PRIVATE
        plugins
        GTest::gtest_main
)

target_compile_definitions(test_plugin PRIVATE
        TEST_DATA_DIR="${PROJECT_SOURCE_DIR}/tests/data"
        DUMMY_PLUGIN_PATH="$<TARGET_FILE:dummy_micro_iterations_plugin>"
)

add_test(NAME test_plugin COMMAND test_plugin)
set_property(TEST test_plugin PROPERTY LABELS unit)

if(TARGET rl_data_sender)
    add_executable(test_rl_data_sender
            utilities/rl/test_benders_iteration_data_sender.cpp
    )

    target_link_libraries(test_rl_data_sender PRIVATE
            rl_data_sender
            GTest::gtest_main
    )

    add_test(NAME test_rl_data_sender COMMAND test_rl_data_sender)
    set_property(TEST test_rl_data_sender PROPERTY LABELS unit)
endif()
