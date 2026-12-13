cmake_minimum_required(VERSION 3.20)
project(sunsetriders C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(NOT MSVC)
  add_compile_options(-Wall -Wextra)
endif()

# Núcleo de la placa: 68000 de retrorecomp (src/cpu/m68k), su host y su bus (src/machine)
add_library(ss_core STATIC
  src/cpu/m68k/m68k.c
  src/machine/ss_bus.c
  src/machine/ss_load.c
  src/common/sha1.c)
target_include_directories(ss_core PUBLIC
  src/machine
  src/cpu/m68k
  src/common)
if(UNIX)
  target_link_libraries(ss_core PUBLIC m)
endif()

# Comprueba el programa de tus ROMs (CRC-32 y SHA-1 de MAME) y corre unas instrucciones
add_executable(sscheck tools/sscheck/sscheck.c)
target_link_libraries(sscheck PRIVATE ss_core)

# Pruebas sin ROMs: bus, entrelazado y CRC-32
add_executable(test_load tests/machine/test_load.c)
target_link_libraries(test_load PRIVATE ss_core)

# SingleStepTests del 68000 (los archivos de prueba no se versionan; ver docs/PLAN.md, F1)
add_executable(m68ktest tests/cpu/m68ktest.c)
target_include_directories(m68ktest PRIVATE tests/cpu)
target_link_libraries(m68ktest PRIVATE ss_core)

enable_testing()
add_test(NAME load COMMAND test_load)
