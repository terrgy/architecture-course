cmake_minimum_required(VERSION 3.24)
project(pos LANGUAGES C CXX)

set(CMAKE_CXX_EXTENSIONS OFF)

add_subdirectory(src/domain)
add_subdirectory(src/application)
add_subdirectory(src/infrastructure/repo)

add_executable(pos src/main.cpp)
target_link_libraries(pos PRIVATE pos_application)

option(BUILD_TESTING "Build the POS test suite" OFF)
include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
