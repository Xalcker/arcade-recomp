-- Lo que MAME ve de las ROM de un juego (G1), para compararlo con `<id>run --comprobar --volcar PREFIJO --leer DIR,DIR...`: el
-- programa tal como lo lee la CPU principal, las demás regiones y unas lecturas sueltas. El guion de cada juego
-- (mame/volcar_programa.lua) solo pone su tabla:
--
--   dofile(aqui .. "../../../placas/comun/mame/volcar_programa.lua") {
--     programa = { 0x000000, 0x03FFFF },         -- por dónde ve su ROM la CPU principal: la primera y la última dirección. Si la
--                                                -- tiene en varios tramos, { { 0x0000, 0x3FFF }, { 0x8000, 0xBFFF } }; lo de en medio, en 0.
--                                                -- Con bancos no la ve entera: el nombre de su región ("maincpu") o, si
--                                                -- aquí va en otro orden, sus tramos: { "maincpu", { 0x10000, 0x2FFFF },
--                                                -- { 0x8000, 0xFFFF } }
--     regiones = { "soundcpu", "gfx1" },         -- las demás, con el nombre de la ficha: las de RunPlaca.regiones. Si en MAME se llama
--                                                -- de otra forma o mide distinto, { etiqueta, nombre, tamaño }: se recorta o se
--   }                                            -- completa con ceros hasta ese tamaño
--
--   cpu   (opcional) la CPU principal, ":maincpu" si no se dice
--
-- Variables de entorno:
--
--   MAME_SALIDA     prefijo de lo que escribe: SALIDA.rom, una SALIDA.<región> por región y SALIDA.txt, con una línea
--                   `leer DIR 16=VVVV 8=VV` por lectura
--   MAME_LECTURAS   direcciones hexadecimales separadas por comas. Leer un chip puede tener efectos: se eligen direcciones sin
--                   dispositivo, aunque caigan entre las de la E/S
--   MAME_REGIONES   0 = no vuelca las regiones, solo el programa y las lecturas (1)
--
--   mame snowbros -rompath "RUTA/roms/snowbros;RUTA/roms" -video none -sound none -seconds_to_run 1 -autoboot_delay 0
--        -autoboot_script juegos/snowbros/mame/volcar_programa.lua
return function(t)
  local maquina = manager.machine
  local salida = assert(os.getenv("MAME_SALIDA"), "volcar_programa.lua: falta MAME_SALIDA")
  local espacio = maquina.devices[t.cpu or ":maincpu"].spaces["program"]

  local function escribir(extension, texto)
    local f = assert(io.open(salida .. "." .. extension, "wb"))
    f:write(texto)
    f:close()
  end

  local function region(etiqueta, primera, ultima)
    local r = assert(maquina.memory.regions[":" .. etiqueta], "volcar_programa.lua: MAME no tiene la región " .. etiqueta)
    local trozos, bytes = {}, {}
    ultima = ultima or r.size - 1
    for desde = primera or 0, ultima, 4096 do
      local n = math.min(4096, ultima + 1 - desde)
      for i = 1, n do bytes[i] = r:read_u8(desde + i - 1) end
      trozos[#trozos + 1] = string.char(table.unpack(bytes, 1, n))
    end
    return table.concat(trozos)
  end

  if type(t.programa) == "string" then
    escribir("rom", region(t.programa))
  elseif type(t.programa[1]) == "string" then
    local rom = {}
    for i = 2, #t.programa do rom[#rom + 1] = region(t.programa[1], table.unpack(t.programa[i])) end
    escribir("rom", table.concat(rom))
  else
    local tramos, rom, siguiente = type(t.programa[1]) == "table" and t.programa or { t.programa }, {}, nil
    for _, r in ipairs(tramos) do
      rom[#rom + 1] = string.rep("\0", r[1] - (siguiente or r[1])) .. espacio:read_range(r[1], r[2], 8)
      siguiente = r[2] + 1
    end
    escribir("rom", table.concat(rom))
  end
  if os.getenv("MAME_REGIONES") ~= "0" then
    for _, e in ipairs(t.regiones or {}) do
      if type(e) == "string" then
        escribir(e, region(e))
      else
        local etiqueta, nombre, tam = table.unpack(e)
        local r = assert(maquina.memory.regions[":" .. etiqueta], "volcar_programa.lua: MAME no tiene la región " .. etiqueta)
        local datos = region(etiqueta, 0, math.min(tam, r.size) - 1)
        escribir(nombre, datos .. string.rep("\0", tam - #datos))
      end
    end
  end
  local lecturas = {}
  for dir in string.gmatch(os.getenv("MAME_LECTURAS") or "", "[^,]+") do
    local a = tonumber(dir, 16)
    lecturas[#lecturas + 1] = string.format("leer %06x 16=%04x 8=%02x\n", a, espacio:read_u16(a), espacio:read_u8(a))
  end
  escribir("txt", table.concat(lecturas))
  maquina:exit()
end
