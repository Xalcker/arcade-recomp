// license:BSD-3-Clause
// copyright-holders:Paul Leaman
/*
 * Street Fighter II: lo que la placa CPS1 necesita saber del juego (placas/cps1/src/cps1_juego.h). La E/S se midió en MAME 0.289;
 * qué mapeador y qué CPS-B lleva cada set y las rarezas de los piratas salen de cps1_v.cpp de MAME 0.289 (cps1_config_table), con
 * este aviso:
 *
 * BSD 3-Clause License. Copyright (c) Paul Leaman (el titular que anota el encabezado de cps1_v.cpp). All rights reserved.
 * Redistribution and use in source and binary forms, with or without modification, are permitted provided that the
 * following conditions are met: (1) redistributions of source code must retain the above copyright notice, this list of
 * conditions and the following disclaimer; (2) redistributions in binary form must reproduce the above copyright
 * notice, this list of conditions and the following disclaimer in the documentation and/or other materials provided
 * with the distribution; (3) neither the name of the copyright holder nor the names of its contributors may be used
 * to endorse or promote products derived from this software without specific prior written permission.
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
 * INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */
#include "cps1_juego.h"

/* Los interruptores de fábrica: los de Japón cambian un bit */
#define NORMAL  { 0xFF, 0xFC, 0x9F }
#define JAPON   { 0xFF, 0xF4, 0x9F }

static const Cps1Perfil PERFILES[] = {
    /* El CPS-B de cada tirada de Capcom, con su registro de identificación */
    { .sets = "sf2 sf2ug",
      .es = { CPS1_ES_6_BOTONES(0x32, 0x0401), .dip = NORMAL }, .video = { .cpsb = &cps1_b11, .mapa = &cps1_stf29 } },
    { .sets = "sf2ed sf2ud",
      .es = { CPS1_ES_6_BOTONES(0x20, 0x0005), .dip = NORMAL }, .video = { .cpsb = &cps1_b05, .mapa = &cps1_stf29 } },
    { .sets = "sf2uc",
      .es = { CPS1_ES_6_BOTONES(0x20, 0x0402), .dip = NORMAL }, .video = { .cpsb = &cps1_b12, .mapa = &cps1_stf29 } },
    { .sets = "sf2jc",
      .es = { CPS1_ES_6_BOTONES(0x20, 0x0402), .dip = JAPON }, .video = { .cpsb = &cps1_b12, .mapa = &cps1_stf29 } },
    { .sets = "sf2uh",
      .es = { CPS1_ES_6_BOTONES(0x2E, 0x0403), .dip = NORMAL }, .video = { .cpsb = &cps1_b13, .mapa = &cps1_stf29 } },
    { .sets = "sf2j sf2jh",
      .es = { CPS1_ES_6_BOTONES(0x2E, 0x0403), .dip = JAPON }, .video = { .cpsb = &cps1_b13, .mapa = &cps1_stf29 } },
    { .sets = "sf2ui sf2qp2",
      .es = { CPS1_ES_6_BOTONES(0x1E, 0x0404), .dip = NORMAL }, .video = { .cpsb = &cps1_b14, .mapa = &cps1_stf29 } },
    { .sets = "sf2ef sf2uf",
      .es = { CPS1_ES_6_BOTONES(0x0E, 0x0405), .dip = NORMAL }, .video = { .cpsb = &cps1_b15, .mapa = &cps1_stf29 } },
    { .sets = "sf2jf",
      .es = { CPS1_ES_6_BOTONES(0x0E, 0x0405), .dip = JAPON }, .video = { .cpsb = &cps1_b15, .mapa = &cps1_stf29 } },
    { .sets = "sf2ea sf2eb sf2em sf2en sf2qp1 sf2ua sf2ub sf2uk sf2um",
      .es = { CPS1_ES_6_BOTONES(0x08, 0x0407), .dip = NORMAL }, .video = { .cpsb = &cps1_b17, .mapa = &cps1_stf29 } },
    { .sets = "sf2j17 sf2ja sf2jl",
      .es = { CPS1_ES_6_BOTONES(0x08, 0x0407), .dip = JAPON }, .video = { .cpsb = &cps1_b17, .mapa = &cps1_stf29 } },
    /* Con el CPS-B en 0x8001C0 */
    { .sets = "sf2ee sf2ue",
      .es = { .cpsb = 0x1C0, .mul = CPS1_CUADRADO, .id_reg = 0x10, .id = 0x0408, .in2 = 0x1FC, .in2_forma = CPS1_IN2_BAJO,
              .in0 = 0x18, .dip = NORMAL, .latch = 0x180 },
      .video = { .cpsb = &cps1_b18, .mapa = &cps1_stf29 } },

    /* Piratas: con una segunda ventana al CPS-B */
    { .sets = "sf2thndr sf2thndr2",
      .es = { CPS1_ES_6_BOTONES(0x08, 0x0407), .dip = NORMAL, .cpsb_espejo = 0x1C0 },
      .video = { .cpsb = &cps1_b17, .mapa = &cps1_stf29 } },
    /* con las patadas en el byte alto */
    { .sets = "sf2ebbl sf2ebbl2 sf2ebbl3 sf2rk sf2stt",
      .es = { CPS1_ES_PIRATA, .mul = CPS1_CUADRADO, .id_reg = 0x08, .id = 0x0407, .dip = NORMAL },
      .video = { .cpsb = &cps1_b17, .mapa = &cps1_stf29, .pirata = 0x41 } },
    { .sets = "sf2rules",
      .es = { CPS1_ES_PIRATA, .mul = CPS1_SIN_MUL, .id_reg = CPS1_SIN, .dip = NORMAL },
      .video = { .cpsb = &cps1_b_pirata, .mapa = &cps1_stf29, .pirata = 0x41 } },
};

const Cps1Juego cps1_juego = { &cps1_roms, 0x600000, 10, PERFILES, ROM_N(PERFILES) };
