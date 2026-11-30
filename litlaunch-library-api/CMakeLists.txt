cmake_minimum_required(VERSION 3.15)
project(litlaunch-library-api VERSION 0.2.4.7 LANGUAGES C)

set(CMAKE_C_STANDARD 90)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Strict ISO C90: reject anything the standard doesn't allow.
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-pedantic-errors -Wall -Wextra)
elseif(MSVC)
    add_compile_options(/W4 /permissive-)
endif()

set(LITLAUNCH_LIBRARY_API_VERSION "${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}.${PROJECT_VERSION_PATCH}+build.${PROJECT_VERSION_TWEAK}")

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
target_include_directories(litlaunch-library-api PUBLIC include src/main/private ${CMAKE_CURRENT_BINARY_DIR}/private)

add_custom_command(TARGET litlaunch-library-api POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy
        "$<TARGET_FILE:litlaunch-library-api>"
        "${PROJECT_SOURCE_DIR}/../builds/$<TARGET_FILE_NAME:litlaunch-library-api>"
        COMMENT "Copying to output directory")

enable_testing()
add_subdirectory(test)