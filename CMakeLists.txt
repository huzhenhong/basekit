cmake_minimum_required(VERSION 3.23)

project(
    basekit
    VERSION 0.1.0
    DESCRIPTION "Industrial C++ base toolkit"
    LANGUAGES CXX
)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
include(CTest)

option(BUILD_SHARED_LIBS "Build shared libraries by default" ON)
option(BASEKIT_BUILD_EXAMPLES "Build local usage examples" OFF)
option(BASEKIT_BUILD_TESTS "Build local tests" OFF)
option(BASEKIT_BUILD_BENCHMARKS "Build local benchmarks" OFF)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN YES)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

set(BASEKIT_CMAKE_INSTALL_DIR "${CMAKE_INSTALL_LIBDIR}/cmake/basekit")
set(BASEKIT_RUNTIME_OUTPUT_DIR "${CMAKE_BINARY_DIR}/${CMAKE_INSTALL_BINDIR}")
set(BASEKIT_LIBRARY_OUTPUT_DIR "${CMAKE_BINARY_DIR}/${CMAKE_INSTALL_LIBDIR}")

add_subdirectory(src/core)
add_subdirectory(src/log)
add_subdirectory(src/config)

find_package(fmt REQUIRED)
find_package(CLI11 REQUIRED)
find_package(Tracy REQUIRED)

add_library(basekit_fmt INTERFACE)
add_library(basekit::fmt ALIAS basekit_fmt)
target_link_libraries(basekit_fmt INTERFACE fmt::fmt)

add_library(basekit_cli11 INTERFACE)
add_library(basekit::cli11 ALIAS basekit_cli11)
target_link_libraries(basekit_cli11 INTERFACE CLI11::CLI11)

add_library(basekit_tracy INTERFACE)
add_library(basekit::tracy ALIAS basekit_tracy)
target_link_libraries(basekit_tracy INTERFACE Tracy::TracyClient)

if(BASEKIT_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

if(BASEKIT_BUILD_TESTS)
    add_subdirectory(tests)
endif()

if(BASEKIT_BUILD_BENCHMARKS)
    add_subdirectory(benchmark)
endif()

write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/basekitConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

configure_package_config_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/basekitConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/basekitConfig.cmake
    INSTALL_DESTINATION ${BASEKIT_CMAKE_INSTALL_DIR}
)

install(
    FILES
        ${CMAKE_CURRENT_BINARY_DIR}/basekitConfig.cmake
        ${CMAKE_CURRENT_BINARY_DIR}/basekitConfigVersion.cmake
    DESTINATION ${BASEKIT_CMAKE_INSTALL_DIR}
)

install(
    EXPORT basekitTargets
    FILE basekitTargets.cmake
    NAMESPACE basekit::
    DESTINATION ${BASEKIT_CMAKE_INSTALL_DIR}
)
