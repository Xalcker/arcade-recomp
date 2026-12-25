# El programa `arcade`: lista los juegos, busca sus ROM, los recompila y los lanza. Necesita SDL3 (frontal/README.md).
#
#   cmake -S arcade -B build/arcade -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/arcade
#
# Los juegos los prepara con el CMake, el Ninja, el clang y el SDL3 de este build.
cmake_minimum_required(VERSION 3.20)
project(arcade C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(NOT MSVC)
  add_compile_options(-Wall -Wextra)
endif()
if(WIN32)
  add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
endif()

get_filename_component(RAIZ "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
include("${RAIZ}/nucleos/nucleos.cmake")
include("${RAIZ}/frontal/frontal.cmake")
if(NOT TARGET arcade_frontal)
  message(FATAL_ERROR "arcade necesita SDL3: define SDL3_DIR (ver frontal/README.md)")
endif()

add_executable(arcade src/carpetas.c src/catalogo.c src/comprobar.c src/json.c src/lista.c src/preparar.c src/principal.c)
arcade_nucleos(arcade crc32)
arcade_ventana(arcade)

# Simpsons lleva C++: su compilador es el que acompaña al de C
get_filename_component(carpeta_clang "${CMAKE_C_COMPILER}" DIRECTORY)
find_program(ARCADE_CXX NAMES clang++ HINTS "${carpeta_clang}" DOC "El compilador de C++ para preparar los juegos que lo usan")
if(NOT ARCADE_CXX)
  set(ARCADE_CXX "")
endif()
set(ninja "")
if(CMAKE_GENERATOR STREQUAL "Ninja")
  set(ninja "${CMAKE_MAKE_PROGRAM}")
endif()
target_compile_definitions(arcade PRIVATE "ARCADE_REPO=\"${RAIZ}\"" "ARCADE_CMAKE=\"${CMAKE_COMMAND}\"" "ARCADE_NINJA=\"${ninja}\""
  "ARCADE_CC=\"${CMAKE_C_COMPILER}\"" "ARCADE_CXX=\"${ARCADE_CXX}\"" "ARCADE_SDL3_DIR=\"${SDL3_DIR}\"")
