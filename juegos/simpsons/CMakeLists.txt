# The Simpsons: los programas del juego sobre los núcleos comunes del repo.
#
#   cmake -S juegos/simpsons -B build/simpsons -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
#         -DCMAKE_BUILD_TYPE=Release -DSIMPSONS_ROMS=RUTA/roms/simpsons
#   cmake --build build/simpsons
#   ctest --test-dir build/simpsons
#
# Sin SIMPSONS_ROMS se compilan las herramientas, simpsons (el juego con la ventana común, si se encuentra SDL3; SDL3_DIR dice
# dónde) con el intérprete y la prueba sin ROM. Con SIMPSONS_ROMS (la carpeta del set simpsons; los clones en subcarpetas),
# simpsons-recomp genera el C de la CPU principal de cada versión completa durante el build. El código generado no se versiona y
# queda en la carpeta del build.
cmake_minimum_required(VERSION 3.20)
project(simpsons_recomp C CXX)

set(CMAKE_C_STANDARD 99)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(SIMPSONS_WITH_INTERP "Incluir el intérprete (modos descubrimiento, intérprete y validación)" ON)
option(SIMPSONS_WITH_MODS "Incluir los ganchos de los mods (con OFF el código generado es el original, sin ganchos)" ON)
set(SIMPSONS_ROMS "" CACHE PATH
    "Carpeta con las ROMs de MAME: el set 'simpsons' y, en subcarpetas con el nombre de cada clon, los archivos que cambian")
set(SIMPSONS_COVERAGE "${CMAKE_CURRENT_SOURCE_DIR}/coverage/simpsons_cov.txt" CACHE FILEPATH
    "Archivo de cobertura del set principal (puntos de entrada descubiertos en ejecución); los demás sets usan <set>_cov.txt en la misma carpeta")
set(SIMPSONS_SETS "auto" CACHE STRING
    "Versiones que se recompilan: 'auto' (todas las que estén completas en SIMPSONS_ROMS) o una lista de ids de src/machine/romsets.def separados por ';'")

if(MSVC OR CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
endif()

get_filename_component(RAIZ "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
set(NUCLEOS "${RAIZ}/nucleos")
set(AQUI "${CMAKE_CURRENT_SOURCE_DIR}")

# ---------------------------------------------------------------- recompilador
add_executable(simpsons-recomp tools/recomp/recomp.cpp src/cpu/konami_isa.c src/machine/romsets.c)
target_include_directories(simpsons-recomp PRIVATE src/cpu src/machine)
if(MINGW)
    # LLVM-MinGW enlaza libc++.dll y libunwind.dll por defecto; con -static el generador corre sin el PATH de LLVM.
    target_link_options(simpsons-recomp PRIVATE -static)
endif()

# ---------------------------------------------------------------- versiones del juego
# La lista (ids, archivos y CRC) sale de src/machine/romsets.def, la misma que usa el programa.
file(READ "${AQUI}/src/machine/romsets.def" _def)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${AQUI}/src/machine/romsets.def")
string(FIND "${_def}" "*/" _cend)
math(EXPR _cstart "${_cend} + 2")
string(SUBSTRING "${_def}" ${_cstart} -1 _def)
string(REGEX MATCHALL "ROMSET\\(([a-z0-9]+)," _def_ids "${_def}")
string(REGEX MATCHALL "R\\(\"[^\"]+\", *0x[0-9a-f]+\\)" _def_files "${_def}")
set(ALL_SETS "")
set(_i 0)
foreach(_m IN LISTS _def_ids)
    string(REGEX REPLACE "ROMSET\\(([a-z0-9]+)," "\\1" _id "${_m}")
    list(APPEND ALL_SETS "${_id}")
    foreach(_k RANGE 0 5) # 0-3 programa de la CPU principal, 4 programa del Z80, 5 EEPROM
        math(EXPR _ix "${_i} * 6 + ${_k}")
        list(GET _def_files ${_ix} _f)
        string(REGEX REPLACE "R\\(\"([^\"]+)\", *0x([0-9a-f]+)\\)" "\\1" _name "${_f}")
        string(REGEX REPLACE "R\\(\"([^\"]+)\", *0x([0-9a-f]+)\\)" "\\2" _crc "${_f}")
        set(SET_${_id}_NAME_${_k} "${_name}")
        set(SET_${_id}_CRC_${_k} "${_crc}")
        list(APPEND CRC_${_crc}_NAMES "${_name}")
    endforeach()
    math(EXPR _i "${_i} + 1")
endforeach()

# Busca el archivo k de la versión 'set' como lo hace el programa (romset_locate): primero en su
# carpeta, luego en la raíz y en las de las demás versiones; prueba su nombre y los alternativos
# con el mismo CRC.
function(simpsons_find_rom out set k)
    set(_names "${SET_${set}_NAME_${k}}" ${CRC_${SET_${set}_CRC_${k}}_NAMES})
    list(REMOVE_DUPLICATES _names)
    set(_dirs "${SIMPSONS_ROMS}/${set}" "${SIMPSONS_ROMS}")
    foreach(_s IN LISTS ALL_SETS)
        if(NOT _s STREQUAL set)
            list(APPEND _dirs "${SIMPSONS_ROMS}/${_s}")
        endif()
    endforeach()
    foreach(_d IN LISTS _dirs)
        foreach(_n IN LISTS _names)
            if(EXISTS "${_d}/${_n}")
                file(SIZE "${_d}/${_n}" _sz)
                if(_sz EQUAL 131072)
                    set(${out} "${_d}/${_n}" PARENT_SCOPE)
                    return()
                endif()
            endif()
        endforeach()
    endforeach()
    set(${out} "" PARENT_SCOPE)
endfunction()

set(BUILD_SETS "")
if(SIMPSONS_ROMS)
    if(NOT IS_DIRECTORY "${SIMPSONS_ROMS}")
        message(FATAL_ERROR "SIMPSONS_ROMS no es una carpeta: ${SIMPSONS_ROMS}")
    endif()
    if(SIMPSONS_SETS STREQUAL "auto")
        set(_wanted ${ALL_SETS})
    else()
        set(_wanted ${SIMPSONS_SETS})
    endif()
    foreach(_s IN LISTS _wanted)
        if(NOT _s IN_LIST ALL_SETS)
            message(FATAL_ERROR "SIMPSONS_SETS: versión desconocida «${_s}» (ver src/machine/romsets.def)")
        endif()
        set(_ok TRUE)
        set(_paths "")
        set(_missing "")
        foreach(_k RANGE 0 4)
            simpsons_find_rom(_p ${_s} ${_k})
            if(_p STREQUAL "")
                set(_ok FALSE)
                list(APPEND _missing "${SET_${_s}_NAME_${_k}}")
            else()
                list(APPEND _paths "${_p}")
            endif()
        endforeach()
        if(_ok)
            list(APPEND BUILD_SETS ${_s})
            set(SET_${_s}_PATHS "${_paths}")
        elseif(NOT SIMPSONS_SETS STREQUAL "auto")
            message(WARNING "La versión ${_s} no se recompila: faltan ${_missing} en ${SIMPSONS_ROMS}")
        endif()
    endforeach()
    if(NOT BUILD_SETS)
        message(FATAL_ERROR "No hay ninguna versión completa del juego en SIMPSONS_ROMS (${SIMPSONS_ROMS}). "
                            "Pon ahí las ROMs del set 'simpsons' de MAME (ver README.md).")
    endif()
    message(STATUS "Versiones que se recompilan: ${BUILD_SETS}")
else()
    if(NOT SIMPSONS_WITH_INTERP)
        message(FATAL_ERROR "Sin SIMPSONS_ROMS solo se puede compilar con el intérprete (SIMPSONS_WITH_INTERP)")
    endif()
    message(STATUS "Sin SIMPSONS_ROMS: no se genera el código recompilado (todo corre con el intérprete)")
endif()

set(GEN_DIR "${CMAKE_BINARY_DIR}/generated")
file(MAKE_DIRECTORY "${GEN_DIR}")
get_filename_component(_covdir "${SIMPSONS_COVERAGE}" DIRECTORY)
file(MAKE_DIRECTORY "${_covdir}")

set(GEN_SOURCES "${GEN_DIR}/kgen_hooks.c")
set(ROM_DEPS "")
set(RECOMP_SETS_ARGS "")
set(COV_DEPS "")
set(SETS_DECLS "")
set(SETS_ENTRIES "")
set(HOOKS_FILE "${AQUI}/src/mods/hooks.txt")
foreach(_s IN LISTS BUILD_SETS)
    if(_s STREQUAL "simpsons")
        set(_cov "${SIMPSONS_COVERAGE}")
    else()
        set(_cov "${_covdir}/${_s}_cov.txt")
    endif()
    if(NOT EXISTS "${_cov}")
        file(WRITE "${_cov}" "# Puntos de entrada descubiertos en ejecución (banco:pc)\n")
    endif()
    list(APPEND COV_DEPS "${_cov}")
    list(APPEND ROM_DEPS ${SET_${_s}_PATHS})
    list(APPEND RECOMP_SETS_ARGS --set "${_s}" --cov "${_cov}")
    # los ganchos de los mods son direcciones del set principal; las demás versiones no los llevan
    if(SIMPSONS_WITH_MODS AND _s STREQUAL "simpsons")
        list(APPEND RECOMP_SETS_ARGS --hooks "${HOOKS_FILE}")
        list(APPEND ROM_DEPS "${HOOKS_FILE}")
    endif()
    foreach(_p RANGE 0 16)
        if(_p LESS 10)
            set(_pn "0${_p}")
        else()
            set(_pn "${_p}")
        endif()
        list(APPEND GEN_SOURCES "${GEN_DIR}/kgen_${_s}_p${_pn}.c")
    endforeach()
    list(APPEND GEN_SOURCES "${GEN_DIR}/kgen_${_s}_table.c")
    string(APPEND SETS_DECLS
        "extern const KBlockEntry k_block_table_${_s}[];\nextern const int k_block_count_${_s};\n")
endforeach()
foreach(_s IN LISTS BUILD_SETS)
    string(APPEND SETS_ENTRIES
        "    { \"${_s}\", k_block_table_${_s}, &k_block_count_${_s} },\n")
endforeach()
list(LENGTH BUILD_SETS _nsets)
if(_nsets EQUAL 0)
    set(SETS_ENTRIES "    { 0, 0, 0 }\n") # C no admite un arreglo vacío; la cuenta es 0
endif()

# registro de las versiones recompiladas (solo se reescribe si cambia, para no recompilar de más)
set(_sets_c "/* Generado por CMake: versiones recompiladas en este binario. NO EDITAR. */\n#include \"kset.h\"\n\n${SETS_DECLS}\nconst KSetCode k_set_code[] = {\n${SETS_ENTRIES}};\nconst int k_set_code_count = ${_nsets};\n")
set(_old "")
if(EXISTS "${GEN_DIR}/kgen_sets.c")
    file(READ "${GEN_DIR}/kgen_sets.c" _old)
endif()
if(NOT _old STREQUAL _sets_c)
    file(WRITE "${GEN_DIR}/kgen_sets.c" "${_sets_c}")
endif()
list(APPEND GEN_SOURCES "${GEN_DIR}/kgen_sets.c")

set(_gen_outputs ${GEN_SOURCES})
list(REMOVE_ITEM _gen_outputs "${GEN_DIR}/kgen_sets.c") # lo escribe CMake, no el recompilador
if(_nsets GREATER 0)
    add_custom_command(
        OUTPUT ${_gen_outputs}
        COMMAND $<TARGET_FILE:simpsons-recomp> --rom-dir "${SIMPSONS_ROMS}" --out "${GEN_DIR}" ${RECOMP_SETS_ARGS}
        DEPENDS simpsons-recomp ${ROM_DEPS} ${COV_DEPS}
        COMMENT "Recompilando ${_nsets} versión(es) del juego a C"
        VERBATIM)
else()
    if(SIMPSONS_WITH_MODS)
        set(_hooks "${HOOKS_FILE}")
    else()
        set(_hooks "${GEN_DIR}/sin_ganchos.txt")
        file(WRITE "${_hooks}" "")
    endif()
    add_custom_command(
        OUTPUT "${GEN_DIR}/kgen_hooks.c"
        COMMAND $<TARGET_FILE:simpsons-recomp> --gen-hooks "${_hooks}" "${GEN_DIR}/kgen_hooks.c"
        DEPENDS simpsons-recomp "${_hooks}"
        COMMENT "Generando la tabla de ganchos de los mods"
        VERBATIM)
endif()

add_custom_command(
    OUTPUT "${GEN_DIR}/konami_interp.c"
    COMMAND $<TARGET_FILE:simpsons-recomp> --gen-interp "${GEN_DIR}/konami_interp.c"
    DEPENDS simpsons-recomp
    COMMENT "Generando el intérprete de referencia"
    VERBATIM)

# ---------------------------------------------------------------- núcleo
# La placa sobre los núcleos comunes del Z80, el YM2151 y el K053260
set(CORE_SOURCES
    src/cpu/konami_isa.c src/cpu/konami_cpu.c src/cpu/kruntime.c
    src/machine/simpsons.c src/machine/romsets.c src/machine/eeprom.c src/machine/settings.c src/machine/memlog.c
    src/machine/savestate.c src/machine/rewind.c
    src/video/chips.c src/video/video.c
    src/sound/k053260.c src/sound/ym2151.c
    src/simpsons_maquina.c src/simpsons_sets.c
    src/mods/mods.c
    ${NUCLEOS}/k052109/k052109.c
    ${NUCLEOS}/k053247/k053247.c
    ${NUCLEOS}/k053251/k053251.c
    ${NUCLEOS}/k053260/k260.c
    ${NUCLEOS}/ym2151/opm.c
    ${NUCLEOS}/ym2151/opm_temporizadores.c
    ${NUCLEOS}/z80/z80.c
    ${GEN_SOURCES})
if(SIMPSONS_WITH_INTERP)
    list(APPEND CORE_SOURCES "${GEN_DIR}/konami_interp.c")
endif()
if(SIMPSONS_WITH_MODS)
    list(APPEND CORE_SOURCES src/mods/hooks.c)
endif()

add_library(simpsons_core STATIC ${CORE_SOURCES})
target_include_directories(simpsons_core PUBLIC src src/cpu src/machine
    ${NUCLEOS}/k052109 ${NUCLEOS}/k053247 ${NUCLEOS}/k053251 ${NUCLEOS}/k053260 ${NUCLEOS}/ym2151 ${NUCLEOS}/z80)
include("${RAIZ}/placas/comun/comun.cmake")
arcade_descripcion(simpsons_core)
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
add_executable(simpsons-cli tools/cli/main_cli.c)
target_link_libraries(simpsons-cli PRIVATE simpsons_core)
target_compile_definitions(simpsons-cli PRIVATE SIMPSONS_DEFAULT_COV="${SIMPSONS_COVERAGE}")

# extractor de sprites y tiles de fondo (no se instala; sirve para preparar reemplazos)
add_executable(simpsons-sprites tools/sprites/sprites.c)
target_link_libraries(simpsons-sprites PRIVATE simpsons_core)
if(MSVC OR CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(simpsons-sprites PRIVATE -Wall -Wextra)
endif()

# El driver para la ventana común, sin SDL (con SIMPSONS_ROMS corre además el juego)
add_executable(test_driver tests/test_driver.c)
target_include_directories(test_driver PRIVATE "${RAIZ}/frontal")
target_link_libraries(test_driver PRIVATE simpsons_core)
add_executable(test_ym2151 tests/test_ym2151.c)
target_link_libraries(test_ym2151 PRIVATE simpsons_core)

# El juego con la ventana común (frontal, sobre SDL3): driver.c es lo único que Simpsons pone
include("${RAIZ}/frontal/frontal.cmake")
if(TARGET arcade_frontal)
    arcade_juego(simpsons driver.c)
    target_link_libraries(simpsons PRIVATE simpsons_core)
endif()

# ---------------------------------------------------------------- pruebas
enable_testing()
add_test(NAME driver COMMAND test_driver)
add_test(NAME ym2151 COMMAND test_ym2151)
if(SIMPSONS_ROMS AND "simpsons" IN_LIST BUILD_SETS)
    add_test(NAME driver_roms COMMAND test_driver "${SIMPSONS_ROMS}" WORKING_DIRECTORY "${CMAKE_BINARY_DIR}")
    # el código generado, instrucción a instrucción contra el intérprete
    add_test(NAME validar COMMAND simpsons-cli --rom-dir "${SIMPSONS_ROMS}" --mode validate --frames 600 --coin-at 200
                                  --start-at 260 --autoplay --players 4)
    # rebobinar y repetir da lo mismo
    add_test(NAME rebobinado COMMAND simpsons-cli --rom-dir "${SIMPSONS_ROMS}" --rewind-test 600 --coin-at 200 --start-at 260
                                     --autoplay)
    add_test(NAME ajustes_de_fabrica COMMAND simpsons-cli --rom-dir "${SIMPSONS_ROMS}" --frames 1 --settings-factory-check)
    set_tests_properties(ajustes_de_fabrica PROPERTIES FAIL_REGULAR_EXPRESSION "DIFIERE")
endif()
