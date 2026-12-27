# Circuito de vídeo de Pac-Man común: procedencia

El plano de losetas y los 8 sprites de la placa de Pac-Man, hecho núcleo común el 25 de diciembre de 2026, al agregar `pengo`, que lleva el
mismo circuito con más bancos.

## De dónde sale

`juegos/puckman/src/puckman_video.c`, escrito ese mismo día al hacer G4 de `puckman`. Es **código propio, con licencia MIT**, a partir de lo
medido en MAME 0.289 con programas inventados y con los 41 sets. No contiene código de MAME.

## Lo que se midió

- Dónde está cada loseta en la memoria, el orden de los bits de cada gráfico y el peso de cada bit de color.
- Un sprite de 256 píxeles más allá entra por la otra orilla, y en las dos columnas de losetas de cada lado no se ve ninguno.
- Los tres primeros sprites de Pac-Man salen un píxel más allá que los demás. Es de esa placa y no del circuito: por eso se pide con
  `corridos`.
- En la placa de Birdiy, los sprites van girados 180 grados, ellos y su posición, y ninguno sale corrido. Se pide con `girados`.
- El volteo solo cambia las losetas.
- MAME corta el cuadro a media instrucción: lo que se escribe después de ese instante no sale en su imagen (`PacmanCorte`).

## Quién lo usa

`pengo` y la placa `placas/namco-pacman`. Al sacarlo de `puckman`, sus 41 sets siguieron dando el mismo volcado, las mismas capturas y el mismo audio, byte a byte.

## Pruebas

```powershell
python -m unittest discover -s nucleos/pacman_video -p "test_*.py"
```

`test_pacman_video.c`, con gráficos inventados: las losetas, los bancos, los sprites y el corte. Contra MAME, en las pruebas de cada juego.
