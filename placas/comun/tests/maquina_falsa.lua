-- Una máquina inventada para probar los guiones de placas/comun/mame dentro de MAME y sin ROM (test_guiones_mame.py): el guion común
-- cree que habla con MAME, y aquí se le dan a mano las memorias, los accesos y los fotogramas.
--
--   COMUN          la carpeta placas/comun/mame
--   MAQUINA        68000 (volcado_cuadros.lua, con bus de 16 bits y un Z80), ocho (el mismo, con una CPU de 8 bits), z80 (el mismo,
--                  con un Z80 en el modo IM), programa (volcar_programa.lua), tramos (el mismo, con la ROM en dos), region (el mismo,
--                  con la de una región), tiempos (medir_tiempos.lua, con los NIVELES de esa variable), tiempos_z80 (el mismo, con un
--                  Z80 en el modo IM) o tiempos_konami (el mismo, con la CPU Konami)
local real = manager.machine
local que = os.getenv("MAQUINA")
local im = tonumber(os.getenv("IM") or "")
local maquina68 = que ~= "ocho" and que ~= "tiempos_konami" and not im

local function memoria(ancho, mascara)
  local m = { data_width = ancho, address_mask = mascara, bytes = {}, taps = {} }
  function m:poner(dir, ...) for i, v in ipairs({ ... }) do self.bytes[dir + i - 1] = v end end
  function m:leer(dir, n)
    local v = 0
    for i = 0, n - 1 do v = v << 8 | (self.bytes[dir + i] or 0) end
    return v
  end
  function m:read_u8(dir) return self:leer(dir, 1) end
  function m:read_u16(dir)
    local v = self:leer(dir, 2)
    return im and (v & 0xFF) << 8 | v >> 8 or v         -- el Z80, con el byte bajo delante
  end
  function m:read_u32(dir) return self:leer(dir, 4) end
  function m:read_range(desde, hasta)
    local t = {}
    for a = desde, hasta do t[#t + 1] = string.char(self.bytes[a] or 0) end
    return table.concat(t)
  end
  local function instalar(tipo)
    return function(self, desde, hasta, _, fn)
      self.taps[#self.taps + 1] = { tipo = tipo, desde = desde, hasta = hasta, fn = fn }
      return self.taps[#self.taps]
    end
  end
  m.install_read_tap, m.install_write_tap = instalar("R"), instalar("W")
  function m:acceso(tipo, dir, dato, carriles)
    for _, t in ipairs(self.taps) do
      if t.tipo == tipo and dir & self.address_mask >= t.desde and dir & self.address_mask <= t.hasta then
        t.fn(dir, dato, carriles or (1 << self.data_width) - 1)
      end
    end
  end
  return m
end

local main = memoria(maquina68 and 16 or 8, maquina68 and 0xFFFFFF or 0xFFFF)
local audio, io = memoria(8, 0xFFFF), memoria(8, 0xFF)          -- los puertos solo decodifican 8 bits, como en Snow Bros
local pc, k, fotograma, parar, fuera = { value = 0 }, 0, nil, nil, false
local sp, hora = { value = im and 0x4FFE or 0x100800 }, { seconds = 0, attoseconds = 0 }
local curpc = { value = 0 }
local estado = { PC = pc, SP = sp, S = sp, CURPC = im and curpc, IM = im and { value = im } }

-- En _G: MAME corre este guion con un entorno propio, y el que se carga con dofile ve el de verdad
local de_verdad = { manager = manager, emu = emu }
_G.manager = { machine = {
  screens = { [":screen"] = { frame_number = function() return k end } },
  devices = { [":maincpu"] = { spaces = { program = main }, state = estado }, [":audiocpu"] = { spaces = { program = audio, io = io } } },
  memory = { regions = { [":gfx"] = { size = 5000, read_u8 = function(_, i) return i * 3 & 0xFF end } } },
  time = hora,
  exit = function() fuera = true end,
} }
_G.emu = { romname = function() return "inventado" end, app_version = function() return "0.0" end,
           register_frame_done = function(fn) fotograma = fn end, add_machine_stop_notifier = function(fn) parar = fn return {} end }

local function un_fotograma()
  fotograma()
  k = k + 1
end

local entradas = {}
local guion = ({ programa = "volcar_programa.lua", tramos = "volcar_programa.lua", region = "volcar_programa.lua",
                 tiempos = "medir_tiempos.lua", tiempos_z80 = "medir_tiempos.lua", tiempos_konami = "medir_tiempos.lua" })[que] or "volcado_cuadros.lua"
local comun = dofile(os.getenv("COMUN") .. "/" .. guion)
local ok, e = pcall(function()
  local rutina = im == 2 and 0x1234 or 0x38             -- la de la IRQ de un Z80
  if im == 2 then main:poner(0x3FFC, 0x34, 0x12) end
  local de_im = im == 2 and { vector = 0x3FFC } or { rutina = 0x38 }
  if que == "programa" or que == "tramos" then
    for i = 0, 0xFFF do main:poner(i, i // 16 + i & 0xFF) end
    comun { programa = que == "tramos" and { { 0x10, 0x11 }, { 0x14, 0x15 }, { 0x16, 0x16 } } or { 0, 0xFFF }, regiones = { "gfx" } }
  elseif que == "region" then
    comun { programa = "gfx" }
  elseif que == "tiempos_konami" then
    comun { reloj = 3000000, vectores = { { 1, 0xFFF8 }, { 2, 0xFFF6 } }, perro = 0x1FCA, perro_lee = true }
    sp.value = 0x5000
    main:poner(0x5000, 0x80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x81, 0x23)     -- lo que apila la IRQ: CC, con E, y al final el PC
    main:poner(0x5100, 0x04, 0x90, 0x56)                                -- y la FIRQ: CC y el PC
    hora.attoseconds = 7 * 333333333333                                 -- 7 ciclos
    pc.value = 0x9000
    main:acceso("R", 0xFFF8, 0)                                         -- una suma de la ROM: no es una IRQ
    pc.value = 0x8123
    main:acceso("R", 0xFFF8, 0)
    pc.value, sp.value = 0x9056, 0x5100
    main:acceso("R", 0xFFF6, 0)
    main:acceso("R", 0x1FCA, 0)
    un_fotograma()
  elseif que == "tiempos_z80" then
    de_im.reloj, de_im.perro = 3072000, 0x50C0
    comun(de_im)
    main:poner(0x4FFE, 0x56, 0x34)                      -- el PC que apiló la IRQ
    hora.attoseconds = 13 * 325520833333 + 5            -- 13 ciclos
    pc.value = 0x300B
    main:acceso("R", rutina, 0)                         -- una suma de la ROM: no es una IRQ
    pc.value = rutina
    main:acceso("R", rutina, 0)
    pc.value, curpc.value = 0x2003, 0x2000
    main:acceso("W", 0x50C0, 0)
    main:acceso("W", 0x50C1, 0)                         -- el de al lado no es el perro
    un_fotograma()
  elseif que == "z80" then
    main:poner(0x4000, 0x61)
    de_im.juego, de_im.cpus, de_im.regiones = "z80", { main = ":maincpu" }, { { "ram", "main", 0x4000, 1 } }
    de_im.observa = { { "W", "main", 0x5000, 0x5000 } }
    comun(de_im)
    pc.value = 0x300B
    main:acceso("R", rutina, 0)
    pc.value = rutina
    main:acceso("R", rutina, 0)
    main:acceso("W", 0x5000, 1)
    un_fotograma()
    parar()
  elseif que == "tiempos" then
    local niveles = {}
    for n in os.getenv("NIVELES"):gmatch("%d") do niveles[#niveles + 1] = tonumber(n) end
    comun { reloj = 12000000, niveles = niveles, perro = 0x300000, entrada = { poner = function(n) entradas[#entradas + 1] = n end } }
    main:poner(0x100802, 0x00, 0x12, 0x34, 0x56)        -- el PC que apiló la IRQ, detrás del SR
    local function ciclo(n)                             -- a 12 MHz, un ciclo no son attosegundos enteros
      hora.seconds, hora.attoseconds = n // 12000000, (n % 12000000) * 83333333333
    end
    ciclo(100)
    pc.value = 0x2000
    main:acceso("R", 0x70, 0)                           -- alguien lee el vector: no es una IRQ
    pc.value = 0x70
    main:acceso("R", 0x70, 0, 0xFF00)
    main:acceso("R", 0x70, 0)
    pc.value = 0x4002
    main:acceso("W", 0x300000, 0)
    un_fotograma()
    ciclo(24000007)
    pc.value = 0x6C
    main:acceso("R", 0x6C, 0)
    un_fotograma()
  elseif maquina68 then
    main:poner(0x70, 0x00, 0x00, 0x12, 0x34)            -- el autovector del nivel 4
    for i = 0, 0xBFF do main:poner(0x100000 + i, (i * 7 + i // 256) & 0xFF) end
    audio:poner(0x8000, 1, 2, 3, 4)
    comun {
      juego = "falso", irq = 4, nota = "una nota",
      regiones = { { "ram", "main", 0x100000, 0xC00 }, { "zram", "audio", 0x8000, 4, al_vblank = true },
                   { "ram_sin_pila", "main", 0x100010, 0x5F0 } },
      observa = { { "W", "main", 0x300000, 0x300003 }, { "W", "main", 0x400000, 0x400001, carriles = 0x00FF },
                  { "R", "main", 0x500000, 0x500001, primeras = 2 }, { "W", "audio", 0x02, 0x04, espacio = "io" } },
      entrada = { texto = "a mano", poner = function(n) entradas[#entradas + 1] = n end },
    }
    local function irq(dir, carriles)
      pc.value = dir or 0x70
      main:acceso("R", 0x70, 0, carriles)
    end
    main:acceso("W", 0x300000, 0xABCD)                  -- antes de la primera IRQ: cuadro 0
    irq(0x2000)                                         -- alguien lee el vector: no es una IRQ
    irq(0x70, 0xFF00)
    irq()                                               -- 1: el audio, sin ningún vblank todavía, en ceros
    main:acceso("W", 0x300000, 0xABCD, 0xFF00)
    main:acceso("W", 0x300002, 0xABCD, 0x00FF)
    main:acceso("W", 0x400000, 0x1122, 0xFF00)          -- no toca el byte bajo
    main:acceso("W", 0x400000, 0x1122, 0x00FF)
    for i = 1, 3 do main:acceso("R", 0x500000, i) end   -- solo las dos primeras
    un_fotograma()
    audio:poner(0x8000, 9)                              -- después del vblank: se ve en el siguiente
    irq()                                               -- 2
    io:acceso("W", 0xFF03, 0x5A)                        -- el Z80 pone la mitad alta que quiera
    main:poner(0x100500, 0xEE)                          -- cambia una página y las demás no
    un_fotograma()
    irq()                                               -- 3
    main:poner(0x100BFF, 0x11)
    irq()                                               -- 4
    irq()                                               -- ya no cabe: sale
    main:acceso("W", 0x300000, 1)                       -- después del final no se anota nada
  else
    main:poner(0xFFF8, 0x80, 0x10)                      -- el vector
    main:poner(0x4000, 0x61)
    comun { juego = "ocho", vector = 0xFFF8, hash = "fnv1a32", cpus = { main = ":maincpu" }, regiones = { { "ram", "main", 0x4000, 1 } },
            observa = { { "R", "main", 0x1FC4, 0x1FC4 } } }
    pc.value = 0x9000
    main:acceso("R", 0x8010, 0)                         -- una suma de la ROM: no es una IRQ
    pc.value = 0x8011
    main:acceso("R", 0x8010, 0)
    main:acceso("R", 0x1FC4, 0x7F)
    un_fotograma()
    parar()                                             -- MAME se cierra antes de llegar a MAME_IRQS
  end
end)
_G.manager, _G.emu = de_verdad.manager, de_verdad.emu
print("ERROR " .. tostring(ok and "ninguno" or e))
print("SALIO " .. tostring(fuera), "ENTRADAS " .. table.concat(entradas, ","))
_G.io.stdout:flush()          -- `io` es aquí la memoria de los puertos del Z80
real:exit()
