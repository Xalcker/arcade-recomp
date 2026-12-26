/*
 * El recorrido y la escritura de los recompiladores de la familia del 6809 (nucleos/m6809_gen y nucleos/konami_gen). Es una plantilla: la
 * incluye el .c de cada uno, que antes define
 *
 *   F6809(n)              sus constantes: KON_##n, M9_##n. Los modos, las formas y a dónde sigue una instrucción se llaman igual en todas
 *   Ins                   su instrucción decodificada (KonamiIns, M6809Ins)
 *   F6809_OP              su tabla de instrucciones, y F6809_DECODIFICAR, F6809_DESENSAMBLAR y F6809_TOCA_PC, sus funciones
 *   F6809_VECTORES        los vectores de los que parte
 *   F6809_CON_EA(in)      ¿usa una dirección efectiva?
 *   F6809_BASE(in)        desde dónde cuenta el PC cuando es el índice
 *   F6809_MACRO, F6809_FUNCION y F6809_TIPO   cómo empiezan los nombres del código que escribe: "KONAMI", "kon", "Konami"
 *
 * y después define destino_fijo, anotar, cambia_banco y escribir_propio.
 *
 * Un lugar es una posición de la ROM: con ella se sabe su banco y la dirección en que lo ve la CPU. El análisis sigue el flujo desde los
 * vectores y lleva la cuenta de qué banco está puesto cuando el programa lo dice; si salta a la ventana sin que se sepa el banco, prueba en
 * todos y se queda con los que tienen sentido como código. Una instrucción de más no cambia nada: solo ocupa.
 */
#include <ctype.h>

#include "../gen/gen.h"
#include "familia6809_placa.h"

#define SIN_BANCO (-1)
#define NINGUNO 0xFFFFFFFFu
#define TABLA_MAX 128           /* entradas de una tabla de saltos hacia cada lado */
#define TABLA_HUECOS 4          /* ceros seguidos que puede haber dentro: los números que el programa no usa */
#define RUTINA_MAX 32           /* instrucciones que se miran de una rutina para saber si cambia el banco */
#define TRAS_SALTO 64           /* y las que se siguen tras una rama o un salto con lo que se sabe de los registros */
#define CAMINOS (1u << 20)      /* tope de esos caminos */
#define FUNCION_MAX 256         /* instrucciones por función: después se corta en cuanto el flujo termina */
#define HUECO_MAX 32            /* bytes sin código que puede haber dentro de una función */

static const F6809GenPlaca *placa;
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
static void decodificar(uint32_t o, Ins *in)
{
    const uint16_t pc = pc_de(o);
    uint8_t b[F6809(LARGO)];
    for (unsigned i = 0; i < F6809(LARGO); i++) {
        const uint32_t l = lugar((uint16_t)(pc + i), banco_de(o));
        b[i] = l != NINGUNO && l < tam ? rom[l] : 0xFF;
    }
    F6809_DECODIFICAR(b, pc, in);
}

/* El destino de un JMP o un JSR, si lo dice la instrucción */
static int destino_fijo(const Ins *in, uint16_t *a);

/* --- Los pendientes --- */

/* Los registros de los que se lleva la cuenta: los que indexan, con su número, y los acumuladores */
enum { REG_A = 6, REG_B, REGISTROS };

typedef struct {
    int32_t vale[REGISTROS];        /* la constante que tiene, o -1 */
    int32_t de_tabla[REGISTROS];    /* la tabla de la que salió, o -1 */
} Sabido;

static void olvidar(Sabido *s, int r) { s->vale[r] = s->de_tabla[r] = -1; }
static void olvidar_todo(Sabido *s) { for (int r = 0; r < REGISTROS; r++) olvidar(s, r); }
static int nada_sabido(const Sabido *s)
{
    for (int r = 0; r < REGISTROS; r++) if (s->vale[r] >= 0 || s->de_tabla[r] >= 0) return 0;
    return 1;
}

/* Un lugar por el que seguir. `quedan`: cuántas instrucciones se siguen con lo que se sabe de los registros, o -1 si no se sabe nada */
typedef struct { uint32_t o; int banco, quedan; Sabido s; } Pendiente;
static Pendiente *cola;
static size_t n_cola, cap_cola;
static uint64_t *caminos;       /* los que ya se encolaron sabiendo algo, por su huella */
static unsigned n_caminos;

static void encolar(const Pendiente *p)
{
    if (n_cola == cap_cola) {
        cap_cola = cap_cola ? 2 * cap_cola : 4096;
        cola = realloc(cola, cap_cola * sizeof *cola);
        if (!cola) gen_morir("sin memoria");
    }
    cola[n_cola++] = *p;
}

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
    Pendiente p = { .o = o, .banco = banco, .quedan = -1 };
    olvidar_todo(&p.s);
    encolar(&p);
}

/* Lo mismo, por un camino en el que se sabe qué hay en los registros: una sola vez por cada cosa que se sepa */
static void agregar_con(uint32_t o, int banco, const Sabido *s, int quedan)
{
    int algo = 0;
    for (int r = 0; r < REG_A; r++) algo |= s->vale[r] >= 0 || s->de_tabla[r] >= 0;
    if (o >= tam || !algo || quedan <= 0 || n_caminos >= CAMINOS) return;
    Pendiente p = { .o = o, .banco = es_fijo(o) ? banco : SIN_BANCO, .quedan = quedan, .s = *s };
    uint64_t h = (o ^ (uint64_t)(p.banco + 1) << 32) * 0x9E3779B97F4A7C15u;
    for (int r = 0; r < REGISTROS; r++) {
        h = (h ^ h >> 29 ^ (uint32_t)s->vale[r]) * 0xBF58476D1CE4E5B9u;
        h = (h ^ h >> 32 ^ (uint32_t)s->de_tabla[r]) * 0x94D049BB133111EBu;
    }
    h |= 1;
    if (!caminos && !(caminos = calloc(2 * CAMINOS, sizeof *caminos))) gen_morir("sin memoria");
    uint32_t i = (uint32_t)(h >> 40) % (2 * CAMINOS);
    for (; caminos[i]; i = (i + 1) % (2 * CAMINOS)) if (caminos[i] == h) return;
    caminos[i] = h;
    n_caminos++;
    encolar(&p);
}

/* ¿Tiene sentido como código lo que hay desde `o`? Se sigue en línea recta hasta que el flujo termina o hasta 64 instrucciones */
static int parece_codigo(uint32_t o)
{
    const uint32_t desde = o;
    if (descartado[desde]) return 0;
    for (int n = 0; n < 64; n++) {
        Ins in;
        uint16_t a;
        if (inicio[o]) return 1;                /* llega a algo que ya se sabe que lo es */
        decodificar(o, &in);
        const int sigue = F6809_OP[in.op].sigue;
        const int mal = in.modo == F6809(ILEGAL) || (in.modo == F6809(IDX) && in.forma == F6809(INVALIDO)) ||
                        ((sigue == F6809(RAMA) || sigue == F6809(SALTO) || sigue == F6809(LLAMADA)) && destino_fijo(&in, &a) &&
                         lugar(a, 0) == NINGUNO);
        if (mal) {
            descartado[desde] = 1;
            return 0;
        }
        if (sigue == F6809(SALTO) || sigue == F6809(RETORNO) || (sigue == F6809(PILA) && F6809_TOCA_PC(in.op, in.pb))) return 1;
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

/* El puntero que hay en esa dirección. 0 si no es ROM */
static int puntero(uint16_t a, int banco, uint16_t *t)
{
    const uint32_t alto = lugar(a, banco), bajo = lugar((uint16_t)(a + 1u), banco);
    if (alto == NINGUNO || bajo == NINGUNO) return 0;
    *t = (uint16_t)(rom[alto] << 8 | rom[bajo]);
    return 1;
}

/* Una tabla de punteros a código. El índice es con signo: hay entradas antes de la base */
static void seguir_tabla(uint16_t tabla, int banco)
{
    unsigned n = 0;
    if (gen_op.sin_tablas) return;
    for (int lado = 1; lado >= -1; lado -= 2)
        for (int i = lado > 0 ? 0 : 1, huecos = 0; i < TABLA_MAX; i++) {
            uint16_t t;
            if (!puntero((uint16_t)(tabla + lado * 2 * i), banco, &t)) break;
            if (!t && ++huecos <= TABLA_HUECOS) continue;
            const uint32_t o = lugar(t, banco);
            if (o == NINGUNO ? !en_ventana(t) : !parece_codigo(o)) break;
            ir_a(t, banco);
            huecos = 0;
            n++;
        }
    if (n) { tablas++; entradas_tabla += n; }
}

/* Una tabla de esas tablas: sus entradas llegan hasta la primera que no apunta a un puntero a código */
static void seguir_tablas(uint16_t tabla, int banco)
{
    for (int i = 0; i < TABLA_MAX; i++) {
        uint16_t una, t;
        if (!puntero((uint16_t)(tabla + 2 * i), banco, &una) || !puntero(una, banco, &t)) return;
        const uint32_t o = lugar(t, banco);
        if (o == NINGUNO || !parece_codigo(o)) return;
        seguir_tabla(una, banco);
    }
}

/* --- El recorrido --- */

/* La dirección que da el modo indexado, si se sabe cuánto vale su registro; si no, -1 */
static int32_t indexado(const Sabido *s, const Ins *in)
{
    if (!in->reg || in->reg >= REG_A || in->forma <= F6809(PREDEC2) || in->forma > F6809(CERO) || s->vale[in->reg] < 0) return -1;
    const uint16_t mas = in->forma == F6809(CERO) ? 0 : in->forma == F6809(DESP16) ? in->dato : (uint16_t)(int8_t)in->dato;
    return (uint16_t)(s->vale[in->reg] + mas);
}

/* Un JMP o un JSR a donde dicen los registros */
static void ir_por_registro(const Sabido *s, const Ins *in, int banco)
{
    const int con_indice = in->forma >= F6809(CON_A) && in->forma <= F6809(CON_D), r = in->reg;
    const int32_t a = indexado(s, in);
    uint16_t t = (uint16_t)a;
    if (r && r < REG_A && in->indirecto && con_indice && s->vale[r] >= 0) seguir_tabla((uint16_t)s->vale[r], banco);    /* LDX #tabla ... JMP [A,X] */
    else if (r && r < REG_A && in->indirecto && con_indice && s->de_tabla[r] >= 0)
        seguir_tablas((uint16_t)s->de_tabla[r], banco);                                         /* LDX #tabla ... LDX A,X ... JMP [B,X] */
    else if (r && r < REG_A && !in->indirecto && in->forma == F6809(CERO) && s->de_tabla[r] >= 0)
        seguir_tabla((uint16_t)s->de_tabla[r], banco);                                          /* LDX #tabla ... LDX A,X ... JSR ,X */
    else if (a >= 0 && (!in->indirecto || puntero(t, banco, &t)) && lugar(t, banco) != NINGUNO && parece_codigo(lugar(t, banco)))
        ir_a(t, banco);                                                                         /* LDX #rutina ... JMP ,X, o JMP [1,X] */
    else dinamicos++;
}

/* --- Lo que dice cada CPU (la que incluye este archivo) --- */

/* Qué hace con los registros una instrucción que no salta */
static void anotar(Sabido *s, const Ins *in);
/* 1 si la instrucción cambia el banco de la ventana. Deja en `banco` el nuevo, o SIN_BANCO si no se sabe */
static int cambia_banco(const Sabido *s, const Ins *in, int *banco);
/* Una instrucción que no sigue como las demás: escribe a dónde va y devuelve 1 */
static int escribir_propio(FILE *f, uint32_t o, const Ins *in, uint16_t sig, uint32_t caida);

/* El banco que queda puesto al volver de esa rutina, si es una de las que solo lo cambian: en línea recta hasta su retorno */
static int banco_al_volver(uint32_t o, int banco)
{
    const int antes = banco;
    Sabido s;
    olvidar_todo(&s);
    for (int n = 0; n < RUTINA_MAX && o != NINGUNO && o < tam; n++) {
        Ins in;
        decodificar(o, &in);
        const int sigue = F6809_OP[in.op].sigue;
        if (in.modo == F6809(ILEGAL)) break;
        if (sigue == F6809(RETORNO) || (sigue == F6809(PILA) && F6809_TOCA_PC(in.op, in.pb))) return banco;
        if (sigue != F6809(SIGUE) && sigue != F6809(PILA)) break;
        if (!cambia_banco(&s, &in, &banco)) anotar(&s, &in);
        o = lugar((uint16_t)(in.pc + in.largo), banco_de(o));
    }
    return antes;
}

static void recorrer(Pendiente p)
{
    uint32_t o = p.o;
    int banco = p.banco, quedan = p.quedan;
    Sabido s = p.s;
    for (int primera = 1;; primera = 0) {
        Ins in;
        uint16_t a;
        if (quedan >= 0 && !quedan--) { agregar(o, banco); return; }
        /* Si ya se pasó por aquí en las mismas condiciones, lo que sigue ya está */
        if (!primera) {
            const int ya = banco == SIN_BANCO || !es_fijo(o) ? visto_sin[o] : (int)(visto[o] >> banco & 1u);
            if (ya && nada_sabido(&s)) return;
            if (banco == SIN_BANCO || !es_fijo(o)) visto_sin[o] = 1;
            else visto[o] |= (uint64_t)1 << banco;
        }
        decodificar(o, &in);
        if (in.modo == F6809(ILEGAL) || (in.modo == F6809(IDX) && in.forma == F6809(INVALIDO))) { ilegales++; return; }
        inicio[o] = 1;
        const int puesto = es_fijo(o) ? banco : banco_de(o);
        const uint16_t sig = (uint16_t)(in.pc + in.largo);
        const int sigue = F6809_OP[in.op].sigue;
        int sigue_banco = banco;
        switch (sigue) {
        case F6809(RAMA):
            ir_a(in.destino, puesto);
            agregar_con(lugar(in.destino, puesto), puesto, &s, quedan < 0 ? TRAS_SALTO : quedan);
            break;
        case F6809(SALTO):
        case F6809(LLAMADA):
            if (!destino_fijo(&in, &a)) ir_por_registro(&s, &in, puesto);
            else {
                ir_a(a, puesto);
                /* Lo que se sabe sirve también en el trozo común al que salta */
                if (sigue == F6809(SALTO)) agregar_con(lugar(a, puesto), puesto, &s, quedan < 0 ? TRAS_SALTO : quedan);
            }
            if (sigue == F6809(SALTO)) return;
            /* Al volver, los que indexan casi siempre siguen igual, y solo sirven para buscar tablas. Los acumuladores, no */
            olvidar(&s, REG_A);
            olvidar(&s, REG_B);
            if (es_fijo(o) && destino_fijo(&in, &a) && a >= placa->mapa.fija_dir) sigue_banco = banco_al_volver(lugar(a, SIN_BANCO), puesto);
            break;
        case F6809(RETORNO):
            return;
        case F6809(PILA):
            if (F6809_TOCA_PC(in.op, in.pb)) return;
            anotar(&s, &in);
            break;
        default:
            if (!cambia_banco(&s, &in, &sigue_banco)) {
                anotar(&s, &in);
                break;
            }
            if (!es_fijo(o) && en_ventana(sig)) {                                  /* cambió el banco en el que corre */
                /* Si no se sabe cuál puso, es el mismo: el registro lleva también otras cosas, y el programa las cambia desde ahí */
                ir_a(sig, sigue_banco != SIN_BANCO ? sigue_banco : puesto);
                return;
            }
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
    static const uint16_t vectores[] = { F6809_VECTORES };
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
        Ins in;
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
        const int sigue = F6809_OP[in.op].sigue;
        termina = sigue == F6809(SALTO) || sigue == F6809(RETORNO);
        funcion[n_funciones - 1].hasta = o;
        de_quien[o] = (uint16_t)n_funciones;
        if (o + in.largo > fin) fin = o + in.largo;
        n++;
    }
}

/* --- El código --- */

/* Copia lo que hace la instrucción con lo que nombra puesto */
static void escribir_lo_que_hace(FILE *f, const Ins *in)
{
    const char *t = F6809_OP[in->op].codigo;
    const int idx = F6809_CON_EA(in);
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

static void escribir_instruccion(FILE *f, uint32_t o, uint32_t caida)
{
    Ins in;
    char texto[48];
    decodificar(o, &in);
    F6809_DESENSAMBLAR(&in, texto, sizeof texto);
    const uint16_t sig = (uint16_t)(in.pc + in.largo);
    const int sigue = F6809_OP[in.op].sigue;
    fprintf(f, "    case 0x%04X: L_%04X: /* %s */\n        " F6809_MACRO "_INI(%uu, 0x%04X);", in.pc, in.pc, texto, in.largo, sig);
    if (F6809_CON_EA(&in))
        fprintf(f, " ea = " F6809_FUNCION "_direccion(g, %u, %u, %u, 0x%04X, 0x%04X);", in.forma, in.reg, in.indirecto, in.dato, F6809_BASE(&in));
    fprintf(f, " { ");
    escribir_lo_que_hace(f, &in);
    fprintf(f, " } " F6809_MACRO "_FIN;");
    uint16_t a;
    switch (sigue) {
    case F6809(RAMA):
        fprintf(f, " if (k->pc == 0x%04X) {", in.destino);
        escribir_ir(f, o, in.destino, NINGUNO);
        fprintf(f, " }");
        escribir_ir(f, o, sig, caida);
        break;
    case F6809(SALTO):
        if (destino_fijo(&in, &a)) escribir_ir(f, o, a, caida);
        else fprintf(f, " return 1;");
        break;
    case F6809(LLAMADA):
    case F6809(RETORNO):
        fprintf(f, " return 1;");
        break;
    case F6809(PILA):
        if (F6809_TOCA_PC(in.op, in.pb)) fprintf(f, " return 1;");
        else escribir_ir(f, o, sig, caida);
        break;
    default:
        if (!escribir_propio(f, o, &in, sig, caida)) escribir_ir(f, o, sig, caida);
    }
    fputc('\n', f);
}

static void escribir_funcion(FILE *f, unsigned n)
{
    const Funcion *fn = &funcion[n];
    fprintf(f, "int f_%05X(struct " F6809_MACRO "_HOST *g)\n{\n    " F6809_TIPO " *const k = &g->cpu;\n    uint64_t antes;\n    uint16_t ea;\n"
               "    switch (k->pc) {\n", (unsigned)fn->desde);
    for (uint32_t o = fn->desde; o <= fn->hasta; ) {
        uint32_t s = o + 1;
        while (s <= fn->hasta && !inicio[s]) s++;
        escribir_instruccion(f, o, s <= fn->hasta ? s : NINGUNO);
        o = s;
    }
    fprintf(f, "    }\n    return 0;\n}\n\n");
}

static void escribir_archivos(void)
{
    char nombre[64];
    snprintf(nombre, sizeof nombre, "%s_gen.h", placa->prefijo);
    GenSalida s = gen_abrir(nombre);
    fprintf(s.f, "/* Generado por %s: no editar. */\n#ifndef " F6809_MACRO "_GEN_SALIDA_H\n#define " F6809_MACRO "_GEN_SALIDA_H\n"
                 "#include \"%s_recomp.h\"\n\n", placa->programa, placa->prefijo);
    for (unsigned n = 0; n < n_funciones; n++) fprintf(s.f, "int f_%05X(struct " F6809_MACRO "_HOST *g);\n", (unsigned)funcion[n].desde);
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
            escribir_funcion(s.f, n);
            for (uint32_t o = funcion[n].desde; o <= funcion[n].hasta; o++) hechas += inicio[o];
        }
        gen_cerrar(&s);
    }

    /* El despachador: por cada lugar de la ROM, la función de la instrucción que empieza ahí */
    s = gen_abrir("dispatch.c");
    fprintf(s.f, "/* Generado por %s: no editar. */\n#include \"%s_gen.h\"\n\nstatic const " F6809_TIPO "RecompFn f_fn[%u] = {", placa->programa,
            placa->prefijo, n_funciones ? n_funciones : 1);
    for (n = 0; n < n_funciones; n++) fprintf(s.f, "%sf_%05X,", n % 8 ? " " : "\n    ", (unsigned)funcion[n].desde);
    fprintf(s.f, "%s\n};\n\n/* Por cada lugar de la ROM: 1 + la función de la instrucción que empieza ahí, o 0 */\n"
                 "static const uint16_t en[%u] = {", n_funciones ? "" : "0", (unsigned)tam);
    for (uint32_t o = 0; o < tam; o++) fprintf(s.f, "%s%u,", o % 32 ? "" : "\n    ", de_quien[o]);
    fprintf(s.f, "\n};\n\n" F6809_TIPO "RecompFn recomp_lookup(uint32_t donde)\n{\n    const unsigned f = donde < %uu ? en[donde] : 0;\n"
                 "    return f ? f_fn[f - 1] : 0;\n}\n", (unsigned)tam);
    gen_cerrar(&s);
}

static int f6809_gen(int argc, char **argv, const F6809GenPlaca *p)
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
