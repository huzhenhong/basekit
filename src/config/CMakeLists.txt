include(GenerateExportHeader)

find_package(nlohmann_json REQUIRED)
find_package(tomlplusplus REQUIRED)

add_library(basekit_config
    config_store.cpp
)

add_library(basekit::config ALIAS basekit_config)

generate_export_header(
    basekit_config
    EXPORT_FILE_NAME ${CMAKE_CURRENT_BINARY_DIR}/generated/basekit/config/config_export.h
    EXPORT_MACRO_NAME BK_CONFIG_EXPORT
)

target_include_directories(basekit_config
    PUBLIC
        $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/generated>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_link_libraries(basekit_config
    PUBLIC
        basekit::core
    PRIVATE
        nlohmann_json::nlohmann_json
        tomlplusplus::tomlplusplus
)

target_compile_features(basekit_config PUBLIC cxx_std_17)

set_target_properties(basekit_config PROPERTIES
    OUTPUT_NAME basekit_config
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}
    EXPORT_NAME config
    RUNTIME_OUTPUT_DIRECTORY ${BASEKIT_RUNTIME_OUTPUT_DIR}
    LIBRARY_OUTPUT_DIRECTORY ${BASEKIT_LIBRARY_OUTPUT_DIR}
    ARCHIVE_OUTPUT_DIRECTORY ${BASEKIT_LIBRARY_OUTPUT_DIR}
)

install(
    TARGETS basekit_config
    EXPORT basekitTargets
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)
install(FILES
    ${PROJECT_SOURCE_DIR}/include/basekit/config/config_store.h
    ${CMAKE_CURRENT_BINARY_DIR}/generated/basekit/config/config_export.h
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/basekit/config
)
