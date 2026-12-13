cmake_minimum_required(VERSION 3.20)
project(sunsetriders C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(NOT MSVC)
  add_compile_options(-Wall -Wextra)
endif()

# Núcleo de la placa: 68000 y Z80 de retrorecomp (src/cpu/m68k, src/cpu/z80), sus hosts, su bus (src/machine),
# E/S, EEPROM, protección, sonido y control de cuadros
add_library(ss_core STATIC
  src/cpu/m68k/m68k.c
  src/cpu/z80/z80.c
  src/machine/eeprom_er5911.c
  src/machine/ss_bus.c
  src/machine/ss_io.c
  src/machine/ss_load.c
  src/machine/ss_placa.c
  src/machine/ss_prot.c
  src/machine/ss_sonido.c
  src/common/sha1.c)
target_include_directories(ss_core PUBLIC
  src/machine
  src/cpu/m68k
  src/cpu/z80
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

# Pruebas sin ROMs de F2: EEPROM ER5911, E/S, protección, IRQ y watchdog
add_executable(test_eeprom tests/machine/test_eeprom.c)
target_link_libraries(test_eeprom PRIVATE ss_core)
add_executable(test_io tests/machine/test_io.c)
target_link_libraries(test_io PRIVATE ss_core)
add_executable(test_sonido tests/machine/test_sonido.c)
target_link_libraries(test_sonido PRIVATE ss_core)

# SingleStepTests del 68000 (los archivos de prueba no se versionan; ver docs/PLAN.md, F1)
add_executable(m68ktest tests/cpu/m68ktest.c)
target_include_directories(m68ktest PRIVATE tests/cpu)
target_link_libraries(m68ktest PRIVATE ss_core)

enable_testing()
add_test(NAME load COMMAND test_load)
add_test(NAME eeprom COMMAND test_eeprom)
add_test(NAME io COMMAND test_io)
add_test(NAME sonido COMMAND test_sonido)
