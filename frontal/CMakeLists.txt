# La ventana común por sí sola, con un juego de mentira para probarla sin ROM (tests/test_frontal.py la compila así):
#
#   cmake -S frontal -B build/frontal -G Ninja -DCMAKE_C_COMPILER=clang
#   cmake --build build/frontal
cmake_minimum_required(VERSION 3.20)
project(arcade_frontal C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(NOT MSVC)
  add_compile_options(-Wall -Wextra)
endif()
if(WIN32)
  add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
endif()

include("${CMAKE_CURRENT_SOURCE_DIR}/../placas/comun/comun.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/frontal.cmake")
if(TARGET arcade_frontal)
  arcade_juego(juego_prueba tests/juego_prueba.c)
  arcade_descripcion(juego_prueba)
endif()
