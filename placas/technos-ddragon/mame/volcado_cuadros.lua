-- El volcado por cuadro de los juegos de la placa technos-ddragon en MAME, para compararlo con `<id>run --dump-frames`. Las opciones y un ejemplo,
-- en placas/comun/mame/volcado_cuadros.lua. Regiones y sucesos son los de placas/technos-ddragon/src/dd_oraculo.c. Lo llama el guion de cada
-- juego con su tabla:
--
--   juego      su id
--   ram, paleta   dónde acaba la RAM de la principal y dónde está su paleta
--   regiones, observa   lo de las otras dos CPU, que se llaman sub y audio
--   entrada    su entrada.lua
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
return function(t)
  local regiones = {
    { "ram", "main", 0x0000, t.ram },
    { "paleta", "main", t.paleta, 0x400 },
    { "texto", "main", 0x1800, 0x800 },
    { "sprites", "main", 0x2800, 0x800 },
    { "fondo", "main", 0x3000, 0x800 },
  }
  local observa = {
    { "W", "main", 0x3808, 0x380F },            -- el control, los scrolls y lo que pide
    { "R", "main", 0x380B, 0x380F },            -- que también se pide leyendo
    { "R", "main", 0x3800, 0x3804, primeras = 64 },     -- las primeras lecturas de los puertos: el estado inicial
  }
  table.move(t.regiones, 1, #t.regiones, #regiones + 1, regiones)
  table.move(t.observa, 1, #t.observa, #observa + 1, observa)
  dofile(aqui .. "../../comun/mame/volcado_cuadros.lua") {
    juego = t.juego,
    vector = 0xFFFC,                            -- la NMI: una por vblank
    cpus = { main = ":maincpu", sub = ":sub", audio = ":soundcpu" },
    regiones = regiones,
    observa = observa,
    entrada = t.entrada,
  }
end
