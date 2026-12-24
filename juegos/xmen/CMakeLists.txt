# X-Men (Konami 1992): los programas del juego sobre los núcleos comunes del repo.
#
#   cmake -S juegos/xmen -B build/xmen -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/xmen
#   build/xmen/xmencheck RUTA/roms/xmen --todos
#   build/xmen/xmenrun RUTA/roms/xmen --dump-frames volcado.txt
cmake_minimum_required(VERSION 3.20)
project(xmen C)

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

add_library(xmen_core STATIC
  src/xmen_bus.c
  src/xmen_load.c
  src/xmen_oraculo.c
  src/xmen_placa.c
  ${NUCLEOS}/crc32/crc32.c
  ${NUCLEOS}/er5911/eeprom_er5911.c
  ${NUCLEOS}/k052109/k052109.c
  ${NUCLEOS}/k053247/k053247.c
  ${NUCLEOS}/k053251/k053251.c
  ${NUCLEOS}/m68k/m68k.c
  ${NUCLEOS}/m68k/m68k_dis.c
  ${NUCLEOS}/m68k_irq/m68k_irq.c
  ${NUCLEOS}/sha1/sha1.c)
target_include_directories(xmen_core PUBLIC
  src
  ${NUCLEOS}/crc32
  ${NUCLEOS}/er5911
  ${NUCLEOS}/k052109
  ${NUCLEOS}/k053247
  ${NUCLEOS}/k053251
  ${NUCLEOS}/m68k
  ${NUCLEOS}/m68k_irq
  ${NUCLEOS}/sha1)

add_executable(xmencheck tools/xmencheck.c)
target_link_libraries(xmencheck PRIVATE xmen_core)

add_executable(xmenrun tools/xmenrun.c)
target_link_libraries(xmenrun PRIVATE xmen_core)
