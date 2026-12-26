# Pac-Man (arcade), recompilado

El juego de arcade de Namco (set `puckman` de MAME 0.289 y 40 de sus clones, entre ellos `pacman`), el primero del repo con un Z80 como
CPU principal. **El alta está en curso:** qué compuertas pasó está en [`ESTADO.md`](ESTADO.md), y el hardware, en [`ficha.md`](ficha.md).

**Necesitas tus propias ROM:** el repo no trae nada del juego, y lo que sale de ellas (el código generado, las imágenes, el audio, los
estados guardados) no se versiona. La carpeta es la del set padre `puckman`, con cada clon en una subcarpeta con su nombre.

`puckmanrun` corre el juego sin ventana y es lo que usan las comprobaciones contra MAME; la lista de sus opciones la da
`puckmanrun --ayuda`.
