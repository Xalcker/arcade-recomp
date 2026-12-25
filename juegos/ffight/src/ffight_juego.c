// license:BSD-3-Clause
// copyright-holders:Paul Leaman
/*
 * Final Fight: lo que la placa CPS1 necesita saber del juego (placas/cps1/src/cps1_juego.h). La E/S se midió en MAME 0.289; los
 * mapeadores y qué CPS-B lleva cada set salen de cps1_v.cpp de MAME 0.289 (mapper_* y cps1_config_table), con este aviso:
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

/* Los mismos rangos en un banco de 0x8000 (S224B) o en dos de 0x4000 (S222B, las placas de Japón) */
static const Cps1Mapa S224B = {
    { 0x8000, 0, 0, 0 }, 4,
    { { CPS1_TILE_OBJ, 0x00000, 0x043FF, 0 }, { CPS1_TILE_S1, 0x04400, 0x04BFF, 0 }, { CPS1_TILE_S3, 0x04C00, 0x05FFF, 0 },
      { CPS1_TILE_S2, 0x06000, 0x07FFF, 0 } }
};
static const Cps1Mapa S222B = {
    { 0x4000, 0x4000, 0, 0 }, 5,
    { { CPS1_TILE_OBJ, 0x00000, 0x03FFF, 0 }, { CPS1_TILE_OBJ, 0x04000, 0x043FF, 1 }, { CPS1_TILE_S1, 0x04400, 0x04BFF, 1 },
      { CPS1_TILE_S3, 0x04C00, 0x05FFF, 1 }, { CPS1_TILE_S2, 0x06000, 0x07FFF, 1 } }
};

#define DIP { 0xFF, 0xF4, 0x9F }

/* Tres botones por jugador. Lo que cambia entre los sets es la tirada del CPS-B, con su registro de identificación, y el mapeador */
static const Cps1Perfil PERFILES[] = {
    { .sets = "ffight ffighta ffightu ffightu1",
      .es = { CPS1_ES_3_BOTONES(0x20, 0x0004), .dip = DIP }, .video = { .cpsb = &cps1_b04, .mapa = &S224B } },
    { .sets = "ffightj",
      .es = { CPS1_ES_3_BOTONES(0x20, 0x0004), .dip = DIP }, .video = { .cpsb = &cps1_b04, .mapa = &S222B } },
    /* CPS-B-01 no tiene identificación: MAME contesta 0 en el registro 0 */
    { .sets = "ffightua ffightjh",
      .es = { CPS1_ES_3_BOTONES(0x00, 0x0000), .dip = DIP }, .video = { .cpsb = &cps1_b01, .mapa = &S224B } },
    { .sets = "ffightj1",
      .es = { CPS1_ES_3_BOTONES(0x00, 0x0000), .dip = DIP }, .video = { .cpsb = &cps1_b01, .mapa = &S222B } },
    { .sets = "ffightj2",
      .es = { CPS1_ES_3_BOTONES(0x20, 0x0002), .dip = DIP }, .video = { .cpsb = &cps1_b02, .mapa = &S222B } },
    { .sets = "ffightub",
      .es = { CPS1_ES_3_BOTONES(0x24, 0x0003), .dip = DIP }, .video = { .cpsb = &cps1_b03, .mapa = &S224B } },
    { .sets = "ffightj3",
      .es = { CPS1_ES_3_BOTONES(0x24, 0x0003), .dip = DIP }, .video = { .cpsb = &cps1_b03, .mapa = &S222B } },
    { .sets = "ffightuc",
      .es = { CPS1_ES_3_BOTONES(0x20, 0x0005), .dip = DIP }, .video = { .cpsb = &cps1_b05, .mapa = &S224B } },
    { .sets = "ffightj4",
      .es = { CPS1_ES_3_BOTONES(0x20, 0x0005), .dip = DIP }, .video = { .cpsb = &cps1_b05, .mapa = &S222B } },
};

/* ffightae iría con cps1_12mhz, pero es un hackeo y no está en la ficha */
const Cps1Juego cps1_juego = { &cps1_roms, 0x200000, PERFILES, ROM_N(PERFILES) };
