/* Pruebas de los temporizadores, el estado y el ocupado del YM2151 (opm_temporizadores.h). Las corre test_opm.py */
#include <stdio.h>

#include "opm_temporizadores.h"

static int fallos;
#define OK(c) do { if (!(c)) { fallos++; printf("FALLO línea %d: %s\n", __LINE__, #c); } } while (0)

static Opm o;
static OpmTemp t;

/* La escritura del registro 0x14, como la hace una placa */
static void modo(uint8_t v, uint64_t ahora)
{
    opm_modo(&o, v);
    opm_temp_control(&t, &o, v, ahora, o.relojes, 1);
}

/* Lo mismo en otra unidad: todo dura `ciclo` veces más, y con las mismas muestras vence lo mismo y en el mismo orden */
static void otra_unidad(uint64_t ciclo)
{
    static Opm p, q;
    OpmTemp x, y;
    opm_iniciar(&p);
    opm_escribir(&p, 0x10, 0xF7);
    opm_escribir(&p, 0x11, 0x02);
    opm_escribir(&p, 0x12, 0xFD);
    opm_modo(&p, 0x0F);
    q = p;
    opm_temp_iniciar(&x);
    opm_temp_iniciar(&y);
    opm_temp_control(&x, &p, 0x0F, 777, 21, 1);
    opm_temp_control(&y, &q, 0x0F, 777ull * ciclo, 21, ciclo);
    OK(x.b == 777 + 3 * 1024 - 5 * 64);
    for (int i = 0; i < 50; i++) {
        OK(opm_temp_siguiente(&y) == opm_temp_siguiente(&x) * ciclo);
        opm_temp_vencer(&x, &p, 1);
        opm_temp_vencer(&y, &q, ciclo);
        OK(y.a == x.a * ciclo && y.b == x.b * ciclo && y.estado == x.estado);
    }
    opm_temp_ocupar(&y, 5ull * ciclo, ciclo);
    OK(opm_temp_estado(&y, 69ull * ciclo - 1) == 0x83 && opm_temp_estado(&y, 69ull * ciclo) == 0x03);
}

int main(void)
{
    opm_iniciar(&o);
    opm_temp_iniciar(&t);
    OK(opm_temp_siguiente(&t) == OPM_NUNCA && !opm_temp_irq(&t) && opm_temp_estado(&t, 0) == 0);

    /* A: (1024 - NA) x 64. Con NA = 1023, cada 64 ciclos */
    opm_escribir(&o, 0x10, 0xFF);
    opm_escribir(&o, 0x11, 0x03);
    modo(0x05, 1000);                           /* cargar A y dejar que ponga su indicador */
    OK(opm_temp_siguiente(&t) == 1064 && !opm_temp_irq(&t));
    opm_temp_vencer(&t, &o, 1);
    OK(opm_temp_irq(&t) && opm_temp_estado(&t, 1064) == 0x01 && opm_temp_siguiente(&t) == 1128);
    modo(0x15, 1070);                           /* borrar el indicador no reinicia el que ya corre */
    OK(!opm_temp_irq(&t) && opm_temp_siguiente(&t) == 1128);
    modo(0x00, 1080);                           /* sin el bit de carga se para */
    OK(opm_temp_siguiente(&t) == OPM_NUNCA);

    /* Sin el bit que lo permite, desborda sin poner el indicador */
    modo(0x01, 2000);
    opm_temp_vencer(&t, &o, 1);
    OK(!opm_temp_irq(&t) && opm_temp_siguiente(&t) == 2128);
    modo(0x00, 2100);

    /* B: (256 - NB) x 1024, y el primero más corto en (muestras generadas & 15) x 64 */
    opm_escribir(&o, 0x12, 0xFF);
    o.relojes = 19;
    modo(0x0A, 3000);
    OK(opm_temp_siguiente(&t) == 3000 + 1024 - 3 * 64);
    opm_temp_vencer(&t, &o, 1);
    OK(opm_temp_estado(&t, 9000) == 0x02 && opm_temp_siguiente(&t) == 3000 + 1024 - 3 * 64 + 1024);
    modo(0x20, 4000);
    OK(!opm_temp_irq(&t) && opm_temp_siguiente(&t) == OPM_NUNCA);

    /* Ocupado durante 64 ciclos tras una escritura */
    opm_temp_ocupar(&t, 5000, 1);
    OK(opm_temp_estado(&t, 5000) == 0x80 && opm_temp_estado(&t, 5063) == 0x80 && opm_temp_estado(&t, 5064) == 0);

    /* CSM: solo el desbordamiento de A toca las teclas */
    modo(0x85, 6000);
    OK(opm_temp_csm(&t, &o) == 1);
    modo(0x00, 6001);
    modo(0x8A, 6002);
    OK(opm_temp_csm(&t, &o) == 0);

    otra_unidad(2);
    otra_unidad(16000000);                      /* la de placas/konami-tmnt2 */
    otra_unidad(279365114839u);                 /* attosegundos (juegos/ddragon) */

    /* Mover el origen: los dos siguen corriendo, lo ocupado que ya pasó queda en el pasado y lo parado sigue parado */
    opm_temp_iniciar(&t);
    opm_temp_mover(&t, 1000);
    OK(t.a == OPM_NUNCA && t.b == OPM_NUNCA && t.ocupado_fin == 0);
    modo(0x01, 5000);
    opm_temp_ocupar(&t, 5000, 1);
    opm_temp_mover(&t, 5000);
    OK(opm_temp_siguiente(&t) == 64 && t.b == OPM_NUNCA && opm_temp_estado(&t, 63) == 0x80 && opm_temp_estado(&t, 64) == 0);
    opm_temp_mover(&t, 64);
    OK(opm_temp_siguiente(&t) == 0 && opm_temp_estado(&t, 0) == 0);

    if (fallos) return 1;
    printf("opm_temporizadores: ok\n");
    return 0;
}
