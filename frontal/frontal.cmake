# La ventana común a todos los juegos (frontal), sobre SDL3. Cada juego hace include() de este archivo y, si quedó definido el
# objetivo arcade_frontal, llama a arcade_juego(nombre driver.c) para crear su ejecutable.
# Sin SDL3 no define nada y el juego compila sus demás programas igual. SDL3_DIR (de CMake o de entorno) dice dónde está.
find_package(SDL3 QUIET CONFIG)
if(NOT SDL3_FOUND)
  message(STATUS "Sin SDL3: no se compila la ventana del juego (define SDL3_DIR)")
  return()
endif()

set(ARCADE_FRONTAL_DIR "${CMAKE_CURRENT_LIST_DIR}")
add_library(arcade_frontal STATIC
  "${ARCADE_FRONTAL_DIR}/src/config.c"
  "${ARCADE_FRONTAL_DIR}/src/controles.c"
  "${ARCADE_FRONTAL_DIR}/src/dibujo.c"
  "${ARCADE_FRONTAL_DIR}/src/foto.c"
  "${ARCADE_FRONTAL_DIR}/src/interruptores.c"
  "${ARCADE_FRONTAL_DIR}/src/logica.c"
  "${ARCADE_FRONTAL_DIR}/src/menu.c"
  "${ARCADE_FRONTAL_DIR}/src/rebobinado.c")
target_include_directories(arcade_frontal PUBLIC "${ARCADE_FRONTAL_DIR}" "${ARCADE_FRONTAL_DIR}/src"
  "${ARCADE_FRONTAL_DIR}/../placas/comun/src")
target_link_libraries(arcade_frontal PUBLIC SDL3::SDL3)

# Enlaza un ejecutable con lo común. En Windows deja SDL3.dll a su lado
function(arcade_ventana nombre)
  target_link_libraries(${nombre} PRIVATE arcade_frontal)
  if(WIN32 AND TARGET SDL3::SDL3-shared)
    add_custom_command(TARGET ${nombre} POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:SDL3::SDL3-shared> $<TARGET_FILE_DIR:${nombre}>
      VERBATIM)
  endif()
endfunction()

# El ejecutable de un juego: sus fuentes (el driver) más el programa común. Su biblioteca lleva la descripción del juego
# (arcade_chasis o arcade_descripcion, de placas/comun/comun.cmake)
function(arcade_juego nombre)
  add_executable(${nombre} ${ARGN} "${ARCADE_FRONTAL_DIR}/src/principal.c")
  arcade_ventana(${nombre})
endfunction()
