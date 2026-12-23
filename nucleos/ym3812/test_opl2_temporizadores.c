/* Prueba de opl2_temporizadores: periodos, máscaras, reconocimiento de la IRQ y el primer periodo corto del temporizador 2 */
#include <stdio.h>

#include "opl2_temporizadores.h"

static int total, fallos;
#define CHECK(cond, ...) do {                                           \
        total++;                                                        \
        if (!(cond)) { fallos++; printf("FALLA l.%d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } \
    } while (0)

/* Vence todo lo que toque hasta el instante dado */
static void hasta(Opl2Temp *t, uint64_t ahora)
{
    while (opl2_temp_siguiente(t) <= ahora) opl2_temp_vencer(t);
}

int main(void)
{
    Opl2Temp t;
    opl2_temp_iniciar(&t, 1);                   /* el tiempo, en ciclos del chip */
    CHECK(opl2_temp_siguiente(&t) == OPL2_NUNCA && opl2_temp_estado(&t) == 0x06 && !opl2_temp_irq(&t), "parado al iniciar");

    opl2_temp_escribir(&t, 2, 0x8A, 0);
    opl2_temp_escribir(&t, 4, 0x01, 100);
    CHECK(t.t1 == 100 + (256 - 0x8A) * 288u, "el temporizador 1 cuenta de 4 en 4 muestras de 72 ciclos: %llu", (unsigned long long)t.t1);
    uint64_t primero = t.t1;
    hasta(&t, primero - 1);
    CHECK(!opl2_temp_irq(&t), "antes no desborda");
    hasta(&t, primero);
    CHECK(opl2_temp_irq(&t) && opl2_temp_estado(&t) == 0xC6, "desborda: IRQ e indicador del 1: %02x", opl2_temp_estado(&t));
    CHECK(t.t1 == primero + (256 - 0x8A) * 288u, "y sigue contando desde el desbordamiento");
    opl2_temp_escribir(&t, 4, 0x01, primero + 5);
    CHECK(t.t1 == primero + (256 - 0x8A) * 288u, "cargar uno que ya corre no lo reinicia");

    opl2_temp_escribir(&t, 4, 0x80, primero + 10);
    CHECK(!opl2_temp_irq(&t) && opl2_temp_estado(&t) == 0x06 && t.reg4 == 0x01 && t.t1 != OPL2_NUNCA,
          "el bit 7 borra los indicadores y no toca nada más");
    opl2_temp_escribir(&t, 4, 0x41, primero + 20);
    hasta(&t, t.t1);
    CHECK(!opl2_temp_irq(&t), "enmascarado, el 1 no marca");
    opl2_temp_escribir(&t, 4, 0x00, primero + 30);
    CHECK(t.t1 == OPL2_NUNCA, "bajar su bit lo para");

    opl2_temp_iniciar(&t, 2);                   /* dos unidades por ciclo del chip */
    opl2_temp_escribir(&t, 3, 0xF0, 0);
    opl2_temp_escribir(&t, 4, 0x02, 0);
    CHECK(t.t2 == (16u * 16u - 1u) * 72u * 2u, "el primer periodo del 2, una muestra corto en el instante 0: %llu", (unsigned long long)t.t2);
    uint64_t corto = t.t2;
    hasta(&t, corto);
    CHECK(opl2_temp_estado(&t) == 0xA6, "indicador del 2: %02x", opl2_temp_estado(&t));
    CHECK(t.t2 == corto + 16u * 16u * 72u * 2u, "los siguientes, enteros");
    opl2_temp_escribir(&t, 4, 0x22, corto + 1);
    CHECK(!opl2_temp_irq(&t), "enmascararlo borra su indicador");

    printf("%d comprobaciones, %d fallos\n", total, fallos);
    if (!fallos) printf("opl2_temporizadores: ok\n");
    return fallos ? 1 : 0;
}
