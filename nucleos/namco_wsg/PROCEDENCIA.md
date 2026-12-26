# Generador de sonido de Namco (WSG) común: procedencia

El generador de tres voces de Pac-Man (`namco_wsg.c`) y su paso a la salida de 48 kHz, para las placas donde es el único chip de sonido
(`wsg_salida.c`, que usa [`nucleos/remuestreo`](../remuestreo/PROCEDENCIA.md)). Escritos el 25 de diciembre de 2026 al hacer G5 de
`puckman`, que es quien los usa.

## De dónde sale

Es **código propio, con licencia MIT**, como el resto de arcade-recomp. Se escribió a partir de lo medido en MAME 0.289: programas inventados
que manejan el chip y graban su salida a 192 kHz, sin remuestrear. No contiene código de MAME.

Antes de escribirlo se buscó (el 25 de diciembre de 2026) un núcleo MIT del WSG y no apareció ninguno. `floooh/chips` lo emula dentro de su
Pac-Man (`systems/namco.h`), con licencia zlib.

## Lo que se midió

- La muestra de una voz es (onda − 8) × volumen, y las tres se suman sobre un fondo de 128 por voz. MAME las divide antes de sumarlas: si se
  divide la suma, 1 de cada 100 muestras cambia en el último bit.
- La frecuencia de la voz 0 tiene 20 bits, y las de las otras, 16: les falta la cifra baja. El bit 3 de la forma de onda no cuenta, y
  escribir los registros de los contadores no hace nada.
- Con el volumen en 0 o con el chip apagado, el contador se para.
- MAME saca 192 000 muestras por segundo, dos por cada una del chip, y el contador avanza la mitad en cada una.
- Una escritura vale desde la primera muestra que no empieza antes que ella, y si no cambia el registro, el chip ni se pone al día.
- **El encendido es la excepción:** MAME cambia ese bit sin poner antes el chip al día, así que vale también para las muestras que van desde la
  última escritura o mezcla. En la placa de verdad el cambio sería inmediato. Aquí se hace como en MAME, que es la referencia.

## Pruebas

```powershell
python -m unittest discover -s nucleos/namco_wsg -p "test_*.py"
```

- `test_namco_wsg.c`, con formas de onda inventadas: cada registro, los contadores, la suma y el encendido.
- `test_wsg_salida.c`: en qué instante se mezcla, desde qué muestra vale una escritura y qué pasa con lo que nadie lee.
- Con MAME, en `juegos/puckman/tests/test_puckman.py`: un programa que escribe al azar en los registros, con todas las instrucciones que
  pueden hacerlo, y los 41 sets, muestra a muestra.
