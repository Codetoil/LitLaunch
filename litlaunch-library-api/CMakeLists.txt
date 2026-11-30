cmake_minimum_required(VERSION 3.15)
project(litlaunch-library-api VERSION 0.2.7.2 LANGUAGES C)

set(CMAKE_C_STANDARD 90)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Strict ISO C90: reject anything the standard doesn't allow.
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-pedantic-errors -Wall -Wextra)
elseif(MSVC)
    add_compile_options(/W4 /permissive-)
endif()

set(LITLAUNCH_LIBRARY_API_VERSION "${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}.${PROJECT_VERSION_PATCH}+tweak.${PROJECT_VERSION_TWEAK}")

# Platform suffix for artifacts copied to builds/, so cross builds don't
# overwrite native ones.
if(EMSCRIPTEN)
    set(LITLAUNCH_PLATFORM_SUFFIX "-wasm32-emscripten")
else()
    set(LITLAUNCH_PLATFORM_SUFFIX "")
endif()

string(APPEND LITLAUNCH_PLATFORM_SUFFIX "$<$<CONFIG:Debug>:-debug>$<$<NOT:$<CONFIG:Debug>>:-release>")

configure_file(src/main/private/litlaunch/config.h.in private/litlaunch/config.h)

add_library(litlaunch-library-api STATIC
        src/main/c/location.c
        src/main/c/dependencies.c
        src/main/c/litlaunch-library-api.c
        include/c_semver.c
)
set_target_properties(
        litlaunch-library-api
        PROPERTIES
            OUTPUT_NAME "litlaunch-library-api-${LITLAUNCH_LIBRARY_API_VERSION}${LITLAUNCH_PLATFORM_SUFFIX}"
)

target_include_directories(litlaunch-library-api PUBLIC include src/main/public ${CMAKE_CURRENT_BINARY_DIR}/public)
target_include_directories(litlaunch-library-api PRIVATE src/main/private ${CMAKE_CURRENT_BINARY_DIR}/private)

add_custom_command(TARGET litlaunch-library-api POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy
        "$<TARGET_FILE:litlaunch-library-api>"
        "${PROJECT_SOURCE_DIR}/../builds/$<TARGET_FILE_NAME:litlaunch-library-api>"
        COMMENT "Copying to output directory")

if(EMSCRIPTEN)
    # A static archive can't carry an export list, so link the library into a
    # standalone ES module (.mjs) + .wasm whose exports are every extern function declared in
    # src/main/public. The list is regenerated from the headers at build time.
    file(GLOB_RECURSE LITLAUNCH_PUBLIC_HEADERS CONFIGURE_DEPENDS
            "${PROJECT_SOURCE_DIR}/src/main/public/*.h")
    set(LITLAUNCH_EXPORTS_FILE "${CMAKE_CURRENT_BINARY_DIR}/exported_functions.json")

    add_custom_command(
            OUTPUT "${LITLAUNCH_EXPORTS_FILE}"
            COMMAND "${CMAKE_COMMAND}"
                "-DOUTPUT=${LITLAUNCH_EXPORTS_FILE}"
                "-DHEADERS=${LITLAUNCH_PUBLIC_HEADERS}"
                "-DEXTRA=_malloc\\;_free"
                -P "${PROJECT_SOURCE_DIR}/cmake/GenerateEmscriptenExports.cmake"
            DEPENDS ${LITLAUNCH_PUBLIC_HEADERS} "${PROJECT_SOURCE_DIR}/cmake/GenerateEmscriptenExports.cmake"
            COMMENT "Generating Emscripten export list from public headers"
            VERBATIM)
    add_custom_target(litlaunch-library-api-exports DEPENDS "${LITLAUNCH_EXPORTS_FILE}")

    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/wasm_module_stub.c" "typedef int litlaunch_wasm_module_stub;\n")
    add_executable(litlaunch-library-api-wasm "${CMAKE_CURRENT_BINARY_DIR}/wasm_module_stub.c")
    add_dependencies(litlaunch-library-api-wasm litlaunch-library-api-exports)
    target_link_libraries(litlaunch-library-api-wasm PRIVATE litlaunch-library-api)
    set_target_properties(
            litlaunch-library-api-wasm
            PROPERTIES
                SUFFIX ".mjs"
                LINK_DEPENDS "${LITLAUNCH_EXPORTS_FILE}"
                OUTPUT_NAME "litlaunch-library-api-${LITLAUNCH_LIBRARY_API_VERSION}${LITLAUNCH_PLATFORM_SUFFIX}"
    )
    target_link_options(litlaunch-library-api-wasm PRIVATE
            "--no-entry"
            "-sMODULARIZE=1"
            "-sEXPORT_ES6=1"
            "-sEXPORT_NAME=LitLaunchLibraryApi"
            "-sALLOW_MEMORY_GROWTH=1"
            "-sEXPORTED_FUNCTIONS=@${LITLAUNCH_EXPORTS_FILE}"
            "-sEXPORTED_RUNTIME_METHODS=ccall,cwrap,UTF8ToString,stringToNewUTF8"
            "$<$<CONFIG:Debug>:-sASSERTIONS=2>")

    add_custom_command(TARGET litlaunch-library-api-wasm POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E copy
                "$<TARGET_FILE:litlaunch-library-api-wasm>"
                "${PROJECT_SOURCE_DIR}/../builds/$<TARGET_FILE_NAME:litlaunch-library-api-wasm>"
            COMMAND "${CMAKE_COMMAND}" -E copy
                "$<TARGET_FILE_DIR:litlaunch-library-api-wasm>/$<TARGET_FILE_BASE_NAME:litlaunch-library-api-wasm>.wasm"
                "${PROJECT_SOURCE_DIR}/../builds/$<TARGET_FILE_BASE_NAME:litlaunch-library-api-wasm>.wasm"
            COMMENT "Copying wasm module to output directory")

    # npm package, staged next to the wasm module as <target dir>/npm. The tweak
    # goes in a prerelease tag rather than build metadata (+tweak.N), because npm
    # ignores build metadata and tweak-only changes couldn't be published.
    set(LITLAUNCH_NPM_VERSION "${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}.${PROJECT_VERSION_PATCH}-tweak.${PROJECT_VERSION_TWEAK}")
    set(LITLAUNCH_NPM_DIR "$<TARGET_FILE_DIR:litlaunch-library-api-wasm>/npm")
    configure_file(npm/package.json.in "${CMAKE_CURRENT_BINARY_DIR}/npm-package.json.in" @ONLY)
    file(GENERATE
            OUTPUT "${LITLAUNCH_NPM_DIR}/package.json"
            INPUT "${CMAKE_CURRENT_BINARY_DIR}/npm-package.json.in")

    add_custom_command(TARGET litlaunch-library-api-wasm POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E make_directory "${LITLAUNCH_NPM_DIR}"
            COMMAND "${CMAKE_COMMAND}" -E copy
                "$<TARGET_FILE:litlaunch-library-api-wasm>"
                "$<TARGET_FILE_DIR:litlaunch-library-api-wasm>/$<TARGET_FILE_BASE_NAME:litlaunch-library-api-wasm>.wasm"
                "${PROJECT_SOURCE_DIR}/npm/index.d.mts"
                "${PROJECT_SOURCE_DIR}/../LICENSE.md"
                "${PROJECT_SOURCE_DIR}/../LICENSE-C-SEMVER"
                "${LITLAUNCH_NPM_DIR}"
            COMMENT "Staging npm package")

    find_program(LITLAUNCH_NPM_EXECUTABLE npm)
    if(LITLAUNCH_NPM_EXECUTABLE)
        # Packed on every build (when its inputs change) and copied to builds/.
        set(LITLAUNCH_NPM_TARBALL "${PROJECT_SOURCE_DIR}/../builds/litlaunch-library-api-${LITLAUNCH_LIBRARY_API_VERSION}${LITLAUNCH_PLATFORM_SUFFIX}.tgz")
        add_custom_command(
                OUTPUT "${LITLAUNCH_NPM_TARBALL}"
                COMMAND "${LITLAUNCH_NPM_EXECUTABLE}" pack --pack-destination "${CMAKE_CURRENT_BINARY_DIR}"
                COMMAND "${CMAKE_COMMAND}" -E copy
                    "${CMAKE_CURRENT_BINARY_DIR}/litlaunch-library-api-${LITLAUNCH_NPM_VERSION}.tgz"
                    "${LITLAUNCH_NPM_TARBALL}"
                WORKING_DIRECTORY "${LITLAUNCH_NPM_DIR}"
                DEPENDS
                    litlaunch-library-api-wasm
                    "${LITLAUNCH_NPM_DIR}/package.json"
                    "${PROJECT_SOURCE_DIR}/npm/index.d.mts"
                    "${PROJECT_SOURCE_DIR}/../LICENSE.md"
                    "${PROJECT_SOURCE_DIR}/../LICENSE-C-SEMVER"
                COMMENT "Packing npm package into builds/"
                VERBATIM)
        add_custom_target(litlaunch-library-api-npm-pack ALL DEPENDS "${LITLAUNCH_NPM_TARBALL}")
    endif()

    # Import the staged package from Node the way a consumer would.
    if(CMAKE_CROSSCOMPILING_EMULATOR)
        set(LITLAUNCH_NODE ${CMAKE_CROSSCOMPILING_EMULATOR})
    else()
        find_program(LITLAUNCH_NODE node)
    endif()
    if(LITLAUNCH_NODE)
        add_test(NAME litlaunch-library-api-npm-smoke-test
                COMMAND ${LITLAUNCH_NODE} "${PROJECT_SOURCE_DIR}/npm/smoke-test.mjs" "${LITLAUNCH_NPM_DIR}")
    endif()
endif()

enable_testing()
add_subdirectory(test)