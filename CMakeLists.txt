cmake_minimum_required(VERSION 3.32)
project(drocc LANGUAGES C CXX)

add_library(drocc_warn INTERFACE)

set(CMAKE_C_STANDARD 23)
target_compile_features(drocc_warn INTERFACE c_std_23)

set(gcc_clang_warnings
    -Wall
    -Wextra
    -Wpedantic
)

set(msvc_warnings
    /W4
    /permissive-
)

target_compile_options(drocc_warn INTERFACE
    $<$<AND:$<COMPILE_LANGUAGE:C>,$<C_COMPILER_ID:GNU,Clang,AppleClang>>:${gcc_clang_warnings}>
    $<$<AND:$<COMPILE_LANGUAGE:C>,$<C_COMPILER_ID:MSVC>>:${msvc_warnings}>
)

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/InternalModules.cmake")
  include("${CMAKE_CURRENT_SOURCE_DIR}/InternalModules.cmake")
  message(STATUS "Loaded modules natively from drocc directories.")
else()
  find_package(Saulgood REQUIRED)
  message(STATUS "Loaded modules from system installation.")
endif()

set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_compile_options(-fmacro-prefix-map=${CMAKE_SOURCE_DIR}/=)

# libraries
add_subdirectory(core)
add_subdirectory(amalgamator)
add_subdirectory(macromancer)
add_subdirectory(saulgood)
add_subdirectory(sgrun)

add_subdirectory(chu80)
add_subdirectory(chasm)

add_subdirectory(macromancer/tests macromancer_tests)

add_subdirectory(skuld)
