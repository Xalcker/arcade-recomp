/*
 * El bucle que corre una CPU de la familia del 6809 como CPU principal de una placa, igual con el intérprete que con el código recompilado. Es
 * lo que z80_correr.h es para el Z80. Es una plantilla: la incluyen konami_correr.h y m6809_correr.h, que antes definen
 *
 *   F6809_C(n)            el nombre de cada función: konami_##n, m6809_##n
 *   F6809_C_HOST          la estructura de la placa, con cpu, cyc y trace
 *   F6809_C_SIN_ROM       lo que dice en_rom si no es ROM
 *   F6809_C_NMI           la que no se avisa al planificador (su línea es de la placa)
 *   F6809_C_EMPIEZA(k)    0 si está a la mitad de una instrucción
 *   F6809_C_PARADA(k)     1 si no ejecuta nada hasta la siguiente interrupción
 *   F6809_C_TRAS(k)       lo que se hace tras una instrucción del intérprete
 *
 * y la función por_atender. Aquí se borran todos al final.
 */

/* Dónde está en rom el código que la CPU ve en esa dirección, con el banco de ahora; F6809_C_SIN_ROM si no es ROM. La define la placa */
uint32_t F6809_C(en_rom)(const F6809_C_HOST *g, uint16_t pc);

/* La CPU acaba de atender una IRQ: el PC de vuelta ya está en la pila, cpu.pc es el del manejador y cyc cuenta la entrada. La define el
 * chasis (placas/comun/src/planificador.c). nivel: el de la IRQ o el de la FIRQ */
void F6809_C(int_ack)(F6809_C_HOST *g, int nivel);

/* Atiende la NMI, la FIRQ o la IRQ. 0 si toca ejecutar una instrucción */
static inline int F6809_C(atender)(F6809_C_HOST *g)
{
    if (__builtin_expect(!F6809_C(por_atender)(&g->cpu), 1)) return 0;
    const uint64_t antes = g->cyc;
    const int cual = F6809_C(entrar)(g);
    METRICA(g, irq, g->cyc - antes);
    if (cual && cual != F6809_C_NMI) F6809_C(int_ack)(g, cual);
    return 1;
}

/* Una instrucción con el intérprete, sin mirar las IRQ, o un ciclo si está parada */
static inline void F6809_C(paso)(F6809_C_HOST *g)
{
    if (F6809_C_PARADA(&g->cpu)) {
        g->cyc++;
        METRICA(g, espera, 1);
        return;
    }
    const uint32_t donde = F6809_C(en_rom)(g, g->cpu.pc);
    const uint64_t antes = g->cyc;
    const int empieza = F6809_C_EMPIEZA(&g->cpu);
    if (g->trace && donde != F6809_C_SIN_ROM && !g->trace[donde]) g->trace[donde] = 0x80000000u | donde;
    F6809_C(interpretar)(g);
    F6809_C_TRAS(&g->cpu);
    if ((const void *)g != metrica_de) return;
    metrica.ins_int += (unsigned)empieza;
    if (donde != F6809_C_SIN_ROM) metrica.rom += g->cyc - antes;
    else metrica.ram += g->cyc - antes;
}

/* Corre hasta que `despues`, que va tras cada instrucción (y tras cada elemento de un bloque) y tras cada entrada a una IRQ, devuelva 1.
 * `nativo`: NULL, o quien corre el código recompilado (familia6809_recomp.h). Devuelve 0 si no tiene esa instrucción, y entonces la hace el
 * intérprete; 1 si corrió y 2 si además terminó, y en los dos casos ya llamó a `despues` tras cada instrucción */
static inline void F6809_C(correr)(F6809_C_HOST *g, int (*despues)(F6809_C_HOST *g), int (*nativo)(F6809_C_HOST *g))
{
    for (;;) {
        if (!F6809_C(atender)(g)) {
            const int r = nativo && !F6809_C_PARADA(&g->cpu) ? nativo(g) : 0;
            if (r == 2) return;
            if (r) continue;
            F6809_C(paso)(g);
        }
        if (despues(g)) return;
    }
}

#undef F6809_C
#undef F6809_C_HOST
#undef F6809_C_SIN_ROM
#undef F6809_C_NMI
#undef F6809_C_EMPIEZA
#undef F6809_C_PARADA
#undef F6809_C_TRAS
