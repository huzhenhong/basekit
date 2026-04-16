include(GenerateExportHeader)

find_package(fmt REQUIRED)
find_package(quill REQUIRED)

add_library(basekit_log
    logger.cpp
)

add_library(basekit::log ALIAS basekit_log)

generate_export_header(
    basekit_log
    EXPORT_FILE_NAME ${CMAKE_CURRENT_BINARY_DIR}/generated/basekit/log/log_export.h
    EXPORT_MACRO_NAME BK_LOG_EXPORT
)

target_include_directories(basekit_log
    PUBLIC
        $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/generated>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_link_libraries(basekit_log
    PUBLIC
        basekit::core
    PRIVATE
        fmt::fmt
        quill::quill
)

target_compile_features(basekit_log PUBLIC cxx_std_17)

set_target_properties(basekit_log PROPERTIES
    OUTPUT_NAME basekit_log
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}
    EXPORT_NAME log
    RUNTIME_OUTPUT_DIRECTORY ${BASEKIT_RUNTIME_OUTPUT_DIR}
    LIBRARY_OUTPUT_DIRECTORY ${BASEKIT_LIBRARY_OUTPUT_DIR}
    ARCHIVE_OUTPUT_DIRECTORY ${BASEKIT_LIBRARY_OUTPUT_DIR}
)

install(
    TARGETS basekit_log
    EXPORT basekitTargets
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)
install(FILES
    ${PROJECT_SOURCE_DIR}/include/basekit/log/logger.h
    ${CMAKE_CURRENT_BINARY_DIR}/generated/basekit/log/log_export.h
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/basekit/log
)
