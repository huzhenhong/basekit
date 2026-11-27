include(GenerateExportHeader)

find_package(fmt REQUIRED)

add_library(basekit_xlog
    Distribution.cpp
    fmtlogDetail.cpp
    xlog.cpp
)

add_library(basekit::xlog ALIAS basekit_xlog)

generate_export_header(
    basekit_xlog
    EXPORT_FILE_NAME ${CMAKE_CURRENT_BINARY_DIR}/generated/basekit/xlog/xlog_export.h
    EXPORT_MACRO_NAME BK_XLOG_EXPORT
)

target_include_directories(basekit_xlog
    PUBLIC
        $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/generated>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

# fmt 为 PUBLIC：公开头 basekit/xlog/xlog.h 及 detail/ 下的模板（Log/LogOnce）直接使用 fmt 类型，
# 这与 basekit::fmt 直通组件的现有架构一致（fmt 不在 PImpl 隐藏名单内）。
target_link_libraries(basekit_xlog
    PUBLIC
        basekit::core
        fmt::fmt
)

target_compile_features(basekit_xlog PUBLIC cxx_std_17)

set_target_properties(basekit_xlog PROPERTIES
    OUTPUT_NAME basekit_xlog
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}
    EXPORT_NAME xlog
    RUNTIME_OUTPUT_DIRECTORY ${BASEKIT_RUNTIME_OUTPUT_DIR}
    LIBRARY_OUTPUT_DIRECTORY ${BASEKIT_LIBRARY_OUTPUT_DIR}
    ARCHIVE_OUTPUT_DIRECTORY ${BASEKIT_LIBRARY_OUTPUT_DIR}
)

install(
    TARGETS basekit_xlog
    EXPORT basekitTargets
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)
install(FILES
    ${PROJECT_SOURCE_DIR}/include/basekit/xlog/xlog.h
    ${CMAKE_CURRENT_BINARY_DIR}/generated/basekit/xlog/xlog_export.h
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/basekit/xlog
)
install(FILES
    ${PROJECT_SOURCE_DIR}/include/basekit/xlog/detail/Common.h
    ${PROJECT_SOURCE_DIR}/include/basekit/xlog/detail/SPSCVarQueueOPT.h
    ${PROJECT_SOURCE_DIR}/include/basekit/xlog/detail/StaticLogInfo.h
    ${PROJECT_SOURCE_DIR}/include/basekit/xlog/detail/TSCNS.h
    ${PROJECT_SOURCE_DIR}/include/basekit/xlog/detail/argutil.h
    ${PROJECT_SOURCE_DIR}/include/basekit/xlog/detail/fmtlog.h
    ${PROJECT_SOURCE_DIR}/include/basekit/xlog/detail/fmtlogDetail.h
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/basekit/xlog/detail
)
