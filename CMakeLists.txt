cmake_minimum_required(VERSION 3.14)
project(sentinel_stream)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# --- Declare dependencies (both before MakeAvailable) ---
FetchContent_Declare(
    nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.hpp
    DOWNLOAD_NO_EXTRACT TRUE
    DOWNLOAD_DIR ${CMAKE_SOURCE_DIR}/external
)

FetchContent_Declare(
    spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog.git
    GIT_TAG        v1.13.0
)

FetchContent_MakeAvailable(nlohmann_json spdlog)

# --- Executable ---
add_executable(sentinel_stream src/main.cpp)

target_compile_options(sentinel_stream PRIVATE -Wall -Wextra -Wpedantic)

target_include_directories(sentinel_stream PRIVATE 
    include/
    external/       # ← add this for json.hpp
)

find_package(Threads REQUIRED)
target_link_libraries(sentinel_stream PRIVATE spdlog::spdlog Threads::Threads)
