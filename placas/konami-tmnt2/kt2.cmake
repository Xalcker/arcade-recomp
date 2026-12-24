# Lo que comparten los juegos de la placa konami-tmnt2 (TMNT2 y Sunset Riders, de konami/tmnt2.cpp en MAME): cada
# juegos/<id>/CMakeLists.txt incluye este archivo y llama kt2_juego(<id> <programas>).
#
# De cada juego salen <programas>check (comprueba las ROM), <programas>recomp (el recompilador del 68000), el juego con la
# ventana común (<id>, si se encuentra SDL3) y la prueba de su driver. Lo que pone el juego está en juegos/<id>/: su
# kt2_juego.h, sus tablas de sets, su protección, sus formatos de archivo y sus programas.

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(NOT MSVC)
  add_compile_options(-Wall -Wextra)
endif()
if(WIN32)
  add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
endif()

get_filename_component(KT2_DIR "${CMAKE_CURRENT_LIST_DIR}" ABSOLUTE)
get_filename_component(RAIZ "${KT2_DIR}/../.." ABSOLUTE)
set(NUCLEOS "${RAIZ}/nucleos")

# Aquí y no dentro de la función: ahí no alcanza al directorio y ctest no encontraría las pruebas
enable_testing()

# La biblioteca <programas>_core con la placa y lo del juego, <programas>check, <programas>recomp, el juego con la ventana
# común y la prueba del driver. El juego agrega después sus programas de diagnóstico y sus pruebas, y si tiene las ROM llama
# kt2_recompilado
function(kt2_juego id programas)
  add_library(${programas}_core STATIC
    "${KT2_DIR}/src/kt2_bus.c"
    "${KT2_DIR}/src/kt2_estado.c"
    "${KT2_DIR}/src/kt2_io.c"
    "${KT2_DIR}/src/kt2_load.c"
    "${KT2_DIR}/src/kt2_oraculo.c"
    "${KT2_DIR}/src/kt2_placa.c"
    "${KT2_DIR}/src/kt2_sonido.c"
    "${KT2_DIR}/src/kt2_video.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/kt2_formato.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/kt2_sets.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/${programas}_prot.c"
    "${NUCLEOS}/crc32/crc32.c"
    "${NUCLEOS}/er5911/eeprom_er5911.c"
    "${NUCLEOS}/estado/estado.c"
    "${NUCLEOS}/k052109/k052109.c"
    "${NUCLEOS}/k053251/k053251.c"
    "${NUCLEOS}/k053260/k260.c"
    "${NUCLEOS}/m68k/m68k.c"
    "${NUCLEOS}/m68k/m68k_dis.c"
    "${NUCLEOS}/png/png.c"
    "${NUCLEOS}/sha1/sha1.c"
    "${NUCLEOS}/ym2151/opm.c"
    "${NUCLEOS}/z80/z80.c")
  target_include_directories(${programas}_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${KT2_DIR}/src"
    "${NUCLEOS}/crc32"
    "${NUCLEOS}/er5911"
    "${NUCLEOS}/estado"
    "${NUCLEOS}/k052109"
    "${NUCLEOS}/k053251"
    "${NUCLEOS}/k053260"
    "${NUCLEOS}/m68k"
    "${NUCLEOS}/png"
    "${NUCLEOS}/sha1"
    "${NUCLEOS}/ym2151"
    "${NUCLEOS}/z80")
  if(UNIX)
    target_link_libraries(${programas}_core PUBLIC m)
  endif()

  # Comprueba el programa de tus ROM (CRC-32 y SHA-1 de MAME) y corre unas instrucciones
  add_executable(${programas}check tools/${programas}check.c)
  target_link_libraries(${programas}check PRIVATE ${programas}_core)

  # El recompilador del 68000: el generador común con lo de la placa
  add_executable(${programas}recomp "${KT2_DIR}/tools/kt2recomp.c" "${NUCLEOS}/m68k_gen/m68k_gen.c")
  target_include_directories(${programas}recomp PRIVATE "${NUCLEOS}/m68k_gen")
  target_link_libraries(${programas}recomp PRIVATE ${programas}_core)

  # El driver para la ventana común, sin ROM y sin SDL
  add_executable(test_driver tests/test_driver.c)
  target_include_directories(test_driver PRIVATE "${RAIZ}/frontal")
  target_link_libraries(test_driver PRIVATE ${programas}_core)
  add_test(NAME driver COMMAND test_driver)

  # El juego con la ventana común (frontal, sobre SDL3): juegos/<id>/driver.c es lo único que pone cada juego
  include("${RAIZ}/frontal/frontal.cmake")
  if(TARGET arcade_frontal)
    arcade_juego(${id} driver.c "${KT2_DIR}/src/kt2_driver.c")
    target_link_libraries(${id} PRIVATE ${programas}_core)
  endif()
endfunction()

# El código recompilado de un set, generado durante el build desde las ROM del usuario: la biblioteca `biblioteca`, con el
# despachador y lo generado en `gen_dir`, enlazada a los programas que se pasen (y a la ventana, si la hay)
function(kt2_recompilado id programas biblioteca roms set_ gen_dir trazas_dir)
  if(NOT IS_DIRECTORY "${roms}")
    message(FATAL_ERROR "La carpeta de ROMs no es una carpeta: ${roms}")
  endif()
  set(GEN_SRC "${gen_dir}/dispatch.c")
  # Mismo número que M68K_GEN_ARCHIVOS en nucleos/m68k_gen/m68k_gen.h
  foreach(nn RANGE 0 31)
    if(nn LESS 10)
      list(APPEND GEN_SRC "${gen_dir}/code_0${nn}.c")
    else()
      list(APPEND GEN_SRC "${gen_dir}/code_${nn}.c")
    endif()
  endforeach()

  file(GLOB TRAZAS "${trazas_dir}/*.trace")
  set(TRAZAS_ARGS)
  foreach(t ${TRAZAS})
    list(APPEND TRAZAS_ARGS --trace "${t}")
  endforeach()

  add_custom_command(
    OUTPUT ${GEN_SRC} "${gen_dir}/kt2_gen.h"
    COMMAND ${programas}recomp "${roms}" --set "${set_}" -o "${gen_dir}" ${TRAZAS_ARGS}
    DEPENDS ${programas}recomp ${TRAZAS}
    COMMENT "${programas}recomp: generando el código de ${set_} desde ${roms}"
    VERBATIM)

  add_library(${biblioteca} STATIC "${KT2_DIR}/src/kt2_recomp.c" ${GEN_SRC})
  target_include_directories(${biblioteca} PUBLIC "${gen_dir}")
  target_link_libraries(${biblioteca} PUBLIC ${programas}_core)
  # El código generado, optimizado aunque el build sea Debug; los avisos de etiquetas y funciones sin usar son esperables
  set_source_files_properties(${GEN_SRC} PROPERTIES COMPILE_OPTIONS
    "-O1;-Wno-unused-label;-Wno-unused-function;-Wno-unused-variable;-Wno-unused-parameter")

  set(todos ${ARGN})
  if(TARGET ${id} AND TARGET arcade_frontal)
    list(APPEND todos ${id})
  endif()
  foreach(p ${todos})
    target_compile_definitions(${p} PRIVATE KT2_CON_RECOMP KT2_SET_RECOMP="${set_}")
    target_link_libraries(${p} PRIVATE ${biblioteca})
  endforeach()
endfunction()
