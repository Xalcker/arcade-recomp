/*
 * Lo que el código recompilado de una CPU de la familia del 6809 necesita para correr en una placa. Es lo que z80_placa.h es para el Z80. Es
 * una plantilla: la incluyen konami_placa.h y m6809_placa.h, que antes definen
 *
 *   F6809_R(n)            el nombre de cada función: konami_##n, m6809_##n
 *   F6809_R_FN            el tipo de una función generada
 *   F6809_R_HOST          la estructura de la placa
 *   F6809_R_SIN_ROM       lo que dice en_rom si no es ROM
 *   F6809_R_EMPIEZA(k)    0 si está a la mitad de una instrucción
 *   F6809_R_SALE(k)       1 si tras esta instrucción hay que volver al despachador aunque no haya interrupción
 *   F6809_R_DESPUES(g)    lo que la placa hace tras cada instrucción, lo mismo que con el intérprete. Distinto de 0 al terminar el cuadro. El PC
 *                         ya es el de la instrucción que sigue
 *   F6809_R_REINICIO(g)   solo si la placa puede reiniciar la CPU ahí (su perro guardián): el campo que lo dice
 *
 * El código generado sale en cuanto hay una IRQ que atender: eso lo hace el bucle de familia6809_correr.h, instrucción por instrucción y no por
 * bloque, así que las IRQ caen en la misma que con el intérprete. Aquí se borran los nombres al final.
 */

/* Una función generada: corre desde cpu.pc. 1 si hay que volver al despachador, 2 si terminó el cuadro */
typedef int (*F6809_R_FN)(F6809_R_HOST *g);

/* Tras una instrucción que empezó en el ciclo `antes`: la métrica, la placa al día y si hay que volver al despachador. 0: seguir */
static inline int F6809_R(tras_instruccion)(F6809_R_HOST *g, uint64_t antes)
{
    if ((const void *)g == metrica_de) {
        metrica.ins_nat += (unsigned)F6809_R_EMPIEZA(&g->cpu);
        metrica.nat += g->cyc - antes;
    }
#ifdef F6809_R_REINICIO
    F6809_R_REINICIO(g) = 0;
#endif
    if (__builtin_expect(F6809_R_DESPUES(g), 0)) return 2;
#ifdef F6809_R_REINICIO
    if (__builtin_expect(F6809_R_REINICIO(g), 0)) return 1;
#endif
    if (__builtin_expect(F6809_R_SALE(&g->cpu), 0)) return 1;
    return __builtin_expect(F6809_R(por_atender)(&g->cpu), 0);
}

/* Generado (dispatch.c): la función que tiene ese lugar de la ROM, o 0 */
F6809_R_FN recomp_lookup(uint32_t donde);

/* El despachador, para el bucle: busca la función del PC y la corre. Devuelve 0 si no ejecutó nada: entonces el intérprete hace una
 * instrucción, y la métrica anota por qué */
static inline int F6809_R(nativo)(F6809_R_HOST *g)
{
    const uint32_t donde = F6809_R(en_rom)(g, g->cpu.pc);
    const F6809_R_FN f = donde != F6809_R_SIN_ROM ? recomp_lookup(donde) : 0;
    if (f) return f(g);
    metrica_motivo(g, donde != F6809_R_SIN_ROM ? MOTIVO_FALTA : MOTIVO_RAM, donde != F6809_R_SIN_ROM ? donde : g->cpu.pc);
    return 0;
}

#undef F6809_R
#undef F6809_R_FN
#undef F6809_R_HOST
#undef F6809_R_SIN_ROM
#undef F6809_R_EMPIEZA
#undef F6809_R_SALE
#undef F6809_R_DESPUES
#undef F6809_R_REINICIO
