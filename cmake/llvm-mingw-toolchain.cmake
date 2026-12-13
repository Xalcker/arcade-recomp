# Toolchain para compilar con LLVM-MinGW (clang + lld + mingw-w64 con runtime UCRT), sin Visual Studio.
#
# Uso, desde la raíz del repo, con la carpeta donde se extrajo LLVM-MinGW en la variable de entorno LLVM_MINGW:
#   $env:LLVM_MINGW = "C:\ruta\llvm-mingw-20261202-ucrt-x86_64"
#   cmake -S . -B build -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/llvm-mingw-toolchain.cmake -DCMAKE_BUILD_TYPE=Release
#   cmake --build build
#
# Se usa la variable de entorno y no -D: CMake vuelve a leer este archivo al probar el compilador, y ese
# subproyecto no recibe las variables de caché de la línea de comandos.
# Paquete oficial: winget MartinStorsjo.LLVM-MinGW.UCRT (zip portable, sin administrador).

if(NOT DEFINED ENV{LLVM_MINGW} OR "$ENV{LLVM_MINGW}" STREQUAL "")
    message(FATAL_ERROR "Falta la carpeta de LLVM-MinGW: define la variable de entorno LLVM_MINGW.")
endif()
file(TO_CMAKE_PATH "$ENV{LLVM_MINGW}" LLVM_MINGW)

set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)

set(CMAKE_C_COMPILER   "${LLVM_MINGW}/bin/x86_64-w64-mingw32-clang.exe")
set(CMAKE_CXX_COMPILER "${LLVM_MINGW}/bin/x86_64-w64-mingw32-clang++.exe")
set(CMAKE_RC_COMPILER  "${LLVM_MINGW}/bin/windres.exe")
set(CMAKE_AR           "${LLVM_MINGW}/bin/llvm-ar.exe")
set(CMAKE_RANLIB       "${LLVM_MINGW}/bin/llvm-ranlib.exe")

set(CMAKE_FIND_ROOT_PATH "${LLVM_MINGW}/x86_64-w64-mingw32")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
