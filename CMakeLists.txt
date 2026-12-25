cmake_minimum_required(VERSION 3.28)
project(cassiter LANGUAGES C CXX)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
option(BUILD_TESTING "Build dependency tests" OFF)

foreach(lib IN ITEMS mudmux lpcvm)
    if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/libs/${lib}/CMakeLists.txt")
        message(FATAL_ERROR "Missing libs/${lib}. Run git submodule update --init --recursive from the repository root.")
    endif()
endforeach()

# FetchContent uses the first declaration. Lock the upstream release tags
# to their tested commits. Mudmux already pins yaml-cpp by commit.
include(FetchContent)
FetchContent_Declare(spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog.git
    GIT_TAG 79524ddd08a4ec981b7fea76afd08ee05f83755d # v1.17.0
    OVERRIDE_FIND_PACKAGE)
FetchContent_Declare(argparse
    GIT_REPOSITORY https://github.com/p-ranav/argparse.git
    GIT_TAG 3eda91b2e1ce7d569f84ba295507c4cd8fd96910 # v3.2
    OVERRIDE_FIND_PACKAGE)

add_subdirectory(libs/mudmux EXCLUDE_FROM_ALL)
add_subdirectory(libs/lpcvm EXCLUDE_FROM_ALL)

add_executable(cassiter src/server.cpp src/script.cpp src/game.cpp)
target_compile_features(cassiter PRIVATE cxx_std_20)
target_include_directories(cassiter PRIVATE "${CMAKE_BINARY_DIR}")
target_link_libraries(cassiter PRIVATE mudmux::mudmux lpcvm spdlog::spdlog)

add_custom_target(check
    COMMAND python3 "${CMAKE_CURRENT_SOURCE_DIR}/tests/check.py" "$<TARGET_FILE:cassiter>"
    DEPENDS cassiter
    USES_TERMINAL
    VERBATIM)
