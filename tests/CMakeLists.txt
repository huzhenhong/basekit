cmake_minimum_required(VERSION 3.23)

enable_testing()

find_package(Catch2 REQUIRED)
include(Catch)

set(BASEKIT_TESTS_RUNTIME_OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/bin")

function(basekit_add_test target_name source_file)
    add_executable(${target_name} ${source_file})
    target_compile_features(${target_name} PRIVATE cxx_std_17)
    set_target_properties(${target_name} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${BASEKIT_TESTS_RUNTIME_OUTPUT_DIR}
    )
    target_link_libraries(${target_name} PRIVATE Catch2::Catch2WithMain)
    # Windows: test executables live in tests/bin while basekit DLLs are in bin,
    # without DL_PATHS the discovery step cannot load the DLLs and blocks the build.
    catch_discover_tests(${target_name}
        WORKING_DIRECTORY ${BASEKIT_TESTS_RUNTIME_OUTPUT_DIR}
        TEST_PREFIX "${target_name}::"
        DL_PATHS "${BASEKIT_RUNTIME_OUTPUT_DIR}/$<CONFIG>"
    )
endfunction()

basekit_add_test(basekit_test_core test_core.cpp)
target_link_libraries(basekit_test_core PRIVATE basekit::core)

basekit_add_test(basekit_test_log test_log.cpp)
target_link_libraries(basekit_test_log PRIVATE basekit::log)

basekit_add_test(basekit_test_config test_config.cpp)
target_link_libraries(basekit_test_config PRIVATE basekit::config)

basekit_add_test(basekit_test_xlog test_xlog.cpp)
target_link_libraries(basekit_test_xlog PRIVATE basekit::xlog)

basekit_add_test(basekit_test_fmt test_fmt.cpp)
target_link_libraries(basekit_test_fmt PRIVATE basekit::fmt)

basekit_add_test(basekit_test_cli11 test_cli11.cpp)
target_link_libraries(basekit_test_cli11 PRIVATE basekit::cli11)

basekit_add_test(basekit_test_tracy test_tracy.cpp)
target_link_libraries(basekit_test_tracy PRIVATE basekit::tracy)

basekit_add_test(basekit_test_all test_all.cpp)
target_link_libraries(basekit_test_all
    PRIVATE
        basekit::core
        basekit::log
        basekit::config
        basekit::xlog
        basekit::fmt
        basekit::cli11
        basekit::tracy
)

configure_file(config.test.json ${BASEKIT_TESTS_RUNTIME_OUTPUT_DIR}/config.test.json COPYONLY)
configure_file(config.test.toml ${BASEKIT_TESTS_RUNTIME_OUTPUT_DIR}/config.test.toml COPYONLY)
