# Sunset Riders (Konami 1991), sobre la placa konami-tmnt2 (placas/konami-tmnt2/kt2.cmake).
#
#   cmake -S juegos/ssriders -B build/ssriders -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DARCADE_ROMS=RUTA/roms/ssriders
#   cmake --build build/ssriders
#   build/ssriders/ssriders RUTA/roms/ssriders                             (la ventana común; hace falta SDL 3)
#   build/ssriders/ssridersrun RUTA/roms/ssriders --comprobar --todos      (comprueba tus ROM)
#
# Sin ARCADE_ROMS corre el intérprete.
cmake_minimum_required(VERSION 3.20)
project(ssriders C)

include("${CMAKE_CURRENT_SOURCE_DIR}/../../placas/konami-tmnt2/kt2.cmake")
kt2_juego(ssriders)

# Corre unos cuadros y dice lo que midió de la IRQ, el perro guardián y la protección
add_executable(sscheck tools/sscheck.c)
target_link_libraries(sscheck PRIVATE ssriders_core)

# Las pruebas en C. Con las ROM, las que las usan se corren otra vez: la EEPROM de los 13 sets, el dibujo y el estado guardado
foreach(prueba eeprom estado io load sets sonido video)
  add_executable(test_${prueba} tests/test_${prueba}.c)
  target_link_libraries(test_${prueba} PRIVATE ssriders_core)
  add_test(NAME ${prueba} COMMAND test_${prueba})
endforeach()
if(ARCADE_ROMS)
  foreach(prueba estado sets video)
    add_test(NAME ${prueba}_roms COMMAND test_${prueba} "${ARCADE_ROMS}" WORKING_DIRECTORY "${CMAKE_BINARY_DIR}")
  endforeach()
endif()
