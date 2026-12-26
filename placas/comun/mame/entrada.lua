-- Lo común de las entradas de prueba en MAME. El mame/entrada.lua de cada juego o placa lo carga, escribe sus reglas (las mismas
-- que las de `<id>run`) y devuelve lo que da E.elegir: { poner = función(k) o nil, texto = el de la cabecera del volcado o nil }.
-- La usan el volcado, las capturas y las medidas.
--
-- poner(k) se llama al terminar el fotograma de vídeo k, y el juego ve lo que ponga en el k + 1.
--
-- Variables de entorno:
--   MAME_ENTRADA      cuál, por su nombre (ficha)
--   MAME_JUGADORES    cuántos juegan; con la de la ficha, solo uno (1)
--   MAME_SEMILLA      la semilla (1)
--   MAME_SIN_ENTRADA  1 = no tocar las entradas (0)
--   MAME_PARTIDA      el archivo de una partida grabada, como `<id>run --partida`, para la entrada que la usa
local E = {
  jugadores = tonumber(os.getenv("MAME_JUGADORES") or "1"),
  semilla = tonumber(os.getenv("MAME_SEMILLA") or "1"),
}

-- El campo de un puerto por su máscara, o nil si el set no lo tiene
function E.campo(puerto, mascara)
  for _, c in pairs(manager.machine.ioport.ports[puerto].fields) do
    if c.mask == mascara then return c end
  end
end

-- Los controles de un jugador: n bits seguidos de un puerto desde `primero`, contados desde 0
function E.mando(puerto, primero, n)
  local mando = {}
  for b = 0, n - 1 do mando[b] = E.campo(puerto, primero << b) end
  return mando
end

function E.pon(campo, si) campo:set_value(si and 1 or 0) end

-- Pulsa los controles del mando que están en la máscara m y suelta los demás. Lo que el set no tiene no hace nada
function E.pulsar(mando, m)
  for b, c in pairs(mando) do c:set_value((m >> b) & 1) end
end

-- ¿Cae k en los n fotogramas que empiezan en `desde`, de cada `cada`?
function E.cae(k, cada, desde, n) return k % cada >= desde and k % cada < desde + n end

-- La regla de la ficha para un jugador { mando =, moneda =, start = o nil }:
--   moneda_en   la moneda, 3 fotogramas de cada 500 desde este; Start, 30 después
--   controles   los 8 primeros fotogramas de cada 40, uno solo, que va cambiando entre estos primeros bits
--   boton_en    donde no hay Start, el fotograma en que el botón 1 arranca la partida (10 seguidos)
function E.ficha(jugador, regla)
  return function(k)
    local m = k % 40 < 8 and 1 << (((k // 40) * 7 + E.semilla) % regla.controles) or 0
    if regla.boton_en and k >= regla.boton_en and k < regla.boton_en + 10 then m = 0x10 end
    E.pon(jugador.moneda, E.cae(k, 500, regla.moneda_en, 3))
    if jugador.start then E.pon(jugador.start, E.cae(k, 500, regla.moneda_en + 30, 3)) end
    E.pulsar(jugador.mando, m)
  end
end

-- La partida grabada, escrita con esas letras (las de RunPlaca.letras): una función que dice cuál le toca al fotograma k, como su
-- posición desde 0, o nil si ya se acabó o no hay. Cada una dura 8 fotogramas
function E.partida(letras)
  local ruta, escrita = os.getenv("MAME_PARTIDA"), ""
  if ruta then
    local f = assert(io.open(ruta))
    escrita = f:read("a"):gsub("%s", "")
    f:close()
  end
  return function(k)
    local letra = escrita:sub(k // 8 + 1, k // 8 + 1)
    if letra == "" then return nil end
    return assert(letras:find(letra, 1, true), "MAME_PARTIDA: una letra que no es de «" .. letras .. "»") - 1
  end
end

-- La entrada que pide el entorno, de las que tiene el juego: { ficha = { poner =, texto = }, ... }. `maximo`: jugadores que admite
function E.elegir(entradas, maximo)
  if os.getenv("MAME_SIN_ENTRADA") == "1" then return { texto = "ninguna" } end
  local modo = os.getenv("MAME_ENTRADA") or "ficha"
  local nombres = {}
  for nombre in pairs(entradas) do nombres[#nombres + 1] = nombre end
  table.sort(nombres)
  assert(entradas[modo], "MAME_ENTRADA: " .. table.concat(nombres, ", "))
  assert(E.jugadores >= 1 and E.jugadores <= maximo, "MAME_JUGADORES va de 1 a " .. maximo .. " en este set")
  assert(E.jugadores == 1 or modo ~= "ficha", "MAME_JUGADORES: la entrada de la ficha es de un jugador")
  return entradas[modo]
end

return E
