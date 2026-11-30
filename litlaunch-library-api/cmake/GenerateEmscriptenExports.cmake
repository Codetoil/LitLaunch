# Scans C headers for extern function declarations and writes an Emscripten
# EXPORTED_FUNCTIONS response file (a JSON array of "_name" strings).
#
# Usage (script mode):
#   cmake -DOUTPUT=<file> -DHEADERS=<h1;h2;...> [-DEXTRA=<_sym1;_sym2>] -P GenerateEmscriptenExports.cmake

if(NOT OUTPUT OR NOT HEADERS)
    message(FATAL_ERROR "GenerateEmscriptenExports: OUTPUT and HEADERS must be set")
endif()

set(_symbols ${EXTRA})

foreach(_header IN LISTS HEADERS)
    file(READ "${_header}" _src)

    # Avoid list-separator surprises before splitting on ';'.
    string(REPLACE "[" "" _src "${_src}")
    string(REPLACE "]" "" _src "${_src}")

    # Strip /* */ comments (non-greedy emulation: no '*' followed by '/').
    string(REGEX REPLACE "/\\*([^*]|\\*+[^*/])*\\*+/" "" _src "${_src}")
    # Strip // comments and preprocessor lines.
    string(REGEX REPLACE "//[^\n]*" "" _src "${_src}")
    string(REGEX REPLACE "(^|\n)[ \t]*#[^\n]*" "\\1" _src "${_src}")
    # Drop brace bodies (struct/enum members), repeated to handle nesting.
    set(_prev "")
    while(NOT _prev STREQUAL _src)
        set(_prev "${_src}")
        string(REGEX REPLACE "{[^{}]*}" "" _src "${_src}")
    endwhile()

    # One declaration per ';'-separated element.
    string(REPLACE "\\" "" _src "${_src}")
    foreach(_decl IN LISTS _src)
        string(STRIP "${_decl}" _decl)
        # Only explicitly 'extern' declarations are part of the exported API.
        if(NOT _decl MATCHES "^extern[ \t\r\n]")
            continue()
        endif()
        # A function declaration has an identifier followed by '(' that is
        # not the '(*' of a function-pointer declarator (extern variables
        # have no '(' and are skipped).
        if(_decl MATCHES "([A-Za-z_][A-Za-z0-9_]*)[ \t\r\n]*\\([^*]")
            list(APPEND _symbols "_${CMAKE_MATCH_1}")
        endif()
    endforeach()
endforeach()

list(REMOVE_DUPLICATES _symbols)
list(SORT _symbols)

set(_json "[")
set(_sep "")
foreach(_sym IN LISTS _symbols)
    string(APPEND _json "${_sep}\n  \"${_sym}\"")
    set(_sep ",")
endforeach()
string(APPEND _json "\n]\n")

# Only touch the file when it changes, so the link step isn't re-run needlessly.
file(CONFIGURE OUTPUT "${OUTPUT}" CONTENT "${_json}" @ONLY)
