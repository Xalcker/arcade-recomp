-- Dónde está la rutina de la IRQ del cuadro en el set que corre: { vector = la dirección de su entrada de la tabla } en los que usan
-- IM 2 y { rutina = 0x38 } en los demás. Medido en los 41 (ver la ficha).
local IM2 = {
  puckman = true, abscam = true, pacman = true, pacmanf = true, pacmanfm = true, pacmanug = true, pacmod = true, pacuman = true,
  piranha = true, piranhao = true, titanpac = true,
}
return IM2[emu.romname()] and { vector = 0x3FFC } or { rutina = 0x38 }
