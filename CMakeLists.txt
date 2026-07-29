cmake_minimum_required(VERSION 3.21)

project(TreeInCpp LANGUAGES CXX)

file(GLOB SRC_FILES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.h"
)

add_executable(TreeInCpp
    ${SRC_FILES}
)

target_compile_features(TreeInCpp PRIVATE
    cxx_std_20
)

target_compile_options(TreeInCpp PRIVATE
    -Wall
    -Wextra
    -Wpedantic
    -O2
)