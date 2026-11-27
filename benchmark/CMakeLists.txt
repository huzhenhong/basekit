cmake_minimum_required(VERSION 3.23)

find_package(benchmark REQUIRED)

set(BASEKIT_BENCHMARKS_RUNTIME_OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/bin")

function(basekit_add_benchmark target_name source_file)
    add_executable(${target_name} ${source_file})
    target_compile_features(${target_name} PRIVATE cxx_std_17)
    set_target_properties(${target_name} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${BASEKIT_BENCHMARKS_RUNTIME_OUTPUT_DIR}
    )
    target_link_libraries(${target_name} PRIVATE benchmark::benchmark)
endfunction()

basekit_add_benchmark(basekit_benchmark_log log_benchmark.cpp)
target_link_libraries(basekit_benchmark_log PRIVATE basekit::log)

basekit_add_benchmark(basekit_benchmark_xlog xlog_benchmark.cpp)
target_link_libraries(basekit_benchmark_xlog PRIVATE basekit::xlog)
