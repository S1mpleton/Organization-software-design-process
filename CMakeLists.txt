cmake_minimum_required(VERSION 3.16)
project(Practice4 LANGUAGES CXX)

if(MSVC)
    add_compile_options(/utf-8)
endif()

add_library(commands STATIC commands.cpp)
target_compile_features(commands PUBLIC cxx_std_17)
target_include_directories(commands PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")

add_executable(practice4 main.cpp)
target_link_libraries(practice4 PRIVATE commands)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(unit_tests)
endif()
