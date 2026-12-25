/* Escribe la descripción de un juego sin su placa: basta con su máquina y su tabla de sets. La compila test_describir.py */
#include "arcade_maquina.h"

extern const ArcadeSets TABLA;

int main(void)
{
    arcade_describir(&TABLA, stdout);
    return 0;
}
