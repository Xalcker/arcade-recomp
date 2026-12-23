# Snow Bros (Toaplan 1990): los programas del juego sobre los núcleos comunes del repo.
#
#   cmake -S juegos/snowbros -B build/snowbros -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/snowbros
#   build/snowbros/snowbroscheck RUTA/roms/snowbros --todos
cmake_minimum_required(VERSION 3.20)
project(snowbros C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(NOT MSVC)
  add_compile_options(-Wall -Wextra)
endif()
if(WIN32)
  add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
endif()

get_filename_component(RAIZ "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
set(NUCLEOS "${RAIZ}/nucleos")

add_library(snowbros_core STATIC
  src/snowbros_bus.c
  src/snowbros_load.c
  src/snowbros_oraculo.c
  src/snowbros_placa.c
  ${NUCLEOS}/crc32/crc32.c
  ${NUCLEOS}/m68k/m68k.c
  ${NUCLEOS}/m68k/m68k_dis.c
  ${NUCLEOS}/m68k_irq/m68k_irq.c
  ${NUCLEOS}/sha1/sha1.c)
target_include_directories(snowbros_core PUBLIC
  src
  ${NUCLEOS}/crc32
  ${NUCLEOS}/m68k
  ${NUCLEOS}/m68k_irq
  ${NUCLEOS}/sha1)

add_executable(snowbroscheck tools/snowbroscheck.c)
target_link_libraries(snowbroscheck PRIVATE snowbros_core)

add_executable(snowbrosrun tools/snowbrosrun.c)
target_link_libraries(snowbrosrun PRIVATE snowbros_core)

enable_testing()
