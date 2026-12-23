/*
 * Lo propio de TMNT2 (Teenage Mutant Ninja Turtles: Turtles in Time, Konami 1991) dentro de la placa konami-tmnt2
 * (placas/konami-tmnt2/src/kt2.h, que incluye este archivo). Mapa según MAME 0.289 (tmnt2_main_map); está resumido en la
 * ficha (juegos/tmnt2/ficha.md). Frente a Sunset Riders cambian los tamaños de las ROM, el ancho visible, la mezcla del
 * K053260, el chip de protección (053990, tmnt2_prot.c) y los detalles de abajo.
 */
#ifndef KT2_JUEGO_H
#define KT2_JUEGO_H

#define KT2_ID        "tmnt2"       /* el nombre del juego y de su set padre */

/* Programa del 68000: la ventana de ROM es 0x000000-0x0FFFFF (MAME: map(0x000000, 0x0fffff).rom() y ROM_REGION de
 * 0x100000), pero los cuatro archivos de 128 KB solo llenan 0x000000-0x07FFFF; el resto se lee como 0 (medido en MAME). */
#define KT2_ROM_TAM      0x100000u
#define KT2_ROM_DATOS    0x080000u
#define KT2_KMUESTRAS_TAM 0x200000u                 /* 063b06.1d, 2 MB */
#define KT2_SPRITES_TAM  0x400000u                  /* 4 MB (la mitad de arriba, vacía) */

/* El área visible de MAME es de 304 columnas, desde la 8: set_raw(..., 384, 0 + 8, 320 - 8, 264, 16, 240). Las posiciones de
 * las capas y de los sprites son las mismas en coordenadas del cuadro de la placa, no en las del bitmap visible: medido
 * contra MAME, con el origen en la columna 16 la imagen salía desplazada 8 píxeles. */
#define KT2_ANCHO 304
#define KT2_X0    8
/* Con volteo, el píxel de origen de un sprite se cuenta desde el otro extremo del destino (1) o como 15 menos el del
 * sentido normal (0). Con una escala que no es exacta (un sprite con zoom) los dos dan píxeles distintos en algún borde */
#define KT2_VOLTEO_EN_DESTINO 1

#define KT2_AUD_K260_GANANCIA 0.75                  /* YM2151 a 1,0 y K053260 a 0,75 por lado */

/* Lo que se lee de una dirección sin dispositivo o que no se puede leer: 0 (medido en MAME) */
#define KT2_BUS_VACIO 0x0000u
/* 1 si una lectura de programa sin dispositivo también anota la dirección en ult_sin_dispositivo */
#define KT2_FETCH_ANOTA 1
/* El vblank que ve el puerto 0x1C0102, con `t` en ciclos desde el inicio del cuadro (negativo antes del primero): MAME lo
 * marca desde la línea 240 hasta la 16 del cuadro siguiente. Medido en MAME: las primeras lecturas del arranque dan vblank
 * hasta pasar la línea 16 */
#define KT2_EN_VBLANK(t) ((t) < (int64_t)(16u * KT2_CICLOS_LINEA) || (t) >= (int64_t)KT2_CICLOS_VBLANK)

#define KT2_PROT_BYTES 0x20u                        /* 0x1C0800-0x1C081F (053990, solo escritura) */
/* Nada más que anotar al escribir el registro de la IRQ del K052109 */
#define KT2_ANOTA_IRQ_REG(g, v) ((void)0)
/* El encendido borra la RAM, la memoria de los chips y las estadísticas (1) o da por hecho que la estructura ya está en
 * cero y solo enciende la EEPROM y el sonido (0) */
#define KT2_ENCENDIDO_BORRA 1
/* Lo que solo tiene este juego y el encendido también borra (la protección) */
#define KT2_BORRAR_PROPIO(g) (memset((g)->prot, 0, sizeof (g)->prot), \
                              (g)->est_prot_escrituras = (g)->est_prot_sprites = (g)->est_prot_ignoradas = 0)

/* El volcado del oráculo (docs/ORACULO.md): los tramos de la RAM principal sin el contexto de la CPU interrumpida, como
 * { desplazamiento, tamaño }. Comparando la RAM de MAME y la de aquí en 1500 entradas a la IRQ, solo se separan:
 *   - 0x104AFB-0x104AFF: el SR y el PC que apila la IRQ en la pila de supervisor (SSP en 0x104B00, vector 0);
 *   - 0x1048F3-0x1048FF: el fondo de la pila de usuario (USP en 0x104900 al entrar en la IRQ), datos de llamadas anteriores;
 *   - 0x104443 y 0x10447B (en 1 a 4 de cada 600 cuadros, ±1): el byte bajo de D0 y de A6 en el área donde el manejador
 *     guarda los registros de la CPU interrumpida con su primer MOVEM.L d0-d7/a0-a6,($104440): 0x104440-0x10447B.
 * Se deja fuera 0x200 bytes por pila, como en Sunset (0x104700-0x104AFF), y el área de los registros guardados: la RAM sin
 * contexto son tres tramos, por debajo (ram_baja_sin_pila), en medio (ram_media_sin_pila) y por encima
 * (ram_alta_sin_pila). */
#define KT2_ORACULO_REGIONES { { 0x000u, 0x440u }, { 0x47Cu, 0x284u }, { 0xB00u, KT2_RAM_TAM - 0xB00u } }
/* Las escrituras del 68000 que anota el volcado: el K053260 y el disparo de la IRQ del Z80, la EEPROM y el control */
#define KT2_ORACULO_OBSERVA(a) (((a) >= 0x5C0600u && (a) <= 0x5C0605u) || (a) == 0x1C0200u || (a) == 0x1C0300u)
/* Y las primeras lecturas de las monedas y la EEPROM («primeras 64» de R main 1c0100-1c0103) */
#define KT2_ORACULO_LECTURAS 64u

/* La EEPROM de fábrica es el .nv del set; el estado guardado (kt2_formato.c) */
#define KT2_ESTADO_MINIMO 24u
#define KT2_ESTADO_TAM    (24u + sizeof(Kt2) + 64u)     /* lo más que puede ocupar */
#define KT2_ESTADO_MAXIMO KT2_ESTADO_TAM                /* lo más grande que se intenta leer */

/* El recompilador (kt2recomp.c) */
#define KT2_RECOMP_PROGRAMA  "tmnt2recomp"
#define KT2_RECOMP_VECTORES  64                     /* los que usa la placa: del 64 en adelante no hay quien los pida */
/* ¿RAM o un chip de la placa? Un acceso absoluto ahí es señal de que un tramo suelto es código */
#define KT2_RECOMP_ES_DISPOSITIVO(a) ((a) >= 0x104000u && (a) < 0x700000u)

/*
 * G1 (CPU y ROM): la ROM del 68000, su RAM de trabajo y el bus. G2 (arranque): las entradas, las monedas, la EEPROM, el
 * perro guardián, la IRQ de nivel 4 y el control de cuadro. G3 (recompilación): met_c0, para la métrica del código
 * recompilado. G4 (vídeo): el búfer de sprites del K053245, la protección 053990 (tmnt2_prot.c) y el renderizador. G5
 * (sonido): el Z80 con su mapa, el YM2151, el K053260, los latches con el 68000 y el audio mezclado.
 */
struct Kt2 {
    KT2_CAMPOS_CPU
    u8   zrom[KT2_ZROM_TAM];            /* programa del Z80 (063b01.2f): se leen 0x0000-0xEFFF */
    u8   kmuestras[KT2_KMUESTRAS_TAM];  /* muestras del K053260 */
    KT2_CAMPOS_MEMORIA
    u16  k53245_buf[0x400];     /* búfer de sprites del K053245: lo llena el registro 6 del K053244 y lo vacía el 7 */
    u8   k53251[0x10];          /* prioridad 0x5C0700 (solo bytes impares) */
    KT2_CAMPOS_PUERTOS
    u8   prot[0x20];            /* chip de protección 053990, 0x1C0800-0x1C081F (solo escritura): lo escrito, tal cual */
    KT2_CAMPOS_REG_1C
    Z80  z80;                   /* registros del Z80 (nucleos/z80) */
    KT2_CAMPOS_Z80_YM
    u64  nmi_fin;               /* hasta cuándo el K053260 no puede pedir NMI (4 T tras escribir 0xFC00) */
    u8   z80_en_paso;           /* 1 mientras corre una instrucción del Z80 */
    u8   nmi_rearme;            /* 1 si la instrucción escribió 0xFC00: se aplica al acabar, en el ciclo de la escritura */
    KT2_CAMPOS_K260
    KT2_CAMPOS_AUDIO
    KT2_CAMPOS_ENTRADAS

    /* Tiempo y cuadros */
    u64  cuadro_ini;            /* ciclo en que empezó el cuadro actual */
    u64  wd_ultimo;             /* ciclo del último toque al watchdog */
    u8   reinicio_wd;           /* 1 si el último kt2_despues reinició el 68000 (lo lee el código recompilado) */
    int  vblank_hecho;          /* 1 si ya se emitió la IRQ de este cuadro */
    u32  cuadros;               /* cuadros de vídeo terminados */
    u64  met_c0;                /* ciclo en que empezó la instrucción que corre el código recompilado (métrica) */
    struct Kt2Video *video;     /* NULL, o el renderizador (kt2_video.h): foto del vídeo al empezar el cuadro y el vblank */

    /* Estadística (tmnt2run y las pruebas) */
    KT2_CAMPOS_EST_IRQ
    KT2_CAMPOS_EST_WD
    u32  est_prot_escrituras;   /* escrituras al chip de protección */
    u32  est_prot_sprites;      /* sprites que armó */
    u32  est_prot_ignoradas;    /* disparos sin la orden 0x82 */
    KT2_CAMPOS_EST_SONIDO
};

#endif
