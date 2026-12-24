cmake_minimum_required(VERSION 3.21)
project(erpl-adt VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# --- Version injection ---
# CI passes -DERPL_ADT_VERSION=X.Y.Z; fall back to PROJECT_VERSION, then "dev".
if(NOT DEFINED ERPL_ADT_VERSION)
    set(ERPL_ADT_VERSION "${PROJECT_VERSION}")
endif()
if(NOT ERPL_ADT_VERSION OR ERPL_ADT_VERSION STREQUAL "")
    set(ERPL_ADT_VERSION "dev")
endif()
configure_file(
    "${CMAKE_SOURCE_DIR}/include/erpl_adt/core/version.hpp.in"
    "${CMAKE_BINARY_DIR}/generated/erpl_adt/core/version.hpp"
    @ONLY
)

# Compiler warnings
if(MSVC)
    add_compile_options(/W4 /WX)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
else()
    add_compile_options(-Wall -Wextra -Werror)
endif()

# --- vcpkg dependencies ---
find_package(httplib CONFIG REQUIRED)
find_package(tinyxml2 CONFIG REQUIRED)
find_package(yaml-cpp CONFIG REQUIRED)
find_package(argparse CONFIG REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(ftxui CONFIG REQUIRED)
find_package(DuckDB CONFIG REQUIRED)
find_package(reproc CONFIG REQUIRED)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    include(cmake/StaticDBus.cmake)
endif()

# --- Shared DataZoo telemetry library (git submodule) ---
# Built from third_party/posthog-telemetry. It expects a `duckdb_httplib_openssl`
# httplib (its DuckDB heritage); third_party/posthog_shim/httplib.hpp aliases our
# vcpkg cpp-httplib into that namespace. Linked PRIVATE — no consumer of
# erpl_adt_lib sees the duckdb:: telemetry API transitively.
if(EXISTS "${CMAKE_SOURCE_DIR}/third_party/posthog-telemetry/CMakeLists.txt")
    # The submodule's cmake_minimum_required(3.14) predates CMP0091, which would
    # leave the MSVC_RUNTIME_LIBRARY abstraction disabled for its target (so our
    # /MT override below would be ignored). Force the policy NEW for that scope.
    set(CMAKE_POLICY_DEFAULT_CMP0091 NEW)
    add_subdirectory(third_party/posthog-telemetry EXCLUDE_FROM_ALL)
    # The shim header must resolve for the library's quoted #include "httplib.hpp",
    # and it needs the real cpp-httplib on its include/link path.
    target_include_directories(posthog_telemetry PRIVATE
        ${CMAKE_SOURCE_DIR}/third_party/posthog_shim)
    target_link_libraries(posthog_telemetry PRIVATE httplib::httplib)
    # Third-party code: do not fail its build on our strict warnings-as-errors
    # policy (e.g. httplib's CPPHTTPLIB_OPENSSL_SUPPORT macro redefinition on MSVC).
    if(MSVC)
        target_compile_options(posthog_telemetry PRIVATE /w /WX-)
        # Match erpl-adt's static CRT (/MT). The submodule's CMake doesn't set
        # this, so it would default to /MD and fail linking with LNK2038.
        set_property(TARGET posthog_telemetry PROPERTY
            MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    else()
        target_compile_options(posthog_telemetry PRIVATE -w)
    endif()
    set(ERPL_ADT_HAVE_TELEMETRY TRUE)
else()
    message(WARNING
        "third_party/posthog-telemetry not found — telemetry compiled out. "
        "Run: git submodule update --init --recursive")
    set(ERPL_ADT_HAVE_TELEMETRY FALSE)
endif()

# Feedback banner (header-only, no dependencies of its own). Its banner_shown
# event goes through posthog-telemetry, so the flag has to follow whether that
# submodule is actually present -- otherwise the banner header would include a
# telemetry.hpp that is not there.
set(DATAZOO_BANNER_TELEMETRY ${ERPL_ADT_HAVE_TELEMETRY} CACHE BOOL "" FORCE)
add_subdirectory(third_party/datazoo-banner EXCLUDE_FROM_ALL)
if(ERPL_ADT_HAVE_TELEMETRY)
    # The banner's telemetry branch includes telemetry.hpp directly, and here
    # posthog_telemetry is linked PRIVATE into erpl_adt_lib -- so its include
    # path does not reach the translation units that include the banner header.
    # Carry it on the banner's own INTERFACE instead.
    target_include_directories(datazoo_banner INTERFACE
        ${CMAKE_SOURCE_DIR}/third_party/posthog-telemetry/include)
endif()

# --- Embedded web UI (the Lit kit's web build baked into the binary via CMakeRC) ---
# packages/erpl-adt-ui/dist/web is committed, so the C++ build needs no Node
# toolchain; `make ui` rebuilds it. In a tree without it we skip the resource
# library entirely — `erpl-adt catalog webui` still builds, it just serves an
# instructional message instead of the app. See ERPL_ADT_HAVE_WEBUI below.
set(WEBUI_WEB_DIR "${CMAKE_SOURCE_DIR}/packages/erpl-adt-ui/dist/web")
if(EXISTS "${WEBUI_WEB_DIR}/index.html")
    # CMakeRC.cmake's own cmake_minimum_required(3.12) predates CMP0091 — same
    # issue as the posthog-telemetry submodule above — so force the policy NEW
    # here too, otherwise the generated webui_resources target ignores our /MT
    # override below and defaults to /MD, failing to link with LNK2038.
    set(CMAKE_POLICY_DEFAULT_CMP0091 NEW)
    include(${CMAKE_SOURCE_DIR}/third_party/cmrc/CMakeRC.cmake)
    file(GLOB_RECURSE WEBUI_WEB_FILES CONFIGURE_DEPENDS "${WEBUI_WEB_DIR}/*")
    cmrc_add_resource_library(webui_resources
        ALIAS webui::rc
        NAMESPACE webui
        WHENCE "${WEBUI_WEB_DIR}"
        ${WEBUI_WEB_FILES}
    )
    if(MSVC)
        # Match erpl-adt's static CRT (/MT) — CMakeRC's generated target
        # doesn't set this, so it defaults to /MD and fails linking with
        # LNK2038 (RuntimeLibrary mismatch), same fix as posthog_telemetry.
        set_property(TARGET webui_resources PROPERTY
            MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    endif()
    set(ERPL_ADT_HAVE_WEBUI TRUE)
    message(STATUS "Web UI: embedding ${WEBUI_WEB_DIR} into the binary")
else()
    set(ERPL_ADT_HAVE_WEBUI FALSE)
    message(STATUS "Web UI: no build output at ${WEBUI_WEB_DIR} — run 'make ui' to embed it. "
                    "'erpl-adt catalog webui' will build but serve an instructional message instead of the app.")
endif()

# --- Embedded ABAP sources ---
# The classic-object engine (src/abap/*.abap) is the body of the temporary
# console helper class erpl-adt writes to SAP for dynpros, GUI status,
# transactions, text pools and domains. It is kept as a real ABAP file (so it
# can be read, diffed and linted as ABAP) and embedded at build time; MSVC's
# 16 KB string-literal limit rules out a raw string in C++.
set(CMAKE_POLICY_DEFAULT_CMP0091 NEW)
include(${CMAKE_SOURCE_DIR}/third_party/cmrc/CMakeRC.cmake)
file(GLOB ERPL_ABAP_FILES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/src/abap/*.abap")
cmrc_add_resource_library(erpl_abap_resources
    ALIAS erpl_abap::rc
    NAMESPACE erpl_abap
    WHENCE "${CMAKE_SOURCE_DIR}/src/abap"
    ${ERPL_ABAP_FILES}
)
if(MSVC)
    set_property(TARGET erpl_abap_resources PROPERTY
        MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# --- Embedded MCP App views ---
# The ui:// resources of the MCP server: single-file HTML, built from
# packages/erpl-adt-ui and committed under its dist/mcp-apps, so the C++ build
# needs no Node toolchain.
set(MCP_APPS_DIR "${CMAKE_SOURCE_DIR}/packages/erpl-adt-ui/dist/mcp-apps")
file(GLOB MCP_APP_FILES CONFIGURE_DEPENDS "${MCP_APPS_DIR}/*.html")
cmrc_add_resource_library(mcp_app_resources
    ALIAS mcp_apps::rc
    NAMESPACE mcp_apps
    WHENCE "${MCP_APPS_DIR}"
    ${MCP_APP_FILES}
)
if(MSVC)
    set_property(TARGET mcp_app_resources PROPERTY
        MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# --- Static library (everything except main.cpp) ---
file(GLOB_RECURSE LIB_SOURCES CONFIGURE_DEPENDS "src/*.cpp")
list(FILTER LIB_SOURCES EXCLUDE REGEX "src/main\\.cpp$")

if(LIB_SOURCES)
    add_library(erpl_adt_lib STATIC ${LIB_SOURCES})
    option(ERPL_ADT_WITH_RFC "Build the optional BSL-licensed erpl-proto RFC/SNC transport" OFF)
    if(ERPL_ADT_WITH_RFC)
        include(cmake/ErplProto.cmake)
    endif()
    target_include_directories(erpl_adt_lib PUBLIC
        ${CMAKE_SOURCE_DIR}/include
        ${CMAKE_BINARY_DIR}/generated
    )
    target_link_libraries(erpl_adt_lib PUBLIC
        httplib::httplib
        tinyxml2::tinyxml2
        yaml-cpp::yaml-cpp
        argparse::argparse
        OpenSSL::SSL
        OpenSSL::Crypto
        nlohmann_json::nlohmann_json
        ftxui::component
        $<IF:$<TARGET_EXISTS:duckdb>,duckdb,duckdb_static>
    )
    target_link_libraries(erpl_adt_lib PUBLIC datazoo_banner)
    target_link_libraries(erpl_adt_lib PRIVATE erpl_abap::rc mcp_apps::rc)
    if(ERPL_ADT_HAVE_TELEMETRY)
        target_link_libraries(erpl_adt_lib PRIVATE posthog_telemetry)
        target_compile_definitions(erpl_adt_lib PRIVATE ERPL_ADT_TELEMETRY_ENABLED=1)
    endif()
    if(ERPL_ADT_HAVE_WEBUI)
        target_link_libraries(erpl_adt_lib PRIVATE webui::rc)
        # PUBLIC (not PRIVATE like ERPL_ADT_TELEMETRY_ENABLED above): the test
        # target needs to know at compile time which serving behavior to
        # assert on (real embedded app vs. instructional fallback).
        target_compile_definitions(erpl_adt_lib PUBLIC ERPL_ADT_HAVE_WEBUI=1)
    endif()
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        # Not -static-libgcc: a loaded DuckDB extension (anofox_visualization)
        # unwinds with libgcc_s, and an error it throws into our frames aborted
        # the process while they had an unwinder of their own.
        target_link_options(erpl_adt_lib PUBLIC -static-libstdc++)
        find_path(ERPL_GSSAPI_INCLUDE_DIR gssapi/gssapi_ext.h REQUIRED)
        target_include_directories(erpl_adt_lib PRIVATE ${ERPL_GSSAPI_INCLUDE_DIR})
        target_link_libraries(erpl_adt_lib PRIVATE ${CMAKE_DL_LIBS})
    elseif(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
        include(cmake/StaticKerberos.cmake)
        target_link_libraries(erpl_adt_lib PRIVATE PkgConfig::ERPL_MIT_GSS)
        configure_file("${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/share/krb5/copyright"
            "${CMAKE_BINARY_DIR}/MIT-KRB5-NOTICE" COPYONLY)
        target_link_libraries(erpl_adt_lib PUBLIC
            "-framework IOKit"
            "-framework CoreFoundation"
            "-framework Security")
    elseif(MSVC)
        set_property(TARGET erpl_adt_lib PROPERTY
            MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
        target_link_libraries(erpl_adt_lib PUBLIC iphlpapi winhttp crypt32 advapi32 ws2_32)
    endif()
else()
    # No source files yet — INTERFACE library so dependents still get includes/deps
    add_library(erpl_adt_lib INTERFACE)
    target_include_directories(erpl_adt_lib INTERFACE
        ${CMAKE_SOURCE_DIR}/include
        ${CMAKE_BINARY_DIR}/generated
    )
    target_link_libraries(erpl_adt_lib INTERFACE
        httplib::httplib
        tinyxml2::tinyxml2
        yaml-cpp::yaml-cpp
        argparse::argparse
        OpenSSL::SSL
        OpenSSL::Crypto
        nlohmann_json::nlohmann_json
        ftxui::component
        $<IF:$<TARGET_EXISTS:duckdb>,duckdb,duckdb_static>
    )
endif()

# --- Executable ---
add_executable(erpl-adt src/main.cpp)
if(MSVC)
    target_sources(erpl-adt PRIVATE cmake/erpl-adt.manifest)
endif()
target_link_libraries(erpl-adt PRIVATE erpl_adt_lib)
target_link_libraries(erpl_adt_lib PRIVATE reproc)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_link_libraries(erpl_adt_lib PRIVATE PkgConfig::ERPL_DBUS)
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_link_options(erpl-adt PRIVATE -static-libstdc++)
elseif(MSVC)
    set_property(TARGET erpl-adt PROPERTY
        MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# --- Tests ---
enable_testing()
add_subdirectory(test)
