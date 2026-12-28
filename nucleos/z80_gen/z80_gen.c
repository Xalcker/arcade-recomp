/*
 * El recompilador estático del Z80 para una placa (z80_gen.h). Qué es código lo dicen z80_recomp.h y z80_heuristicas.h, tramo por
 * tramo: un tramo son las filas de ROM seguidas del mapa de la placa. Aquí se siembran, se siguen los saltos de uno a otro y se
 * reparten las funciones en los archivos que espera el build.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "z80_gen.h"
#include Z80_HOST_HEADER
#include "../gen/gen.h"

#include "z80_recomp.h"
#include "z80_heuristicas.h"

#define TRAMOS 16

static const Z80GenPlaca *placa;
static const uint8_t *rom;          /* rom[a]: el byte de la dirección a */
static Z80Rc *tramo[TRAMOS + Z80_GEN_COPIAS];        /* los de la ROM y, detrás, uno por cada rutina en RAM */
static int n_tramos, n_copias;
static Z80GenCopia copia[Z80_GEN_COPIAS];
static unsigned de_traza;           /* entradas de la traza que no se habían descubierto */

/* --- Los tramos de ROM --- */

static Z80Rc *tramo_de(uint32_t a)
{
    for (int i = 0; i < n_tramos; i++)
        if (z80rc_in(tramo[i], a)) return tramo[i];
    return NULL;
}

static Z80Rc *nuevo_tramo(const char *prefijo, uint16_t lo, uint16_t hi, const uint8_t *bytes)
{
    Z80Rc *r = malloc(sizeof *r);
    if (!r) gen_morir("sin memoria");
    z80rc_init(r, prefijo, lo, hi, bytes);
    return r;
}

/* Las filas de ROM del mapa, juntas las que van seguidas: una instrucción puede quedar entre dos */
static void armar_tramos(size_t tam)
{
    for (int i = 0; i < placa->mapa->n; i++) {
        const BusZ80Rango *f = &placa->mapa->rangos[i];
        if (f->tipo != BUS_Z80_TIPO_ROM || f->ini >= tam) continue;
        const uint16_t hi = (uint16_t)(f->fin < tam ? f->fin : tam - 1);
        if (n_tramos && tramo[n_tramos - 1]->hi + 1u == f->ini) {
            tramo[n_tramos - 1]->hi = hi;
            continue;
        }
        if (n_tramos == TRAMOS) gen_morir("el mapa tiene más de %d tramos de ROM", TRAMOS);
        tramo[n_tramos++] = nuevo_tramo("f_", f->ini, hi, rom + f->ini);
    }
    if (!n_tramos) gen_morir("el mapa de la placa no tiene ROM");
}

/* --- El descubrimiento --- */

static int sembrar(uint32_t a, int como)
{
    Z80Rc *r = tramo_de(a);
    if (!r || r->queued[a]) return 0;
    z80rc_seed(r, (uint16_t)a, como);
    return 1;
}

static int h_byte(void *ctx, uint32_t a) { (void)ctx; return tramo_de(a) ? rom[a] : -1; }
static int h_sembrar(void *ctx, uint16_t a, int como, uint32_t desde) { (void)ctx; (void)desde; return sembrar(a, como); }
static uint32_t h_origen(void *ctx, uint16_t a) { (void)ctx; return a; }

static Z80Host host = { .peek = h_byte, .seed = h_sembrar, .origin = h_origen, .min_target = 8, .loose_min = 4 };

/* Los destinos de las instrucciones de un tramo que caen en otro: z80rc_discover solo sigue los de dentro */
static int cruces(const Z80Rc *r)
{
    int nuevas = 0;
    for (uint32_t a = r->lo; a <= r->hi; a++) {
        if (!r->ins[a]) continue;
        uint8_t b[4];
        uint16_t s[2];
        Z80Insn in;
        z80rc_bytes(r, (uint16_t)a, b);
        z80_decode(b, (uint16_t)a, &in);
        const int n = z80rc_succ((uint16_t)a, &in, s);
        for (int i = 0; i < n; i++)
            if (!z80rc_in(r, s[i])) nuevas += sembrar(s[i], Z80RC_FLOW);
    }
    return nuevas;
}

/* --- Los datos que van detrás de una llamada --- */

/* Hay subrutinas que toman datos escritos justo detrás del CALL o del RST que las llama: sacan de la pila la dirección de vuelta, los
 * leen y siguen después de ellos; o es una tabla de direcciones y saltan a la que dice A. Nada de eso se ve en la llamada, así que
 * se le pregunta a la subrutina: la corre el intérprete, con la ROM de la placa y su RAM en cero, y se mira a dónde sale */

enum { SIN_PROBAR, NO_SIGUE_AHI, HAY_TABLA, VUELVE /* más los bytes que se salta */ };
enum { SALTO_MAX = 16, PASOS_MAX = 4000 };
static uint8_t tras_llamada[0x10000];           /* lo que hace la subrutina de cada dirección */
static struct Z80_HOST *prueba, *en_cero;       /* la placa donde se prueban, y como estaba al empezar */
static uint16_t pila;                           /* donde termina su última RAM */
static unsigned con_datos, tablas_en_linea, en_registro, apiladas;

static void preparar_prueba(size_t tam)
{
    prueba = calloc(1, sizeof *prueba);
    en_cero = calloc(1, sizeof *en_cero);
    if (!prueba || !en_cero) gen_morir("sin memoria");
    memcpy(en_cero->rom, rom, tam < sizeof en_cero->rom ? tam : sizeof en_cero->rom);
    for (int i = 0; i < placa->mapa->n; i++)
        if (placa->mapa->rangos[i].tipo == BUS_Z80_TIPO_RAM) pila = (uint16_t)(placa->mapa->rangos[i].fin + 1u);
}

static uint16_t palabra(uint32_t a)
{
    const int lo = h_byte(NULL, a), hi = h_byte(NULL, a + 1u);
    return lo < 0 || hi < 0 ? 0 : (uint16_t)(lo | hi << 8);
}

/* Llama a la subrutina con un valor en A, con `vuelta` en la pila, hasta que la saca y sale por ahí cerca */
static int llamar(uint16_t subrutina, uint16_t vuelta, uint8_t a)
{
    *prueba = *en_cero;
    Z80 *z = &prueba->cpu;
    z80_reset(z);
    z->a = a;
    z->sp = pila;
    z80_write(prueba, --z->sp, (uint8_t)(vuelta >> 8));
    z80_write(prueba, --z->sp, (uint8_t)vuelta);
    z->pc = subrutina;
    for (int i = 0; i < PASOS_MAX; i++) {
        z80_step(prueba, z);
        if (z->sp != pila) continue;
        if (z->pc == palabra(vuelta + 2u * a)) return HAY_TABLA;
        if ((unsigned)z->pc - vuelta <= SALTO_MAX) return VUELVE + z->pc - vuelta;
    }
    return NO_SIGUE_AHI;
}

static int probar(uint16_t subrutina, uint16_t vuelta)
{
    /* Si la subrutina está pegada a la llamada, seguir y volver se confunden */
    if (!pila || (unsigned)subrutina - vuelta <= SALTO_MAX) return NO_SIGUE_AHI;
    const int con_0 = llamar(subrutina, vuelta, 0), con_1 = llamar(subrutina, vuelta, 1);
    return con_0 == con_1 ? con_0 : NO_SIGUE_AHI;
}

/* La tabla también puede ir en un registro, que se carga justo antes de la llamada: LD rr,tabla / CALL subrutina, y ella salta a la
 * entrada que dice A. Se le pregunta igual, con las dos primeras */
static int salta_por(uint16_t subrutina, uint8_t carga, uint16_t base)
{
    for (unsigned a = 0; a < 2; a++) {
        const uint16_t destino = palabra(base + 2u * a);
        *prueba = *en_cero;
        Z80 *z = &prueba->cpu;
        z80_reset(z);
        z->a = (uint8_t)a;
        z->sp = (uint16_t)(pila - 2u);
        if (carga == 0x01) { z->b = (uint8_t)(base >> 8); z->c = (uint8_t)base; }
        else if (carga == 0x11) { z->d = (uint8_t)(base >> 8); z->e = (uint8_t)base; }
        else { z->h = (uint8_t)(base >> 8); z->l = (uint8_t)base; }
        z->pc = subrutina;
        int pasos = 0;
        while (z->pc != destino && pasos++ < 32) z80_step(prueba, z);
        if (pasos > 32 || !destino) return 0;
    }
    return 1;
}

static int que_hace(uint16_t subrutina, uint16_t vuelta)
{
    uint8_t *que = &tras_llamada[subrutina];
    if (*que == SIN_PROBAR) {
        *que = (uint8_t)probar(subrutina, vuelta);
        if (gen_op.detalles && *que == HAY_TABLA) printf("tabla tras la llamada a $%04X\n", subrutina);
        if (gen_op.detalles && *que > VUELVE) printf("%d bytes tras la llamada a $%04X\n", *que - VUELVE, subrutina);
    }
    return *que;
}

static int a_codigo(uint16_t a) { return tramo_de(a) && z80h_plausible(&host, NULL, a); }

/* La tabla acaba donde empieza la primera de sus rutinas o donde hay dos entradas seguidas que no llevan a código. Con una sola sigue:
 * es una rutina que no lo parece (una con muchos NOP, por ejemplo) */
static int sembrar_tabla(uint32_t base)
{
    uint32_t fin = 0x10000;
    int nuevas = 0;
    for (uint32_t en = base; en + 1u < fin && en < base + 256u; en += 2) {
        const uint16_t a = palabra(en);
        if (!a_codigo(a) && !a_codigo(palabra(en + 2u))) break;
        if (a > en && a < fin) fin = a;
        nuevas += sembrar(a, Z80H_TABLE);
    }
    return nuevas;
}

/* Las tablas de saltos (LD HL,tabla y, tras sumarle algo, JP (HL)) las lee z80h_heuristics, que se detiene donde ya hay código. Si otra
 * tabla, leída más allá de su final, tomó por código el principio de una, esa se queda sin leer: aquí se lee con lo que dicen sus
 * propias rutinas, haya lo que haya encima */
static int tablas_tapadas(const Z80Rc *r)
{
    int nuevas = 0;
    for (uint32_t a = r->lo; a <= r->hi; a++) {
        if (!r->ins[a] || h_byte(NULL, a) != 0xE9) continue;
        uint32_t base = 0x10000;
        int sumado = 0;
        for (uint32_t x = a > r->lo + 24u ? a - 24u : r->lo; x < a; x++) {
            const int op = r->ins[x] ? h_byte(NULL, x) : 0;
            if (op == 0x21 && x + 2u < a) { base = palabra(x + 1u); sumado = 0; }
            else if ((op & 0xCF) == 0x09) sumado = 1;
        }
        const Z80Rc *t = sumado && base < 0xFFFC ? tramo_de(base) : NULL;
        if (t && base + 3u <= t->hi && (t->ins[base + 2u] || t->ins[base + 3u])) nuevas += sembrar_tabla(base);
    }
    return nuevas;
}

/* LD rr,nn en `a` (`carga` es su primer byte) y, siguiendo el código, un PUSH rr que nadie saca hasta un RET: ese RET salta a nn. Lo mismo
 * si en vez del RET hay una llamada con una tabla detrás, que también es un salto: la rutina a la que va vuelve a nn. Es lo que a
 * z80h_heuristics se le escapa por el JR que haya en medio, las llamadas o el propio RET */
static int es_vuelta(uint32_t a, uint8_t carga)
{
    const uint8_t push = carga | 0xC4;
    int hondo = 0;                              /* lo que hay en la pila desde nn, incluida */
    for (int n = 0; n < 40; n++) {
        uint8_t b[4];
        Z80Insn in;
        if (!z80h_fetch4(&host, NULL, a, b)) return 0;
        z80_decode(b, (uint16_t)a, &in);
        a += in.len;
        const uint8_t op = b[0] == 0xDD || b[0] == 0xFD ? b[1] : b[0];
        if (!in.cond && (in.kind == Z80_INS_JP || in.kind == Z80_INS_JR)) a = in.target;
        else if (in.kind == Z80_INS_JP_IND) return 0;
        else if (in.kind == Z80_INS_RET || in.kind == Z80_INS_RETI) { if (!in.cond) return hondo == 1; }
        else if (in.kind == Z80_INS_CALL || in.kind == Z80_INS_RST) {
            const int que = in.cond || !tramo_de(in.target) ? NO_SIGUE_AHI : que_hace(in.target, (uint16_t)a);
            if (!hondo) return 0;
            if (que == HAY_TABLA) return hondo == 1;
            if (que > VUELVE) a += (unsigned)(que - VUELVE);
        }
        else if (!hondo && b[0] == carga) return 0;                                 /* otra carga: esta no era */
        else if (hondo ? (op & 0xCF) == 0xC5 : b[0] == push) hondo++;               /* PUSH */
        else if (hondo && ((op & 0xCF) == 0xC1 || op == 0xE3) && !--hondo) return 0;        /* POP, o EX (SP),HL */
    }
    return 0;
}

/* El destino de un JP (HL), (IX) o (IY) cuyo registro se cargó por mitades justo antes (LD L,n / LD H,n), o 0 */
static uint16_t por_mitades(uint32_t salto)
{
    const int pre = h_byte(NULL, salto) == 0xE9 ? 0 : h_byte(NULL, salto), largo = pre ? 3 : 2;
    int mitad[2] = { -1, -1 };                  /* L y H */
    for (int i = 1; i <= 2; i++) {
        const uint32_t a = salto - (uint32_t)(i * largo);
        const int op = h_byte(NULL, a + (pre ? 1u : 0u));
        if (a >= salto || (pre && h_byte(NULL, a) != pre) || (op != 0x2E && op != 0x26)) return 0;
        mitad[op == 0x26] = h_byte(NULL, a + (uint32_t)largo - 1u);
    }
    return mitad[0] < 0 || mitad[1] < 0 ? 0 : (uint16_t)(mitad[0] | mitad[1] << 8);
}

static int datos_tras_llamada(const Z80Rc *r)
{
    static uint8_t vista[0x10000];
    int nuevas = 0;
    for (uint32_t a = r->lo; a <= r->hi; a++) {
        if (!r->ins[a] || vista[a]) continue;
        vista[a] = 1;
        uint8_t b[4];
        Z80Insn in;
        z80rc_bytes(r, (uint16_t)a, b);
        z80_decode(b, (uint16_t)a, &in);
        const uint16_t vuelta = (uint16_t)(a + in.len), nn = (uint16_t)(b[1] | b[2] << 8);
        if ((b[0] == 0x01 || b[0] == 0x11 || b[0] == 0x21) && a_codigo(nn) && es_vuelta(vuelta, b[0])) {
            apiladas++;
            nuevas += sembrar(nn, Z80H_PUSHED);
        }
        if (in.kind == Z80_INS_JP_IND && a_codigo(por_mitades(a))) nuevas += sembrar(por_mitades(a), Z80H_CONST);
        if ((in.kind != Z80_INS_CALL && in.kind != Z80_INS_RST) || !tramo_de(in.target)) continue;
        const int que = que_hace(in.target, vuelta);
        const uint8_t carga = a >= r->lo + 3u && r->ins[a - 3u] ? rom[a - 3u] : 0;
        if (pila && (carga == 0x01 || carga == 0x11 || carga == 0x21) && salta_por(in.target, carga, palabra(a - 2u))) {
            if (gen_op.detalles) printf("tabla en $%04X para la llamada a $%04X\n", palabra(a - 2u), in.target);
            en_registro++;
            nuevas += sembrar_tabla(palabra(a - 2u));
        }
        if (que == HAY_TABLA) {
            tablas_en_linea++;
            nuevas += sembrar_tabla(vuelta);
        } else if (que > VUELVE) {
            const int salta = que - VUELVE;
            con_datos++;
            nuevas += sembrar((uint32_t)vuelta + (unsigned)salta, Z80RC_FLOW);
            /* Si son varias palabras, pueden ser direcciones para quien llamó */
            for (int i = 0; salta >= 4 && !(salta & 1) && i < salta; i += 2)
                if (a_codigo(palabra((uint32_t)vuelta + (unsigned)i))) nuevas += sembrar(palabra((uint32_t)vuelta + (unsigned)i), Z80H_TABLE);
        }
    }
    return nuevas;
}

static void descubrir(void)
{
    for (int nuevas = 1; nuevas;) {
        nuevas = 0;
        for (int i = 0; i < n_tramos; i++) z80rc_discover(tramo[i]);
        for (int i = 0; i < n_tramos; i++) nuevas += cruces(tramo[i]);
        for (int i = 0; i < n_tramos && !gen_op.sin_tablas; i++) nuevas += datos_tras_llamada(tramo[i]);
        for (int i = 0; i < n_tramos && !nuevas && !gen_op.sin_tablas; i++) nuevas += z80h_heuristics(&host, NULL, tramo[i]);
        for (int i = 0; i < n_tramos && !nuevas && !gen_op.sin_tablas; i++) nuevas += tablas_tapadas(tramo[i]);
    }
}

/* Una dirección que se supone de código (la rutina de un RST, el manejador de un vector) se toma solo si lo parece */
static void semilla(uint32_t a, const char *que, int segura)
{
    const int vale = segura ? tramo_de(a) != NULL : z80h_plausible(&host, NULL, (uint16_t)a);
    if (vale) sembrar(a, Z80RC_SEED);
    if (gen_op.detalles) printf("%s $%04X%s\n", que, (unsigned)a, vale ? "" : ": no parece código");
}

static void semillas(void)
{
    semilla(0, "reset", 1);
    for (uint32_t a = 0x08; a <= 0x38; a += 8) semilla(a, "RST", 0);
    for (int i = 0; i < placa->n_entradas; i++) semilla(placa->entradas[i], "entrada", 1);
    for (int i = 0; i < placa->n_vectores; i++) {
        const int lo = h_byte(NULL, placa->vectores[i]), hi = h_byte(NULL, placa->vectores[i] + 1u);
        if (lo >= 0 && hi >= 0) semilla((uint32_t)(lo | hi << 8), "vector", 0);
    }
}

/* Las rutinas que el programa arma en RAM. Cada instrucción comprueba sus bytes (la guarda de z80_recomp.h), y a dónde salen es
 * código de la ROM */
static void poner_copias(size_t tam)
{
    n_copias = placa->copias ? placa->copias(rom, tam, copia) : 0;
    for (int i = 0; i < n_copias; i++) {
        char prefijo[8];
        snprintf(prefijo, sizeof prefijo, "c%02d_", i);
        Z80Rc *r = nuevo_tramo(prefijo, copia[i].destino, (uint16_t)(copia[i].destino + copia[i].largo - 1u), copia[i].bytes);
        r->guard = 1;
        z80rc_seed(r, copia[i].destino, Z80RC_SEED);
        z80rc_discover(r);
        cruces(r);
        tramo[n_tramos + i] = r;
    }
    if (n_copias) printf("código que el programa arma en RAM: %d rutina%s\n", n_copias, n_copias > 1 ? "s" : "");
}

static void de_la_traza(uint32_t a) { if (a <= 0xFFFF) de_traza += (unsigned)sembrar(a, Z80RC_TRACE); }

static unsigned instrucciones(void)
{
    unsigned n = 0;
    for (int i = 0; i < n_tramos; i++) n += tramo[i]->ninsns;
    return n;
}

/* --- Los archivos --- */

static unsigned funciones(void)
{
    unsigned n = 0;
    for (int i = 0; i < n_tramos + n_copias; i++) n += tramo[i]->nfuncs;
    return n;
}

/* La función número n, contando las de todos los tramos */
static const Z80Rc *funcion(unsigned n, unsigned *en_el_tramo)
{
    int i = 0;
    while (n >= tramo[i]->nfuncs) n -= tramo[i++]->nfuncs;
    *en_el_tramo = n;
    return tramo[i];
}

static void escribir_cabecera(void)
{
    char nombre[64];
    snprintf(nombre, sizeof nombre, "%s_gen.h", placa->prefijo);
    GenSalida s = gen_abrir(nombre);
    fprintf(s.f, "/* Generado por %s: no editar. */\n#ifndef Z80_GEN_SALIDA_H\n#define Z80_GEN_SALIDA_H\n"
                 "#include \"z80_ops.h\"\n#include \"%s_recomp.h\"\n\n", placa->programa, placa->prefijo);
    for (unsigned n = 0, k; n < funciones(); n++) {
        const Z80Rc *r = funcion(n, &k);
        fprintf(s.f, "int %s%04X(struct Z80_HOST *g, uint64_t target);\n", r->prefix, r->funcs[k].lo);
    }
    fprintf(s.f, "\n#endif\n");
    gen_cerrar(&s);
}

static void escribir_codigo(void)
{
    const unsigned total = funciones();
    for (unsigned parte = 0; parte < GEN_ARCHIVOS; parte++) {
        char nombre[64];
        snprintf(nombre, sizeof nombre, "code_%02u.c", parte);
        GenSalida s = gen_abrir(nombre);
        fprintf(s.f, "/* Generado por %s: no editar. */\n#include \"%s_gen.h\"\n\n", placa->programa, placa->prefijo);
        for (unsigned n = total * parte / GEN_ARCHIVOS, k; n < total * (parte + 1) / GEN_ARCHIVOS; n++) {
            const Z80Rc *r = funcion(n, &k);
            z80rc_emit_function(s.f, r, k);
        }
        gen_cerrar(&s);
    }
}

/* El despachador de las rutinas en RAM: la función que tiene esa dirección, si la memoria es la de una de las copias */
static void escribir_copias(FILE *f, unsigned antes)
{
    fprintf(f, "\nZ80RecompFn recomp_copia(const struct Z80_HOST *g, uint16_t pc)\n{\n");
    if (!n_copias) {
        fprintf(f, "    (void)g;\n    (void)pc;\n    return 0;\n}\n");
        return;
    }
    fprintf(f, "    static const struct { uint16_t desde; uint8_t largo, bytes[%d]; uint16_t funcion[%d]; } copia[%d] = {", Z80_GEN_COPIA_MAX,
            Z80_GEN_COPIA_MAX, n_copias);
    for (int i = 0; i < n_copias; i++) {
        const Z80Rc *r = tramo[n_tramos + i];
        fprintf(f, "\n        { 0x%04X, %u, {", copia[i].destino, copia[i].largo);
        for (int k = 0; k < copia[i].largo; k++) fprintf(f, " 0x%02X,", copia[i].bytes[k]);
        fprintf(f, " }, {");
        for (int k = 0; k < copia[i].largo; k++) fprintf(f, " %u,", r->fn_of[r->lo + k] ? antes + r->fn_of[r->lo + k] : 0u);
        fprintf(f, " } },");
        antes += r->nfuncs;
    }
    fprintf(f, "\n    };\n"
               "    for (unsigned i = 0; i < %du; i++) {\n"
               "        const unsigned en = (unsigned)pc - copia[i].desde;\n"
               "        unsigned k = 0;\n"
               "        if (en >= copia[i].largo || !copia[i].funcion[en]) continue;\n"
               "        while (k < copia[i].largo && Z80RC_BYTE(copia[i].desde + k) == copia[i].bytes[k]) k++;\n"
               "        if (k == copia[i].largo) return f_fn[copia[i].funcion[en] - 1];\n"
               "    }\n    return 0;\n}\n", n_copias);
}

/* El despachador: por cada dirección de la ROM, la función de la instrucción que empieza ahí */
static void escribir_despachador(void)
{
    const unsigned total = funciones();
    GenSalida s = gen_abrir("dispatch.c");
    fprintf(s.f, "/* Generado por %s: no editar. */\n#include \"%s_gen.h\"\n\nstatic const Z80RecompFn f_fn[%u] = {", placa->programa,
            placa->prefijo, total ? total : 1);
    for (unsigned n = 0, k; n < total; n++) {
        const Z80Rc *r = funcion(n, &k);
        fprintf(s.f, "%s%s%04X,", n % 8 ? " " : "\n    ", r->prefix, r->funcs[k].lo);
    }
    fprintf(s.f, "%s\n};\n", total ? "" : "0");
    unsigned antes = 0;
    for (int i = 0; i < n_tramos; i++) {
        const Z80Rc *r = tramo[i];
        fprintf(s.f, "\n/* Desde $%04X: 1 + la función de la instrucción que empieza en cada dirección, o 0 */\n"
                     "static const uint16_t en_%04X[%u] = {", r->lo, r->lo, (unsigned)(r->hi - r->lo) + 1u);
        for (uint32_t a = r->lo; a <= r->hi; a++)
            fprintf(s.f, "%s%u,", (a - r->lo) % 32 ? "" : "\n    ", r->fn_of[a] ? antes + r->fn_of[a] : 0u);
        fprintf(s.f, "\n};\n");
        antes += r->nfuncs;
    }
    fprintf(s.f, "\nZ80RecompFn recomp_lookup(uint16_t pc)\n{\n    unsigned f = 0;\n");
    for (int i = 0; i < n_tramos; i++)
        fprintf(s.f, "    if ((unsigned)pc - 0x%04Xu <= 0x%04Xu) f = en_%04X[pc - 0x%04X];\n", tramo[i]->lo,
                (unsigned)(tramo[i]->hi - tramo[i]->lo), tramo[i]->lo, tramo[i]->lo);
    fprintf(s.f, "    return f ? f_fn[f - 1] : 0;\n}\n");
    escribir_copias(s.f, antes);
    gen_cerrar(&s);
}

int z80_gen(int argc, char **argv, const Z80GenPlaca *p)
{
    placa = p;
    const int fin = gen_opciones(argc, argv, p->programa, p->set_padre);
    if (fin >= 0) return fin;

    char err[1200] = "";
    size_t tam = 0;
    if (placa->cargar(gen_op.carpeta, gen_op.set, gen_op.imagen, &rom, &tam, err, sizeof err) != 0) {
        fprintf(stderr, "%s: %s\n", placa->programa, err);
        return 1;
    }
    armar_tramos(tam);
    preparar_prueba(tam);
    size_t bytes = 0;
    for (int i = 0; i < n_tramos; i++) bytes += (size_t)(tramo[i]->hi - tramo[i]->lo) + 1u;
    host.max_target = (uint32_t)tramo[n_tramos - 1]->hi + 1u;
    if (gen_op.sin_sueltos) host.loose_min = 0;
    printf("%s: programa de %zu KB en %d tramo%s, %s\n", gen_op.set, bytes / 1024, n_tramos, n_tramos > 1 ? "s" : "",
           gen_op.imagen ? "imagen sin verificar (--imagen)" : "carga verificada con CRC-32 y SHA-1");

    /* Primero sin traza, y después con las trazas que se le pasen */
    semillas();
    poner_copias(tam);
    descubrir();
    const unsigned antes = instrucciones();
    for (int i = 0; i < gen_op.n_trazas; i++) gen_leer_traza(gen_op.trazas[i], de_la_traza);
    descubrir();
    printf("código: %u instrucciones", instrucciones());
    if (gen_op.n_trazas)
        printf(", %u más con las trazas (%u entradas de traza sin descubrir antes)", instrucciones() - antes, de_traza);
    printf("\n");
    if (gen_op.detalles)
        printf("tablas: %u (%u entradas), direcciones apiladas: %u, JP (HL) constantes: %u, tablas sueltas: %u, "
               "llamadas con una tabla detrás: %u, en un registro: %u, con datos: %u, RET a una dirección apilada: %u\n", host.tables,
               host.table_entries, host.pushed, host.consts, host.loose, tablas_en_linea, en_registro, con_datos, apiladas);

    for (int i = 0; i < n_tramos + n_copias; i++)
        if (!z80rc_partition(tramo[i])) gen_morir("sin memoria");
    gen_crear_carpeta();
    escribir_cabecera();
    escribir_codigo();
    escribir_despachador();
    printf("%u funciones en %s (%s_gen.h, code_00..%02d.c, dispatch.c)\n", funciones(), gen_op.salida, placa->prefijo, GEN_ARCHIVOS - 1);
    return 0;
}
