/*
 * El menú del juego (menu.h). Parte del menú de simpsons-arcade-recomp (`src/app/menu.c`, del mismo titular).
 */
#include <stdio.h>
#include <string.h>

#include "dibujo.h"
#include "menu.h"

/* Las filas de la principal. Entre F_PANTALLA y F_CONTROLES van las del juego (F_PROPIA), que se calculan al vuelo */
enum { F_SEGUIR, F_GUARDAR, F_CARGAR, F_REINICIAR, F_VOLUMEN, F_PANTALLA, F_CONTROLES, F_SALIR, F_TOTAL, F_PROPIA };
/* Página de controles: el jugador, sus controles, las teclas de fábrica y volver */
#define C_JUGADOR 0
#define C_PRIMERO 1
#define C_FABRICA(m) (C_PRIMERO + menu_controles(m))
#define C_VOLVER(m)  (C_FABRICA(m) + 1)
#define C_TOTAL(m)   (C_VOLVER(m) + 1)
#define PASO_VOLUMEN 5

static const char *const rotulos[F_TOTAL] = {
    "Continuar", "Guardar estado", "Cargar estado", "Reiniciar", "Volumen", "Pantalla completa", "Controles",
    "Salir del juego"
};
/* Todos los controles que puede listar la página; los botones que el juego no tiene se saltan (control_de) */
static const char *const controles[MENU_CONTROLES] = {
    "Arriba", "Abajo", "Izquierda", "Derecha",
    "Botón 1", "Botón 2", "Botón 3", "Botón 4", "Botón 5", "Botón 6",
    "Start", "Moneda"
};
static const int accion_de_control[MENU_CONTROLES] = {
    AC_ARR, AC_ABA, AC_IZQ, AC_DER, AC_B1, AC_B2, AC_B3, AC_B4, AC_B5, AC_B6, AC_START, AC_MONEDA
};

int menu_controles(const Menu *m) { return 4 + m->botones + 2; }

/* El control de las tablas que va en la fila `i` de los que se listan */
static int control_de(const Menu *m, int i) { return i < 4 + m->botones ? i : i + ARCADE_BOTONES - m->botones; }

/* ---------- las filas del juego ---------- */
/* La fila propia número k de la principal: una opción suelta (*op >= 0) o la entrada a una página (*op = -1). 0 si no hay */
static int fila_propia(const Menu *m, int k, int *pag, int *op)
{
    for (int p = 0, n = 0; p < m->n_paginas; p++) {
        int filas = m->paginas[p].titulo ? 1 : m->paginas[p].n;
        if (k < n + filas) {
            *pag = p;
            *op = m->paginas[p].titulo ? -1 : k - n;
            return 1;
        }
        n += filas;
    }
    return 0;
}

static int propias(const Menu *m)
{
    int n = 0, pag, op;
    while (n < ARCADE_FILAS_PROPIAS && fila_propia(m, n, &pag, &op)) n++;
    return n;
}

/* Qué es la fila `fila` de la principal */
static int que_fila(const Menu *m, int fila)
{
    if (fila < F_CONTROLES) return fila;
    int k = fila - F_CONTROLES, n = propias(m);
    return k < n ? F_PROPIA : F_CONTROLES + k - n;
}

/* La página de opciones abierta: sus opciones y, si las aplica al reiniciar, «Guardar y reiniciar»; al final, «Volver» */
static int filas_de_pagina(const Menu *m)
{
    const ArcadePagina *p = &m->paginas[m->pag];
    return p->n + (p->reinicia ? 2 : 1);
}

/* ---------- lógica ---------- */
void menu_abrir(Menu *m, int ranura, int volumen, int completa, unsigned ocupadas)
{
    memset(m, 0, sizeof *m);
    m->ranura = ranura;
    m->volumen = volumen;
    m->completa = completa;
    m->ocupadas = ocupadas;
    m->botones = 2;
}

void menu_botones(Menu *m, int botones) { m->botones = botones < 0 ? 0 : botones > ARCADE_BOTONES ? ARCADE_BOTONES : botones; }

void menu_opciones(Menu *m, const ArcadePagina *paginas, int n)
{
    m->paginas = paginas;
    m->n_paginas = n < 0 ? 0 : n > ARCADE_PAGINAS ? ARCADE_PAGINAS : n;
}

void menu_mensaje(Menu *m, const char *texto) { snprintf(m->mensaje, sizeof m->mensaje, "%s", texto); }

int menu_control(const Menu *m, int fila) { return AC_DE(m->jugador, accion_de_control[control_de(m, fila)]); }

int menu_control_elegido(const Menu *m) { return menu_control(m, m->fila_ctl - C_PRIMERO); }

static int mover(int fila, unsigned teclas, int total)
{
    if (teclas & MI_ARR) fila = (fila + total - 1) % total;
    if (teclas & MI_ABA) fila = (fila + 1) % total;
    return fila;
}

static MenuOrden entrada_controles(Menu *m, unsigned teclas)
{
    int dir = ((teclas & MI_DER) ? 1 : 0) - ((teclas & MI_IZQ) ? 1 : 0);
    if (teclas & MI_ATRAS) { m->pagina = 0; m->mensaje[0] = 0; return MENU_NADA; }
    if (teclas & (MI_ARR | MI_ABA)) m->mensaje[0] = 0;
    m->fila_ctl = mover(m->fila_ctl, teclas, C_TOTAL(m));
    if (m->fila_ctl == C_JUGADOR) {
        if (teclas & MI_ACEPTAR) dir = 1;
        if (dir) m->jugador = (m->jugador + dir + ARCADE_JUGADORES) % ARCADE_JUGADORES;
        return MENU_NADA;
    }
    if (!(teclas & MI_ACEPTAR)) return MENU_NADA;
    if (m->fila_ctl == C_VOLVER(m)) { m->pagina = 0; m->mensaje[0] = 0; return MENU_NADA; }
    if (m->fila_ctl == C_FABRICA(m)) return MENU_FABRICA;
    m->esperando = 1;
    menu_mensaje(m, "Pulsa la tecla (Esc cancela)");
    return MENU_ASIGNAR;
}

/* Pasa la opción al valor siguiente o anterior y enseña su aviso */
static void cambiar_opcion(Menu *m, int pag, int op, int dir)
{
    const ArcadeOpcion *o = &m->paginas[pag].opcion[op];
    if (o->n < 1) return;
    int v = (m->valor[pag][op] + dir + o->n) % o->n;
    m->valor[pag][op] = v;
    m->pag = pag;
    m->op = op;
    menu_mensaje(m, v && o->aviso ? o->aviso : "");
}

static void volver_de_pagina(Menu *m)
{
    const ArcadePagina *p = &m->paginas[m->pag];
    if (p->reinicia) memcpy(m->valor[m->pag], m->antes, sizeof m->antes);    /* lo no guardado se descarta */
    m->pagina = 0;
    m->mensaje[0] = 0;
}

static MenuOrden entrada_opciones(Menu *m, unsigned teclas)
{
    const ArcadePagina *p = &m->paginas[m->pag];
    int dir = ((teclas & MI_DER) ? 1 : 0) - ((teclas & MI_IZQ) ? 1 : 0);
    if (teclas & MI_ATRAS) { volver_de_pagina(m); return MENU_NADA; }
    if (teclas & (MI_ARR | MI_ABA)) m->mensaje[0] = 0;
    m->fila_op = mover(m->fila_op, teclas, filas_de_pagina(m));
    if (m->fila_op < p->n) {
        if (teclas & MI_ACEPTAR) dir = 1;          /* Enter pasa al valor siguiente */
        if (!dir) return MENU_NADA;
        cambiar_opcion(m, m->pag, m->fila_op, dir);
        return p->reinicia ? MENU_NADA : MENU_OPCION;
    }
    if (!(teclas & MI_ACEPTAR)) return MENU_NADA;
    if (p->reinicia && m->fila_op == p->n) {
        if (!memcmp(m->valor[m->pag], m->antes, sizeof m->antes)) {
            menu_mensaje(m, "No hay cambios que guardar");
            return MENU_NADA;
        }
        return MENU_APLICAR;
    }
    volver_de_pagina(m);
    return MENU_NADA;
}

MenuOrden menu_entrada(Menu *m, unsigned teclas)
{
    if (m->esperando) return MENU_NADA;      /* la tecla la recoge quien conoce el teclado */
    if (m->pagina == 1) return entrada_controles(m, teclas);
    if (m->pagina == 2) return entrada_opciones(m, teclas);
    if (teclas & MI_ATRAS) return MENU_CERRAR;
    if (teclas & (MI_ARR | MI_ABA)) m->mensaje[0] = 0;
    m->fila = mover(m->fila, teclas, F_TOTAL + propias(m));
    int fila = que_fila(m, m->fila), pag = 0, op = -1;
    if (fila == F_PROPIA) fila_propia(m, m->fila - F_CONTROLES, &pag, &op);
    int dir = ((teclas & MI_DER) ? 1 : 0) - ((teclas & MI_IZQ) ? 1 : 0);
    if (dir) {
        if (fila == F_GUARDAR || fila == F_CARGAR) {
            m->ranura = (m->ranura + dir + MENU_RANURAS) % MENU_RANURAS;
            m->mensaje[0] = 0;
            return MENU_RANURA;
        }
        if (fila == F_VOLUMEN) {
            int v = m->volumen + dir * PASO_VOLUMEN;
            v = v < 0 ? 0 : v > 100 ? 100 : v;
            if (v == m->volumen) return MENU_NADA;
            m->volumen = v;
            return MENU_VOLUMEN;
        }
        if (fila == F_PANTALLA) return MENU_PANTALLA;
        if (fila == F_PROPIA && op >= 0) { cambiar_opcion(m, pag, op, dir); return MENU_OPCION; }
    }
    if (!(teclas & MI_ACEPTAR)) return MENU_NADA;
    switch (fila) {
    case F_PROPIA:
        if (op >= 0) { cambiar_opcion(m, pag, op, 1); return MENU_OPCION; }
        if (m->paginas[pag].no_disponible) { menu_mensaje(m, m->paginas[pag].no_disponible); return MENU_NADA; }
        m->pagina = 2;
        m->pag = pag;
        m->fila_op = 0;
        memcpy(m->antes, m->valor[pag], sizeof m->antes);
        menu_mensaje(m, m->paginas[pag].aviso ? m->paginas[pag].aviso : "");
        return MENU_NADA;
    case F_SEGUIR: return MENU_CERRAR;
    case F_GUARDAR: return MENU_GUARDAR;
    case F_CARGAR: return MENU_CARGAR;
    case F_REINICIAR: return MENU_REINICIAR;
    case F_PANTALLA: return MENU_PANTALLA;
    case F_CONTROLES:
        m->pagina = 1;
        m->fila_ctl = C_JUGADOR;
        m->mensaje[0] = 0;
        return MENU_NADA;
    case F_SALIR: return MENU_SALIR;
    default: return MENU_NADA;
    }
}

/* ---------- dibujo ---------- */
#define PANEL_W 272
#define PANEL_ANCHO_MAX 312
#define PANEL_H 216
#define PANEL_ALTO_MAX 232
#define FILA_H  13

#define COL_VELO   0x99000000u

static void valor_de_opcion(const Menu *m, int pag, int op, char *v, size_t n)
{
    const ArcadeOpcion *o = &m->paginas[pag].opcion[op];
    int i = m->valor[pag][op];
    snprintf(v, n, "< %s >", i >= 0 && i < o->n ? o->valores[i] : "?");
}

/* El rótulo de la fila de la página abierta y, en v, su valor */
static const char *fila_de(const Menu *m, int i, char *v, size_t n)
{
    v[0] = 0;
    if (m->pagina == 1) {
        if (i == C_JUGADOR) { snprintf(v, n, "< %d >", m->jugador + 1); return "Jugador"; }
        if (i == C_FABRICA(m)) return "Teclas de fábrica";
        if (i == C_VOLVER(m)) return "Volver";
        snprintf(v, n, "%s", m->esperando && i == m->fila_ctl ? "..." : m->teclas[i - C_PRIMERO]);
        return controles[control_de(m, i - C_PRIMERO)];
    }
    if (m->pagina == 2) {
        const ArcadePagina *p = &m->paginas[m->pag];
        if (i >= p->n) return p->reinicia && i == p->n ? "Guardar y reiniciar" : "Volver";
        valor_de_opcion(m, m->pag, i, v, n);
        return p->opcion[i].nombre;
    }
    int fila = que_fila(m, i);
    if (fila == F_PROPIA) {
        int pag = 0, op = -1;
        fila_propia(m, i - F_CONTROLES, &pag, &op);
        if (op < 0) return m->paginas[pag].titulo;
        valor_de_opcion(m, pag, op, v, n);
        return m->paginas[pag].opcion[op].nombre;
    }
    if (fila == F_GUARDAR || fila == F_CARGAR)
        snprintf(v, n, "< %d %s >", m->ranura, (m->ocupadas >> m->ranura) & 1 ? "ocupada" : "vacía");
    else if (fila == F_VOLUMEN) snprintf(v, n, "< %d%% >", m->volumen);
    else if (fila == F_PANTALLA) snprintf(v, n, "< %s >", m->completa ? "Sí" : "No");
    return rotulos[fila];
}

/* Un rótulo, sin las letras que no caben en `ancho` píxeles */
static void rotulo_que_quepa(const Lienzo *l, int x, int y, const char *s, int ancho, uint32_t color)
{
    char corto[80];
    int n = 0, letras = 0;
    for (; s[n] && n < (int)sizeof corto - 1; n++) {
        if ((s[n] & 0xC0) != 0x80 && ++letras * 8 > ancho) break;       /* los bytes de continuación de UTF-8 no son letras */
        corto[n] = s[n];
    }
    corto[n] = 0;
    dibujo_texto(l, x, y, corto, color);
}

/* Lo que pide de ancho la página abierta: el panel de siempre o, si alguna opción con su valor más largo no cabe, lo que haga falta */
static int ancho_del_panel(const Menu *m)
{
    int ancho = PANEL_W;
    for (int i = 0; m->pagina == 2 && i < m->paginas[m->pag].n; i++) {
        const ArcadeOpcion *o = &m->paginas[m->pag].opcion[i];
        for (int v = 0; v < o->n; v++) {
            const int pide = 22 + dibujo_largo(o->nombre) + dibujo_largo(" <  >") + dibujo_largo(o->valores[v]) + 12;
            if (pide > ancho) ancho = pide;
        }
    }
    return ancho < PANEL_ANCHO_MAX ? ancho : PANEL_ANCHO_MAX;
}

/* El mensaje, en una línea o partido en dos por el último espacio que quepa */
static void mensaje(const Lienzo *l, int y, const char *s, uint32_t color)
{
    const int caben = (PANEL_W - 8) / 8;
    int n = 0, corte = 0, letras_al_corte = 0;
    if (dibujo_largo(s) <= caben * 8) { dibujo_centrado(l, y, s, color); return; }
    for (int i = 0; s[i] && n <= caben; i++) {
        if (s[i] == ' ') { corte = i; letras_al_corte = n; }
        if ((s[i] & 0xC0) != 0x80) n++;            /* los bytes de continuación de UTF-8 no son letras */
    }
    if (!corte || !letras_al_corte) { dibujo_centrado(l, y, s, color); return; }
    char arriba[80];
    snprintf(arriba, sizeof arriba, "%.*s", corte, s);
    dibujo_centrado(l, y - 4, arriba, color);
    dibujo_centrado(l, y + 6, s + corte + 1, color);
}

void menu_dibujar(const Menu *m, uint32_t *capa)
{
    const Lienzo lienzo = { capa, MENU_ANCHO, MENU_ALTO }, *l = &lienzo;
    for (int i = 0; i < MENU_ANCHO * MENU_ALTO; i++) capa[i] = COL_VELO;
    int filas = m->pagina == 2 ? filas_de_pagina(m) : m->pagina ? C_TOTAL(m) : F_TOTAL + propias(m);
    /* Con muchos controles o muchas opciones el panel crece y, si aun así no caben, las filas se juntan (64: lo que no son filas) */
    int alto = (m->pagina == 1 && menu_controles(m) > 8) || (m->pagina == 2 && filas * FILA_H > PANEL_H - 64) ? PANEL_ALTO_MAX : PANEL_H;
    int fila_h = filas * FILA_H <= alto - 64 ? FILA_H : (alto - 64) / filas;
    const int ancho = ancho_del_panel(m), x = (MENU_ANCHO - ancho) / 2, y = (MENU_ALTO - alto) / 2;
    dibujo_rectangulo(l, x, y, ancho, alto, COL_PANEL);
    dibujo_marco(l, x, y, ancho, alto, COL_BORDE);
    const char *titulo = m->pagina == 2 ? m->paginas[m->pag].titulo : m->pagina ? "Controles" : "Menú del juego";
    dibujo_centrado(l, y + 8, titulo, COL_BORDE);
    dibujo_rectangulo(l, x + 8, y + 19, ancho - 16, 1, COL_ELEGIDA);

    int elegida = m->pagina == 2 ? m->fila_op : m->pagina ? m->fila_ctl : m->fila, y0 = y + 26;
    for (int i = 0; i < filas; i++) {
        int yf = y0 + i * fila_h, sel = i == elegida;
        char v[48];
        const char *rotulo = fila_de(m, i, v, sizeof v);
        if (sel) {
            const int sube = fila_h < 11 ? fila_h - 9 : 2;       /* con las filas juntas, sin tapar las letras de la de arriba */
            dibujo_rectangulo(l, x + 6, yf - sube, ancho - 12, fila_h < FILA_H ? fila_h : FILA_H - 1, COL_ELEGIDA);
            dibujo_texto(l, x + 10, yf + 1, ">", COL_BLANCO);
        }
        rotulo_que_quepa(l, x + 22, yf + 1, rotulo, ancho - 34 - (v[0] ? dibujo_largo(v) + 8 : 0), sel ? COL_BLANCO : COL_TEXTO);
        if (v[0]) dibujo_texto(l, x + ancho - 12 - dibujo_largo(v), yf + 1, v, sel ? COL_BLANCO : COL_VALOR);
    }
    if (m->mensaje[0]) mensaje(l, y + alto - 34, m->mensaje, COL_MENSAJE);
    if (!m->pagina && !m->mensaje[0]) dibujo_centrado(l, y + alto - 34, "Retroceso rebobina  Tab acelera", COL_PISTA);
    dibujo_centrado(l, y + alto - 14, m->pagina ? "Enter cambia   Esc vuelve" : "Enter acepta   Esc cierra", COL_PISTA);
}

void menu_dibujar_aviso(const char *s, uint32_t *capa)
{
    const Lienzo lienzo = { capa, MENU_ANCHO, MENU_ALTO }, *l = &lienzo;
    memset(capa, 0, (size_t)MENU_ANCHO * MENU_ALTO * sizeof *capa);
    int w = dibujo_largo(s) + 12;
    dibujo_rectangulo(l, (MENU_ANCHO - w) / 2, MENU_ALTO - 26, w, 16, 0xD00E1430u);
    dibujo_centrado(l, MENU_ALTO - 22, s, COL_TEXTO);
}
