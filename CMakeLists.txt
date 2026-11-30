cmake_minimum_required(VERSION 3.24)
project(pos LANGUAGES C CXX)

set(CMAKE_CXX_EXTENSIONS OFF)

add_subdirectory(src/domain)
add_subdirectory(src/application)
add_subdirectory(src/infrastructure/repo)
add_subdirectory(src/infrastructure/export)
add_subdirectory(src/infrastructure/cli)

include(FetchContent)
FetchContent_Declare(
    pos_boost_di
    GIT_REPOSITORY https://github.com/boost-ext/di.git
    GIT_TAG 20b6454c889f23c1e7c9eb5136cd7e3d6f6d718d # v1.3.2
    SOURCE_SUBDIR include
)
FetchContent_MakeAvailable(pos_boost_di)

add_executable(pos src/main.cpp src/bootstrap/configured_transaction_factory.cpp)
target_include_directories(pos SYSTEM PRIVATE "${pos_boost_di_SOURCE_DIR}/include")
target_link_libraries(pos PRIVATE pos_cli pos_repositories)

option(BUILD_TESTING "Build the POS test suite" OFF)
include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
