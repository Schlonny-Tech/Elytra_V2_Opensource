# Elytra Project
# Owned and made by Schlonny
# License: STS 1
# Repository: https://github.com/Schlonny-Tech/Elytra-V2
#
# This software is proprietary. All rights reserved.
#
# Note: Pipe connection and networking functionality removed for future use
# to prevent leaking of internal systems.

cmake_minimum_required(VERSION 3.16)
project(ElytraInjector VERSION 2.0.0 LANGUAGES C CXX)

set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)

set(CMAKE_C_COMPILER x86_64-w64-mingw32-gcc)
set(CMAKE_CXX_COMPILER x86_64-w64-mingw32-g++)
set(CMAKE_RC_COMPILER x86_64-w64-mingw32-windres)

set(CMAKE_FIND_ROOT_PATH /usr/x86_64-w64-mingw32)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_C_STANDARD 11)

set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -static -static-libgcc -static-libstdc++ -O2")
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -static -static-libgcc -O2")
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -static -Wl,--gc-sections -Wl,--strip-all -s")
set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -static -Wl,--gc-sections -Wl,--strip-all -s")

set(DEPS_DIR ${CMAKE_SOURCE_DIR}/deps)

set(FUNCHOOK_DIR ${DEPS_DIR}/funchook)
set(FUNCHOOK_LIB ${FUNCHOOK_DIR}/build/libfunchook.a)
set(DISTORM_LIB ${FUNCHOOK_DIR}/build/libdistorm.a)

if(NOT (EXISTS ${FUNCHOOK_LIB} AND EXISTS ${DISTORM_LIB}))
    message(FATAL_ERROR "funchook or distorm not built")
endif()

file(GLOB ELYTRA_SRC src/module/*.cpp)

add_library(elytra SHARED ${ELYTRA_SRC})

target_include_directories(elytra PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${FUNCHOOK_DIR}/include
)

target_link_libraries(elytra PRIVATE
    ${FUNCHOOK_LIB}
    ${DISTORM_LIB}
   glu32 user32 psapi shlwapi advapi32 gdi32 dwmapi imm32 winmm ole32 kernel32 ws2_32 winhttp
)

target_compile_definitions(elytra PRIVATE
    _WIN32_WINNT=0x0600 WINVER=0x0600 _WIN32 _WIN64 _WINDOWS
)

set_target_properties(elytra PROPERTIES
    OUTPUT_NAME elytra
    PREFIX ""
    SUFFIX ".dll"
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
)

set(INJECTOR_SOURCES
    src/injector/injector.cpp
    src/injector/pidfinder.cpp
)

add_executable(injector WIN32 ${INJECTOR_SOURCES})

target_include_directories(injector PRIVATE
    ${CMAKE_SOURCE_DIR}/include
)

target_link_libraries(injector PRIVATE
    user32 kernel32 psapi shlwapi ws2_32 winhttp
)

target_compile_definitions(injector PRIVATE
    _WIN32_WINNT=0x0600 WINVER=0x0600
)

set_target_properties(injector PROPERTIES
    OUTPUT_NAME injector
    SUFFIX ".exe"
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
)
