cmake_minimum_required(VERSION 3.15 FATAL_ERROR)
project(litlaunch-library-api-tests VERSION 0.1.3.1 LANGUAGES C)
set(CMAKE_C_STANDARD 90)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(LITLAUNCH_LIBRARY_API_TESTS_VERSION "${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}.${PROJECT_VERSION_PATCH}+tweak.${PROJECT_VERSION_TWEAK}")

configure_file(src/main/private/config.h.in private/config.h)

add_executable(litlaunch-library-api-tests src/main/c/run.c)
target_include_directories(litlaunch-library-api-tests PUBLIC ../src/main/public)
target_include_directories(litlaunch-library-api-tests PUBLIC include src/main/public ${CMAKE_CURRENT_BINARY_DIR}/public)
target_include_directories(litlaunch-library-api-tests PUBLIC include src/main/private ${CMAKE_CURRENT_BINARY_DIR}/private)
target_link_libraries(litlaunch-library-api-tests LINK_PUBLIC litlaunch-library-api)

set_target_properties(
        litlaunch-library-api-tests
        PROPERTIES
        OUTPUT_NAME "litlaunch-library-api-tests-${LITLAUNCH_LIBRARY_API_TESTS_VERSION}${LITLAUNCH_PLATFORM_SUFFIX}"
)

if(EMSCRIPTEN)
    # Emit a Node-runnable .js loader + .wasm module. EXIT_RUNTIME makes
    # main()'s return value (and failed asserts) become the process exit code.
    set_target_properties(litlaunch-library-api-tests PROPERTIES SUFFIX ".js")
    target_link_options(litlaunch-library-api-tests PRIVATE
            "-sENVIRONMENT=node"
            "-sEXIT_RUNTIME=1"
            "$<$<CONFIG:Debug>:-sASSERTIONS=2>")
endif()

add_custom_command(TARGET litlaunch-library-api-tests POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy
        "$<TARGET_FILE:litlaunch-library-api-tests>"
        "${PROJECT_SOURCE_DIR}/../../builds/$<TARGET_FILE_NAME:litlaunch-library-api-tests>"
        COMMENT "Copying to output directory")

if(EMSCRIPTEN)
    add_custom_command(TARGET litlaunch-library-api-tests POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E copy
            "$<TARGET_FILE_DIR:litlaunch-library-api-tests>/$<TARGET_FILE_BASE_NAME:litlaunch-library-api-tests>.wasm"
            "${PROJECT_SOURCE_DIR}/../../builds/$<TARGET_FILE_BASE_NAME:litlaunch-library-api-tests>.wasm"
            COMMENT "Copying wasm module to output directory")
endif()

# Under Emscripten, CMAKE_CROSSCOMPILING_EMULATOR (node) is applied automatically.
add_test(NAME litlaunch-library-api-tests COMMAND litlaunch-library-api-tests)
