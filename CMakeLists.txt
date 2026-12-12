cmake_minimum_required(VERSION 3.20)
project(simpsons_recomp C CXX)

set(CMAKE_C_STANDARD 99)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(SIMPSONS_WITH_INTERP "Incluir el intérprete (modos descubrimiento, intérprete y validación)" ON)
option(SIMPSONS_BUILD_GUI "Construir el ejecutable con ventana y launcher" ON)
option(SIMPSONS_WITH_MODS "Incluir los ganchos de los mods (con OFF el código generado es el original, sin ganchos)" ON)
set(SIMPSONS_ROM_DIR "${CMAKE_SOURCE_DIR}/simpsons" CACHE PATH "Directorio con el set 'simpsons' de MAME")
set(SIMPSONS_COVERAGE "${CMAKE_SOURCE_DIR}/coverage/simpsons_cov.txt" CACHE FILEPATH
    "Archivo de cobertura (puntos de entrada descubiertos en ejecución)")

if(MSVC OR CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
endif()

# ---------------------------------------------------------------- recompilador
add_executable(simpsons-recomp tools/recomp/recomp.cpp tools/recomp/zrecomp.cpp src/cpu/konami_isa.c)
target_include_directories(simpsons-recomp PRIVATE src/cpu)

set(GEN_DIR "${CMAKE_BINARY_DIR}/generated")
file(MAKE_DIRECTORY "${GEN_DIR}")
if(NOT EXISTS "${SIMPSONS_COVERAGE}")
    get_filename_component(_covdir "${SIMPSONS_COVERAGE}" DIRECTORY)
    file(MAKE_DIRECTORY "${_covdir}")
    file(WRITE "${SIMPSONS_COVERAGE}" "# Puntos de entrada descubiertos en ejecución (banco:pc)\n")
endif()

set(GEN_SOURCES "${GEN_DIR}/kgen_fixed.c" "${GEN_DIR}/kgen_table.c" "${GEN_DIR}/kgen_hooks.c" "${GEN_DIR}/zgen.c")
foreach(b RANGE 0 63)
    math(EXPR _bn "${b}" OUTPUT_FORMAT HEXADECIMAL)
    string(SUBSTRING "${_bn}" 2 -1 _h)
    string(TOUPPER "${_h}" _h)
    string(LENGTH "${_h}" _len)
    if(_len EQUAL 1)
        set(_h "0${_h}")
    endif()
    list(APPEND GEN_SOURCES "${GEN_DIR}/kgen_bank${_h}.c")
endforeach()

set(MAIN_ROMS
    "${SIMPSONS_ROM_DIR}/072-g02.16c" "${SIMPSONS_ROM_DIR}/072-g01.17c"
    "${SIMPSONS_ROM_DIR}/072-j13.13c" "${SIMPSONS_ROM_DIR}/072-j12.15c" "${SIMPSONS_ROM_DIR}/072-e03.6g")

set(HOOKS_FILE "${CMAKE_SOURCE_DIR}/src/mods/hooks.txt")
if(SIMPSONS_WITH_MODS)
    set(HOOKS_ARGS --hooks "${HOOKS_FILE}")
    set(HOOKS_DEPS "${HOOKS_FILE}")
else()
    set(HOOKS_ARGS "")
    set(HOOKS_DEPS "")
endif()

add_custom_command(
    OUTPUT ${GEN_SOURCES}
    COMMAND simpsons-recomp --rom-dir "${SIMPSONS_ROM_DIR}" --out "${GEN_DIR}" --cov "${SIMPSONS_COVERAGE}" ${HOOKS_ARGS}
    DEPENDS simpsons-recomp ${MAIN_ROMS} "${SIMPSONS_COVERAGE}" ${HOOKS_DEPS}
    COMMENT "Recompilando el programa de la CPU 053248 a C"
    VERBATIM)

add_custom_command(
    OUTPUT "${GEN_DIR}/konami_interp.c"
    COMMAND simpsons-recomp --gen-interp "${GEN_DIR}/konami_interp.c"
    DEPENDS simpsons-recomp
    COMMENT "Generando el intérprete de referencia"
    VERBATIM)

# ---------------------------------------------------------------- núcleo
set(CORE_SOURCES
    src/cpu/konami_isa.c src/cpu/konami_cpu.c src/cpu/kruntime.c src/cpu/zruntime.c
    src/machine/simpsons.c src/machine/eeprom.c src/machine/settings.c src/machine/memlog.c src/machine/savestate.c src/machine/rewind.c
    src/video/k052109.c src/video/k053247.c src/video/video.c
    src/sound/k053260.c src/sound/ym2151.c
    src/mods/mods.c
    ${GEN_SOURCES})
if(SIMPSONS_WITH_INTERP)
    list(APPEND CORE_SOURCES "${GEN_DIR}/konami_interp.c" src/cpu/z80.c)
endif()
if(SIMPSONS_WITH_MODS)
    list(APPEND CORE_SOURCES src/mods/hooks.c)
endif()

add_library(simpsons_core STATIC ${CORE_SOURCES})
target_include_directories(simpsons_core PUBLIC src src/cpu)
if(NOT SIMPSONS_WITH_MODS)
    target_compile_definitions(simpsons_core PUBLIC SIMPSONS_NO_MODS=1)
endif()
if(SIMPSONS_WITH_INTERP)
    target_compile_definitions(simpsons_core PUBLIC SIMPSONS_WITH_INTERP=1)
endif()
# el código generado es grande y simple; -O1 compila mucho más rápido
set_source_files_properties(${GEN_SOURCES} PROPERTIES COMPILE_OPTIONS "-O1")
if(NOT WIN32)
    target_link_libraries(simpsons_core PUBLIC m)
endif()

# ---------------------------------------------------------------- ejecutables
add_executable(simpsons-cli tools/cli/main_cli.c src/app/menu.c)
target_link_libraries(simpsons-cli PRIVATE simpsons_core)
target_compile_definitions(simpsons-cli PRIVATE SIMPSONS_DEFAULT_COV="${SIMPSONS_COVERAGE}")

# extractor de sprites y tiles de fondo (no se instala; sirve para preparar reemplazos)
add_executable(simpsons-sprites tools/sprites/sprites.c)
target_link_libraries(simpsons-sprites PRIVATE simpsons_core)
if(MSVC OR CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(simpsons-sprites PRIVATE -Wall -Wextra)
endif()

if(WIN32 AND SIMPSONS_BUILD_GUI)
    add_executable(simpsons WIN32
        src/app/main.c src/app/menu.c src/app/config.c src/app/soundtest.c src/app/launcher_win32.c
        src/platform/platform_win32.c src/app/simpsons.rc src/app/simpsons.manifest)
    target_link_libraries(simpsons PRIVATE simpsons_core user32 gdi32 winmm comdlg32 comctl32 shell32 ole32)
    target_compile_definitions(simpsons PRIVATE
        SIMPSONS_DEFAULT_ROM_DIR="${SIMPSONS_ROM_DIR}"
        SIMPSONS_DEFAULT_COV="${SIMPSONS_COVERAGE}")
endif()
