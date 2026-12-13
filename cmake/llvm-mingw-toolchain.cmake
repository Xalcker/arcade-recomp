# Toolchain para compilar con LLVM-MinGW (clang + lld + mingw-w64 con runtime UCRT), sin Visual Studio.
#
# Uso, desde la raíz del repo, con la carpeta donde se extrajo LLVM-MinGW:
#   cmake -S . -B build -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/llvm-mingw-toolchain.cmake -DLLVM_MINGW=C:/ruta/llvm-mingw-20261202-ucrt-x86_64
#   cmake --build build
#
# También se puede pasar la ruta en la variable de entorno LLVM_MINGW.
# Paquete oficial: winget MartinStorsjo.LLVM-MinGW.UCRT (zip portable, sin administrador).

if(NOT DEFINED LLVM_MINGW)
    if(DEFINED ENV{LLVM_MINGW})
        set(LLVM_MINGW "$ENV{LLVM_MINGW}")
    else()
        message(FATAL_ERROR "Falta la carpeta de LLVM-MinGW: pasa -DLLVM_MINGW=<ruta> o define LLVM_MINGW.")
    endif()
endif()
file(TO_CMAKE_PATH "${LLVM_MINGW}" LLVM_MINGW)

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
