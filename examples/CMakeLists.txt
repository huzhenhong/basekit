cmake_minimum_required(VERSION 3.23)

set(BASEKIT_EXAMPLES_RUNTIME_OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/bin")

function(basekit_add_example target_name source_file)
    add_executable(${target_name} ${source_file})
    target_compile_features(${target_name} PRIVATE cxx_std_17)
    set_target_properties(${target_name} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${BASEKIT_EXAMPLES_RUNTIME_OUTPUT_DIR}
    )
endfunction()

basekit_add_example(basekit_example_core core.cpp)
target_link_libraries(basekit_example_core PRIVATE basekit::core)

basekit_add_example(basekit_example_log log.cpp)
target_link_libraries(basekit_example_log PRIVATE basekit::log)

basekit_add_example(basekit_example_config config.cpp)
target_link_libraries(basekit_example_config PRIVATE basekit::config)

basekit_add_example(basekit_example_xlog xlog.cpp)
target_link_libraries(basekit_example_xlog PRIVATE basekit::xlog)

basekit_add_example(basekit_example_fmt fmt.cpp)
target_link_libraries(basekit_example_fmt PRIVATE basekit::fmt)

basekit_add_example(basekit_example_cli11 cli11.cpp)
target_link_libraries(basekit_example_cli11 PRIVATE basekit::cli11)

basekit_add_example(basekit_example_tracy tracy.cpp)
target_link_libraries(basekit_example_tracy PRIVATE basekit::tracy)

basekit_add_example(basekit_example_all all.cpp)
target_link_libraries(basekit_example_all
    PRIVATE
        basekit::core
        basekit::log
        basekit::config
        basekit::xlog
        basekit::fmt
        basekit::cli11
        basekit::tracy
)

configure_file(config.sample.json ${BASEKIT_EXAMPLES_RUNTIME_OUTPUT_DIR}/config.sample.json COPYONLY)
configure_file(config.sample.toml ${BASEKIT_EXAMPLES_RUNTIME_OUTPUT_DIR}/config.sample.toml COPYONLY)
