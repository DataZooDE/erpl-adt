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

# DuckDB names its platform <os>_<arch> (windows_amd64, linux_amd64, osx_arm64;
# src/include/duckdb/common/platform.hpp) and downloads extensions under that
# name. Natively it detects it. A cross build cannot run the detection program,
# and vcpkg counts x64-windows-static on an x64 Windows host as one.
if(VCPKG_CROSSCOMPILING AND NOT DEFINED DUCKDB_EXPLICIT_PLATFORM)
    set(duckdb_arch "")
    if(VCPKG_TARGET_ARCHITECTURE STREQUAL "arm64")
        set(duckdb_arch "arm64")
    elseif(VCPKG_TARGET_ARCHITECTURE STREQUAL "x64")
        set(duckdb_arch "amd64")
    elseif(VCPKG_TARGET_ARCHITECTURE STREQUAL "x86")
        set(duckdb_arch "i686")
    endif()

    set(duckdb_os "")
    set(duckdb_suffix "")
    if(VCPKG_TARGET_IS_ANDROID)
        set(duckdb_os "linux")
        set(duckdb_suffix "_android")
    elseif(VCPKG_TARGET_IS_FREEBSD)
        set(duckdb_os "freebsd")
    elseif(VCPKG_TARGET_IS_LINUX)
        set(duckdb_os "linux")
    elseif(VCPKG_TARGET_IS_OSX)
        set(duckdb_os "osx")
    elseif(VCPKG_TARGET_IS_WINDOWS)
        set(duckdb_os "windows")
        if(VCPKG_TARGET_IS_MINGW)
            set(duckdb_suffix "_mingw")
        endif()
    endif()

    # Empty when unknown; override in the triplet file then.
    set(DUCKDB_EXPLICIT_PLATFORM "")
    if(duckdb_os AND duckdb_arch)
        set(DUCKDB_EXPLICIT_PLATFORM "${duckdb_os}_${duckdb_arch}${duckdb_suffix}")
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
