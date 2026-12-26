-- En qué ciclo de la CPU principal atiende MAME cada IRQ y toca el juego el perro guardián (G2), para compararlo con `<id>run --medir-irq` y
-- `--medir-watchdog`. El guion de cada juego (mame/medir_tiempos.lua) solo pone su tabla:
--
--   dofile(aqui .. "../../../placas/comun/mame/medir_tiempos.lua") {
--     reloj = 8000000,                   -- el de la CPU: MAME no se lo dice a sus guiones
--     niveles = { 2, 3, 4 },             -- los de las IRQ de un 68000, todas por autovector. Con un Z80, en su lugar:
--     rutina = 0x38,                     -- la de la IRQ en IM 1; en IM 2, vector = la dirección de su entrada de la tabla
--                                        -- Y con la CPU Konami o un 6809:
--     vectores = { { 1, 0xFFF8 }, { 2, 0xFFF6 } },   -- el nivel y la dirección del vector de la IRQ y de la FIRQ
--     perro = 0x200000,                  -- la dirección del perro guardián, o { varias } si el juego lo toca también en sus espejos;
--                                        -- sin ella no se mide
--     perro_lee = true,                  -- si leerla también lo toca
--     entrada = dofile(aqui .. "entrada.lua"),
--   }
--
-- Variables de entorno:
--
--   MAME_IRQ          una línea «n ciclo pc» por cada vez que la CPU entra en una IRQ (el 68000, la CPU Konami y el 6809, al leer su vector; el Z80,
--                     al leer el primer código de la rutina), con el PC que apiló; si el juego usa más de un nivel, «n nivel ciclo pc»
--   MAME_WD           una línea «n ciclo pc» por cada toque
--   MAME_FOTOGRAMAS   fotogramas tras los que MAME sale (1500)
--
-- La diferencia con lo nuestro no es 0 pero tiene que ser siempre la misma: MAME da la hora al empezar el acceso y aquí se anota al
-- terminarlo.
return function(t)
  local maquina = manager.machine
  local cpu_dev = maquina.devices[":maincpu"]
  local cpu = cpu_dev.spaces["program"]
  local pantalla = maquina.screens[":screen"]
  local hasta = tonumber(os.getenv("MAME_FOTOGRAMAS") or "1500")

  local firq = assert(io.open(assert(os.getenv("MAME_IRQ"), "medir_tiempos.lua: falta MAME_IRQ"), "wb"))
  local fwd = t.perro and assert(io.open(assert(os.getenv("MAME_WD"), "medir_tiempos.lua: falta MAME_WD"), "wb"))

  -- La hora es siempre un múltiplo del ciclo; se redondea por los relojes en los que un ciclo no son attosegundos enteros
  local attos = 1000000000000000000 // t.reloj
  local function ciclo()
    local hora = maquina.time
    return hora.seconds * t.reloj + (hora.attoseconds + attos // 2) // attos
  end

  -- En una variable global: si Lua los recoge como basura, MAME quita los taps sin avisar
  TAPS_MEDIDA = {}
  local vectores, toques = 0, 0
  if cpu_dev.state["IM"] then                   -- un Z80
    local rutina = t.rutina or cpu:read_u16(t.vector)
    TAPS_MEDIDA[1] = cpu:install_read_tap(rutina, rutina, "rutina", function()
      if cpu_dev.state["PC"].value ~= rutina then return end        -- alguien lee la ROM: no es una IRQ
      vectores = vectores + 1
      firq:write(string.format("%d %d %06X\n", vectores, ciclo(), cpu:read_u16(cpu_dev.state["SP"].value)))
    end)
  end
  for _, nivel in ipairs(t.niveles or {}) do
    local v = 0x60 + nivel * 4
    TAPS_MEDIDA[#TAPS_MEDIDA + 1] = cpu:install_read_tap(v, v + 1, "vector" .. nivel, function(_, _, mascara)
      if mascara ~= 0xFFFF or cpu_dev.state["PC"].value ~= v then return end    -- alguien lee la tabla: no es una IRQ
      vectores = vectores + 1
      local sp = cpu_dev.state["SP"].value
      local pc = (cpu:read_u16(sp + 2) << 16 | cpu:read_u16(sp + 4)) & 0xFFFFFF
      firq:write(vectores, " ", #t.niveles > 1 and nivel .. " " or "", ciclo(), string.format(" %06X\n", pc))
    end)
  end
  for _, v in ipairs(t.vectores or {}) do
    local nivel, dir = table.unpack(v)
    TAPS_MEDIDA[#TAPS_MEDIDA + 1] = cpu:install_read_tap(dir, dir, "vector" .. nivel, function()
      -- Lee el vector con todo en la pila (CC y, si lleva E, los demás registros; el PC, al final) y el PC todavía en la instrucción que
      -- cortó. Si no es el mismo, alguien lee la ROM
      local s = cpu_dev.state["S"].value
      local pc = cpu:read_u16(s + (cpu:read_u8(s) & 0x80 ~= 0 and 10 or 1))
      if pc ~= cpu_dev.state["PC"].value then return end
      vectores = vectores + 1
      firq:write(vectores, " ", #t.vectores > 1 and nivel .. " " or "", ciclo(), string.format(" %06X\n", pc))
    end)
  end
  if fwd then
    local pc = cpu_dev.state[cpu_dev.state["IM"] and "CURPC" or "PC"]       -- el Z80 ya va por la instrucción siguiente
    for _, perro in ipairs(type(t.perro) == "table" and t.perro or { t.perro }) do
      local hasta_ahi = perro + cpu.data_width // 8 - 1
      local function toque()
        toques = toques + 1
        fwd:write(string.format("%d %d %06X\n", toques, ciclo(), pc.value & 0xFFFFFF))
      end
      TAPS_MEDIDA[#TAPS_MEDIDA + 1] = cpu:install_write_tap(perro, hasta_ahi, "perro" .. perro, toque)
      if t.perro_lee then TAPS_MEDIDA[#TAPS_MEDIDA + 1] = cpu:install_read_tap(perro, hasta_ahi, "perro_lee" .. perro, toque) end
    end
  end

  emu.register_frame_done(function()
    local bien, e = pcall(function()
      local k = pantalla:frame_number()
      if t.entrada and t.entrada.poner then t.entrada.poner(k) end
      if k + 1 >= hasta then
        firq:close()
        if fwd then fwd:close() end
        maquina:exit()
      end
    end)
    if not bien then print("medir_tiempos.lua: ERROR " .. tostring(e)) end
  end)
end
