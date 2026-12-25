/*
 * El driver de la ventana común sin SDL (../driver.c). Sin argumentos comprueba lo que no necesita ROM; con la carpeta de ROMs
 * juega: estados, instantáneas del rebobinado, opciones e intérprete contra código recompilado. Sale con 1 si algo falla.
 *
 *   test_driver [CARPETA_DE_ROMS]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../driver.c"

static int fallos, total;
#define CHECK(cond, que) do { total++; if (!(cond)) { fallos++; printf("FALLA (línea %d): %s\n", __LINE__, que); } } while (0)

static const ArcadeJuego *const j = &arcade_juego;

static uint32_t huella(const void *datos, size_t n, uint32_t h)
{
    const uint8_t *p = datos;
    for (size_t i = 0; i < n; i++) h = (h ^ p[i]) * 16777619u;
    return h;
}

/* Juega `cuadros` desde el número `desde`, con moneda, start y golpes a ratos; devuelve la huella de la imagen y el audio */
static uint32_t jugar(void *m, int desde, int cuadros)
{
    uint32_t h = 2166136261u;
    for (int f = desde; f < desde + cuadros; f++) {
        ArcadeEntradas e;
        int16_t trozo[2 * 1024];
        size_t n;
        memset(&e, 0, sizeof e);
        if (f >= 200 && f < 204) e.monedas = 1;
        if (f >= 260 && f < 264) e.jugador[0] = ARCADE_START;
        if (f > 400) e.jugador[0] = (uint16_t)((f / 40 % 2 ? ARCADE_DER : ARCADE_IZQ) | (f % 16 < 4 ? ARCADE_B1 : 0));
        j->cuadro(m, &e);
        while ((n = j->audio(m, trozo, 1024)) > 0) h = huella(trozo, n * 4, h);
        h = huella(j->imagen(m), (size_t)j->ancho_actual(m) * SCREEN_H * 4, h);
    }
    return h;
}

static void *abrir_bien(const char *roms, const char *set, int interprete)
{
    char err[600] = "";
    void *m = j->abrir(roms, set, interprete, err, sizeof err);
    if (!m) { printf("no se pudo abrir %s: %s\n", set, err); return NULL; }
    j->encender(m, NULL, 0);
    return m;
}

static void sin_roms(void)
{
    char err[600] = "";
    CHECK(!strcmp(j->sets->id, "simpsons") && !strcmp(j->set, "simpsons"), "quién es");
    CHECK(simpsons_maquina.ancho == 288 && simpsons_maquina.alto == 224, "imagen");
    CHECK(simpsons_maquina.audio_hz == (int)(SOUND_RATE + 0.5), "la frecuencia del audio es la que entrega la placa");
    CHECK(j->sets->n == romset_count(), "la tabla de sets y la de sus archivos tienen los mismos");
    for (int i = 0; i < romset_count(); i++)
        CHECK(arcade_set(j->sets, romset_get(i)->id, NULL, 0), "cada set que se puede cargar está en la tabla");
    CHECK(!strcmp(simpsons_titulo("simpsons2pj"), "The Simpsons (2 Players Japan)") && !strcmp(simpsons_titulo("x"), "x"),
          "el título de un set, o su nombre si no está");
    CHECK(!j->abrir("no-existe", "otro_juego", 0, err, sizeof err) && err[0], "un set desconocido no abre y dice por qué");
    err[0] = 0;
    CHECK(!j->abrir("no-existe", "simpsons", 1, err, sizeof err) && err[0], "sin ROM no abre y dice por qué");
}

static void con_roms(const char *roms)
{
    void *m = abrir_bien(roms, "simpsons", 0);
    CHECK(m != NULL, "abre el set principal");
    if (!m) return;
    CHECK(j->recompilado(m) == 1, "con el código recompilado");

    size_t tam = j->estado_tam(m), n;
    uint8_t *a = malloc(tam), *b = malloc(tam), *c = malloc(tam);
    uint32_t h0 = jugar(m, 0, 600);
    CHECK(!j->error(m), "600 cuadros sin fallos");

    /* un estado cargado sigue igual que la partida de la que salió */
    n = j->estado_guardar(m, a, tam);
    CHECK(n == tam, "guarda el estado");
    uint32_t h1 = jugar(m, 600, 120);
    char err[600] = "";
    CHECK(!j->estado_cargar(m, a, n, err, sizeof err), "lo carga");
    CHECK(jugar(m, 600, 120) == h1, "y juega lo mismo");
    CHECK(j->estado_cargar(m, a, n - 100, err, sizeof err) == 1 && err[0], "uno recortado no se carga");

    /* la instantánea del rebobinado no lleva la imagen, y tras correr los cuadros se llega al mismo estado */
    size_t foto = j->instantanea_guardar(m, b, tam);
    CHECK(foto > 0 && foto < tam / 4, "la instantánea es pequeña");
    uint32_t h2 = jugar(m, 720, 4);
    j->estado_guardar(m, a, tam);
    jugar(m, 724, 50);
    CHECK(!j->instantanea_cargar(m, b, foto), "carga la instantánea");
    CHECK(jugar(m, 720, 4) == h2, "misma imagen y sonido");
    j->estado_guardar(m, c, tam);
    CHECK(!memcmp(a, c, tam), "mismo estado, byte a byte");

    /* las opciones */
    const ArcadePagina *pagina;
    CHECK(j->paginas(m, &pagina) == 3 && !pagina[0].titulo && pagina[1].reinicia && !pagina[2].reinicia, "tres páginas");
    CHECK(pagina[1].n == SETTINGS_COUNT && !pagina[2].no_disponible, "ocho ajustes y mods en el set principal");
    j->poner(m, 0, 0, 1);
    CHECK(j->ancho_actual(m) == 384 && j->opcion(m, 0, 0) == 1, "imagen ancha");
    jugar(m, 724, 4);
    j->poner(m, 0, 0, 0);
    CHECK(j->ancho_actual(m) == 288, "y de vuelta");
    uint8_t nv[256], antes[256];
    CHECK(j->nv(m, antes, sizeof antes) == 128, "la EEPROM son 128 bytes");
    int dificultad = j->opcion(m, 1, 0);
    j->poner(m, 1, 0, (dificultad + 1) % 4);
    j->nv(m, nv, sizeof nv);
    CHECK(j->opcion(m, 1, 0) == (dificultad + 1) % 4 && memcmp(nv, antes, 128) && settings_checksum_ok(nv),
          "un ajuste va a la EEPROM con su suma");
    j->reiniciar(m);
    jugar(m, 0, 120);
    j->nv(m, antes, sizeof antes);
    CHECK(antes[0x6C] == nv[0x6C], "y sigue ahí tras reiniciar y arrancar");
    j->poner(m, 2, 0, 1);
    j->poner(m, 2, 2, 4);
    CHECK(j->opcion(m, 2, 0) == 1 && j->opcion(m, 2, 2) == 4 && g_mods == (MOD_LIVES | MOD_STAGE) && g_mod_stage == 5,
          "vidas infinitas y nivel 5");
    j->poner(m, 2, 0, 0);
    j->poner(m, 2, 2, 0);
    CHECK(g_mods == 0, "sin mods");
    CHECK(j->servicio(m) == 1 && j->servicio(m) == 0, "el interruptor de prueba va y viene");
    j->cerrar(m);

    /* el intérprete juega igual que el código recompilado */
    m = abrir_bien(roms, "simpsons", 1);
    CHECK(m && !j->recompilado(m), "abre con el intérprete");
    if (m) {
        CHECK(jugar(m, 0, 600) == h0, "600 cuadros idénticos a los del recompilado");
        j->cerrar(m);
    }

    /* las demás versiones: sin mods */
    if (kruntime_has_set("simpsons2p")) {
        m = abrir_bien(roms, "simpsons2p", 0);
        CHECK(m != NULL, "abre simpsons2p");
        if (m) {
            CHECK(j->paginas(m, &pagina) == 3 && pagina[2].no_disponible, "no admite mods");
            j->poner(m, 2, 0, 1);
            CHECK(g_mods == 0 && j->opcion(m, 2, 0) == 1, "la preferencia se recuerda pero no se aplica");
            jugar(m, 0, 60);
            CHECK(!j->error(m), "corre");
            j->cerrar(m);
        }
    }
    free(a);
    free(b);
    free(c);
}

int main(int argc, char **argv)
{
    sin_roms();
    if (argc > 1) con_roms(argv[1]);
    printf("test_driver: %d comprobaciones, %d fallos%s\n", total, fallos, argc > 1 ? "" : " (sin ROM)");
    return fallos != 0;
}
