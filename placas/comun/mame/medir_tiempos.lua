-- En qué ciclo del 68000 atiende MAME cada IRQ y toca el juego el perro guardián (G2), para compararlo con `<id>run --medir-irq` y
-- `--medir-watchdog`. El guion de cada juego (mame/medir_tiempos.lua) solo pone su tabla:
--
--   dofile(aqui .. "../../../placas/comun/mame/medir_tiempos.lua") {
--     reloj = 8000000,                   -- el del 68000: MAME no se lo dice a sus guiones
--     niveles = { 2, 3, 4 },             -- los de sus IRQ, todas por autovector
--     perro = 0x200000,                  -- la dirección del perro guardián; sin ella no se mide
--     entrada = dofile(aqui .. "entrada.lua"),
--   }
--
-- Variables de entorno:
--
--   MAME_IRQ          una línea «n ciclo pc» por cada vez que el 68000 lee el vector de una IRQ, con el PC que apiló; si el juego usa
--                     más de un nivel, «n nivel ciclo pc»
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
  for _, nivel in ipairs(t.niveles) do
    local v = 0x60 + nivel * 4
    TAPS_MEDIDA[#TAPS_MEDIDA + 1] = cpu:install_read_tap(v, v + 1, "vector" .. nivel, function(_, _, mascara)
      if mascara ~= 0xFFFF or cpu_dev.state["PC"].value ~= v then return end    -- alguien lee la tabla: no es una IRQ
      vectores = vectores + 1
      local sp = cpu_dev.state["SP"].value
      local pc = (cpu:read_u16(sp + 2) << 16 | cpu:read_u16(sp + 4)) & 0xFFFFFF
      firq:write(vectores, " ", #t.niveles > 1 and nivel .. " " or "", ciclo(), string.format(" %06X\n", pc))
    end)
  end
  if fwd then
    TAPS_MEDIDA[#TAPS_MEDIDA + 1] = cpu:install_write_tap(t.perro, t.perro + 1, "perro", function()
      toques = toques + 1
      fwd:write(string.format("%d %d %06X\n", toques, ciclo(), cpu_dev.state["PC"].value & 0xFFFFFF))
    end)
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
