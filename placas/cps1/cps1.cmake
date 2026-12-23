# Lo que comparten los juegos de CPS1: cada juegos/<id>/CMakeLists.txt incluye este archivo y llama cps1_juego(<id>).
#
#   cmake -S juegos/sf2 -B build/sf2 -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
#
# G2 (arranque): la placa (cargador, bus, E/S e IRQ) sobre nucleos/m68k, <id>check para comprobar las ROM y <id>run para
# correr el juego sin ventana.
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(NOT MSVC)
  add_compile_options(-Wall -Wextra)
endif()
if(WIN32)
  add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
endif()

get_filename_component(CPS1_DIR "${CMAKE_CURRENT_LIST_DIR}" ABSOLUTE)
get_filename_component(RAIZ "${CPS1_DIR}/../.." ABSOLUTE)
set(NUCLEOS "${RAIZ}/nucleos")

# Aquí y no dentro de la función: ahí no alcanza al directorio y ctest no encontraría la prueba
enable_testing()

function(cps1_juego id)
  add_library(${id}_core STATIC
    "${CPS1_DIR}/src/cps1_bus.c"
    "${CPS1_DIR}/src/cps1_es.c"
    "${CPS1_DIR}/src/cps1_load.c"
    "${CPS1_DIR}/src/cps1_oraculo.c"
    "${CPS1_DIR}/src/cps1_placa.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/${id}_sets.c"
    "${NUCLEOS}/crc32/crc32.c"
    "${NUCLEOS}/m68k/m68k.c"
    "${NUCLEOS}/m68k/m68k_dis.c"
    "${NUCLEOS}/m68k_irq/m68k_irq.c"
    "${NUCLEOS}/sha1/sha1.c")
  target_include_directories(${id}_core PUBLIC
    "${CPS1_DIR}/src"
    "${NUCLEOS}/crc32"
    "${NUCLEOS}/m68k"
    "${NUCLEOS}/m68k_irq"
    "${NUCLEOS}/sha1")

  add_executable(${id}check "${CPS1_DIR}/tools/cps1check.c")
  target_link_libraries(${id}check PRIVATE ${id}_core)

  # Corre el juego con el intérprete y escribe el volcado del oráculo (G2)
  add_executable(${id}run "${CPS1_DIR}/tools/cps1run.c")
  target_link_libraries(${id}run PRIVATE ${id}_core)

  # Sin ROM solo se puede listar la tabla de sets; el cargador y el bus se prueban en placas/cps1/tests
  add_test(NAME sets COMMAND ${id}check --listar)
endfunction()
