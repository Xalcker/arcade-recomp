-- mame_frames.lua - volcado por cuadro de The Simpsons (set simpsons, MAME 0.289) para compararlo con el
-- recompilador (src/machine/simpsons.c). Escribe el formato v1 del oráculo (arcade-recomp, docs/ORACULO.md), el mismo
-- que `simpsons-cli --dump-frames`; se compara con arcade-recomp/tools/oraculo/oraculo.py. Sigue el mismo criterio que
-- tools/mame_sound_cmds.lua de SF2Recomp.
--
-- Cuadro: cada entrada al manejador de la IRQ de la CPU principal (vector 0xFFF8 del 053248). Es el punto en
-- que el recompilador (k_check_interrupts en src/cpu/konami_cpu.c) toma la IRQ del K052109. El número de cuadro
-- cuenta esas entradas, no los cuadros de vídeo de MAME (esos solo aparecen al final, para comprobar).
--
-- Variables de entorno:
--   SIMPSONS_DUMP        archivo de salida (por omisión build/mame_frames.txt; la carpeta debe existir)
--   SIMPSONS_FRAMES      cuadros tras los que MAME termina (0 = hasta el -str de la línea de comandos)
--   SIMPSONS_HASH_EVERY  hash de la RAM en cada N-ésimo cuadro (por omisión 1; 0 = nunca)
--   SIMPSONS_CHIPS       1 = anota también las escrituras del Z80 al YM2151 y al K053260 (por omisión 0)
--   SIMPSONS_PRIMERAS    cuántas lecturas de 0x1F81 y de 0x1FCA se anotan (por omisión 128)
--
-- Salida (ver docs/ORACULO.md de arcade-recomp), un registro por línea, en el orden en que ocurren:
--   H cuadro ram zram           al entrar en el cuadro: FNV-1a de 32 bits de la RAM de trabajo de la CPU principal
--                               (0x4000-0x5FFF) y de la RAM del Z80 (0xF000-0xF7FF), en hexadecimal
--   W cuadro main dir valor     escritura de la CPU principal en 0x1FC6 (código) o 0x1FC7 (parámetro) del K053260
--   R cuadro main 1fc4 valor    lectura de 0x1FC4, que pide la IRQ del Z80 (io_read de src/machine/simpsons.c)
--   R cuadro main 1f81|1fca v   las primeras lecturas de cada una (estado inicial: EEPROM y vigilancia)
--   W cuadro audio dir valor    (con SIMPSONS_CHIPS=1) escrituras del Z80 a F800-F801 (YM2151) y FC00-FC2F (K053260)
--   # fin cuadros N fotogramas M   al final (M = fotogramas de vídeo de MAME; solo para comprobar)
--
-- Los W y R de un cuadro van después de su H y antes del H del siguiente. Los anteriores a la primera entrada a la
-- IRQ llevan cuadro 0.
--
-- El juego no siempre tiene la IRQ activada (el K052109 la habilita con el bit 2 de 0x1D00). En los fotogramas
-- sin IRQ no hay punto de muestra y el número de cuadro no avanza; por eso "fotogramas" de la última línea
-- puede ser mayor que "cuadros".

local SYS = manager.machine
local maincpu = assert(SYS.devices[":maincpu"], "no hay CPU principal ':maincpu'")
local zcpu = assert(SYS.devices[":audiocpu"], "no hay CPU de sonido ':audiocpu'")
local main = maincpu.spaces["program"]
local snd = zcpu.spaces["program"]

local out_path = os.getenv("SIMPSONS_DUMP") or "build/mame_frames.txt"
local max_frames = tonumber(os.getenv("SIMPSONS_FRAMES") or "") or 0
local hash_every = tonumber(os.getenv("SIMPSONS_HASH_EVERY") or "") or 1
local with_chips = (os.getenv("SIMPSONS_CHIPS") or "0") == "1"
local PRIMERAS = tonumber(os.getenv("SIMPSONS_PRIMERAS") or "") or 128

-- vector de IRQ (big-endian: el byte alto va primero)
local irq_pc = (main:read_u8(0xFFF8) << 8) | main:read_u8(0xFFF9)
assert(irq_pc >= 0x8000, string.format("vector de IRQ no valido: %04X", irq_pc))

-- "wb": finales de línea LF también en Windows, como pide el formato
local out = assert(io.open(out_path, "wb"))
local okv, version = pcall(emu.app_version)
local okn, romname = pcall(emu.romname)
out:write("# oraculo 1\n# juego simpsons\n")
out:write(string.format("# set %s\n", okn and romname or "simpsons"))
out:write(string.format("# emisor mame %s\n", okv and tostring(version) or ""))
out:write(string.format("# irq main %04x\n# hash fnv1a32\n", irq_pc))
out:write("# region ram main 4000 2000\n# region zram audio f000 800\n# region ram_sin_pila main 4000 1db0\n")
out:write("# nota ram_sin_pila deja fuera 5db0-5fff: los marcos de pila de la IRQ dependen del punto exacto donde llega\n")
out:write("# observa W main 1fc6 1fc7\n# observa R main 1fc4 1fc4\n")
out:write(string.format("# observa R main 1f81 1f81 primeras %d\n# observa R main 1fca 1fca primeras %d\n",
    PRIMERAS, PRIMERAS))
if with_chips then
    out:write("# observa W audio f800 f801\n# observa W audio fc00 fc2f\n")
end

local S = { frame = 0, done = false, writes = 0, irqs = 0, vblanks = 0, taps = {}, subs = {}, n1f81 = 0, n1fca = 0 }

local function fnv1a(space, addr, len)
    local h = 0x811C9DC5
    for i = 0, len - 1 do
        h = ((h ~ space:read_u8(addr + i)) * 0x01000193) & 0xFFFFFFFF
    end
    return h
end

local function finish(why)
    if S.done then return end
    S.done = true
    out:write(string.format("# fin cuadros %d fotogramas %d\n", S.frame, S.vblanks))
    out:close()
    print(string.format("mame_frames.lua: %s; %d cuadros, %d escrituras, %d lecturas de IRQ en %s",
        why, S.frame, S.writes, S.irqs, out_path))
end

-- Un error dentro de un tap no debe dejar MAME colgado ni el archivo sin cerrar.
local function guarded(fn)
    return function(...)
        local ok, err = pcall(fn, ...)
        if not ok then
            print("mame_frames.lua: ERROR " .. tostring(err))
            finish("error")
            SYS:exit()
        end
    end
end

-- Punto de muestra: entrada real a la IRQ. Un tap solo en el manejador no basta: las lecturas de datos de la
-- ROM (una suma de comprobación, por ejemplo) también lo disparan. La entrada se reconoce porque la lectura
-- del vector 0xFFF8 va seguida de la del manejador sin otros accesos marcados entre medias. Aquí el estado de
-- la RAM es el de inicio del cuadro.
local armed = false
S.taps.vector = main:install_read_tap(0xFFF8, 0xFFF8, "simpsons_frames_vector", function()
    armed = true
end)
S.taps.sample = main:install_read_tap(irq_pc, irq_pc, "simpsons_frames_irq", guarded(function()
    if not armed then return end
    armed = false
    if S.done then return end
    if max_frames > 0 and S.frame >= max_frames then
        finish("fin")
        SYS:exit()
        return
    end
    S.frame = S.frame + 1
    if hash_every > 0 and S.frame % hash_every == 0 then
        out:write(string.format("H %d %08x %08x %08x\n", S.frame,
            fnv1a(main, 0x4000, 0x2000), fnv1a(snd, 0xF000, 0x800), fnv1a(main, 0x4000, 0x1DB0)))
    end
end))

-- Comandos de sonido: mismas direcciones que k053260_main_write en src/machine/simpsons.c (1FC6 y 1FC7)
S.taps.cmd = main:install_write_tap(0x1FC6, 0x1FC7, "simpsons_frames_k053260", guarded(function(offset, data)
    armed = false
    if S.done then return end
    S.writes = S.writes + 1
    out:write(string.format("W %d main %04x %02x\n", S.frame, offset & 0xFFFF, data & 0xFF))
end))

-- Petición de IRQ al Z80: la lectura de 1FC4 tiene efecto (irq_line del Z80 en io_read)
S.taps.irq = main:install_read_tap(0x1FC4, 0x1FC4, "simpsons_frames_z80irq", guarded(function(offset, data)
    armed = false
    if S.done then return end
    S.irqs = S.irqs + 1
    out:write(string.format("R %d main 1fc4 %02x\n", S.frame, data & 0xFF))
end))

-- Estado inicial (issue 4 de Simpsons): las primeras lecturas de 1F81 (servicio y salida de la EEPROM) y de 1FCA
S.taps.r1f81 = main:install_read_tap(0x1F81, 0x1F81, "simpsons_frames_1f81", guarded(function(offset, data)
    armed = false
    if S.done or S.n1f81 >= PRIMERAS then return end
    S.n1f81 = S.n1f81 + 1
    out:write(string.format("R %d main 1f81 %02x\n", S.frame, data & 0xFF))
end))
S.taps.r1fca = main:install_read_tap(0x1FCA, 0x1FCA, "simpsons_frames_1fca", guarded(function(offset, data)
    armed = false
    if S.done or S.n1fca >= PRIMERAS then return end
    S.n1fca = S.n1fca + 1
    out:write(string.format("R %d main 1fca %02x\n", S.frame, data & 0xFF))
end))

-- Escrituras del Z80 a los chips de sonido (no tocan `armed`: son de otra CPU)
if with_chips then
    S.taps.ym = snd:install_write_tap(0xF800, 0xF801, "simpsons_frames_ym2151", guarded(function(offset, data)
        if S.done then return end
        out:write(string.format("W %d audio %04x %02x\n", S.frame, offset & 0xFFFF, data & 0xFF))
    end))
    S.taps.k260 = snd:install_write_tap(0xFC00, 0xFC2F, "simpsons_frames_k053260z", guarded(function(offset, data)
        if S.done then return end
        out:write(string.format("W %d audio %04x %02x\n", S.frame, offset & 0xFFFF, data & 0xFF))
    end))
end

S.subs.stop = emu.add_machine_stop_notifier(function() finish("fin") end)

local ok_fd, err_fd = pcall(function()
    S.subs.frame = emu.register_frame_done(function() S.vblanks = S.vblanks + 1 end)
end)
if not ok_fd then
    print("mame_frames.lua: aviso, sin cuenta de fotogramas de video: " .. tostring(err_fd))
end

print(string.format("mame_frames.lua: IRQ en 0x%04X, salida en %s, %s cuadros", irq_pc, out_path,
    max_frames > 0 and tostring(max_frames) or "hasta -str"))
