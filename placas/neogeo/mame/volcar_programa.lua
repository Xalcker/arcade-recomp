-- Lo que MAME ve de las ROM de un juego de Neo Geo, para compararlo con `<id>run --comprobar --volcar` (G1). Las opciones y un ejemplo,
-- en placas/comun/mame/volcar_programa.lua. Lo llama el guion de cada juego.
-- Los nombres de la derecha son los de NG_RUN_REGIONES (tools/ngrun.h), con sus tamaños.
--
-- Los gráficos de los sprites y las muestras de ADPCM no se vuelcan aquí: los comprueban las capturas (G4) y el audio (G5).
local aqui = debug.getinfo(1, "S").source:match("^@?(.*[/\\])") or ""
return function()
  dofile(aqui .. "../../comun/mame/volcar_programa.lua") {
    programa = "cslot1:maincpu",
    regiones = {
      { "mainbios", "mainbios", 0x20000 },        -- MAME la repite hasta 512 KB
      "fixedbios",
      { "cslot1:fixed", "fixed", 0x20000 },
      { "spritegen:zoomy", "zoomy", 0x20000 },
      "audiobios",
      { "cslot1:audiocpu", "audiocpu", 0x90000 },  -- la región de MAME mide lo que el juego
    },
  }
end
