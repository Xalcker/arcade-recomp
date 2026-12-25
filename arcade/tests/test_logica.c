/* Pruebas de lo que en `arcade` no depende de SDL: el JSON, el catálogo, las carpetas y la lista. Sale con 1 si algo falla */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "carpetas.h"
#include "catalogo.h"
#include "json.h"
#include "lista.h"
#include "logica.h"

static int fallos, total;
#define CHECK(cond, que) do { total++; if (!(cond)) { fallos++; printf("FALLA (línea %d): %s\n", __LINE__, que); } } while (0)

static int igual(const char *a, const char *b) { return a && b && !strcmp(a, b); }

static void json(void)
{
    char err[200] = "";
    Json *j = json_leer(" {\"a\": [1, -2.5e1, true, false, null], \"b\": \"x\\u00e1\\n\\\"\\/\\ud83c\\udfae\", \"c\": {}, \"d\": []}\n", err, sizeof err);
    CHECK(j && j->tipo == JSON_OBJETO, "un objeto");
    const Json *a = json_de(j, "a");
    CHECK(a && a->tipo == JSON_LISTA && a->hijo->numero == 1 && a->hijo->sigue->numero == -25, "números");
    CHECK(a && a->hijo->sigue->sigue->tipo == JSON_LOGICO && a->hijo->sigue->sigue->numero == 1, "true");
    CHECK(a && a->hijo->sigue->sigue->sigue->numero == 0 && a->hijo->sigue->sigue->sigue->sigue->tipo == JSON_NULO, "false y null");
    CHECK(igual(json_texto(j, "b"), "xá\n\"/\xF0\x9F\x8E\xAE"), "escapes, en UTF-8");
    CHECK(json_de(j, "c") && !json_de(j, "c")->hijo && json_de(j, "d") && !json_de(j, "d")->hijo, "vacíos");
    CHECK(!json_de(j, "e") && !json_texto(j, "a") && json_entero(j, "b", 7) == 7 && !json_de(NULL, "a"), "lo que no hay");
    json_libre(j);

    static const char *const mal[] = {
        "", "{", "[1,", "[1 2]", "{\"a\" 1}", "{a: 1}", "\"sin cerrar", "\"\\x\"", "\"\\u12g4\"", "\"\\ud83c\"", "tru", "[1] 2", "[,]", "{\"a\":}",
        "\"con\nsalto\"", "nullo",
    };
    for (size_t i = 0; i < sizeof mal / sizeof *mal; i++) {
        err[0] = 0;
        j = json_leer(mal[i], err, sizeof err);
        CHECK(!j && !strncmp(err, "línea ", 7), mal[i]);
        json_libre(j);
    }
    CHECK(!json_leer("[\n1,\n2\n3]", err, sizeof err) && !strncmp(err, "línea 4:", 9), "dice la línea");
    char hondo[200];
    memset(hondo, '[', sizeof hondo);
    hondo[sizeof hondo - 1] = 0;
    CHECK(!json_leer(hondo, err, sizeof err) && strstr(err, "niveles"), "no se hunde sin fin");
}

#define SET(set, padre, titulo, roms) "{\"set\": \"" set "\", \"padre\": " padre ", \"anio\": \"1991\", \"fabricante\": \"F\", \"titulo\": \"" titulo \
    "\", \"jugadores\": 2, \"botones\": 1, \"sin_volcado\": 0, \"roms\": [" roms "]}"
#define ROM(nombre) "{\"nombre\": \"" nombre "\", \"tam\": 16, \"crc\": \"0123abCD\"}"
#define JUEGO(id, sets) "{\"id\": \"" id "\", \"sets\": [" sets "]}"

static const char zeta[] = JUEGO("zeta",
    SET("zeta", "null", "Alfa (World, set 1)", ROM("a.bin") ", {\"nombre\": \"b.bin\", \"tambien\": [\"c.bin\", \"d.bin\"], \"tam\": 32, \"crc\": \"00000001\"}") ","
    SET("zetaj", "\"zeta\"", "Alfa (Japan)", ROM("a.bin")) "," SET("azul", "\"zeta\"", "Alfa Dos (bootleg)", ROM("a.bin")) ","
    SET("zetac", "\"zeta\"", "Alfa", ROM("a.bin")));
static const char alfa[] = JUEGO("alfa", SET("alfa", "null", "Zeta: El Regreso", ROM("z.bin")));

static void catalogo(void)
{
    Catalogo c = { 0 };
    char err[200] = "", texto[100];
    int j, i;
    CHECK(!catalogo_agregar(&c, "alfa", alfa, err, sizeof err) && !catalogo_agregar(&c, "zeta", zeta, err, sizeof err), err);
    catalogo_ordenar(&c);
    CHECK(c.n == 2 && igual(c.juego[0].id, "zeta"), "por título, no por id");
    const CatJuego *z = &c.juego[0];
    CHECK(z->n == 4 && igual(z->sets[0].set, "zeta") && igual(z->sets[1].set, "azul") && igual(z->sets[3].set, "zetaj"), "el padre primero");
    CHECK(!z->sets[0].padre && igual(z->sets[1].padre, "zeta") && z->sets[0].jugadores == 2 && z->sets[0].botones == 1, "la fila");
    const CatRom *r = z->sets[0].roms;
    CHECK(z->sets[0].n_roms == 2 && r[0].crc == 0x0123ABCDu && r[0].tam == 16 && !r[0].n_tambien, "un archivo");
    CHECK(r[1].n_tambien == 2 && igual(r[1].tambien[0], "c.bin") && igual(r[1].tambien[1], "d.bin"), "sus otros nombres");
    CHECK(!catalogo_buscar(&c, "zetaj", &j, &i) && j == 0 && i == 3 && catalogo_buscar(&c, "zet", &j, &i), "buscar por el nombre entero");
    CHECK(catalogo_coincide(&z->sets[3], "JAPAN") && catalogo_coincide(&z->sets[3], "etaj") && !catalogo_coincide(&z->sets[3], "world"), "coincide");
    catalogo_titulo_corto(&z->sets[0], texto, sizeof texto);
    CHECK(igual(texto, "Alfa"), "el título sin la versión");
    catalogo_titulo_corto(&c.juego[1].sets[0], texto, sizeof texto);
    CHECK(igual(texto, "Zeta: El Regreso"), "un título sin versión");
    static const char *const versiones[] = { "World, set 1", "Alfa Dos (bootleg)", "Alfa", "Japan" };
    for (i = 0; i < 4; i++) {
        catalogo_version(z, &z->sets[i], texto, sizeof texto);
        CHECK(igual(texto, versiones[i]), versiones[i]);
    }

    static const struct { const char *texto, *dice; } mal[] = {
        { "{", "línea 1" },
        { alfa, "nombre de la carpeta" },
        { "{\"id\": \"mal\"}", "sets" },
        { JUEGO("mal", ""), "sets" },
        { JUEGO("mal", SET("mala", "null", "T", ROM("a"))), "padre" },
        { JUEGO("mal", SET("mal", "\"mal\"", "T", ROM("a"))), "padre" },
        { JUEGO("mal", SET("mal", "null", "T", ROM("a")) "," SET("malb", "null", "T", ROM("a"))), "padre" },
        { JUEGO("mal", "{\"set\": \"mal\"}"), "dato" },
        { JUEGO("mal", SET("mal", "null", "T", "{\"nombre\": \"a\", \"tam\": 0, \"crc\": \"00000000\"}")), "ROM" },
        { JUEGO("mal", SET("mal", "null", "T", "{\"nombre\": \"a\", \"tam\": 1, \"crc\": \"0000000x\"}")), "ROM" },
        { JUEGO("mal", SET("mal", "null", "T", "{\"nombre\": \"a\", \"tam\": 1, \"crc\": \"000\"}")), "ROM" },
        { JUEGO("mal", SET("mal", "null", "T", "{\"nombre\": \"a\", \"tambien\": [1], \"tam\": 1, \"crc\": \"00000000\"}")), "ROM" },
    };
    for (size_t k = 0; k < sizeof mal / sizeof *mal; k++) {
        err[0] = 0;
        CHECK(catalogo_agregar(&c, "mal", mal[k].texto, err, sizeof err) && !strncmp(err, "mal: ", 5) && strstr(err, mal[k].dice), mal[k].texto);
    }
    CHECK(c.n == 2, "uno malo no se queda a medias");
    catalogo_libre(&c);
}

static void carpetas(void)
{
    char l[40] = "", una[RUTA_MAX];
    CHECK(carpetas_cuantas(l) == 0 && carpetas_dame(l, 0, una, sizeof una), "ninguna");
    CHECK(!carpetas_agregar(l, sizeof l, "C:/a b") && !carpetas_agregar(l, sizeof l, "/ñ") && !carpetas_agregar(l, sizeof l, "C:/a b"), "agregar");
    CHECK(igual(l, "C:/a b;/ñ"), "sin repetir");
    CHECK(!carpetas_dame(l, 1, una, sizeof una) && igual(una, "/ñ") && carpetas_dame(l, 2, una, sizeof una) && carpetas_dame(l, 1, una, 3), "la segunda");
    CHECK(carpetas_agregar(l, sizeof l, "a;b") && carpetas_agregar(l, sizeof l, "") &&
          carpetas_agregar(l, sizeof l, "/una/que/no/cabe/en/lo/que/queda") && igual(l, "C:/a b;/ñ"), "las que no valen");
    CHECK(!carpetas_agregar(l, sizeof l, "/z") && carpetas_cuantas(l) == 3, "la tercera");
    carpetas_quitar(l, 1);
    CHECK(igual(l, "C:/a b;/z"), "quitar la de en medio");
    carpetas_quitar(l, 1);
    CHECK(igual(l, "C:/a b"), "quitar la última");
    carpetas_quitar(l, 4);
    carpetas_quitar(l, 0);
    CHECK(!l[0], "quitar la única");
    CHECK(carpetas_cuantas(";;/a;;/b;") == 2 && !carpetas_dame(";;/a;;/b;", 1, una, sizeof una) && igual(una, "/b"), "vacías de más");
}

static ListaOrden pulsar(Lista *l, unsigned tecla, int veces)
{
    ListaOrden o = LISTA_NADA;
    while (veces-- > 0) o = lista_entrada(l, tecla);
    return o;
}

/* Dibuja y comprueba que no se sale de la capa. Devuelve cuántos píxeles no son del fondo */
static int dibujar(const Lista *l)
{
    static uint32_t capa[3 * LISTA_ANCHO * LISTA_ALTO];
    int n = LISTA_ANCHO * LISTA_ALTO, fuera = 0, pintados = 0;
    for (int i = 0; i < 3 * n; i++) capa[i] = 0x12345678u;
    lista_dibujar(l, capa + n);
    for (int i = 0; i < n; i++) {
        fuera += capa[i] != 0x12345678u || capa[2 * n + i] != 0x12345678u;
        pintados += capa[n + i] != capa[n];
    }
    CHECK(!fuera, "el dibujo no se sale");
    return pintados;
}

static void lista(void)
{
    Catalogo c = { 0 };
    char err[200], roms[100] = "/uno;/dos";
    Lista l;
    catalogo_agregar(&c, "zeta", zeta, err, sizeof err);
    catalogo_agregar(&c, "alfa", alfa, err, sizeof err);
    catalogo_ordenar(&c);
    CHECK(!lista_nueva(&l, &c, roms) && lista_juego(&l) == 0 && lista_version(&l) == 0, "empieza en el primero");
    int sin_nota = dibujar(&l);
    CHECK(sin_nota > 500, "se ve algo");
    snprintf(l.falta, sizeof l.falta, "faltan 1 de 2 archivos");
    int con_nota = dibujar(&l);
    lista_mensaje(&l, 0, "Hola");
    CHECK(con_nota > sin_nota && dibujar(&l) < con_nota, "lo que falta se ve si no hay mensaje");
    CHECK(pulsar(&l, MI_ACEPTAR, 1) == LISTA_ABRIR && dibujar(&l) == con_nota, "Enter abre, y lo que falta sigue ahí");
    l.falta[0] = 0;

    /* se abre el padre; si no tiene sus ROM, la primera versión que las tenga */
    l.estado[0][0] = SET_INCOMPLETO;
    l.estado[0][2] = SET_COMPLETO;
    l.estado[0][3] = SET_LISTO;
    CHECK(lista_version(&l) == 2, "la primera con ROM");
    l.estado[0][0] = SET_COMPLETO;
    CHECK(lista_version(&l) == 0, "el padre si las tiene");
    l.estado[0][0] = SET_SIN_ROM;
    CHECK(pulsar(&l, MI_DER, 1) == LISTA_NADA && l.pagina == LISTA_VERSIONES && lista_juego(&l) == 0 && lista_version(&l) == 2, "las versiones");
    CHECK(dibujar(&l) > 500, "se ven");
    CHECK(pulsar(&l, MI_ABA, 1) == LISTA_NADA && lista_version(&l) == 3 && pulsar(&l, MI_ABA, 1) == LISTA_NADA && lista_version(&l) == 0, "da la vuelta");
    CHECK(pulsar(&l, MI_ACEPTAR, 1) == LISTA_ABRIR, "Enter abre esa");

    /* preparar */
    lista_ocupar(&l, "Un título");
    CHECK(lista_juego(&l) == -1 && pulsar(&l, MI_ACEPTAR, 1) == LISTA_NADA && l.pagina == LISTA_OCUPADA, "ocupada no hace caso");
    dibujar(&l);
    l.hechos = 5;
    l.total = 10;
    int a_medias = dibujar(&l);
    l.hechos = 10;
    CHECK(dibujar(&l) > a_medias, "la barra crece");
    CHECK(pulsar(&l, MI_ATRAS, 1) == LISTA_CANCELAR, "Esc cancela");
    l.pagina = LISTA_FALLO;
    l.n_detalle = 14;
    for (int i = 0; i < 14; i++) memset(l.detalle[i], 'W', sizeof l.detalle[i] - 1);
    char largo[600];
    memset(largo, 'M', sizeof largo - 1);
    largo[sizeof largo - 1] = 0;
    lista_mensaje(&l, 1, largo);
    dibujar(&l);
    CHECK(pulsar(&l, MI_ACEPTAR, 1) == LISTA_NADA && l.pagina == LISTA_VERSIONES && !l.mensaje[0], "tras un fallo, vuelve a donde estaba");
    lista_mensaje(&l, 1, largo);
    dibujar(&l);

    /* atrás lleva a los juegos, luego a «Salir» y luego sale */
    CHECK(pulsar(&l, MI_IZQ, 1) == LISTA_NADA && l.pagina == LISTA_JUEGOS && lista_juego(&l) == 0, "izquierda vuelve");
    CHECK(pulsar(&l, MI_ATRAS, 1) == LISTA_NADA && lista_juego(&l) == -1 && dibujar(&l) > 500, "Esc va a Salir");
    CHECK(pulsar(&l, MI_DER, 1) == LISTA_NADA && l.pagina == LISTA_JUEGOS, "Salir no tiene versiones");
    CHECK(pulsar(&l, MI_ATRAS, 1) == LISTA_SALIR && pulsar(&l, MI_ACEPTAR, 1) == LISTA_SALIR, "y sale");

    /* las carpetas */
    CHECK(pulsar(&l, MI_ARR, 1) == LISTA_NADA && pulsar(&l, MI_ACEPTAR, 1) == LISTA_NADA && l.pagina == LISTA_CARPETAS, "las carpetas");
    CHECK(lista_juego(&l) == -1 && dibujar(&l) > 500, "se ven");
    CHECK(pulsar(&l, MI_ACEPTAR, 1) == LISTA_QUITAR && l.sel[LISTA_CARPETAS] == 0, "Enter quita la primera");
    pulsar(&l, MI_ABA, 1);
    CHECK(pulsar(&l, MI_ACEPTAR, 1) == LISTA_QUITAR && l.sel[LISTA_CARPETAS] == 1, "o la segunda");
    pulsar(&l, MI_ABA, 1);
    CHECK(pulsar(&l, MI_ACEPTAR, 1) == LISTA_AGREGAR, "agregar");
    pulsar(&l, MI_ABA, 1);
    carpetas_quitar(roms, 0);
    dibujar(&l);                        /* la elegida ya no existe: hay una fila menos */
    CHECK(pulsar(&l, MI_ACEPTAR, 1) == LISTA_NADA && l.pagina == LISTA_JUEGOS, "volver");
    lista_libre(&l);
    catalogo_libre(&c);
}

int main(void)
{
    json();
    catalogo();
    carpetas();
    lista();
    printf("%d comprobaciones, %d fallos\n", total, fallos);
    return fallos != 0;
}
