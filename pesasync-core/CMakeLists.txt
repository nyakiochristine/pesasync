cmake_minimum_required(VERSION 3.20)

project(pesasync_core VERSION 0.1.0 LANGUAGES CXX)

find_package(Threads REQUIRED)
include(FetchContent)

FetchContent_Declare(
    httplib
    GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
    GIT_TAG v0.18.3
    GIT_SHALLOW TRUE
)
FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(httplib nlohmann_json)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(pesasync-core
    src/main.cpp
    src/ledger.cpp
    src/wal.cpp
    src/sync_client.cpp
    src/sync_checkpoint.cpp
    src/sync_worker.cpp
)

target_include_directories(pesasync-core PRIVATE include)
target_link_libraries(pesasync-core PRIVATE Threads::Threads httplib::httplib nlohmann_json::nlohmann_json)

target_compile_options(pesasync-core PRIVATE
    $<$<CXX_COMPILER_ID:AppleClang,Clang,GNU>:-Wall -Wextra -Wpedantic>
)

enable_testing()
add_executable(pesasync-core-tests
    tests/ledger_tests.cpp
    src/ledger.cpp
    src/wal.cpp
    src/sync_checkpoint.cpp
)
target_include_directories(pesasync-core-tests PRIVATE include)
target_link_libraries(pesasync-core-tests PRIVATE Threads::Threads)
target_compile_options(pesasync-core-tests PRIVATE
    $<$<CXX_COMPILER_ID:AppleClang,Clang,GNU>:-Wall -Wextra -Wpedantic>
)
add_test(NAME pesasync-core-tests COMMAND pesasync-core-tests)
