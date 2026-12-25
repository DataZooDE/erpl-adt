# erpl-adt overlay: DuckDB 2.0.1, static only. See README.erpl.md.
vcpkg_check_linkage(ONLY_STATIC_LIBRARY)

vcpkg_from_github(
    OUT_SOURCE_PATH SOURCE_PATH
    REPO duckdb/duckdb
    REF v${VERSION}
    SHA512 e62717f229383c85b37ea4846ba97a4398d3786819b45577da33717ce1a149e899e8b9578f2f8e277dd750e36058db1d252bae94a8444d4f19c751954331a073
    HEAD_REF main
    PATCHES
        vcpkg-static.diff
)

# DuckDB 2.0.1 declares assert-only variables under D_ASSERT_IS_ENABLED, which
# its assert.hpp defines only for DEBUG builds. A plain debug build without DEBUG
# (vcpkg's MSVC debug variant) maps D_ASSERT to assert(), which then names the
# undeclared variables (expression_rewriter.cpp, statistics_propagator.cpp).
# Make D_ASSERT a no-op there, as it already is in release builds.
vcpkg_replace_string("${SOURCE_PATH}/src/include/duckdb/common/assert.hpp"
    "#define D_ASSERT assert\n" "#define D_ASSERT(...) ((void)0)\n")

# Remove vendored dependencies which are optional or not properly namespaced
file(REMOVE_RECURSE
    "${SOURCE_PATH}/third_party/catch"
    "${SOURCE_PATH}/third_party/imdb"
    "${SOURCE_PATH}/third_party/snowball"
    "${SOURCE_PATH}/third_party/tpce-tool"
)

# 2.0 links json and icu by default; the 1.4.3 build did not have them, and icu
# changes how timestamps convert. Link them only when the feature asks.
foreach(extension IN ITEMS json icu)
    if(NOT extension IN_LIST FEATURES)
        vcpkg_replace_string("${SOURCE_PATH}/extension/extension_config.cmake"
            "duckdb_extension_load(${extension})\nduckdb_extension_statically_link(${extension})" "")
    endif()
endforeach()

set(BUILD_EXTENSIONS "${FEATURES}")
list(FILTER BUILD_EXTENSIONS INCLUDE REGEX "^(autocomplete|icu|json|tpcds|tpch)\$")

if(VCPKG_CROSSCOMPILING AND NOT DEFINED DUCKDB_EXPLICIT_PLATFORM)
    set(DUCKDB_EXPLICIT_PLATFORM "")
    if(VCPKG_TARGET_ARCHITECTURE STREQUAL "arm64")
        set(DUCKDB_EXPLICIT_PLATFORM "arm64")
    elseif(VCPKG_TARGET_ARCHITECTURE STREQUAL "x64")
        set(DUCKDB_EXPLICIT_PLATFORM "amd64")
    elseif(VCPKG_TARGET_ARCHITECTURE STREQUAL "x86")
        set(DUCKDB_EXPLICIT_PLATFORM "i686")
    endif()
    if(DUCKDB_EXPLICIT_PLATFORM)
        if(VCPKG_TARGET_IS_ANDROID)
            string(APPEND DUCKDB_EXPLICIT_PLATFORM "-linux_android")
        elseif(VCPKG_TARGET_IS_FREEBSD)
            string(APPEND DUCKDB_EXPLICIT_PLATFORM "-freebsd")
        elseif(VCPKG_TARGET_IS_LINUX)
            string(APPEND DUCKDB_EXPLICIT_PLATFORM "-linux")
        elseif(VCPKG_TARGET_IS_OSX)
            string(APPEND DUCKDB_EXPLICIT_PLATFORM "-osx")
        elseif(VCPKG_TARGET_IS_WINDOWS)
            string(APPEND DUCKDB_EXPLICIT_PLATFORM "-windows")
            if(VCPKG_TARGET_IS_MINGW)
                string(APPEND DUCKDB_EXPLICIT_PLATFORM "_mingw")
            endif()
        elseif()
            set(DUCKDB_EXPLICIT_PLATFORM "") # unknown. override in triplet file.
        endif()
    endif()
endif()

vcpkg_cmake_configure(
    SOURCE_PATH ${SOURCE_PATH}
    OPTIONS
        -DOVERRIDE_GIT_DESCRIBE=v${VERSION}-0-g0123456789
        -DDUCKDB_EXPLICIT_PLATFORM=${DUCKDB_EXPLICIT_PLATFORM}
        -DDUCKDB_EXPLICIT_VERSION=v${VERSION}
        "-DBUILD_EXTENSIONS=${BUILD_EXTENSIONS}"
        -DLINK_CORE_EXTENSIONS=ON
        # HTTP client and INSTALL/LOAD of external extensions (fts, vss, ...).
        # Not local_extension_repository: it would make automatic installs look
        # into this build tree.
        "-DDUCKDB_CAPABILITIES=httplib loadable_extensions"
        -DBUILD_SHELL=FALSE
        -DBUILD_UNITTESTS=OFF
        -DCMAKE_CXX_STANDARD=17
        -DCMAKE_JOB_POOL_LINK=console # Serialize linking to avoid OOM
        -DENABLE_SANITIZER=OFF
        -DENABLE_THREAD_SANITIZER=OFF
        -DENABLE_UBSAN=OFF
        -DEXTENSION_STATIC_BUILD=ON
        "-DINSTALL_CMAKE_DIR:STRING=share/${PORT}"
)
vcpkg_cmake_install()
vcpkg_cmake_config_fixup()

foreach(path IN ITEMS duckdb.h duckdb/common/winapi.hpp)
    vcpkg_replace_string("${CURRENT_PACKAGES_DIR}/include/${path}" "#ifdef DUCKDB_STATIC_BUILD" "#if 1")
endforeach()

file(REMOVE_RECURSE "${CURRENT_PACKAGES_DIR}/debug/include")
file(REMOVE_RECURSE "${CURRENT_PACKAGES_DIR}/debug/share")
# empty dirs
file(REMOVE_RECURSE "${CURRENT_PACKAGES_DIR}/include/duckdb/main/capi/header_generation")
file(REMOVE_RECURSE "${CURRENT_PACKAGES_DIR}/include/duckdb/storage/serialization")

file(INSTALL "${CMAKE_CURRENT_LIST_DIR}/usage" DESTINATION "${CURRENT_PACKAGES_DIR}/share/${PORT}")

set(third_party_licenses "")
file(GLOB third_party_files "${SOURCE_PATH}/third_party/*")
foreach(maybe_directory IN LISTS third_party_files)
    if(IS_DIRECTORY "${maybe_directory}" AND EXISTS "${maybe_directory}/LICENSE")
        cmake_path(GET maybe_directory FILENAME package)
        set(license_file "${CURRENT_BUILDTREES_DIR}/${TARGET_TRIPLET}-rel/## ${package} license")
        file(COPY_FILE "${maybe_directory}/LICENSE" "${license_file}")
        list(APPEND third_party_licenses "${license_file}")
    endif()
endforeach()
vcpkg_install_copyright(
    COMMENT [[
Duckdb contains copies of many third-party packages which are subject to
separate license terms.
]]
    FILE_LIST
        "${SOURCE_PATH}/LICENSE"
        ${third_party_licenses}
)
