cmake_minimum_required(VERSION 3.20)
project(fo3_mixed_input LANGUAGES CXX)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "Fallout 3 is a 32-bit process; configure for Win32/i686")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# Static CRT, so the Proton prefix needs no VC++ redistributable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

add_library(fo3_mixed_input SHARED
    src/main.cpp
    src/log.cpp
    src/look_hook.cpp
    src/map_hook.cpp
    src/patch.cpp
    src/plugin_path.cpp
    src/settings.cpp
    src/tuning_log.cpp
    src/version.cpp
    src/exports.def)
target_compile_definitions(fo3_mixed_input PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(fo3_mixed_input PRIVATE /W4 /WX)
target_link_libraries(fo3_mixed_input PRIVATE version)
