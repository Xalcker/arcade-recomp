-- El volcado por cuadro de los juegos de Neo Geo en MAME, para compararlo con `<id>run --dump-frames`. Las opciones, en
-- placas/comun/mame/volcado_cuadros.lua. Regiones y sucesos son los de src/neogeo_oraculo.c. Lo llama el guion de cada juego: (su id).
--
-- La hora de la máquina tiene que ir fija, la misma con la que enciende `<id>run`: `-input_directory <carpeta> -playback fijo.inp`.
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""

return function(juego)
  local m = manager.machine

  -- La VRAM no está en el mapa de ninguna CPU: se lee de lo que el chip de sprites guarda en los estados, sus 0x8800 palabras, y va
  -- como la RAM del 68000 (primero el byte alto)
  local vram
  for nombre, indice in pairs(m.devices[":spritegen"].items) do
    if nombre:find("m_videoram", 1, true) then vram = emu.item(indice) end
  end
  assert(vram and vram.count == 0x8800 and vram.size == 2, "no encuentro la VRAM de :spritegen")

  local function leer_vram()
    return (vram:read_block(0, 0x11000):gsub("(.)(.)", "%2%1"))
  end

  dofile(aqui .. "../../comun/mame/volcado_cuadros.lua") {
    juego = juego,
    irq = 1,                                    -- la de vblank
    cpus = { main = ":maincpu", audio = ":audiocpu" },
    regiones = {
      { "ram", "main", 0x100000, 0x10000 },
      { "vram", "video", 0, 0x11000, leer = leer_vram },
      { "pal", "main", 0x400000, 0x2000 },
      { "zram", "audio", 0xF800, 0x800 },
      { "ram_baja_sin_pila", "main", 0x100000, 0xF200 },
      { "ram_alta_sin_pila", "main", 0x10F300, 0xD00 },
    },
    observa = {
      { "W", "main", 0x300000, 0x3BFFFF },
      { "W", "main", 0x3C0006, 0x3C000F },
      { "W", "audio", 0x0000, 0xFFFF, espacio = "io" },     -- el puerto entero: A va en el byte alto de OUT (n),A
      { "R", "main", 0x300000, 0x3BFFFF, primeras = 64 },   -- los puertos: el estado inicial
    },
    entrada = dofile(aqui .. "entrada.lua"),
  }
end
