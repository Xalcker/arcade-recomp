/*
 * Una CPU de la familia del 6809 como CPU principal (ver cpu.h): lo mismo que cpu_68000.h. Es una plantilla: la incluyen cpu_konami.h y
 * cpu_m6809.h, que antes incluyen el bucle de su CPU y definen
 *
 *   C6809(n)          el nombre de sus funciones: konami_##n, m6809_##n
 *   C6809_TIPO        su estructura: Konami, M6809
 *   C6809_K(n)        sus constantes: KON_##n, M9_##n
 *   C6809_ARRANQUE    lo que tarda el reset en MAME, con la lectura del vector
 *   C6809_PARADA(k)   1 si espera a una interrupción
 *   C6809_OTRO(x, y)  1 si difiere algo que solo tiene ella
 *
 * La placa lleva en su estructura cpu, cyc y trace. rom es su programa, con los bancos uno tras otro, y <cpu>_en_rom dice en qué lugar de
 * ella está lo que la CPU ve en cada dirección. Para el planificador, la línea IRQ es el nivel 1 y la FIRQ, el 2. La CPU tiene una máscara
 * para cada una, así que se le ponen las dos y decide ella. La NMI es el nivel 3: su línea la mueve la placa, y aquí solo se sabe cuándo se
 * atendió.
 *
 * cyc avanza con cada acceso: cuando la CPU llama al bus es la hora que da MAME, que cuenta el ciclo antes de hacer el acceso. Es decir,
 * cuando ese ciclo termina (CPU_HORA_AL_TERMINAR). Una placa que necesite que el vblank o la FIRQ caigan entre dos accesos de una misma
 * instrucción pone plan_placa.exacta y llama a PLAN_AL_DIA (planificador.h).
 */

/* --- Para el planificador --- */

#define CPU_AL_ATENDER C6809(int_ack)
#define CPU_DEFINIR METRICA_DEFINIR

#define CPU_HORA_AL_TERMINAR 1

/* Mira las líneas al acabar cada instrucción, y sus tiempos son los del núcleo: no hay nada que ajustar */
#define CPU_AJUSTE_MAX 0u
static inline void cpu_tiempo_seguir(struct PLACA *g) { (void)g; }
static inline void cpu_tiempo_anotar(struct PLACA *g, int entrada) { (void)g; (void)entrada; }
static inline int cpu_ve_irq(const struct PLACA *g, uint64_t ciclo) { (void)g; (void)ciclo; return 1; }
static inline uint64_t cpu_reconocer(struct PLACA *g) { return g->cyc; }
static inline uint64_t cpu_ciclo_lectura(const struct PLACA *g) { return g->cyc; }

static inline void cpu_reiniciar(struct PLACA *g)
{
    C6809(reiniciar)(g);
    g->cyc += C6809_ARRANQUE;
}
static inline void cpu_poner_en_fase(struct PLACA *g) { (void)g; }
static inline int cpu_tiempo_distinto(const struct PLACA *a, const struct PLACA *b) { (void)a; (void)b; return 0; }
static inline void cpu_limpiar(struct PLACA *g) { memset(&g->cpu, 0, sizeof g->cpu); }

static inline void cpu_poner_irq(struct PLACA *g, int nivel)
{
    (void)nivel;
    g->cpu.irq = g->plan.irq_pend >> C6809_K(LA_IRQ) & 1u;
    g->cpu.firq = g->plan.irq_pend >> C6809_K(LA_FIRQ) & 1u;
}
static inline void cpu_correr(struct PLACA *g, int (*despues)(struct PLACA *g)) { C6809(correr)(g, despues, NULL); }

/* --- Para run.c --- */

static inline uint32_t cpu_pc(const struct PLACA *g) { return g->cpu.pc; }
static inline int cpu_detenida(const struct PLACA *g) { (void)g; return C6809_PARADA(&g->cpu); }
static inline void cpu_paso(struct PLACA *g) { if (!C6809(atender)(g)) C6809(paso)(g); }

static inline unsigned cpu_leer8(struct PLACA *g, uint32_t a) { return C6809(leer)(g, (uint16_t)a); }
static inline unsigned cpu_leer16(struct PLACA *g, uint32_t a)
{
    const unsigned alto = C6809(leer)(g, (uint16_t)a);
    return alto << 8 | (unsigned)C6809(leer)(g, (uint16_t)(a + 1u));
}

/* El mapa lo resuelve la placa en sus funciones de leer y escribir: no hay una tabla que revisar */
static inline const char *cpu_mapa_error(void) { return NULL; }

static inline const char *cpu_comparar(const struct PLACA *a, const struct PLACA *b)
{
    const C6809_TIPO *x = &a->cpu, *y = &b->cpu;
    if (x->a != y->a || x->b != y->b || x->dp != y->dp || x->cc != y->cc || x->x != y->x || x->y != y->y || x->u != y->u || x->s != y->s)
        return "registros";
    if (x->pc != y->pc) return "PC";
    if (x->irq != y->irq || x->firq != y->firq || x->nmi != y->nmi || x->lds != y->lds) return "IRQ pendiente";
    return C6809_OTRO(x, y) ? "a la mitad de qué está" : NULL;
}

static inline void cpu_decir(const struct PLACA *g, char *dst, size_t n)
{
    snprintf(dst, n, "PC=%04X S=%04X CC=%02X", g->cpu.pc, g->cpu.s, g->cpu.cc);
}
static inline void cpu_decir_reset(const struct PLACA *g, char *dst, size_t n) { snprintf(dst, n, "PC=%04X", g->cpu.pc); }

/* Esta CPU no tiene excepciones */
static inline unsigned long cpu_excepciones_raras(const struct PLACA *g, const char *set, unsigned niveles)
{
    (void)g;
    (void)set;
    (void)niveles;
    return 0;
}

/* Tiene dos pilas: S, la de las llamadas y las interrupciones, y U, que el programa puede usar para otra cosa */
#define CPU_PILAS 1
static inline uint32_t cpu_pila(const struct PLACA *g, int *cual)
{
    *cual = 0;
    return g->cpu.s;
}
static inline void cpu_decir_pilas(const char *set, const uint32_t min[CPU_PILAS], const uint32_t max[CPU_PILAS])
{
    printf("%s: pila: %04X-%04X\n", set, (unsigned)min[0], (unsigned)max[0]);
}

/* El PC de la instrucción que la interrupción cortó. Al atenderla ya está en la pila: detrás de CC con la FIRQ, y de todos los
 * registros con la IRQ. Lo dice la bandera E de ese CC */
static inline uint16_t cpu_apilado(const struct PLACA *g)
{
    const uint16_t s = g->cpu.s, a = (uint16_t)(s + (C6809(ver)(g, s) & C6809_K(E) ? 10u : 1u));
    return (uint16_t)(C6809(ver)(g, a) << 8 | C6809(ver)(g, (uint16_t)(a + 1u)));
}
static inline uint32_t cpu_pc_apilado(const struct PLACA *g, const uint8_t *ram, uint32_t base, uint32_t tam)
{
    (void)ram;
    (void)base;
    (void)tam;
    return cpu_apilado(g);
}
static inline uint32_t cpu_pc_interrumpido(const struct PLACA *g) { return cpu_apilado(g); }

#define CPU_INS_MIN 1
