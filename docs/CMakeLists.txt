find_package(Python3 COMPONENTS Interpreter REQUIRED)
find_package(Doxygen QUIET)

if(NOT DOXYGEN_FOUND)
    message(WARNING "Doxygen was not found; the docs target is disabled")
    return()
endif()

set(DOXYGEN_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
set(DOXYGEN_HAVE_DOT "NO")
find_program(DOXYGEN_DOT_EXECUTABLE dot)
if(DOXYGEN_DOT_EXECUTABLE)
    set(DOXYGEN_HAVE_DOT "YES")
endif()

configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/Doxyfile.in"
    "${CMAKE_CURRENT_BINARY_DIR}/Doxyfile"
    @ONLY
)

add_custom_target(
    docs
    COMMAND "${DOXYGEN_EXECUTABLE}" "${CMAKE_CURRENT_BINARY_DIR}/Doxyfile"
    COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/doxygen_aliases.py"
            --html "${DOXYGEN_OUTPUT_DIRECTORY}/html"
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
    COMMENT "Generating API documentation with Doxygen"
    VERBATIM
)
