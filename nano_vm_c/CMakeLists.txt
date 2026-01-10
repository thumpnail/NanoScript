# filename: /nano_vm_c/CMakeLists.txt

cmake_minimum_required(VERSION 3.16)

project(nano_vm_c
    VERSION 1.0.0
    DESCRIPTION "Nano VM C reference implementation for data-oriented ALN bytecode"
    LANGUAGES C) [web:0]

# Enable strict warnings for better VM safety on major compilers
if (MSVC)
    add_compile_options(/W4 /permissive-)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# VM core target
add_executable(nano_vm_c
    nanovm.c)

target_include_directories(nano_vm_c
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include)

# Example: enable position independent code if this gets turned into a shared lib later
set_target_properties(nano_vm_c PROPERTIES
    POSITION_INDEPENDENT_CODE ON)
