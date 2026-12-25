/*
 * El recompilador estático del Z80 para una placa (z80_gen.h). Qué es código lo dicen z80_recomp.h y z80_heuristicas.h, tramo por
 * tramo: un tramo son las filas de ROM seguidas del mapa de la placa. Aquí se siembran, se siguen los saltos de uno a otro y se
 * reparten las funciones en los archivos que espera el build.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "z80_gen.h"
#include "../gen/gen.h"

#include "z80_recomp.h"
#include "z80_heuristicas.h"

#define TRAMOS 16

static const Z80GenPlaca *placa;
static const uint8_t *rom;          /* rom[a]: el byte de la dirección a */
static Z80Rc *tramo[TRAMOS];
static int n_tramos;
static unsigned de_traza;           /* entradas de la traza que no se habían descubierto */

/* --- Los tramos de ROM --- */

static Z80Rc *tramo_de(uint32_t a)
{
    for (int i = 0; i < n_tramos; i++)
        if (z80rc_in(tramo[i], a)) return tramo[i];
    return NULL;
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
        Z80Rc *r = malloc(sizeof *r);
        if (!r) gen_morir("sin memoria");
        z80rc_init(r, "f_", f->ini, hi, rom + f->ini);
        tramo[n_tramos++] = r;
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

static void descubrir(void)
{
    for (int nuevas = 1; nuevas;) {
        nuevas = 0;
        for (int i = 0; i < n_tramos; i++) z80rc_discover(tramo[i]);
        for (int i = 0; i < n_tramos; i++) nuevas += cruces(tramo[i]);
        for (int i = 0; i < n_tramos && !nuevas && !gen_op.sin_tablas; i++) nuevas += z80h_heuristics(&host, NULL, tramo[i]);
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
    for (int i = 0; i < n_tramos; i++) n += tramo[i]->nfuncs;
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
    size_t bytes = 0;
    for (int i = 0; i < n_tramos; i++) bytes += (size_t)(tramo[i]->hi - tramo[i]->lo) + 1u;
    host.max_target = (uint32_t)tramo[n_tramos - 1]->hi + 1u;
    if (gen_op.sin_sueltos) host.loose_min = 0;
    printf("%s: programa de %zu KB en %d tramo%s, %s\n", gen_op.set, bytes / 1024, n_tramos, n_tramos > 1 ? "s" : "",
           gen_op.imagen ? "imagen sin verificar (--imagen)" : "carga verificada con CRC-32 y SHA-1");

    /* Primero sin traza, y después con las trazas que se le pasen */
    semillas();
    descubrir();
    const unsigned antes = instrucciones();
    for (int i = 0; i < gen_op.n_trazas; i++) gen_leer_traza(gen_op.trazas[i], de_la_traza);
    descubrir();
    printf("código: %u instrucciones", instrucciones());
    if (gen_op.n_trazas)
        printf(", %u más con las trazas (%u entradas de traza sin descubrir antes)", instrucciones() - antes, de_traza);
    printf("\n");
    if (gen_op.detalles)
        printf("tablas: %u (%u entradas), direcciones apiladas: %u, JP (HL) constantes: %u, tablas sueltas: %u\n", host.tables,
               host.table_entries, host.pushed, host.consts, host.loose);

    for (int i = 0; i < n_tramos; i++)
        if (!z80rc_partition(tramo[i])) gen_morir("sin memoria");
    gen_crear_carpeta();
    escribir_cabecera();
    escribir_codigo();
    escribir_despachador();
    printf("%u funciones en %s (%s_gen.h, code_00..%02d.c, dispatch.c)\n", funciones(), gen_op.salida, placa->prefijo, GEN_ARCHIVOS - 1);
    return 0;
}
