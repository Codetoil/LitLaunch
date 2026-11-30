cmake_minimum_required(VERSION 3.15)
project(litlaunch-library-api VERSION 0.2.4.4 LANGUAGES C)

set(CMAKE_C_STANDARD 90)

# Platform suffix for artifacts copied to builds/, so cross builds don't
# overwrite native ones.
if(EMSCRIPTEN)
    set(LITLAUNCH_PLATFORM_SUFFIX "-wasm32-emscripten")
else()
    set(LITLAUNCH_PLATFORM_SUFFIX "")
endif()

string(APPEND LITLAUNCH_PLATFORM_SUFFIX "$<$<CONFIG:Debug>:-debug>$<$<NOT:$<CONFIG:Debug>>:-release>")

add_library(litlaunch-library-api STATIC
        src/main/c/location.c
        src/main/public/litlaunch/location.h
        src/main/c/dependencies.c
        src/main/public/litlaunch/dependencies.h
        src/main/c/litlaunch-library-api.c
        src/main/public/litlaunch/litlaunch-library-api.h
        include/c_semver.c
        include/c_semver.h
)
set_target_properties(
        litlaunch-library-api
        PROPERTIES
            OUTPUT_NAME "litlaunch-library-api-0.2.4+build.4${LITLAUNCH_PLATFORM_SUFFIX}"
)

target_include_directories(litlaunch-library-api PUBLIC include src/main/public)

add_custom_command(TARGET litlaunch-library-api POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy
        "$<TARGET_FILE:litlaunch-library-api>"
        "${PROJECT_SOURCE_DIR}/../builds/$<TARGET_FILE_NAME:litlaunch-library-api>"
        COMMENT "Copying to output directory")

enable_testing()
add_subdirectory(test)