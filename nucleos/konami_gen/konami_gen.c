/*
 * El recompilador de la CPU Konami. Ver konami_gen.h.
 *
 * Un lugar es una posición de la ROM: con ella se sabe su banco y la dirección en que lo ve la CPU. El análisis sigue el flujo desde los
 * vectores y lleva la cuenta de qué banco está puesto cuando el programa lo dice con SETLN #n; si salta a la ventana sin que se sepa el
 * banco, prueba en todos y se queda con los que tienen sentido como código. Una instrucción de más no cambia nada: solo ocupa.
 */
#include <ctype.h>

#include "../gen/gen.h"
#include "konami.h"
#include "konami_gen.h"

#define SIN_BANCO (-1)
#define NINGUNO 0xFFFFFFFFu
#define TABLA_MAX 128           /* entradas de una tabla de saltos hacia cada lado */
#define FUNCION_MAX 256         /* instrucciones por función: después se corta en cuanto el flujo termina */
#define HUECO_MAX 32            /* bytes sin código que puede haber dentro de una función */

static const KonamiGenPlaca *placa;
static const uint8_t *rom;
static size_t tam;
static uint32_t fija;           /* dónde empieza la parte fija en la ROM */
static unsigned bancos;

static uint8_t *inicio;         /* 1: ahí empieza una instrucción */
static uint64_t *visto;         /* bit b: ya se recorrió con el banco b puesto (en la parte fija) */
static uint8_t *visto_sin;      /* 1: ya se recorrió sin saber el banco */
static uint8_t *descartado;     /* 1: se probó como código y no lo era */

static unsigned tablas, entradas_tabla, a_ciegas, fuera, ilegales, dinamicos, de_traza;

/* --- Lugares y direcciones --- */

static int es_fijo(uint32_t o) { return o >= fija; }
static int banco_de(uint32_t o) { return es_fijo(o) ? SIN_BANCO : (int)(o / placa->mapa.banco_tam); }
static uint16_t pc_de(uint32_t o)
{
    return (uint16_t)(es_fijo(o) ? placa->mapa.fija_dir + (o - fija) : placa->mapa.banco_dir + o % placa->mapa.banco_tam);
}
static int en_ventana(uint16_t pc) { return (unsigned)(pc - placa->mapa.banco_dir) < placa->mapa.banco_tam; }

/* El lugar que la CPU ve en esa dirección con ese banco; NINGUNO si no es ROM o no se sabe */
static uint32_t lugar(uint16_t pc, int banco)
{
    if (pc >= placa->mapa.fija_dir) return fija + (pc - placa->mapa.fija_dir);
    if (en_ventana(pc) && banco != SIN_BANCO) return (uint32_t)banco * placa->mapa.banco_tam + (pc - placa->mapa.banco_dir);
    return NINGUNO;
}

/* Decodifica la que está en `o`. En el borde de un banco, los bytes que faltan son los que la CPU ve después */
static void decodificar(uint32_t o, KonamiIns *in)
{
    const uint16_t pc = pc_de(o);
    uint8_t b[KON_LARGO];
    for (unsigned i = 0; i < KON_LARGO; i++) {
        const uint32_t l = lugar((uint16_t)(pc + i), banco_de(o));
        b[i] = l != NINGUNO && l < tam ? rom[l] : 0xFF;
    }
    konami_decodificar(b, pc, in);
}

/* El destino de un JMP o un JSR, si lo dice la instrucción */
static int destino_fijo(const KonamiIns *in, uint16_t *a)
{
    if (in->modo == KON_REL8 || in->modo == KON_REL16) { *a = in->destino; return 1; }
    if (in->modo != KON_IDX || in->indirecto) return 0;
    if (in->forma == KON_EXT) { *a = in->dato; return 1; }
    if (in->reg != KON_PC) return 0;
    const uint16_t base = (uint16_t)(in->pc + 2u);
    if (in->forma == KON_CERO) *a = base;
    else if (in->forma == KON_DESP8) *a = (uint16_t)(base + (uint16_t)(int8_t)in->dato);
    else if (in->forma == KON_DESP16) *a = (uint16_t)(base + in->dato);
    else return 0;
    return 1;
}

/* --- Los pendientes --- */

typedef struct { uint32_t o; int banco; } Pendiente;
static Pendiente *cola;
static size_t n_cola, cap_cola;

static void agregar(uint32_t o, int banco)
{
    if (o >= tam) { fuera++; return; }
    if (!es_fijo(o)) banco = SIN_BANCO;         /* dentro de un banco, el que está puesto es ese */
    if (banco == SIN_BANCO) {
        if (visto_sin[o]) return;
        visto_sin[o] = 1;
    } else {
        if (visto[o] >> banco & 1u) return;
        visto[o] |= (uint64_t)1 << banco;
    }
    if (n_cola == cap_cola) {
        cap_cola = cap_cola ? 2 * cap_cola : 4096;
        cola = realloc(cola, cap_cola * sizeof *cola);
        if (!cola) gen_morir("sin memoria");
    }
    cola[n_cola++] = (Pendiente){ o, banco };
}

/* ¿Tiene sentido como código lo que hay desde `o`? Se sigue en línea recta hasta que el flujo termina o hasta 64 instrucciones */
static int parece_codigo(uint32_t o)
{
    const uint32_t desde = o;
    if (descartado[desde]) return 0;
    for (int n = 0; n < 64; n++) {
        KonamiIns in;
        uint16_t a;
        if (inicio[o]) return 1;                /* llega a algo que ya se sabe que lo es */
        decodificar(o, &in);
        const int sigue = konami_op[in.op].sigue;
        const int mal = in.modo == KON_ILEGAL || (in.modo == KON_IDX && in.forma == KON_INVALIDO) ||
                        ((sigue == KON_RAMA || sigue == KON_SALTO || sigue == KON_LLAMADA) && destino_fijo(&in, &a) &&
                         lugar(a, 0) == NINGUNO);
        if (mal) {
            descartado[desde] = 1;
            return 0;
        }
        if (sigue == KON_SALTO || sigue == KON_RETORNO || (sigue == KON_PILA && konami_toca_pc(in.op, in.pb))) return 1;
        o = lugar((uint16_t)(in.pc + in.largo), banco_de(o));
        if (o == NINGUNO) return 0;
    }
    return 1;
}

/* Un destino. Si está en la ventana y no se sabe el banco, en todos los que parezcan código */
static void ir_a(uint16_t a, int banco)
{
    const uint32_t o = lugar(a, banco);
    if (o != NINGUNO) { agregar(o, banco); return; }
    if (!en_ventana(a)) { fuera++; return; }
    if (gen_op.sin_sueltos) { dinamicos++; return; }
    for (unsigned b = 0; b < bancos; b++) {
        const uint32_t p = lugar(a, (int)b);
        if (es_fijo(p) || visto_sin[p] || !parece_codigo(p)) continue;
        a_ciegas++;
        agregar(p, SIN_BANCO);
    }
}

/* Una tabla de punteros a código. El índice es con signo: hay entradas antes de la base */
static void seguir_tabla(uint16_t tabla, int banco)
{
    unsigned n = 0;
    if (gen_op.sin_tablas) return;
    for (int lado = 1; lado >= -1; lado -= 2)
        for (int i = lado > 0 ? 0 : 1; i < TABLA_MAX; i++) {
            const uint16_t a = (uint16_t)(tabla + lado * 2 * i);
            const uint32_t alto = lugar(a, banco), bajo = lugar((uint16_t)(a + 1u), banco);
            if (alto == NINGUNO || bajo == NINGUNO) break;
            const uint16_t t = (uint16_t)(rom[alto] << 8 | rom[bajo]);
            const uint32_t o = lugar(t, banco);
            if (o == NINGUNO ? !en_ventana(t) : !parece_codigo(o)) break;
            ir_a(t, banco);
            n++;
        }
    if (n) { tablas++; entradas_tabla += n; }
}

/* --- El recorrido --- */

typedef struct {
    int32_t vale[6];            /* la constante que tiene X, Y o U, o -1 */
    int32_t de_tabla[6];        /* la tabla de la que salió, o -1 */
} Sabido;

static void olvidar(Sabido *s, int r) { s->vale[r] = s->de_tabla[r] = -1; }
static void olvidar_todo(Sabido *s) { for (int r = 0; r < 6; r++) olvidar(s, r); }
static int nada_sabido(const Sabido *s)
{
    for (int r = 0; r < 6; r++) if (s->vale[r] >= 0 || s->de_tabla[r] >= 0) return 0;
    return 1;
}

/* Qué hace con X, Y, U y S una instrucción que no salta */
static void anotar(Sabido *s, const KonamiIns *in)
{
    const int indexado = in->modo == KON_IDX, r = in->reg;
    switch (in->op) {
    case 0x42: olvidar(s, KON_X); s->vale[KON_X] = in->dato; return;                /* LDX, LDY y LDU #n */
    case 0x44: olvidar(s, KON_Y); s->vale[KON_Y] = in->dato; return;
    case 0x46: olvidar(s, KON_U); s->vale[KON_U] = in->dato; return;
    case 0x43: case 0x45: case 0x47: {                                             /* LDX A,X: lo que hay en una tabla */
        const int d = in->op == 0x43 ? KON_X : in->op == 0x45 ? KON_Y : KON_U;
        const int32_t base = r && r < 6 && !in->indirecto && in->forma >= KON_CON_A ? s->vale[r] : -1;
        olvidar(s, d);
        s->de_tabla[d] = base;
        return;
    }
    case 0x08: olvidar(s, KON_X); return;
    case 0x09: olvidar(s, KON_Y); return;
    case 0x0A: olvidar(s, KON_U); return;
    case 0x0B: case 0x48: case 0x49: case 0x0C: olvidar(s, KON_S); return;
    case 0x0D: olvidar(s, KON_U); return;
    case 0x0E: case 0x0F:                                                          /* PULS y PULU: lo que digan */
        if (in->pb & 0x10) olvidar(s, KON_X);
        if (in->pb & 0x20) olvidar(s, KON_Y);
        olvidar(s, KON_U);
        olvidar(s, KON_S);
        return;
    case 0x3E: case 0x3F: case 0xAD: case 0xB0: case 0xB4: case 0xB5: case 0xB6: case 0xB7: case 0xCF: case 0xD0:
        olvidar_todo(s);
        return;
    }
    if (indexado && in->forma >= KON_POSINC1 && in->forma <= KON_PREDEC2 && r < 6) olvidar(s, r);
}

static void recorrer(Pendiente p)
{
    uint32_t o = p.o;
    int banco = p.banco;
    Sabido s;
    olvidar_todo(&s);
    for (int primera = 1;; primera = 0) {
        KonamiIns in;
        uint16_t a;
        /* Si ya se pasó por aquí en las mismas condiciones, lo que sigue ya está */
        if (!primera) {
            const int ya = banco == SIN_BANCO || !es_fijo(o) ? visto_sin[o] : (int)(visto[o] >> banco & 1u);
            if (ya && nada_sabido(&s)) return;
            if (banco == SIN_BANCO || !es_fijo(o)) visto_sin[o] = 1;
            else visto[o] |= (uint64_t)1 << banco;
        }
        decodificar(o, &in);
        if (in.modo == KON_ILEGAL || (in.modo == KON_IDX && in.forma == KON_INVALIDO)) { ilegales++; return; }
        inicio[o] = 1;
        const int puesto = es_fijo(o) ? banco : banco_de(o);
        const uint16_t sig = (uint16_t)(in.pc + in.largo);
        const int sigue = konami_op[in.op].sigue;
        int sigue_banco = banco;
        switch (sigue) {
        case KON_RAMA:
            ir_a(in.destino, puesto);
            break;
        case KON_SALTO:
        case KON_LLAMADA:
            if (destino_fijo(&in, &a)) ir_a(a, puesto);
            else if (in.reg && in.reg < 6 && in.indirecto && in.forma >= KON_CON_A && s.vale[in.reg] >= 0)
                seguir_tabla((uint16_t)s.vale[in.reg], puesto);                    /* LDX #tabla ... JMP [A,X] */
            else if (in.reg && in.reg < 6 && !in.indirecto && in.forma == KON_CERO && s.de_tabla[in.reg] >= 0)
                seguir_tabla((uint16_t)s.de_tabla[in.reg], puesto);                /* LDX A,X ... JSR ,X */
            else dinamicos++;
            if (sigue == KON_SALTO) return;
            olvidar_todo(&s);
            break;
        case KON_RETORNO:
            return;
        case KON_PILA:
            if (konami_toca_pc(in.op, in.pb)) return;
            anotar(&s, &in);
            break;
        case KON_LINEAS:
            sigue_banco = in.modo == KON_IMM8 ? (in.dato & placa->mapa.banco_mascara) : SIN_BANCO;
            if (!es_fijo(o) && en_ventana(sig)) {                                  /* cambió el banco en el que corre */
                if (sigue_banco != SIN_BANCO) ir_a(sig, sigue_banco);
                else dinamicos++;
                return;
            }
            break;
        default:
            anotar(&s, &in);
        }
        const uint32_t despues = lugar(sig, puesto);
        if (despues == NINGUNO || despues >= tam) { fuera++; return; }
        o = despues;
        banco = es_fijo(o) ? sigue_banco : SIN_BANCO;
    }
}

static void descubrir(void)
{
    while (n_cola) recorrer(cola[--n_cola]);
}

static void semillas(void)
{
    static const uint16_t vectores[] = { 0xFFFE, 0xFFFC, 0xFFF8, 0xFFF6 };
    for (unsigned i = 0; i < sizeof vectores / sizeof *vectores; i++) {
        const uint32_t v = lugar(vectores[i], SIN_BANCO);
        const uint16_t a = (uint16_t)(rom[v] << 8 | rom[v + 1]);
        if (a >= placa->mapa.fija_dir) agregar(lugar(a, SIN_BANCO), SIN_BANCO);
    }
}

static void de_la_traza(uint32_t o)
{
    if (o >= tam) return;
    de_traza += !inicio[o] && !visto_sin[o];
    agregar(o, SIN_BANCO);
}

static unsigned instrucciones(void)
{
    unsigned n = 0;
    for (size_t o = 0; o < tam; o++) n += inicio[o];
    return n;
}

/* --- Las funciones: tramos seguidos de código --- */

typedef struct { uint32_t desde, hasta; } Funcion;     /* el primer y el último lugar donde empieza una instrucción */
static Funcion *funcion;
static unsigned n_funciones;
static uint16_t *de_quien;      /* 1 + la función de la instrucción que empieza en cada lugar */

static void partir(void)
{
    unsigned cap = 0, n = 0;
    uint32_t fin = 0;           /* hasta dónde llega el código de la función abierta */
    int termina = 1;            /* la última instrucción no sigue a la de después */
    de_quien = calloc(tam, sizeof *de_quien);
    if (!de_quien) gen_morir("sin memoria");
    for (uint32_t o = 0; o < tam; o++) {
        if (!inicio[o]) continue;
        KonamiIns in;
        decodificar(o, &in);
        const int mismo = n_funciones && es_fijo(o) == es_fijo(funcion[n_funciones - 1].desde) &&
                          banco_de(o) == banco_de(funcion[n_funciones - 1].desde);
        if (!mismo || o > fin + HUECO_MAX || (n >= FUNCION_MAX && termina) || n >= 4 * FUNCION_MAX) {
            if (n_funciones == cap) {
                cap = cap ? 2 * cap : 1024;
                funcion = realloc(funcion, cap * sizeof *funcion);
                if (!funcion) gen_morir("sin memoria");
            }
            if (n_funciones == 0xFFFF) gen_morir("demasiadas funciones");
            funcion[n_funciones++].desde = o;
            n = 0;
            fin = o;
        }
        const int sigue = konami_op[in.op].sigue;
        termina = sigue == KON_SALTO || sigue == KON_RETORNO;
        funcion[n_funciones - 1].hasta = o;
        de_quien[o] = (uint16_t)n_funciones;
        if (o + in.largo > fin) fin = o + in.largo;
        n++;
    }
}

/* --- El código --- */

/* Copia lo que hace la instrucción con lo que nombra puesto */
static void escribir_lo_que_hace(FILE *f, const KonamiIns *in)
{
    const char *t = konami_op[in->op].codigo;
    const int idx = in->modo == KON_IDX;
    while (*t) {
        if (!isalpha((unsigned char)*t) && *t != '_') { fputc(*t++, f); continue; }
        const char *fin = t;
        while (isalnum((unsigned char)*fin) || *fin == '_') fin++;
        const size_t n = (size_t)(fin - t);
#define ES(s) (n == sizeof(s) - 1 && !memcmp(t, s, n))
        if (ES("V8")) idx ? fprintf(f, "LEE(ea)") : fprintf(f, "0x%02X", in->dato);
        else if (ES("V16")) idx ? fprintf(f, "LEE16(ea)") : fprintf(f, "0x%04X", in->dato);
        else if (ES("PB") || ES("CUENTA")) fprintf(f, "0x%02X", in->pb);
        else if (ES("DESTINO")) fprintf(f, "0x%04X", in->destino);
        else if (ES("SIG")) fprintf(f, "0x%04X", (uint16_t)(in->pc + in->largo));
        else fwrite(t, 1, n, f);
#undef ES
        t = fin;
    }
}

/* Sigue en esa dirección: con un goto si está en la misma función, y si no, por el despachador. `caida`: es la que se escribe después */
static void escribir_ir(FILE *f, uint32_t desde, uint16_t a, uint32_t caida)
{
    const uint32_t o = lugar(a, banco_de(desde));
    if (o != NINGUNO && o == caida) return;
    if (o != NINGUNO && o < tam && de_quien[o] && de_quien[o] == de_quien[desde]) fprintf(f, " goto L_%04X;", a);
    else fprintf(f, " return 1;");
}

static int con_gancho(uint32_t o, const uint32_t *ganchos, int n)
{
    for (int i = 0; i < n; i++) if (ganchos[i] == o) return 1;
    return 0;
}

static void escribir_instruccion(FILE *f, uint32_t o, uint32_t caida, int gancho)
{
    KonamiIns in;
    char texto[48];
    decodificar(o, &in);
    konami_desensamblar(&in, texto, sizeof texto);
    const uint16_t sig = (uint16_t)(in.pc + in.largo);
    const int sigue = konami_op[in.op].sigue;
    fprintf(f, "    case 0x%04X: L_%04X: /* %s */\n        KONAMI_INI(%uu, 0x%04X);", in.pc, in.pc, texto, in.largo, sig);
    if (gancho) fprintf(f, " if (KON_RARO(konami_omitir(g, 0x%05X))) { KONAMI_FIN;", (unsigned)o), escribir_ir(f, o, sig, NINGUNO), fprintf(f, " }");
    if (in.modo == KON_IDX)
        fprintf(f, " ea = kon_direccion(g, %u, %u, %u, 0x%04X, 0x%04X);", in.forma, in.reg, in.indirecto, in.dato, (uint16_t)(in.pc + 2u));
    fprintf(f, " { ");
    escribir_lo_que_hace(f, &in);
    fprintf(f, " } KONAMI_FIN;");
    uint16_t a;
    switch (sigue) {
    case KON_RAMA:
        fprintf(f, " if (k->pc == 0x%04X) {", in.destino);
        escribir_ir(f, o, in.destino, NINGUNO);
        fprintf(f, " }");
        escribir_ir(f, o, sig, caida);
        break;
    case KON_SALTO:
        if (destino_fijo(&in, &a)) escribir_ir(f, o, a, caida);
        else fprintf(f, " return 1;");
        break;
    case KON_LLAMADA:
    case KON_RETORNO:
        fprintf(f, " return 1;");
        break;
    case KON_PILA:
        if (konami_toca_pc(in.op, in.pb)) fprintf(f, " return 1;");
        else escribir_ir(f, o, sig, caida);
        break;
    case KON_LINEAS:
        if (es_fijo(o)) escribir_ir(f, o, sig, caida);
        else fprintf(f, " return 1;");
        break;
    case KON_BLOQUE:
        fprintf(f, " if (k->bloque) goto L_%04X;", in.pc);
        escribir_ir(f, o, sig, caida);
        break;
    default:
        escribir_ir(f, o, sig, caida);
    }
    fputc('\n', f);
}

static void escribir_funcion(FILE *f, unsigned n, const uint32_t *ganchos, int n_ganchos)
{
    const Funcion *fn = &funcion[n];
    fprintf(f, "int f_%05X(struct KONAMI_HOST *g)\n{\n    Konami *const k = &g->cpu;\n    uint64_t antes;\n    uint16_t ea;\n"
               "    switch (k->pc) {\n", (unsigned)fn->desde);
    for (uint32_t o = fn->desde; o <= fn->hasta; ) {
        uint32_t s = o + 1;
        while (s <= fn->hasta && !inicio[s]) s++;
        escribir_instruccion(f, o, s <= fn->hasta ? s : NINGUNO, con_gancho(o, ganchos, n_ganchos));
        o = s;
    }
    fprintf(f, "    }\n    return 0;\n}\n\n");
}

static void escribir_archivos(void)
{
    char nombre[64];
    const uint32_t *ganchos = NULL;
    const int n_ganchos = placa->ganchos && !gen_op.imagen ? placa->ganchos(gen_op.set, &ganchos) : 0;
    snprintf(nombre, sizeof nombre, "%s_gen.h", placa->prefijo);
    GenSalida s = gen_abrir(nombre);
    fprintf(s.f, "/* Generado por %s: no editar. */\n#ifndef KONAMI_GEN_SALIDA_H\n#define KONAMI_GEN_SALIDA_H\n"
                 "#include \"%s_recomp.h\"\n\n", placa->programa, placa->prefijo);
    for (unsigned n = 0; n < n_funciones; n++) fprintf(s.f, "int f_%05X(struct KONAMI_HOST *g);\n", (unsigned)funcion[n].desde);
    fprintf(s.f, "\n#endif\n");
    gen_cerrar(&s);

    /* Los archivos se reparten las instrucciones, no las funciones: así tardan lo mismo en compilar */
    const unsigned total = instrucciones();
    unsigned hechas = 0, n = 0;
    for (unsigned parte = 0; parte < GEN_ARCHIVOS; parte++) {
        snprintf(nombre, sizeof nombre, "code_%02u.c", parte);
        s = gen_abrir(nombre);
        fprintf(s.f, "/* Generado por %s: no editar. */\n#include \"%s_gen.h\"\n\n", placa->programa, placa->prefijo);
        for (; n < n_funciones && (parte == GEN_ARCHIVOS - 1 || hechas < (uint64_t)total * (parte + 1) / GEN_ARCHIVOS); n++) {
            escribir_funcion(s.f, n, ganchos, n_ganchos);
            for (uint32_t o = funcion[n].desde; o <= funcion[n].hasta; o++) hechas += inicio[o];
        }
        gen_cerrar(&s);
    }

    /* El despachador: por cada lugar de la ROM, la función de la instrucción que empieza ahí */
    s = gen_abrir("dispatch.c");
    fprintf(s.f, "/* Generado por %s: no editar. */\n#include \"%s_gen.h\"\n\nstatic const KonamiRecompFn f_fn[%u] = {", placa->programa,
            placa->prefijo, n_funciones ? n_funciones : 1);
    for (n = 0; n < n_funciones; n++) fprintf(s.f, "%sf_%05X,", n % 8 ? " " : "\n    ", (unsigned)funcion[n].desde);
    fprintf(s.f, "%s\n};\n\n/* Por cada lugar de la ROM: 1 + la función de la instrucción que empieza ahí, o 0 */\n"
                 "static const uint16_t en[%u] = {", n_funciones ? "" : "0", (unsigned)tam);
    for (uint32_t o = 0; o < tam; o++) fprintf(s.f, "%s%u,", o % 32 ? "" : "\n    ", de_quien[o]);
    fprintf(s.f, "\n};\n\nKonamiRecompFn recomp_lookup(uint32_t donde)\n{\n    const unsigned f = donde < %uu ? en[donde] : 0;\n"
                 "    return f ? f_fn[f - 1] : 0;\n}\n", (unsigned)tam);
    gen_cerrar(&s);
}

int konami_gen(int argc, char **argv, const KonamiGenPlaca *p)
{
    placa = p;
    const int termina = gen_opciones(argc, argv, p->programa, p->set_padre);
    if (termina >= 0) return termina;

    char err[1200] = "";
    if (placa->cargar(gen_op.carpeta, gen_op.set, gen_op.imagen, &rom, &tam, err, sizeof err) != 0) {
        fprintf(stderr, "%s: %s\n", placa->programa, err);
        return 1;
    }
    const uint32_t de_fija = 0x10000u - placa->mapa.fija_dir;
    if (tam < de_fija || tam % placa->mapa.banco_tam) gen_morir("el programa mide %zu bytes", tam);
    fija = (uint32_t)tam - de_fija;
    bancos = (unsigned)(tam / placa->mapa.banco_tam);
    if (bancos > (unsigned)placa->mapa.banco_mascara + 1u) bancos = placa->mapa.banco_mascara + 1u;
    if (bancos > 64) gen_morir("demasiados bancos");
    inicio = calloc(tam, 1);
    visto = calloc(tam, sizeof *visto);
    visto_sin = calloc(tam, 1);
    descartado = calloc(tam, 1);
    if (!inicio || !visto || !visto_sin || !descartado) gen_morir("sin memoria");
    printf("%s: programa de %zu KB en %u bancos y la parte fija, %s\n", gen_op.set, tam / 1024, bancos,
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
        printf("tablas: %u (%u entradas), destinos sin saber el banco: %u, saltos que no se siguieron: %u, fuera de la ROM: %u, "
               "terminan en algo que no es código: %u\n", tablas, entradas_tabla, a_ciegas, dinamicos, fuera, ilegales);

    partir();
    gen_crear_carpeta();
    escribir_archivos();
    printf("%u funciones en %s (%s_gen.h, code_00..%02d.c, dispatch.c)\n", n_funciones, gen_op.salida, placa->prefijo, GEN_ARCHIVOS - 1);
    return 0;
}
