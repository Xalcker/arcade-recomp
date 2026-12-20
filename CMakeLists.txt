cmake_minimum_required(VERSION 3.20)
project(simpsons_recomp C CXX)

set(CMAKE_C_STANDARD 99)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(SIMPSONS_WITH_INTERP "Incluir el intérprete (modos descubrimiento, intérprete y validación)" ON)
option(SIMPSONS_BUILD_GUI "Construir el ejecutable con ventana y launcher" ON)
option(SIMPSONS_WITH_MODS "Incluir los ganchos de los mods (con OFF el código generado es el original, sin ganchos)" ON)
set(SIMPSONS_ROM_DIR "${CMAKE_SOURCE_DIR}/simpsons" CACHE PATH
    "Directorio con las ROMs de MAME: el set 'simpsons' y, en subcarpetas con el nombre de cada clon, los archivos que cambian")
set(SIMPSONS_COVERAGE "${CMAKE_SOURCE_DIR}/coverage/simpsons_cov.txt" CACHE FILEPATH
    "Archivo de cobertura del set principal (puntos de entrada descubiertos en ejecución); los demás sets usan <set>_cov.txt en la misma carpeta")
set(SIMPSONS_SETS "auto" CACHE STRING
    "Versiones que se recompilan: 'auto' (todas las que estén completas en SIMPSONS_ROM_DIR) o una lista de ids de src/machine/romsets.def separados por ';'")

if(MSVC OR CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
endif()

# ---------------------------------------------------------------- recompilador
add_executable(simpsons-recomp tools/recomp/recomp.cpp tools/recomp/zrecomp.cpp src/cpu/konami_isa.c src/machine/romsets.c)
target_include_directories(simpsons-recomp PRIVATE src/cpu src/machine)
if(MINGW)
    # LLVM-MinGW enlaza libc++.dll y libunwind.dll por defecto; con -static el generador corre sin el PATH de LLVM.
    target_link_options(simpsons-recomp PRIVATE -static)
endif()

# ---------------------------------------------------------------- versiones del juego
# La lista (ids, archivos y CRC) sale de src/machine/romsets.def, la misma que usa el programa.
file(READ "${CMAKE_SOURCE_DIR}/src/machine/romsets.def" _def)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/src/machine/romsets.def")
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
    set(_dirs "${SIMPSONS_ROM_DIR}/${set}" "${SIMPSONS_ROM_DIR}")
    foreach(_s IN LISTS ALL_SETS)
        if(NOT _s STREQUAL set)
            list(APPEND _dirs "${SIMPSONS_ROM_DIR}/${_s}")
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

if(SIMPSONS_SETS STREQUAL "auto")
    set(_wanted ${ALL_SETS})
else()
    set(_wanted ${SIMPSONS_SETS})
endif()
set(BUILD_SETS "")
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
        message(WARNING "La versión ${_s} no se recompila: faltan ${_missing} en ${SIMPSONS_ROM_DIR}")
    endif()
endforeach()
if(NOT BUILD_SETS)
    message(FATAL_ERROR "No hay ninguna versión completa del juego en SIMPSONS_ROM_DIR (${SIMPSONS_ROM_DIR}). "
                        "Pon ahí las ROMs del set 'simpsons' de MAME (ver README.md).")
endif()
message(STATUS "Versiones que se recompilan: ${BUILD_SETS}")

# Misma regla en el Z80: las versiones con el mismo programa de sonido (mismo CRC) comparten código.
set(Z_LEADERS "")
foreach(_s IN LISTS BUILD_SETS)
    set(_lead "")
    foreach(_t IN LISTS BUILD_SETS)
        if(_lead STREQUAL "" AND "${SET_${_t}_CRC_4}" STREQUAL "${SET_${_s}_CRC_4}")
            set(_lead ${_t})
        endif()
    endforeach()
    set(SET_${_s}_ZLEADER ${_lead})
    list(APPEND Z_LEADERS ${_lead})
endforeach()
list(REMOVE_DUPLICATES Z_LEADERS)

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
set(HOOKS_FILE "${CMAKE_SOURCE_DIR}/src/mods/hooks.txt")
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
    list(APPEND RECOMP_SETS_ARGS --set "${_s}:${SET_${_s}_ZLEADER}" --cov "${_cov}")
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
foreach(_l IN LISTS Z_LEADERS)
    list(APPEND GEN_SOURCES "${GEN_DIR}/zgen_${_l}.c")
    string(APPEND SETS_DECLS
        "extern const ZEntry z_block_table_${_l}[];\nextern const int z_block_count_${_l};\n")
endforeach()
foreach(_s IN LISTS BUILD_SETS)
    string(APPEND SETS_ENTRIES
        "    { \"${_s}\", k_block_table_${_s}, &k_block_count_${_s}, z_block_table_${SET_${_s}_ZLEADER}, &z_block_count_${SET_${_s}_ZLEADER} },\n")
endforeach()
list(LENGTH BUILD_SETS _nsets)

# registro de las versiones recompiladas (solo se reescribe si cambia, para no recompilar de más)
set(_sets_c "/* Generado por CMake: versiones recompiladas en este binario. NO EDITAR. */\n#include \"kset.h\"\n#include \"zgen.h\"\n\n${SETS_DECLS}\nconst KSetCode k_set_code[] = {\n${SETS_ENTRIES}};\nconst int k_set_code_count = ${_nsets};\n")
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
add_custom_command(
    OUTPUT ${_gen_outputs}
    COMMAND $<TARGET_FILE:simpsons-recomp> --rom-dir "${SIMPSONS_ROM_DIR}" --out "${GEN_DIR}" ${RECOMP_SETS_ARGS}
    DEPENDS simpsons-recomp ${ROM_DEPS} ${COV_DEPS}
    COMMENT "Recompilando ${_nsets} versión(es) del juego a C"
    VERBATIM)

add_custom_command(
    OUTPUT "${GEN_DIR}/konami_interp.c"
    COMMAND $<TARGET_FILE:simpsons-recomp> --gen-interp "${GEN_DIR}/konami_interp.c"
    DEPENDS simpsons-recomp
    COMMENT "Generando el intérprete de referencia"
    VERBATIM)

# ---------------------------------------------------------------- núcleo
set(CORE_SOURCES
    src/cpu/konami_isa.c src/cpu/konami_cpu.c src/cpu/kruntime.c src/cpu/zruntime.c
    src/machine/simpsons.c src/machine/romsets.c src/machine/eeprom.c src/machine/settings.c src/machine/memlog.c
    src/machine/savestate.c src/machine/rewind.c
    src/video/k052109.c src/video/k053247.c src/video/video.c
    src/sound/k053260.c src/nucleos/k053260/k260.c src/sound/ym2151.c src/sound/opm.c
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
    if(MINGW)
        # platform_win32.c define wWinMain (Unicode); MinGW necesita -municode para enlazar ese punto de entrada.
        target_link_options(simpsons PRIVATE -municode)
    endif()
    target_compile_definitions(simpsons PRIVATE
        SIMPSONS_DEFAULT_ROM_DIR="${SIMPSONS_ROM_DIR}"
        SIMPSONS_DEFAULT_COV="${SIMPSONS_COVERAGE}")
endif()
