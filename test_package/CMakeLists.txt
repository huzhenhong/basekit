cmake_minimum_required(VERSION 3.23)

project(basekit_test_package LANGUAGES CXX)

find_package(basekit REQUIRED CONFIG)

enable_testing()

set(BASEKIT_TEST_PACKAGE_RUNTIME_OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/bin")

add_executable(basekit_test_package
    src/main.cpp
)

target_compile_features(basekit_test_package PRIVATE cxx_std_17)

set_target_properties(basekit_test_package PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${BASEKIT_TEST_PACKAGE_RUNTIME_OUTPUT_DIR}
)

configure_file(sample.json ${BASEKIT_TEST_PACKAGE_RUNTIME_OUTPUT_DIR}/sample.json COPYONLY)
configure_file(sample.toml ${BASEKIT_TEST_PACKAGE_RUNTIME_OUTPUT_DIR}/sample.toml COPYONLY)

target_link_libraries(basekit_test_package
    PRIVATE
        basekit::core
        basekit::log
        basekit::xlog
        basekit::config
)

add_test(NAME basekit_test_package COMMAND ${BASEKIT_TEST_PACKAGE_RUNTIME_OUTPUT_DIR}/basekit_test_package)
set_tests_properties(basekit_test_package PROPERTIES
    WORKING_DIRECTORY ${BASEKIT_TEST_PACKAGE_RUNTIME_OUTPUT_DIR}
)
