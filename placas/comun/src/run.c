/*
 * El programa que corre un juego sin ventana. Ver run.h.
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "run.h"

#include CPU_HEADER
#include "metrica.h"
#include "oraculo.h"
#include "png.h"

typedef struct PLACA Placa;

int run_modo = RUN_INTERP;

static Placa g, g2;             /* varios MB: no caben en la pila. g2 es la del código recompilado con --mode validate */
static RunOpciones op;
static const ArcadeSet *fila;           /* la del set en la tabla del juego; con --imagen, la del padre */
static const ArcadeMaquina *maquina;    /* la suya */

/* --- Opciones --- */

static const char *modo, *volcado, *binarios, *traza, *ram_final, *estado_cargar, *estado_guardar, *medida_irq;
static const char *medida_wd, *nvram_entra, *nvram_sale;
static long frames = -1, seed = 1, muestras, cada = 250, jugadores = 1, vigilada = -1;
static int sin_entrada, pila, describir, ayuda;
static int comprobar, todos;
static long instrucciones;
static const char *volcar, *lecturas;
static const char *partida, *ajeno, *dips;

static const RunOpcion COMUNES[] = {
    { "--set", RUN_TEXTO, &op.set, 0, "NOMBRE", "el set (por omisión, el padre)" },
    { "--imagen", RUN_TEXTO, &op.imagen, 0, "ARCHIVO", "una imagen cruda del programa del " CPU_NOMBRE " en vez de CARPETA" },
    { "--programa", RUN_TEXTO, &ajeno, 0, "ARCHIVO", "ese programa del " CPU_NOMBRE " en lugar del que trae el set, con sus gráficos y su sonido, "
                                                     "como placas/comun/mame/programa.lua" },
    { "--mode", RUN_TEXTO, &modo, 0, "MODO", "interp (el intérprete, por omisión), recomp (el código recompilado, con su métrica) o "
                                             "validate (los dos, comparados fotograma a fotograma)" },
    { "--frames", RUN_NUM, &frames, 0, "N", "hasta qué fotograma corre" },
    { "--seed", RUN_NUM, &seed, 0, "S", "cambia la entrada de prueba (la que se compara con MAME es la 1)" },
    { "--sin-entrada", RUN_SI, &sin_entrada, 1, NULL, "no toca los mandos" },
    { "--jugadores", RUN_NUM, &jugadores, 0, "N", "cuántos juegan" },
    { "--trace", RUN_TEXTO, &traza, 0, "ARCHIVO", "las instrucciones de la ROM que corrió el intérprete, para el recompilador" },
    { "--dump-frames", RUN_TEXTO, &volcado, 0, "ARCHIVO", "el volcado del oráculo (docs/ORACULO.md)" },
    { "--dump-samples", RUN_NUM, &muestras, 0, "N", "lo corta tras N entradas a la IRQ" },
    { "--binarios", RUN_TEXTO, &binarios, 0, "CARPETA", "además del volcado, sus regiones enteras en cada muestra" },
    { "--png", RUN_TEXTO, &op.png, 0, "CARPETA", "una captura cada 250 fotogramas: cuadro_<k + 1>.png, la del fotograma k" },
    { "--cada", RUN_NUM, &cada, 0, "N", "una captura cada N fotogramas" },
    { "--wav", RUN_TEXTO, &op.wav, 0, "ARCHIVO", "el audio: estéreo de 16 bits, para compararlo con el de `mame -wavwrite`" },
    { "--ram-final", RUN_TEXTO, &ram_final, 0, "ARCHIVO", "la RAM de trabajo al terminar" },
    { "--anotar-ram", RUN_HEX, &vigilada, 0, "DIR", "avisa cuando cambia ese byte de la RAM de trabajo" },
    { "--estado-cargar", RUN_TEXTO, &estado_cargar, 0, "ARCHIVO", "sigue desde un estado guardado, en su fotograma" },
    { "--estado-guardar", RUN_TEXTO, &estado_guardar, 0, "ARCHIVO", "guarda el estado al terminar" },
    { "--medir-irq", RUN_TEXTO, &medida_irq, 0, "ARCHIVO", "el ciclo y el PC de cada IRQ que atiende el " CPU_NOMBRE },
    { "--pila", RUN_SI, &pila, 1, NULL, "dice por dónde anduvieron las pilas del " CPU_NOMBRE },
    { "--describir", RUN_SI, &describir, 1, NULL, "la máquina y sus sets, y nada más: no pide las ROM" },
    { "--ayuda", RUN_SI, &ayuda, 1, NULL, "esto" },
    { "--comprobar", RUN_SI, &comprobar, 1, NULL, "comprueba las ROM del set (tamaño, CRC-32 y SHA-1) sin correr el juego" },
    { "--todos", RUN_SI, &todos, 1, NULL, "con --comprobar, todos los sets" },
    { "--instrucciones", RUN_NUM, &instrucciones, 0, "N", "con --comprobar, corre N instrucciones del " CPU_NOMBRE " desde el reset, sin IRQ" },
    { "--volcar", RUN_TEXTO, &volcar, 0, "PREFIJO", "con --comprobar, PREFIJO.rom (el programa como lo ve el " CPU_NOMBRE ") y "
                                                    "PREFIJO.<región>, como mame/volcar_programa.lua" },
    { "--leer", RUN_TEXTO, &lecturas, 0, "DIR,DIR...", "con --comprobar, lee esas direcciones por el bus, como volcar_programa.lua" },
};
static const RunOpcion DE_WATCHDOG[] = {
    { "--medir-watchdog", RUN_TEXTO, &medida_wd, 0, "ARCHIVO", "el ciclo y el PC de cada toque al perro guardián" },
};
static const RunOpcion DE_NVRAM[] = {
    { "--nvram", RUN_TEXTO, &nvram_entra, 0, "ARCHIVO", "enciende con esta EEPROM en vez de la de fábrica" },
    { "--nvram-salida", RUN_TEXTO, &nvram_sale, 0, "ARCHIVO", "la EEPROM al terminar" },
};
static const RunOpcion DE_PARTIDA[] = {
    { "--partida", RUN_TEXTO, &partida, 0, "ARCHIVO", "una partida grabada: una letra cada 8 fotogramas, para la entrada que la usa" },
};
static const RunOpcion DE_DIP[] = {
    { "--dip", RUN_TEXTO, &dips, 0, "BANCO:MM:VV,...", "pone esos bits de un banco de interruptores (la máscara y los bits, en hexadecimal)" },
};
enum { GRUPOS = 6 };

/* Las opciones que tiene este programa, por grupos: cuántas hay en el grupo i */
static int grupo(int i, const RunOpcion **t)
{
    switch (i) {
    case 0: *t = COMUNES; return ROM_N(COMUNES);
    case 1: {
        const ArcadeMaquina *m = run_placa.sets->sets[0].maquina;
        *t = DE_WATCHDOG;
        return m->perro_ms || m->perro_cuadros || m->perro_ciclos ? ROM_N(DE_WATCHDOG) : 0;
    }
    case 2: *t = DE_NVRAM; return run_placa.nvram ? ROM_N(DE_NVRAM) : 0;
    case 3: *t = DE_PARTIDA; return run_placa.letras ? ROM_N(DE_PARTIDA) : 0;
    case 4: *t = DE_DIP; return run_placa.interruptor && run_placa.sets->n_bancos ? ROM_N(DE_DIP) : 0;
    default: *t = run_placa.opciones; return run_placa.n_opciones;
    }
}

static const char *programa(void)
{
    static char nombre[64];
    if (run_placa.programa) return run_placa.programa;
    snprintf(nombre, sizeof nombre, "%srun", run_placa.sets->id);
    return nombre;
}

/* Algo salió mal: 1 */
static int falla(const char *formato, ...)
{
    va_list v;
    va_start(v, formato);
    fprintf(stderr, "FALLA: ");
    vfprintf(stderr, formato, v);
    fputc('\n', stderr);
    va_end(v);
    return 1;
}

/* Se usó mal: 2 */
static int uso(const char *formato, ...)
{
    if (formato) {
        va_list v;
        va_start(v, formato);
        vfprintf(stderr, formato, v);
        fputc('\n', stderr);
        va_end(v);
    }
    fprintf(stderr, "uso: %s CARPETA [opciones]   (%s --ayuda las dice todas)\n", programa(), programa());
    return 2;
}

static void linea_de_ayuda(const char *nombre, const char *dato, const char *texto)
{
    char o[64];
    snprintf(o, sizeof o, "%s%s%s", nombre, dato ? " " : "", dato ? dato : "");
    printf("  %-26s %s\n", o, texto);
}

static int imprimir_ayuda(void)
{
    printf("uso: %s CARPETA [opciones]\n     %s --imagen ARCHIVO [opciones]\n\n"
           "CARPETA es la del set padre (%s); los clones, en CARPETA/<clon>/.\n\n", programa(), programa(), run_placa.sets->id);
    for (int i = 0; i < GRUPOS; i++) {
        const RunOpcion *t;
        for (int j = 0, n = grupo(i, &t); j < n; j++) linea_de_ayuda(t[j].nombre, t[j].dato, t[j].ayuda);
    }
    printf("\nLa entrada de prueba, si no se dice otra: %s. Las otras:\n", run_placa.entradas[0].ayuda);
    for (int i = 1; i < run_placa.n_entradas; i++) linea_de_ayuda(run_placa.entradas[i].opcion, NULL, run_placa.entradas[i].ayuda);
    return 0;
}

/* Lee la opción argv[*i] y su dato: 1 si es de esas, 0 si no y -1 si está mal */
static int leer_opcion(const RunOpcion *t, int n, int argc, char **argv, int *i)
{
    for (int j = 0; j < n; j++) {
        if (strcmp(argv[*i], t[j].nombre)) continue;
        if (t[j].tipo == RUN_SI) {
            *(int *)t[j].valor = t[j].si;
            return 1;
        }
        if (*i + 1 >= argc) {
            fprintf(stderr, "a %s le falta su dato: %s\n", t[j].nombre, t[j].dato);
            return -1;
        }
        const char *v = argv[++*i];
        if (t[j].tipo == RUN_TEXTO) {
            *(const char **)t[j].valor = v;
            return 1;
        }
        char *fin;
        *(long *)t[j].valor = strtol(v, &fin, t[j].tipo == RUN_HEX ? 16 : 10);
        if (fin != v && !*fin) return 1;
        fprintf(stderr, "%s: «%s» no es un número\n", t[j].nombre, v);
        return -1;
    }
    return 0;
}

/* Lee la línea de comandos y la comprueba. 0 si va bien; si no, el código de salida */
static int leer_argumentos(int argc, char **argv, const RunEntrada **cual)
{
    for (int i = 1; i < argc; i++) {
        int r = 0;
        for (int j = 0; j < GRUPOS && !r; j++) {
            const RunOpcion *t;
            const int n = grupo(j, &t);
            r = leer_opcion(t, n, argc, argv, &i);
        }
        if (r < 0) return uso(NULL);
        if (r) continue;
        const RunEntrada *e = NULL;
        for (int j = 1; j < run_placa.n_entradas; j++)
            if (!strcmp(argv[i], run_placa.entradas[j].opcion)) e = &run_placa.entradas[j];
        if (e) {
            if (*cual != run_placa.entradas) return uso("%s y %s son dos entradas distintas", (*cual)->opcion, e->opcion);
            *cual = e;
        } else if (argv[i][0] == '-') return uso("opción desconocida: %s", argv[i]);
        else if (op.carpeta) return uso("argumento de más: %s", argv[i]);
        else op.carpeta = argv[i];
    }
    if (ayuda || describir) return 0;
    if ((!op.carpeta) == (!op.imagen)) return uso("falta la CARPETA de las ROM, o --imagen en su lugar");
    if (!comprobar && (todos || instrucciones || volcar || lecturas))
        return uso("--todos, --instrucciones, --volcar y --leer van con --comprobar");
    if (comprobar) {
        if (op.imagen) return uso("--comprobar es para las ROM de un set: no va con --imagen");
        if (todos && (op.set || volcar)) return uso("--todos no va con --set ni con --volcar");
        if (lecturas && lecturas[strspn(lecturas, "0123456789abcdefABCDEF,")])
            return uso("--leer es una lista de direcciones hexadecimales con comas");
        return instrucciones < 0 ? uso("--instrucciones cuenta desde 0") : 0;
    }

    if (modo) {
        if (!strcmp(modo, "interp")) run_modo = RUN_INTERP;
        else if (!strcmp(modo, "recomp")) run_modo = RUN_RECOMP;
        else if (!strcmp(modo, "validate")) run_modo = RUN_VALIDATE;
        else return uso("--mode es interp, recomp o validate");
    }
    if (!op.set) op.set = op.imagen ? "imagen" : run_placa.sets->id;
    fila = arcade_set(run_placa.sets, op.set, NULL, 0);
    if (!fila) fila = &run_placa.sets->sets[0];         /* una imagen, o un nombre que el cargador rechaza */
    maquina = fila->maquina;
    if (muestras < 0 || cada < 1 || frames == 0 || frames < -1) return uso("--frames, --dump-samples y --cada cuentan desde 1");
    if (frames < 0) {
        frames = run_placa.frames;
        if (muestras && 4 * muestras + 1000 > frames) frames = 4 * muestras + 1000;     /* al arrancar hay fotogramas sin IRQ */
    }
    if (jugadores < 1 || jugadores > fila->jugadores) return uso("--jugadores va de 1 a %d en %s", fila->jugadores, op.set);
    if (jugadores > 1 && !(*cual)->varios) return uso("la entrada de la ficha es de un jugador: --jugadores necesita otra");
    if (sin_entrada && *cual != run_placa.entradas) return uso("--sin-entrada y %s se contradicen", (*cual)->opcion);
    op.seed = (unsigned)seed;
    op.jugadores = (int)jugadores;

    if (binarios && !volcado) return uso("--binarios va con --dump-frames");
    if (ajeno && (op.imagen || run_modo != RUN_INTERP)) return uso("--programa es del intérprete (--mode interp) y no va con --imagen");
    if (run_modo != RUN_INTERP && (traza || pila)) return uso("--trace y --pila son del intérprete (--mode interp)");
    if (run_modo == RUN_VALIDATE && (volcado || medida_irq || medida_wd || op.wav || op.png))
        return uso("--mode validate corre dos placas: el volcado, las medidas, --wav y --png van con interp y recomp por separado");
    if (op.png && op.imagen) return uso("--png necesita los gráficos de un set: no va con --imagen");
    if (vigilada >= 0 && (vigilada < (long)run_placa.ram_base || vigilada >= (long)(run_placa.ram_base + sizeof g.ram)))
        return uso("--anotar-ram va de %06X a %06X", (unsigned)run_placa.ram_base,
                   (unsigned)(run_placa.ram_base + sizeof g.ram - 1));
    const char *mal = run_placa.revisar ? run_placa.revisar(&op) : NULL;
    if (mal) return uso("%s", mal);

    if (run_modo == RUN_INTERP) return 0;
    if (!run_placa.set_recomp)
        return falla("este %s no trae el código recompilado (se compila con -DARCADE_ROMS=...)", programa());
    /* Con --mode validate se deja: el código de otro set se separa del intérprete y lo dice */
    if (run_modo == RUN_RECOMP && !op.imagen && strcmp(op.set, run_placa.set_recomp))
        return falla("este %s lleva el código recompilado de %s, no el de %s", programa(), run_placa.set_recomp, op.set);
    return 0;
}

/* --- Archivos --- */

static int guardar(const char *ruta, const void *datos, size_t n)
{
    FILE *f = fopen(ruta, "wb");
    int mal = !f || fwrite(datos, 1, n, f) != n;
    if (f) mal |= fclose(f) != 0;
    return mal ? falla("no se pudo escribir %s", ruta) : 0;
}

static uint8_t letras[16384];
static long n_letras;

int run_letra(long k) { return k / RUN_LETRA < n_letras ? letras[k / RUN_LETRA] : -1; }

static int leer_partida(void)
{
    FILE *f = fopen(partida, "rb");
    if (!f) return falla("no se pudo abrir %s", partida);
    int c;
    for (n_letras = 0; (c = fgetc(f)) != EOF;) {
        if (c == ' ' || c == '\n' || c == '\r') continue;
        const char *l = c ? strchr(run_placa.letras, c) : NULL;
        if (!l || n_letras == (long)sizeof letras) break;
        letras[n_letras++] = (uint8_t)(l - run_placa.letras);
    }
    fclose(f);
    if (c == EOF) return 0;
    if (n_letras == (long)sizeof letras) return falla("%s tiene más de %ld letras", partida, n_letras);
    return falla("%s: la letra %ld no es una de «%s»", partida, n_letras + 1, run_placa.letras);
}

static int leer_nvram(uint8_t *nvram)
{
    FILE *f = fopen(nvram_entra, "rb");
    if (!f) return falla("no se pudo abrir %s", nvram_entra);
    const size_t n = fread(nvram, 1, run_placa.nvram_tam, f);
    const int sobra = fgetc(f) != EOF;
    fclose(f);
    if (n != run_placa.nvram_tam)
        return falla("no se pudieron leer %u bytes de %s", (unsigned)run_placa.nvram_tam, nvram_entra);
    return sobra ? falla("%s tiene más de %u bytes", nvram_entra, (unsigned)run_placa.nvram_tam) : 0;
}

#ifdef CPU_TRAZA_RAM
/* Las rutinas que el programa arma en la RAM de trabajo y ejecuta ahí: por dónde se entra (el PC entero, de 32 bits) y los bytes que corrieron,
 * como estaban entonces */
#define RUTINAS_RAM 32
#define RUTINA_CERCA 64         /* bytes hasta los que un salto hacia delante sigue en la misma rutina */

static struct { uint32_t ini, largo; uint8_t bytes[4096]; } rutina[RUTINAS_RAM];
static int n_rutinas;

static void anotar_ram(struct PLACA *p, uint32_t pc)
{
    const uint32_t en_ram = (pc & 0xFFFFFFu) - run_placa.ram_base;
    if (en_ram >= sizeof p->ram - 1) return;
    const uint32_t fin = pc + cpu_largo((unsigned)p->ram[en_ram] << 8 | p->ram[en_ram + 1]);
    int i = 0;
    while (i < n_rutinas && pc - rutina[i].ini >= rutina[i].largo + RUTINA_CERCA) i++;
    if (i == RUTINAS_RAM) return;
    if (i == n_rutinas) {
        rutina[i].ini = pc;
        n_rutinas++;
    }
    for (uint32_t *largo = &rutina[i].largo; rutina[i].ini + *largo < fin && *largo < sizeof rutina[i].bytes; ++*largo)
        rutina[i].bytes[*largo] = p->ram[(rutina[i].ini + *largo - run_placa.ram_base) % sizeof p->ram];
}
#endif

/* La traza del intérprete: una línea «BB:DDDDDD» por instrucción de la ROM que corrió (BB, la ventana de 512 KB) y una «RAM DDDDDDDD
 * bytes» por rutina de la RAM */
static int guardar_traza(const u32 *t)
{
    FILE *f = fopen(traza, "wb");
    if (!f) return falla("no se pudo crear %s", traza);
    size_t n = 0;
    for (size_t i = 0; i < sizeof g.rom / CPU_INS_MIN; i++)
        if (t[i]) {
            const uint32_t pc = t[i] & 0x7FFFFFFFu;
            fprintf(f, "%02X:%06X\n", (unsigned)(pc >> 19), (unsigned)pc);
            n++;
        }
#ifdef CPU_TRAZA_RAM
    for (int i = 0; i < n_rutinas; i++) {
        fprintf(f, "RAM %08X ", (unsigned)rutina[i].ini);
        for (uint32_t k = 0; k < rutina[i].largo; k++) fprintf(f, "%02X", rutina[i].bytes[k]);
        fputc('\n', f);
    }
#endif
    if (fclose(f)) return falla("no se pudo escribir %s", traza);
    printf("traza: %zu instrucciones de la ROM en %s\n", n, traza);
    return 0;
}

/* --- El audio: WAV estéreo de 16 bits --- */

static FILE *wav;
static uint32_t wav_muestras;

static void le32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

/* La cabecera, con las muestras que haya hasta ahora. 0 si va bien */
static int wav_cabecera(void)
{
    uint8_t h[44];
    memcpy(h, "RIFF\0\0\0\0WAVEfmt \x10\0\0\0\x01\0\x02\0", 24);
    le32(h + 4, 36u + wav_muestras * 4u);
    le32(h + 24, (uint32_t)maquina->audio_hz);
    le32(h + 28, (uint32_t)maquina->audio_hz * 4u);
    memcpy(h + 32, "\x04\0\x10\0data", 8);
    le32(h + 40, wav_muestras * 4u);
    return fseek(wav, 0, SEEK_SET) || fwrite(h, 1, sizeof h, wav) != sizeof h;
}

/* Saca de la placa lo que sonó y, con `escribir`, lo pasa al archivo */
static void wav_vaciar(Placa *p, int escribir)
{
    int16_t m[2 * 1024];
    size_t n;
    while (wav && (n = run_placa.audio(p, m, 1024)) > 0) {
        if (!escribir) continue;
        uint8_t b[4 * 1024];
        for (size_t i = 0; i < 2 * n; i++) {
            b[2 * i] = (uint8_t)m[i];
            b[2 * i + 1] = (uint8_t)((uint16_t)m[i] >> 8);
        }
        fwrite(b, 4, n, wav);
        wav_muestras += (uint32_t)n;
    }
}

static int wav_cerrar(void)
{
    if (!wav) return 0;
    int mal = wav_cabecera();
    mal |= ferror(wav) != 0;
    mal |= fclose(wav) != 0;
    wav = NULL;
    if (mal) return falla("no se pudo escribir %s", op.wav);
    printf("audio: %u muestras (%.2f s) en %s\n", (unsigned)wav_muestras, (double)wav_muestras / maquina->audio_hz, op.wav);
    return 0;
}

/* --- Las medidas --- */

static FILE *f_irq, *f_wd;
static long n_irq, n_wd;

static void anotar_irq(const Placa *p, int nivel, uint32_t pc)
{
    const unsigned niveles = arcade_niveles_irq(maquina);
    if (!f_irq || !(niveles >> nivel & 1u)) return;
    fprintf(f_irq, "%ld ", ++n_irq);
    if (niveles & (niveles - 1u)) fprintf(f_irq, "%d ", nivel);
    fprintf(f_irq, "%llu %06X\n", (unsigned long long)p->cyc, (unsigned)(pc & 0xFFFFFFu));
}

static void anotar_al_atender(Placa *p, int nivel) { anotar_irq(p, nivel, cpu_pc_interrumpido(p)); }

void run_vector(Placa *p, int nivel) { anotar_irq(p, nivel, cpu_pc_apilado(p, p->ram, run_placa.ram_base, sizeof p->ram)); }

static void anotar_watchdog(Placa *p)
{
    if (f_wd) fprintf(f_wd, "%ld %llu %06X\n", ++n_wd, (unsigned long long)p->cyc, (unsigned)cpu_pc(p));
}

/* Abre los archivos de las medidas y pone los ganchos. 0 si va bien */
static int medir(void)
{
    if (medida_irq) {
        f_irq = fopen(medida_irq, "wb");
        if (!f_irq) return falla("no se pudo crear %s", medida_irq);
        if (run_placa.medir_irq) run_placa.medir_irq(&g);
        else g.plan.fijo.al_atender = anotar_al_atender;
    }
    if (medida_wd) {
        f_wd = fopen(medida_wd, "wb");
        if (!f_wd) return falla("no se pudo crear %s", medida_wd);
        g.plan.fijo.al_tocar_perro = anotar_watchdog;
    }
    return 0;
}

/* Hasta dónde llegaron las pilas dentro de la RAM */
static uint32_t pila_min[CPU_PILAS], pila_max[CPU_PILAS];

static int despues_con_pila(Placa *p)
{
    int s;
    const uint32_t sp = cpu_pila(p, &s);
    if (sp - run_placa.ram_base <= sizeof p->ram) {
        if (sp < pila_min[s]) pila_min[s] = sp;
        if (sp > pila_max[s]) pila_max[s] = sp;
    }
    return plan_despues(p);
}

/* --- Correr --- */

/* Lo que tiene que ser igual en las dos corridas, fotograma a fotograma. NULL si lo es; si no, qué difiere */
static const char *comparar(const Placa *a, const Placa *b)
{
    if (a->cyc != b->cyc) return "ciclos";
    const char *d = cpu_comparar(a, b);
    if (d) return d;
    if (memcmp(a->ram, b->ram, sizeof a->ram)) return "RAM de trabajo";
    d = plan_comparar(a, b);
    if (!d) d = run_placa.comparar(a, b);
    if (d) return d;
    if (a->cuadros != b->cuadros) return "fotogramas";
    return a->unmapped != b->unmapped || a->ult_sin_dispositivo != b->ult_sin_dispositivo ? "accesos sin dispositivo" : NULL;
}

/* La métrica y el criterio de G3 (docs/ALTA-JUEGO.md): ninguna instrucción de la CPU fuera del código recompilado */
static int criterio_g3(const Placa *p)
{
    metrica_imprimir(&metrica, p->cyc);
    metrica_imprimir_motivos(&metrica);
    const int ok = metrica.ins_int == 0;
    printf("criterio de G3 (0 instrucciones interpretadas fuera del código generado): %s (%llu interpretadas, %llu nativas)\n",
           ok ? "OK" : "PENDIENTE", metrica.ins_int, metrica.ins_nat);
    if (metrica.motivo[MOTIVO_FALTA]) printf("primer código que falta: $%06lX\n", metrica.falta_pc);
    return ok;
}

/* La línea común y las excepciones que no se esperan. Cuántas hubo */
static unsigned long resumen(long k)
{
    char registros[80];
    cpu_decir(&g, registros, sizeof registros);
    printf("%s: %ld fotogramas, %llu ciclos del " CPU_NOMBRE ", %s, accesos sin dispositivo: %lu (último %06X)\n", op.set, k,
           (unsigned long long)g.cyc, registros, (unsigned long)g.unmapped, (unsigned)g.ult_sin_dispositivo);
    const unsigned long raras = cpu_excepciones_raras(&g, op.set, arcade_niveles_irq(maquina));
    run_placa.resumen(&g, op.set);
    if (pila) cpu_decir_pilas(op.set, pila_min, pila_max);
    return raras;
}

/* Las entradas del fotograma k, si no las adelantó ya una lectura que cruzó el fin del anterior (plan_mandos) */
static const RunEntrada *entrada;
static long siguiente;
static void adelantar(Placa *p) { entrada->poner(p, siguiente, &op); }

static void preparar(Placa *p, long k)
{
    if (!sin_entrada) {
        if (!p->plan.cruzado) entrada->poner(p, k, &op);
        siguiente = k + 1;
        p->plan.fijo.al_cruzar = adelantar;
    }
    if (run_placa.antes) run_placa.antes(p, k);
}

/* Los interruptores de --dip. Encender la placa no los mueve, así que valen puestos después. 0 si va bien */
static int poner_dips(Placa *p)
{
    uint8_t banco[ARCADE_BANCOS] = { 0 };
    const char *fin = dips;
    for (int i = 0; i < run_placa.sets->n_bancos; i++) banco[i] = *run_placa.interruptor(p, i);
    for (const char *t = dips; *fin; t = fin + 1)
        if (arcade_dip_leer(run_placa.sets, t, banco, &fin) || (*fin && *fin != ',')) return falla("--dip no entiende «%s»", t);
    for (int i = 0; i < run_placa.sets->n_bancos; i++) *run_placa.interruptor(p, i) = banco[i];
    return 0;
}

/* Carga una de las dos placas, con el estado de --estado-cargar. 0 si va bien */
static int cargar(Placa *p, const uint8_t *nvram)
{
    char err[1200] = "";
    if (run_placa.cargar(p, &op, nvram, err, sizeof err)) return falla("%s", err);
    if (ajeno) {
        const RomRegion rom = { p->rom, sizeof p->rom };
        if (roms_imagen(ajeno, rom.tam, &rom, 1, err, sizeof err)) return falla("%s", err);
        plan_encender(p, maquina);      /* otra vez: el 68000 saca del programa su primer PC */
    }
    if (dips && poner_dips(p)) return 1;
    if (!estado_cargar) return 0;
    EstadoPlaca e;
    run_placa.estado(p, &e);
    if (estado_placa_cargar(&e, estado_cargar, err, sizeof err)) return falla("%s", err);
    return 0;
}

/* --- Comprobar las ROM (--comprobar) --- */

static int volcar_region(const char *nombre, const void *datos, size_t tam)
{
    char ruta[1200];
    snprintf(ruta, sizeof ruta, "%s.%s", volcar, nombre);
    return guardar(ruta, datos, tam);
}

/* Las lecturas de --leer: una palabra y un byte por dirección, con el formato de placas/comun/mame/volcar_programa.lua */
static void leer_direcciones(void)
{
    for (const char *p = lecturas; p; p = strchr(p, ',') ? strchr(p, ',') + 1 : NULL) {
        const uint32_t a = (uint32_t)strtoul(p, NULL, 16) & 0xFFFFFFu;
        const unsigned palabra = cpu_leer16(&g, a), byte = cpu_leer8(&g, a);
        printf("leer %06x 16=%04x 8=%02x\n", (unsigned)a, palabra, byte);
    }
}

/* Un set: 0 si sus ROM son las de MAME y, con --instrucciones, la CPU las corre sin detenerse ni dar excepciones */
static int comprobar_set(const char *set)
{
    char err[1200] = "", registros[80];
    op.set = set;
    if (run_placa.cargar(&g, &op, NULL, err, sizeof err) || (run_placa.video && run_placa.video(&g, &op, err, sizeof err))) {
        printf("%s: FALLA: %s\n", set, err);
        return 1;
    }
    const ArcadeSet *s = arcade_set(run_placa.sets, set, NULL, 0);
    cpu_decir_reset(&g, registros, sizeof registros);
    printf("%s: %d archivos correctos (tamaño, CRC-32 y SHA-1); el " CPU_NOMBRE " arranca en %s\n", set,
           roms_archivos(run_placa.sets, s), registros);
    if (s->sin_volcado) printf("%s: le faltan %d ROM que MAME no tiene volcadas\n", set, s->sin_volcado);

    int mal = 0;
    if (instrucciones) {
        long hechas = 0;
        for (; hechas < instrucciones && !cpu_detenida(&g); hechas++) cpu_paso(&g);
        printf("%s: %ld instrucciones: PC=%06X detenido=%d, accesos sin dispositivo: %lu (último %06X)\n", set, hechas,
               (unsigned)cpu_pc(&g), cpu_detenida(&g), (unsigned long)g.unmapped, (unsigned)g.ult_sin_dispositivo);
        mal = cpu_excepciones_raras(&g, set, 0) || cpu_detenida(&g);
    }
    if (volcar) {
        mal |= volcar_region("rom", g.rom, sizeof g.rom);
        for (int i = 0; i < run_placa.n_regiones; i++) {
            const RunRegion *r = &run_placa.regiones[i];
            mal |= volcar_region(r->nombre, (const uint8_t *)&g + r->desde, r->tam);
        }
    }
    leer_direcciones();
    return mal;
}

static int comprobar_roms(void)
{
    const char *mapa = cpu_mapa_error();
    if (mapa) {
        printf("%s: FALLA: en el mapa del " CPU_NOMBRE ", %s\n", run_placa.sets->id, mapa);
        return 1;
    }
    if (!todos) return comprobar_set(op.set ? op.set : run_placa.sets->id);
    int mal = 0;
    for (int i = 0; i < run_placa.sets->n; i++) mal += comprobar_set(run_placa.sets->sets[i].set);
    printf("%d de %d sets correctos\n", run_placa.sets->n - mal, run_placa.sets->n);
    return mal != 0;
}

int main(int argc, char **argv)
{
    entrada = run_placa.entradas;
    const int mal = leer_argumentos(argc, argv, &entrada);
    if (mal) return mal;
    if (ayuda) return imprimir_ayuda();
    if (describir) {
        arcade_describir(run_placa.sets, stdout);
        return 0;
    }
    if (comprobar) return comprobar_roms();

    char err[1200] = "";
    uint8_t *nvram = NULL;
    if (partida && leer_partida()) return 1;
    if (nvram_entra) {
        nvram = malloc(run_placa.nvram_tam);
        if (!nvram) return falla("sin memoria");
        if (leer_nvram(nvram)) return 1;
    }
    if (cargar(&g, nvram) || (run_modo == RUN_VALIDATE && cargar(&g2, nvram))) return 1;
    if (op.png && run_placa.video && run_placa.video(&g, &op, err, sizeof err)) return falla("%s", err);
    if (volcado && run_placa.oraculo(&g, volcado, op.set, (uint64_t)muestras)) return falla("no se pudo crear %s", volcado);
    oraculo_binarios(binarios);
    if (medir()) return 1;
    if (op.wav) {
        wav = fopen(op.wav, "wb");
        if (!wav || wav_cabecera()) return falla("no se pudo crear %s", op.wav);
        wav_vaciar(&g, 0);              /* empieza aquí: lo que el estado traiga sin leer ya sonó */
    }
    u32 *t = NULL;
    if (traza) {
        t = calloc(sizeof g.rom / CPU_INS_MIN, sizeof *t);
        if (!t) return falla("sin memoria");
        g.trace = t;
#ifdef CPU_TRAZA_RAM
        CPU_TRAZA_RAM = anotar_ram;
#endif
    }
    if (run_modo != RUN_INTERP) metrica_reiniciar(run_modo == RUN_VALIDATE ? &g2 : &g);

    const long desde = (long)g.cuadros;         /* 0, o el fotograma en que se guardó el estado */
    int byte = -1, bien = 1;
    long k;
    for (int i = 0; i < CPU_PILAS; i++) pila_min[i] = 0xFFFFFFFFu;
    for (k = desde; k < frames && !cpu_detenida(&g) && !(volcado && oraculo_hecho()); k++) {
        preparar(&g, k);
        if (run_modo == RUN_RECOMP) run_placa.cuadro_nativo(&g);
        else if (pila) {
            plan_cuadro_inicio(&g);
            cpu_correr(&g, despues_con_pila);
            g.cuadros++;
        } else plan_cuadro(&g);
        if (run_modo == RUN_VALIDATE) {
            preparar(&g2, k);
            run_placa.cuadro_nativo(&g2);
            const char *d = comparar(&g, &g2);
            if (d) {
                printf("DIFERENCIA en el fotograma %ld: %s (intérprete PC=%06X, recompilado PC=%06X)\n", k, d,
                       (unsigned)cpu_pc(&g), (unsigned)cpu_pc(&g2));
                return 1;
            }
        }
        if (vigilada >= 0) {
            const int ahora = g.ram[(uint32_t)vigilada - run_placa.ram_base];
            if (byte >= 0 && ahora != byte)
                printf("ram %06lx: fotograma %ld: %02x -> %02x\n", (unsigned long)vigilada, k, (unsigned)byte, (unsigned)ahora);
            byte = ahora;
        }
        if (op.png && (k + 1) % cada == 0) {
            const uint8_t *rgb = run_placa.dibujar(&g, k);
            char ruta[1200];
            snprintf(ruta, sizeof ruta, "%s/cuadro_%05ld.png", op.png, k + 1);
            if (rgb && png_escribir_rgb(ruta, rgb, maquina->ancho, maquina->alto)) bien = !falla("no se pudo escribir %s", ruta);
        }
        wav_vaciar(&g, 1);
    }

    /* Aunque algo no se pueda escribir, lo demás se escribe y el volcado se cierra con su pie */
    int fallos = 0;
    if (estado_guardar) {
        EstadoPlaca e;
        run_placa.estado(&g, &e);
        if (estado_placa_guardar(&e, estado_guardar, err, sizeof err)) fallos = falla("%s", err);
    } else if (run_placa.terminar && !(volcado && oraculo_hecho())) {
        run_placa.terminar(&g);
        wav_vaciar(&g, 1);
    }
    fallos |= wav_cerrar();
    oraculo_cerrar(g.cuadros);
    if (f_irq) fclose(f_irq);
    if (f_wd) fclose(f_wd);
    if (nvram_sale) {
        const uint8_t *nv = run_placa.nvram(&g);
        fallos |= nv ? guardar(nvram_sale, nv, run_placa.nvram_tam) : falla("el set %s no tiene EEPROM", op.set);
    }
    if (ram_final) fallos |= guardar(ram_final, g.ram, sizeof g.ram);
    if (t) fallos |= guardar_traza(t);
    if (fallos) return 1;

    if (resumen(k) || cpu_detenida(&g)) bien = 0;
    if (run_modo == RUN_VALIDATE)
        printf("%s: sin diferencias en %ld fotogramas entre el intérprete y el código recompilado: registros, memorias, chips y "
               "ciclos iguales\n", op.set, k - desde);
    if (run_modo != RUN_INTERP && !criterio_g3(run_modo == RUN_VALIDATE ? &g2 : &g)) bien = 0;
    return bien ? 0 : 1;
}
