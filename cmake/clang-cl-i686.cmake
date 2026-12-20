# Cross-compiles to 32-bit Windows (MSVC ABI) using the headers and libraries
# that scripts/setup-toolchain.sh places in .toolchain/winsdk.
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86)

set(CMAKE_C_COMPILER clang-cl)
set(CMAKE_CXX_COMPILER clang-cl)
set(CMAKE_C_COMPILER_TARGET i686-pc-windows-msvc)
set(CMAKE_CXX_COMPILER_TARGET i686-pc-windows-msvc)
set(CMAKE_LINKER lld-link)
set(CMAKE_AR llvm-lib)

get_filename_component(_winsdk "${CMAKE_CURRENT_LIST_DIR}/../.toolchain/winsdk" ABSOLUTE)
if(NOT EXISTS "${_winsdk}/crt/include")
    message(FATAL_ERROR "No ${_winsdk}; run scripts/setup-toolchain.sh first")
endif()

set(_inc "")
foreach(_dir crt/include sdk/include/ucrt sdk/include/um sdk/include/shared)
    string(APPEND _inc " /imsvc \"${_winsdk}/${_dir}\"")
endforeach()
set(CMAKE_C_FLAGS_INIT "${_inc}")
set(CMAKE_CXX_FLAGS_INIT "${_inc}")

set(_link "/manifest:no")
foreach(_dir crt/lib/x86 sdk/lib/ucrt/x86 sdk/lib/um/x86)
    string(APPEND _link " \"/libpath:${_winsdk}/${_dir}\"")
endforeach()
set(CMAKE_EXE_LINKER_FLAGS_INIT "${_link}")
set(CMAKE_SHARED_LINKER_FLAGS_INIT "${_link}")

set(CMAKE_FIND_ROOT_PATH "${_winsdk}")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)

# xwin does not provide the debug CRT, so CMake's compiler check must not use it.
set(CMAKE_TRY_COMPILE_CONFIGURATION Release)
