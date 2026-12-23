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
    "${CPS1_DIR}/src/cps1_estado.c"
    "${CPS1_DIR}/src/cps1_load.c"
    "${CPS1_DIR}/src/cps1_oraculo.c"
    "${CPS1_DIR}/src/cps1_placa.c"
    "${CPS1_DIR}/src/cps1_sonido.c"
    "${CPS1_DIR}/src/cps1_video.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/${id}_sets.c"
    "${NUCLEOS}/crc32/crc32.c"
    "${NUCLEOS}/estado/estado.c"
    "${NUCLEOS}/m68k/m68k.c"
    "${NUCLEOS}/m68k/m68k_dis.c"
    "${NUCLEOS}/m68k_irq/m68k_irq.c"
    "${NUCLEOS}/okim6295/okim6295.c"
    "${NUCLEOS}/png/png.c"
    "${NUCLEOS}/remuestreo/lofi.c"
    "${NUCLEOS}/sha1/sha1.c"
    "${NUCLEOS}/ym2151/opm.c"
    "${NUCLEOS}/ym2151/opm_temporizadores.c"
    "${NUCLEOS}/z80/z80.c")
  target_include_directories(${id}_core PUBLIC
    "${CPS1_DIR}/src"
    "${NUCLEOS}/crc32"
    "${NUCLEOS}/estado"
    "${NUCLEOS}/m68k"
    "${NUCLEOS}/m68k_irq"
    "${NUCLEOS}/okim6295"
    "${NUCLEOS}/png"
    "${NUCLEOS}/remuestreo"
    "${NUCLEOS}/sha1"
    "${NUCLEOS}/ym2151"
    "${NUCLEOS}/z80")

  add_executable(${id}check "${CPS1_DIR}/tools/cps1check.c")
  target_link_libraries(${id}check PRIVATE ${id}_core)

  # El recompilador del 68000 (G3): el generador común con lo de la placa
  add_executable(${id}recomp "${CPS1_DIR}/tools/cps1recomp.c" "${NUCLEOS}/m68k_gen/m68k_gen.c")
  target_include_directories(${id}recomp PRIVATE "${NUCLEOS}/m68k_gen")
  target_link_libraries(${id}recomp PRIVATE ${id}_core)

  # Corre el juego y escribe el volcado del oráculo: con el intérprete (G2) y, con CPS1_ROMS, también con su código
  # recompilado (G3)
  add_executable(${id}run "${CPS1_DIR}/tools/cps1run.c")
  target_link_libraries(${id}run PRIVATE ${id}_core)

  set(programas ${id}run)
  set(set_ ${id})
  # El juego con la ventana común (frontal, sobre SDL3): juegos/<id>/driver.c es lo único que pone cada juego
  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/driver.c")
    include("${RAIZ}/frontal/frontal.cmake")
    if(TARGET arcade_frontal)
      arcade_juego(${id} driver.c "${CPS1_DIR}/src/cps1_driver.c")
      target_link_libraries(${id} PRIVATE ${id}_core)
      list(APPEND programas ${id})
    endif()
  endif()

  if(CPS1_ROMS)
    cps1_recompilado(${id} ${programas})
    if(CPS1_SET)
      set(set_ "${CPS1_SET}")
    endif()
  endif()
  if(TARGET ${id} AND TARGET arcade_frontal)
    target_compile_definitions(${id} PRIVATE CPS1_SET_RECOMP="${set_}")
  endif()

  # Sin ROM solo se puede listar la tabla de sets; el cargador y el bus se prueban en placas/cps1/tests
  add_test(NAME sets COMMAND ${id}check --listar)
endfunction()

# El código recompilado de un set, generado durante el build desde las ROM del usuario; queda en la carpeta del build
function(cps1_recompilado id)
  if(NOT IS_DIRECTORY "${CPS1_ROMS}/${id}")
    message(FATAL_ERROR "CPS1_ROMS debe contener la carpeta del set padre: no existe ${CPS1_ROMS}/${id}")
  endif()
  set(set_ "${CPS1_SET}")
  if(NOT set_)
    set(set_ ${id})
  endif()
  set(GEN_DIR "${CMAKE_BINARY_DIR}/gen")
  set(GEN_SRC "${GEN_DIR}/dispatch.c")
  # Mismo número que M68K_GEN_ARCHIVOS en nucleos/m68k_gen/m68k_gen.h
  foreach(nn RANGE 0 31)
    if(nn LESS 10)
      list(APPEND GEN_SRC "${GEN_DIR}/code_0${nn}.c")
    else()
      list(APPEND GEN_SRC "${GEN_DIR}/code_${nn}.c")
    endif()
  endforeach()

  file(GLOB TRAZAS "${CPS1_TRAZAS_DIR}/*.trace")
  set(TRAZAS_ARGS)
  foreach(t ${TRAZAS})
    list(APPEND TRAZAS_ARGS --trace "${t}")
  endforeach()

  add_custom_command(
    OUTPUT ${GEN_SRC} "${GEN_DIR}/cps1_gen.h"
    COMMAND ${id}recomp "${CPS1_ROMS}/${id}" --set "${set_}" -o "${GEN_DIR}" ${TRAZAS_ARGS}
    DEPENDS ${id}recomp ${TRAZAS}
    COMMENT "${id}recomp: generando el código de ${set_}"
    VERBATIM)

  add_library(${id}_recompilado STATIC "${CPS1_DIR}/src/cps1_recomp.c" ${GEN_SRC})
  target_include_directories(${id}_recompilado PUBLIC "${GEN_DIR}")
  target_link_libraries(${id}_recompilado PUBLIC ${id}_core)
  # El código generado, optimizado aunque el build sea Debug; los avisos de etiquetas y funciones sin usar son esperables
  set_source_files_properties(${GEN_SRC} PROPERTIES COMPILE_OPTIONS
    "-O1;-Wno-unused-label;-Wno-unused-function;-Wno-unused-variable;-Wno-unused-parameter")

  foreach(p ${ARGN})
    target_compile_definitions(${p} PRIVATE CPS1_CON_RECOMP)
    target_link_libraries(${p} PRIVATE ${id}_recompilado)
  endforeach()
  target_compile_definitions(${id}run PRIVATE CPS1_SET_RECOMP="${set_}")
endfunction()

set(CPS1_ROMS "" CACHE PATH "Carpeta que contiene sf2/, sf2ce/...: con ella se genera el código recompilado")
set(CPS1_SET "" CACHE STRING "Set del que se genera el código recompilado (vacío: el padre)")
set(CPS1_TRAZAS_DIR "${CMAKE_BINARY_DIR}/trazas" CACHE PATH "Trazas (*.trace, de <juego>run --trace) para el descubrimiento")
