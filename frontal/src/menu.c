/*
 * El menú del juego (menu.h). El texto es UTF-8 y se dibuja con la fuente de 8x8 de fuente8x8.h; las letras con acento se componen
 * sobre la letra sin él. Parte del menú de simpsons-arcade-recomp (`src/app/menu.c`, del mismo titular).
 */
#include <stdio.h>
#include <string.h>

#include "fuente8x8.h"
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

void menu_botones(Menu *m, int botones) { m->botones = botones <= 0 ? 2 : botones > ARCADE_BOTONES ? ARCADE_BOTONES : botones; }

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

/* ---------- texto ---------- */
static int utf8(const char *s, uint32_t *salida, int max)
{
    const unsigned char *p = (const unsigned char *)s;
    int n = 0;
    while (*p && n < max) {
        uint32_t c = *p++;
        if (c >= 0xC0 && c < 0xE0 && (*p & 0xC0) == 0x80) c = (c & 0x1Fu) << 6 | (*p++ & 0x3Fu);
        else if (c >= 0x80) c = '?';
        salida[n++] = c;
    }
    return n;
}

/* Las diez filas de un carácter: las dos primeras son para el acento */
static void glifo(uint32_t c, uint8_t filas[10])
{
    static const uint8_t lo0[4] = { 0, 0x18, 0x26, 0x12 }, lo1[4] = { 0, 0x0C, 0x18, 0x00 };   /* agudo, tilde, diéresis */
    static const uint8_t alto[4] = { 0, 0x0C, 0x2E, 0x12 };
    uint32_t base = c;
    int acento = 0, mayuscula = 0;
    memset(filas, 0, 10);
    switch (c) {
    case 0xE1: base = 'a'; acento = 1; break;
    case 0xE9: base = 'e'; acento = 1; break;
    case 0xED: base = 'i'; acento = 1; break;
    case 0xF3: base = 'o'; acento = 1; break;
    case 0xFA: base = 'u'; acento = 1; break;
    case 0xF1: base = 'n'; acento = 2; break;
    case 0xFC: base = 'u'; acento = 3; break;
    case 0xC1: base = 'A'; acento = 1; mayuscula = 1; break;
    case 0xC9: base = 'E'; acento = 1; mayuscula = 1; break;
    case 0xCD: base = 'I'; acento = 1; mayuscula = 1; break;
    case 0xD3: base = 'O'; acento = 1; mayuscula = 1; break;
    case 0xDA: base = 'U'; acento = 1; mayuscula = 1; break;
    case 0xD1: base = 'N'; acento = 2; mayuscula = 1; break;
    case 0xBF: memcpy(filas + 2, font8x8_inv_question, 8); return;
    case 0xA1: memcpy(filas + 2, font8x8_inv_exclaim, 8); return;
    default: break;
    }
    if (base < FONT_FIRST || base > FONT_LAST) base = '?';
    memcpy(filas + 2, font8x8_basic[base - FONT_FIRST], 8);
    if (!acento) return;
    uint8_t *g = filas + 2;
    if (mayuscula) {
        for (int r = 7; r > 0; r--) g[r] = g[r - 1];
        g[0] = alto[acento];
    } else {
        if (base == 'i') g[0] = 0;                    /* el acento reemplaza al punto */
        g[0] |= lo0[acento];
        g[1] |= lo1[acento];
    }
}

static void punto(uint32_t *capa, int x, int y, uint32_t color)
{
    if (x >= 0 && y >= 0 && x < MENU_ANCHO && y < MENU_ALTO) capa[y * MENU_ANCHO + x] = color;
}

static void rectangulo(uint32_t *capa, int x, int y, int w, int h, uint32_t color)
{
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) punto(capa, x + i, y + j, color);
}

static int largo(const char *s)
{
    uint32_t c[96];
    return utf8(s, c, 96) * 8;
}

static void texto(uint32_t *capa, int x, int y, const char *s, uint32_t color)
{
    uint32_t c[96];
    int n = utf8(s, c, 96);
    for (int k = 0; k < n; k++, x += 8) {
        uint8_t filas[10];
        glifo(c[k], filas);
        for (int sombra = 1; sombra >= 0; sombra--)
            for (int r = 0; r < 10; r++)
                for (int b = 0; b < 8; b++)
                    if ((filas[r] >> b) & 1) punto(capa, x + b + sombra, y + r - 2 + sombra, sombra ? 0xFF000000u : color);
    }
}

/* ---------- dibujo ---------- */
#define PANEL_W 272
#define PANEL_H 216
#define PANEL_ALTO_MAX 232
#define FILA_H  13

#define COL_VELO   0x99000000u
#define COL_PANEL  0xF00E1430u
#define COL_BORDE  0xFF6F8CFFu
#define COL_TEXTO  0xFFE4E4E4u
#define COL_ELEGIDA 0xFF2850B8u
#define COL_VALOR  0xFF9CDCFFu
#define COL_MENSAJE 0xFFA6FFA6u
#define COL_PISTA  0xFF8C94B0u

static void centrado(uint32_t *capa, int y, const char *s, uint32_t color)
{
    texto(capa, (MENU_ANCHO - largo(s)) / 2, y, s, color);
}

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

/* El mensaje, en una línea o partido en dos por el último espacio que quepa */
static void mensaje(uint32_t *capa, int y, const char *s, uint32_t color)
{
    const int caben = (PANEL_W - 8) / 8;
    int n = 0, corte = 0, letras_al_corte = 0;
    if (largo(s) <= caben * 8) { centrado(capa, y, s, color); return; }
    for (int i = 0; s[i] && n <= caben; i++) {
        if (s[i] == ' ') { corte = i; letras_al_corte = n; }
        if ((s[i] & 0xC0) != 0x80) n++;            /* los bytes de continuación de UTF-8 no son letras */
    }
    if (!corte || !letras_al_corte) { centrado(capa, y, s, color); return; }
    char arriba[80];
    snprintf(arriba, sizeof arriba, "%.*s", corte, s);
    centrado(capa, y - 4, arriba, color);
    centrado(capa, y + 6, s + corte + 1, color);
}

void menu_dibujar(const Menu *m, uint32_t *capa)
{
    for (int i = 0; i < MENU_ANCHO * MENU_ALTO; i++) capa[i] = COL_VELO;
    int filas = m->pagina == 2 ? filas_de_pagina(m) : m->pagina ? C_TOTAL(m) : F_TOTAL + propias(m);
    /* Con muchos controles el panel crece y, si aun así no caben, las filas se juntan (64: lo que no son filas) */
    int alto = m->pagina == 1 && menu_controles(m) > 8 ? PANEL_ALTO_MAX : PANEL_H;
    int fila_h = filas * FILA_H <= alto - 64 ? FILA_H : (alto - 64) / filas;
    int x = (MENU_ANCHO - PANEL_W) / 2, y = (MENU_ALTO - alto) / 2;
    rectangulo(capa, x, y, PANEL_W, alto, COL_PANEL);
    rectangulo(capa, x, y, PANEL_W, 1, COL_BORDE);
    rectangulo(capa, x, y + alto - 1, PANEL_W, 1, COL_BORDE);
    rectangulo(capa, x, y, 1, alto, COL_BORDE);
    rectangulo(capa, x + PANEL_W - 1, y, 1, alto, COL_BORDE);
    const char *titulo = m->pagina == 2 ? m->paginas[m->pag].titulo : m->pagina ? "Controles" : "Menú del juego";
    centrado(capa, y + 8, titulo, COL_BORDE);
    rectangulo(capa, x + 8, y + 19, PANEL_W - 16, 1, COL_ELEGIDA);

    int elegida = m->pagina == 2 ? m->fila_op : m->pagina ? m->fila_ctl : m->fila, y0 = y + 26;
    for (int i = 0; i < filas; i++) {
        int yf = y0 + i * fila_h, sel = i == elegida;
        char v[48];
        const char *rotulo = fila_de(m, i, v, sizeof v);
        if (sel) {
            rectangulo(capa, x + 6, yf - 2, PANEL_W - 12, fila_h < FILA_H ? fila_h : FILA_H - 1, COL_ELEGIDA);
            texto(capa, x + 10, yf + 1, ">", 0xFFFFFFFFu);
        }
        texto(capa, x + 22, yf + 1, rotulo, sel ? 0xFFFFFFFFu : COL_TEXTO);
        if (v[0]) texto(capa, x + PANEL_W - 12 - largo(v), yf + 1, v, sel ? 0xFFFFFFFFu : COL_VALOR);
    }
    if (m->mensaje[0]) mensaje(capa, y + alto - 34, m->mensaje, COL_MENSAJE);
    if (!m->pagina && !m->mensaje[0]) centrado(capa, y + alto - 34, "Retroceso rebobina  Tab acelera", COL_PISTA);
    centrado(capa, y + alto - 14, m->pagina ? "Enter cambia   Esc vuelve" : "Enter acepta   Esc cierra", COL_PISTA);
}

void menu_dibujar_aviso(const char *s, uint32_t *capa)
{
    memset(capa, 0, (size_t)MENU_ANCHO * MENU_ALTO * sizeof *capa);
    int w = largo(s) + 12;
    rectangulo(capa, (MENU_ANCHO - w) / 2, MENU_ALTO - 26, w, 16, 0xD00E1430u);
    centrado(capa, MENU_ALTO - 22, s, COL_TEXTO);
}
