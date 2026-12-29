find_package(Catch2 3 CONFIG REQUIRED)

# ---------------------------------------------------------------------------
# Unit tests (offline, run in CI)
# ---------------------------------------------------------------------------
file(GLOB_RECURSE TEST_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/core/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/adt/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/config/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/workflow/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/cli/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/mcp/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/app/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/storage/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/catalog/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/helpers/unit_isolation.cpp"
)

if(TEST_SOURCES)
    add_executable(erpl_adt_tests ${TEST_SOURCES})
    target_link_libraries(erpl_adt_tests PRIVATE
        erpl_adt_lib
        Catch2::Catch2WithMain
        ${CMAKE_DL_LIBS}
    )
    if(MSVC)
        set_property(TARGET erpl_adt_tests PROPERTY
            MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    endif()
    # A catalog file written by a build with DuckDB 1.4.3 (testdata/duckdb).
    file(ARCHIVE_EXTRACT
        INPUT ${CMAKE_CURRENT_SOURCE_DIR}/testdata/duckdb/catalog_v4_duckdb143.tar.gz
        DESTINATION ${CMAKE_CURRENT_BINARY_DIR}/testdata)
    set_source_files_properties(storage/test_duckdb_engine.cpp PROPERTIES
        COMPILE_DEFINITIONS
        "ERPL_ADT_OLD_CATALOG=\"${CMAKE_CURRENT_BINARY_DIR}/testdata/catalog_v4_duckdb143.duckdb\"")
    # Tests find test/testdata through __FILE__ and run in a directory of their own.
    # A base_dir in the user's ccache configuration would make __FILE__ relative.
    if(CMAKE_CXX_COMPILER_LAUNCHER MATCHES "ccache")
        set_target_properties(erpl_adt_tests PROPERTIES CXX_COMPILER_LAUNCHER
            "${CMAKE_COMMAND};-E;env;CCACHE_BASEDIR=;${CMAKE_CXX_COMPILER_LAUNCHER}")
    endif()
    include(Catch)
    catch_discover_tests(erpl_adt_tests)
else()
    message(STATUS "No test sources found — skipping test target")
endif()

# Real child processes used by the MCP verifier's process acceptance tests.
add_executable(erpl_adt_probe_peer helpers/mcp_probe_child.cpp)
if(MSVC)
    set_property(TARGET erpl_adt_probe_peer PROPERTY
        MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

add_executable(erpl_adt_profile_peer helpers/profile_store_peer.cpp)
add_executable(erpl_adt_native_credential_peer helpers/native_credential_peer.cpp)
target_link_libraries(erpl_adt_native_credential_peer PRIVATE erpl_adt_lib)
if(MSVC)
    set_property(TARGET erpl_adt_native_credential_peer PROPERTY
        MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()
target_link_libraries(erpl_adt_profile_peer PRIVATE erpl_adt_lib)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    # Inject disk-sync failures only into this test process, never production.
    target_compile_definitions(erpl_adt_profile_peer PRIVATE ERPL_ADT_TEST_WRAP_FSYNC)
    target_link_options(erpl_adt_profile_peer PRIVATE "-Wl,--wrap=fsync")
endif()
if(MSVC)
    target_sources(erpl_adt_profile_peer PRIVATE ${CMAKE_SOURCE_DIR}/cmake/erpl-adt.manifest)
    set_property(TARGET erpl_adt_profile_peer PROPERTY
        MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Linux" OR CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    add_executable(erpl_adt_negotiate_sap_session_peer helpers/negotiate_sap_session_peer.cpp)
    target_link_libraries(erpl_adt_negotiate_sap_session_peer PRIVATE erpl_adt_lib)
    add_executable(erpl_adt_negotiate_peer helpers/negotiate_provider_peer.cpp)
    target_link_libraries(erpl_adt_negotiate_peer PRIVATE erpl_adt_lib)
endif()

if(WIN32)
    add_executable(erpl_adt_sspi_contract helpers/windows_sspi_contract.cpp)
    target_link_libraries(erpl_adt_sspi_contract PRIVATE erpl_adt_lib)
    if(MSVC)
        set_property(TARGET erpl_adt_sspi_contract PROPERTY
            MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    endif()
    add_test(NAME windows_sspi_contract COMMAND erpl_adt_sspi_contract)
endif()
