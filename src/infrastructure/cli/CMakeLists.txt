find_package(CLI11 2.4 CONFIG QUIET)
if(NOT TARGET CLI11::CLI11)
    include(FetchContent)
    set(CLI11_BUILD_TESTS OFF)
    set(CLI11_BUILD_EXAMPLES OFF)
    set(CLI11_BUILD_DOCS OFF)
    FetchContent_Declare(
        cli11
        URL https://github.com/CLIUtils/CLI11/archive/refs/tags/v2.7.2.tar.gz
        URL_HASH SHA256=46eef3101da70852ec7af026e09d485ccee81813331c8c6052d39344443b83da
        TLS_VERIFY ON
    )
    FetchContent_MakeAvailable(cli11)
endif()

add_library(pos_cli STATIC
    console.cpp
    student_commands.cpp
    rubric_commands.cpp
    criterion_commands.cpp
    enrollment_commands.cpp
    evaluation_commands.cpp
    total_commands.cpp
)
target_include_directories(pos_cli PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(pos_cli PUBLIC pos_application pos_export PRIVATE CLI11::CLI11)
