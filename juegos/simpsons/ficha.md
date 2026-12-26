# Ficha: simpsons

Datos de MAME 0.289 (mame0289) (`mame -listxml`), generados con `tools/alta/ficha_desde_mame.py`. Lo marcado con POR COMPLETAR se rellena a mano; `tools/alta/validar_juego.py` dice qué falta.

## id

simpsons

## Sets

Padre: simpsons — The Simpsons (4 Players World, set 1) (1991, Konami).
Driver en MAME: `konami/simpsons.cpp` (estado `good`).

| Set | Padre | Año | Fabricante | Jugadores | Botones | Título |
|---|---|---|---|---|---|---|
| simpsons | - | 1991 | Konami | 4 | 2 | The Simpsons (4 Players World, set 1) |
| simpsons2p | simpsons | 1991 | Konami | 2 | 2 | The Simpsons (2 Players World, set 1) |
| simpsons2p2 | simpsons | 1991 | Konami | 4 | 2 | The Simpsons (2 Players World, set 2) |
| simpsons2p3 | simpsons | 1991 | Konami | 2 | 2 | The Simpsons (2 Players World, set 3) |
| simpsons2pa | simpsons | 1991 | Konami | 2 | 2 | The Simpsons (2 Players Asia) |
| simpsons2pj | simpsons | 1991 | Konami | 2 | 2 | The Simpsons (2 Players Japan) |
| simpsons4pa | simpsons | 1991 | Konami | 4 | 2 | The Simpsons (4 Players Asia) |
| simpsons4pe | simpsons | 1991 | Konami | 4 | 2 | The Simpsons (4 Players World, set 2) |
| simpsons4pe2 | simpsons | 1991 | Konami | 4 | 2 | The Simpsons (4 Players World, set 3) |

### simpsons (padre)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 072-g02.16c | 131072 | 580ce1d6 | 5b07fb8e8041e1663980aa35d853fdc13b22dac5 | maincpu | 0 | good | - |
| 072-g01.17c | 131072 | 9f843def | 858432b59101b0577c5cec6ac0c7c20ab0780c9a | maincpu | 20000 | good | - |
| 072-j13.13c | 131072 | aade2abd | 10f178d5ed399b4866266e075d91ca3db26798f8 | maincpu | 40000 | good | - |
| 072-j12.15c | 131072 | 479e12f2 | 15a6cb12e68b4773a29ab463640a43f8e814de59 | maincpu | 60000 | good | - |
| 072-e03.6g | 131072 | 866b7a35 | 98905764eb4c7d968ccc17618a1f24ee12e33c0e | audiocpu | 0 | good | - |
| 072-b07.18h | 524288 | ba1ec910 | 0805ccb641271dea43185dc0365732260db1763d | k052109 | 0 | good | - |
| 072-b06.16h | 524288 | cf2bbcab | 47afea47f9bc8cb5eb1c7b7fbafe954b3e749aeb | k052109 | 2 | good | - |
| 072-b08.3n | 1048576 | 7de500ad | 61b76b8f402e3bde1509679aaaa28ef08cafb0ab | k053246 | 0 | good | - |
| 072-b09.8n | 1048576 | aa085093 | 925239d79bf607021d371263352618876f59c1f8 | k053246 | 2 | good | - |
| 072-b10.12n | 1048576 | 577dbd53 | e603e03e3dcba766074561faa92afafa5761953d | k053246 | 4 | good | - |
| 072-b11.16l | 1048576 | 55fab05d | 54db8559d71ed257de9a29c8808654eaea0df9e2 | k053246 | 6 | good | - |
| 072-d05.1f | 1048576 | 1397a73b | 369422c84cca5472967af54b8351e29fcd69f621 | k053260 | 0 | good | - |
| 072-d04.1d | 262144 | 78778013 | edbd6d83b0d1a20df39bb160b92395586fa3c32d | k053260 | 100000 | good | - |
| simpsons.12c.nv | 128 | ec3f0449 | da35b98cd10bfabe9df3ede05462fabeb0e01ca9 | eeprom | 0 | good | - |

### simpsons2p (clon de simpsons)

The Simpsons (2 Players World, set 1)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 072-g02.16c | 131072 | 580ce1d6 | 5b07fb8e8041e1663980aa35d853fdc13b22dac5 | maincpu | 0 | good | 072-g02.16c |
| 072-p01.17c | 131072 | 07ceeaea | c18255ae1d578c2d53de80d6323cdf41cbe47b57 | maincpu | 20000 | good | - |
| 072-013.13c | 131072 | 8781105a | ef2f16f7a56d3715536511c674df4b3aab1be2bd | maincpu | 40000 | good | - |
| 072-012.15c | 131072 | 244f9289 | eeda7f5c7340cbd1a1cd576af48cd5d1a629914a | maincpu | 60000 | good | - |
| 072-g03.6g | 131072 | 76c1850c | 9047c6b26c4e33c74eb7400a807d3d9f206f7bbe | audiocpu | 0 | good | - |
| 072-b07.18h | 524288 | ba1ec910 | 0805ccb641271dea43185dc0365732260db1763d | k052109 | 0 | good | 072-b07.18h |
| 072-b06.16h | 524288 | cf2bbcab | 47afea47f9bc8cb5eb1c7b7fbafe954b3e749aeb | k052109 | 2 | good | 072-b06.16h |
| 072-b08.3n | 1048576 | 7de500ad | 61b76b8f402e3bde1509679aaaa28ef08cafb0ab | k053246 | 0 | good | 072-b08.3n |
| 072-b09.8n | 1048576 | aa085093 | 925239d79bf607021d371263352618876f59c1f8 | k053246 | 2 | good | 072-b09.8n |
| 072-b10.12n | 1048576 | 577dbd53 | e603e03e3dcba766074561faa92afafa5761953d | k053246 | 4 | good | 072-b10.12n |
| 072-b11.16l | 1048576 | 55fab05d | 54db8559d71ed257de9a29c8808654eaea0df9e2 | k053246 | 6 | good | 072-b11.16l |
| 072-d05.1f | 1048576 | 1397a73b | 369422c84cca5472967af54b8351e29fcd69f621 | k053260 | 0 | good | 072-d05.1f |
| 072-d04.1d | 262144 | 78778013 | edbd6d83b0d1a20df39bb160b92395586fa3c32d | k053260 | 100000 | good | 072-d04.1d |
| simpsons2p.12c.nv | 128 | fbac4e30 | d3ff3a392550d9b06400b9292a44bdac7ba5c801 | eeprom | 0 | good | - |

### simpsons2p2 (clon de simpsons)

The Simpsons (2 Players World, set 2)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 072-g02.16c | 131072 | 580ce1d6 | 5b07fb8e8041e1663980aa35d853fdc13b22dac5 | maincpu | 0 | good | 072-g02.16c |
| 072-p01.17c | 131072 | 07ceeaea | c18255ae1d578c2d53de80d6323cdf41cbe47b57 | maincpu | 20000 | good | - |
| 072-_13.13c | 131072 | 54e6df66 | 1b83ae56cf1deb51b04880fa421f06568c938a99 | maincpu | 40000 | good | - |
| 072-_12.15c | 131072 | 96636225 | 5de95606e5c9337f18bc42f4df791cacafa20399 | maincpu | 60000 | good | - |
| 072-g03.6g | 131072 | 76c1850c | 9047c6b26c4e33c74eb7400a807d3d9f206f7bbe | audiocpu | 0 | good | - |
| 072-b07.18h | 524288 | ba1ec910 | 0805ccb641271dea43185dc0365732260db1763d | k052109 | 0 | good | 072-b07.18h |
| 072-b06.16h | 524288 | cf2bbcab | 47afea47f9bc8cb5eb1c7b7fbafe954b3e749aeb | k052109 | 2 | good | 072-b06.16h |
| 072-b08.3n | 1048576 | 7de500ad | 61b76b8f402e3bde1509679aaaa28ef08cafb0ab | k053246 | 0 | good | 072-b08.3n |
| 072-b09.8n | 1048576 | aa085093 | 925239d79bf607021d371263352618876f59c1f8 | k053246 | 2 | good | 072-b09.8n |
| 072-b10.12n | 1048576 | 577dbd53 | e603e03e3dcba766074561faa92afafa5761953d | k053246 | 4 | good | 072-b10.12n |
| 072-b11.16l | 1048576 | 55fab05d | 54db8559d71ed257de9a29c8808654eaea0df9e2 | k053246 | 6 | good | 072-b11.16l |
| 072-d05.1f | 1048576 | 1397a73b | 369422c84cca5472967af54b8351e29fcd69f621 | k053260 | 0 | good | 072-d05.1f |
| 072-d04.1d | 262144 | 78778013 | edbd6d83b0d1a20df39bb160b92395586fa3c32d | k053260 | 100000 | good | 072-d04.1d |
| simpsons2p2.12c.nv | 128 | fbac4e30 | d3ff3a392550d9b06400b9292a44bdac7ba5c801 | eeprom | 0 | good | - |

### simpsons2p3 (clon de simpsons)

The Simpsons (2 Players World, set 3)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 072-g02.16c | 131072 | 580ce1d6 | 5b07fb8e8041e1663980aa35d853fdc13b22dac5 | maincpu | 0 | good | 072-g02.16c |
| 072-p01.17c | 131072 | 07ceeaea | c18255ae1d578c2d53de80d6323cdf41cbe47b57 | maincpu | 20000 | good | - |
| 4.13c | 131072 | c3040e4f | f6b5cbee5d7c6642a11d115bb6d93a7f2821cd8f | maincpu | 40000 | good | - |
| 3.15c | 131072 | eb4f5781 | 58a556e9b4b9e4bd0e76ac86ab8e062c3f1e2d31 | maincpu | 60000 | good | - |
| 072-g03.6g | 131072 | 76c1850c | 9047c6b26c4e33c74eb7400a807d3d9f206f7bbe | audiocpu | 0 | good | - |
| 072-b07.18h | 524288 | ba1ec910 | 0805ccb641271dea43185dc0365732260db1763d | k052109 | 0 | good | 072-b07.18h |
| 072-b06.16h | 524288 | cf2bbcab | 47afea47f9bc8cb5eb1c7b7fbafe954b3e749aeb | k052109 | 2 | good | 072-b06.16h |
| 072-b08.3n | 1048576 | 7de500ad | 61b76b8f402e3bde1509679aaaa28ef08cafb0ab | k053246 | 0 | good | 072-b08.3n |
| 072-b09.8n | 1048576 | aa085093 | 925239d79bf607021d371263352618876f59c1f8 | k053246 | 2 | good | 072-b09.8n |
| 072-b10.12n | 1048576 | 577dbd53 | e603e03e3dcba766074561faa92afafa5761953d | k053246 | 4 | good | 072-b10.12n |
| 072-b11.16l | 1048576 | 55fab05d | 54db8559d71ed257de9a29c8808654eaea0df9e2 | k053246 | 6 | good | 072-b11.16l |
| 072-d05.1f | 1048576 | 1397a73b | 369422c84cca5472967af54b8351e29fcd69f621 | k053260 | 0 | good | 072-d05.1f |
| 072-d04.1d | 262144 | 78778013 | edbd6d83b0d1a20df39bb160b92395586fa3c32d | k053260 | 100000 | good | 072-d04.1d |
| simpsons2p.12c.nv | 128 | fbac4e30 | d3ff3a392550d9b06400b9292a44bdac7ba5c801 | eeprom | 0 | good | - |

### simpsons2pa (clon de simpsons)

The Simpsons (2 Players Asia)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 072-g02.16c | 131072 | 580ce1d6 | 5b07fb8e8041e1663980aa35d853fdc13b22dac5 | maincpu | 0 | good | 072-g02.16c |
| 072-p01.17c | 131072 | 07ceeaea | c18255ae1d578c2d53de80d6323cdf41cbe47b57 | maincpu | 20000 | good | - |
| 072-113.13c | 131072 | 8781105a | ef2f16f7a56d3715536511c674df4b3aab1be2bd | maincpu | 40000 | good | - |
| 072-112.15c | 131072 | 3bd69404 | e055fed7e9bde8315ae2f9b2d35bc05fece6b80b | maincpu | 60000 | good | - |
| 072-e03.6g | 131072 | 866b7a35 | 98905764eb4c7d968ccc17618a1f24ee12e33c0e | audiocpu | 0 | good | 072-e03.6g |
| 072-b07.18h | 524288 | ba1ec910 | 0805ccb641271dea43185dc0365732260db1763d | k052109 | 0 | good | 072-b07.18h |
| 072-b06.16h | 524288 | cf2bbcab | 47afea47f9bc8cb5eb1c7b7fbafe954b3e749aeb | k052109 | 2 | good | 072-b06.16h |
| 072-b08.3n | 1048576 | 7de500ad | 61b76b8f402e3bde1509679aaaa28ef08cafb0ab | k053246 | 0 | good | 072-b08.3n |
| 072-b09.8n | 1048576 | aa085093 | 925239d79bf607021d371263352618876f59c1f8 | k053246 | 2 | good | 072-b09.8n |
| 072-b10.12n | 1048576 | 577dbd53 | e603e03e3dcba766074561faa92afafa5761953d | k053246 | 4 | good | 072-b10.12n |
| 072-b11.16l | 1048576 | 55fab05d | 54db8559d71ed257de9a29c8808654eaea0df9e2 | k053246 | 6 | good | 072-b11.16l |
| 072-d05.1f | 1048576 | 1397a73b | 369422c84cca5472967af54b8351e29fcd69f621 | k053260 | 0 | good | 072-d05.1f |
| 072-d04.1d | 262144 | 78778013 | edbd6d83b0d1a20df39bb160b92395586fa3c32d | k053260 | 100000 | good | 072-d04.1d |
| simpsons2pa.12c.nv | 128 | fbac4e30 | d3ff3a392550d9b06400b9292a44bdac7ba5c801 | eeprom | 0 | good | - |

### simpsons2pj (clon de simpsons)

The Simpsons (2 Players Japan)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 072-s02.16c | 131072 | 265f7a47 | d39c19a5e303f822313409343b209947f4c47ae4 | maincpu | 0 | good | - |
| 072-t01.17c | 131072 | 91de5c2d | 1e18a5585ed821ec7cda69bdcdbfa4e6c71455c6 | maincpu | 20000 | good | - |
| 072-213.13c | 131072 | b326a9ae | f222c33f2e8b306f2f0ef6f0da9febbf8219e1a4 | maincpu | 40000 | good | - |
| 072-212.15c | 131072 | 584d9d37 | 61b9df4dfb323b7284894e5e1eb9d713ebf64721 | maincpu | 60000 | good | - |
| 072-g03.6g | 131072 | 76c1850c | 9047c6b26c4e33c74eb7400a807d3d9f206f7bbe | audiocpu | 0 | good | - |
| 072-b07.18h | 524288 | ba1ec910 | 0805ccb641271dea43185dc0365732260db1763d | k052109 | 0 | good | 072-b07.18h |
| 072-b06.16h | 524288 | cf2bbcab | 47afea47f9bc8cb5eb1c7b7fbafe954b3e749aeb | k052109 | 2 | good | 072-b06.16h |
| 072-b08.3n | 1048576 | 7de500ad | 61b76b8f402e3bde1509679aaaa28ef08cafb0ab | k053246 | 0 | good | 072-b08.3n |
| 072-b09.8n | 1048576 | aa085093 | 925239d79bf607021d371263352618876f59c1f8 | k053246 | 2 | good | 072-b09.8n |
| 072-b10.12n | 1048576 | 577dbd53 | e603e03e3dcba766074561faa92afafa5761953d | k053246 | 4 | good | 072-b10.12n |
| 072-b11.16l | 1048576 | 55fab05d | 54db8559d71ed257de9a29c8808654eaea0df9e2 | k053246 | 6 | good | 072-b11.16l |
| 072-d05.1f | 1048576 | 1397a73b | 369422c84cca5472967af54b8351e29fcd69f621 | k053260 | 0 | good | 072-d05.1f |
| 072-d04.1d | 262144 | 78778013 | edbd6d83b0d1a20df39bb160b92395586fa3c32d | k053260 | 100000 | good | 072-d04.1d |
| simpsons2pj.12c.nv | 128 | 3550a54e | 370cd40a12c471b3b6690ecbdde9c7979bc2a652 | eeprom | 0 | good | - |

### simpsons4pa (clon de simpsons)

The Simpsons (4 Players Asia)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 072-v02.16c | 131072 | 580ce1d6 | 5b07fb8e8041e1663980aa35d853fdc13b22dac5 | maincpu | 0 | good | 072-g02.16c |
| 072-v01.17c | 131072 | effd6c09 | e5bcdb753bccdd76de18ad6ff7346f74fd02a78f | maincpu | 20000 | good | - |
| 072-x13.13c | 131072 | 3304abb9 | 8f23160077f30d76c0c73e0b3f20996826433566 | maincpu | 40000 | good | - |
| 072-x12.15c | 131072 | fa4fca12 | 3b52a8a52bddfa73d8577315b655eb57ac758326 | maincpu | 60000 | good | - |
| 072-g03.6g | 131072 | 76c1850c | 9047c6b26c4e33c74eb7400a807d3d9f206f7bbe | audiocpu | 0 | good | - |
| 072-b07.18h | 524288 | ba1ec910 | 0805ccb641271dea43185dc0365732260db1763d | k052109 | 0 | good | 072-b07.18h |
| 072-b06.16h | 524288 | cf2bbcab | 47afea47f9bc8cb5eb1c7b7fbafe954b3e749aeb | k052109 | 2 | good | 072-b06.16h |
| 072-b08.3n | 1048576 | 7de500ad | 61b76b8f402e3bde1509679aaaa28ef08cafb0ab | k053246 | 0 | good | 072-b08.3n |
| 072-b09.8n | 1048576 | aa085093 | 925239d79bf607021d371263352618876f59c1f8 | k053246 | 2 | good | 072-b09.8n |
| 072-b10.12n | 1048576 | 577dbd53 | e603e03e3dcba766074561faa92afafa5761953d | k053246 | 4 | good | 072-b10.12n |
| 072-b11.16l | 1048576 | 55fab05d | 54db8559d71ed257de9a29c8808654eaea0df9e2 | k053246 | 6 | good | 072-b11.16l |
| 072-d05.1f | 1048576 | 1397a73b | 369422c84cca5472967af54b8351e29fcd69f621 | k053260 | 0 | good | 072-d05.1f |
| 072-d04.1d | 262144 | 78778013 | edbd6d83b0d1a20df39bb160b92395586fa3c32d | k053260 | 100000 | good | 072-d04.1d |
| simpsons4pa.12c.nv | 128 | ec3f0449 | da35b98cd10bfabe9df3ede05462fabeb0e01ca9 | eeprom | 0 | good | simpsons.12c.nv |

### simpsons4pe (clon de simpsons)

The Simpsons (4 Players World, set 2)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 072-g02.16c | 131072 | 580ce1d6 | 5b07fb8e8041e1663980aa35d853fdc13b22dac5 | maincpu | 0 | good | 072-g02.16c |
| 072-g01.17c | 131072 | 9f843def | 858432b59101b0577c5cec6ac0c7c20ab0780c9a | maincpu | 20000 | good | 072-g01.17c |
| 072-m13.13c | 131072 | f36c9423 | 4a7311ffcb2e6916006c1e79dfc231e7fc570781 | maincpu | 40000 | good | - |
| 072-l12.15c | 131072 | 84f9d9ba | d52f999b7c8125daea5e9b5754c6e82c17861d1b | maincpu | 60000 | good | - |
| 072-e03.6g | 131072 | 866b7a35 | 98905764eb4c7d968ccc17618a1f24ee12e33c0e | audiocpu | 0 | good | 072-e03.6g |
| 072-b07.18h | 524288 | ba1ec910 | 0805ccb641271dea43185dc0365732260db1763d | k052109 | 0 | good | 072-b07.18h |
| 072-b06.16h | 524288 | cf2bbcab | 47afea47f9bc8cb5eb1c7b7fbafe954b3e749aeb | k052109 | 2 | good | 072-b06.16h |
| 072-b08.3n | 1048576 | 7de500ad | 61b76b8f402e3bde1509679aaaa28ef08cafb0ab | k053246 | 0 | good | 072-b08.3n |
| 072-b09.8n | 1048576 | aa085093 | 925239d79bf607021d371263352618876f59c1f8 | k053246 | 2 | good | 072-b09.8n |
| 072-b10.12n | 1048576 | 577dbd53 | e603e03e3dcba766074561faa92afafa5761953d | k053246 | 4 | good | 072-b10.12n |
| 072-b11.16l | 1048576 | 55fab05d | 54db8559d71ed257de9a29c8808654eaea0df9e2 | k053246 | 6 | good | 072-b11.16l |
| 072-d05.1f | 1048576 | 1397a73b | 369422c84cca5472967af54b8351e29fcd69f621 | k053260 | 0 | good | 072-d05.1f |
| 072-d04.1d | 262144 | 78778013 | edbd6d83b0d1a20df39bb160b92395586fa3c32d | k053260 | 100000 | good | 072-d04.1d |
| simpsons4pe.12c.nv | 128 | ec3f0449 | da35b98cd10bfabe9df3ede05462fabeb0e01ca9 | eeprom | 0 | good | simpsons.12c.nv |

### simpsons4pe2 (clon de simpsons)

The Simpsons (4 Players World, set 3)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 2 e. devices.16c | 131072 | 580ce1d6 | 5b07fb8e8041e1663980aa35d853fdc13b22dac5 | maincpu | 0 | good | 072-g02.16c |
| 1 e. devices.17c | 131072 | 9f843def | 858432b59101b0577c5cec6ac0c7c20ab0780c9a | maincpu | 20000 | good | 072-g01.17c |
| 4 e. devices.13c | 131072 | 5f0ada6a | 7aec6083210b751084d32709c9dc50afe524fc02 | maincpu | 40000 | good | - |
| 3 e. devices.15c | 131072 | 22d00d1f | ed73695fb55c5cf931e536c34ef504f0f7b6213d | maincpu | 60000 | good | - |
| 5 e. devices.6g | 131072 | 866b7a35 | 98905764eb4c7d968ccc17618a1f24ee12e33c0e | audiocpu | 0 | good | 072-e03.6g |
| 072-b07.18h | 524288 | ba1ec910 | 0805ccb641271dea43185dc0365732260db1763d | k052109 | 0 | good | 072-b07.18h |
| 072-b06.16h | 524288 | cf2bbcab | 47afea47f9bc8cb5eb1c7b7fbafe954b3e749aeb | k052109 | 2 | good | 072-b06.16h |
| 072-b08.3n | 1048576 | 7de500ad | 61b76b8f402e3bde1509679aaaa28ef08cafb0ab | k053246 | 0 | good | 072-b08.3n |
| 072-b09.8n | 1048576 | aa085093 | 925239d79bf607021d371263352618876f59c1f8 | k053246 | 2 | good | 072-b09.8n |
| 072-b10.12n | 1048576 | 577dbd53 | e603e03e3dcba766074561faa92afafa5761953d | k053246 | 4 | good | 072-b10.12n |
| 072-b11.16l | 1048576 | 55fab05d | 54db8559d71ed257de9a29c8808654eaea0df9e2 | k053246 | 6 | good | 072-b11.16l |
| 072-d05.1f | 1048576 | 1397a73b | 369422c84cca5472967af54b8351e29fcd69f621 | k053260 | 0 | good | 072-d05.1f |
| 072-d04.1d | 262144 | 78778013 | edbd6d83b0d1a20df39bb160b92395586fa3c32d | k053260 | 100000 | good | 072-d04.1d |
| simpsons4pe2.12c.nv | 128 | ec3f0449 | da35b98cd10bfabe9df3ede05462fabeb0e01ca9 | eeprom | 0 | good | simpsons.12c.nv |

## CPU principal

- Modelo según MAME: KONAMI CPU (`maincpu`).
- Reloj del dispositivo en MAME: 12000000 Hz. Puede ser un múltiplo del reloj efectivo del bus.
- Reloj efectivo del bus: 3 000 000 Hz (192 ciclos por línea, 264 líneas por cuadro). El 053248 es un derivado del 6809.
- Mapa de memoria (ROM, RAM, E/S y chips, con direcciones), en `src/simpsons_bus.c`:

  | Direcciones | Qué hay |
  |---|---|
  | 0x0000-0x0FFF | K052109, o la RAM de paleta (bit 0 de 0x1FC2) |
  | 0x1000-0x1FFF | K052109, con la E/S en 0x1F80-0x1FCF |
  | 0x2000-0x3FFF | K052109, o la RAM de sprites (0x2000) y otra RAM (0x3000), con el bit 1 de 0x1FC2 |
  | 0x4000-0x5FFF | RAM de trabajo, 8 KB |
  | 0x6000-0x7FFF | ROM con banco (`SETLN` & 0x3F) |
  | 0x8000-0xFFFF | ROM fija (desde 0x78000 de la región) |

  | E/S | Qué hay |
  |---|---|
  | 0x1F80 | Lectura: las cuatro monedas, activas en bajo |
  | 0x1F81 | Lectura: el interruptor de prueba (bit 0), y de la EEPROM, el dato (4) y si está lista (5) |
  | 0x1F90-0x1F93 | Lectura: los mandos 1 a 4 |
  | 0x1FA0-0x1FA7 | Escritura: K053246 |
  | 0x1FB0-0x1FBF | Escritura: K053251 |
  | 0x1FC0 | Escritura: los contadores de monedas (0 y 1), leer las ROM del K052109 (3) y las del K053246 (5, en bajo) |
  | 0x1FC2 | Escritura: las dos ventanas (0 y 1), dejar pasar la FIRQ (2) y la EEPROM: CS (3), reloj (4) y dato (7). 0xFF no cambia nada |
  | 0x1FC4 | Leerlo pide la INT del Z80 |
  | 0x1FC6-0x1FC7 | Los puertos del K053260 |
  | 0x1FC8-0x1FC9 | Lectura: las ROM de sprites |
  | 0x1FCA | Leerlo toca el perro guardián |

  Cada registro solo se lee o solo se escribe; en el otro sentido, y en los huecos, responde el K052109.
- Vector y nivel de la IRQ de vídeo: IRQ (vector 0xFFF8), la pide el K052109 en el vblank si su registro 0x1D00 la deja pasar; la FIRQ
  (vector 0xFFF6) la pide el K053246 después de copiar los sprites.
- **Los ciclos**, medidos en MAME 0.289 (cómo, en [`nucleos/konami`](../../nucleos/konami/PROCEDENCIA.md)): la primera instrucción empieza en
  el ciclo 5; entrar en una interrupción son 7 más lo que apila (12 bytes la IRQ y 3 la FIRQ). El perro guardián corre desde su primer toque.

## CPU de sonido y chips

- Zilog Z80 (`audiocpu`, cpu): 3579545 Hz.
- YM2151 OPM (`ymsnd`, audio): 3579545 Hz.
- Konami 053260 KDSC (`k053260`, audio): 3579545 Hz.
- Dispositivos según MAME: `konami_cpu`, `z80`, `er5911_8`, `k052109`, `k053247`, `k053251`, `ym2151`, `k053260`.
- Mapa de memoria de la CPU de sonido y de los chips:

  | Direcciones del Z80 | Qué hay |
  |---|---|
  | 0x0000-0x7FFF | ROM (`072-e03.6g` o `072-g03.6g`, según el set) |
  | 0x8000-0xBFFF | ROM con banco (registro 0xFE00) |
  | 0xF000-0xF7FF | RAM, 2 KB |
  | 0xF800-0xF801 | YM2151 |
  | 0xFA00 | Rearme del NMI |
  | 0xFC00-0xFC2F | K053260 |
  | 0xFE00 | Banco de ROM |

- La INT la pide la CPU principal al leer 0x1FC4 y el NMI, el K053260; la IRQ del YM2151 no está conectada. Los bancos 0 a 2 del registro
  0xFE00 son el mismo (0x10000 de la región); el 3 empieza en 0x14000 y el 7, en 0x24000.
- **El sonido (G5)** es el de la placa de TMNT2 y Sunset Riders ([`nucleos/konami_sonido`](../../nucleos/konami_sonido/PROCEDENCIA.md)), con otra
  mezcla: del YM2151 solo sale el canal izquierdo, por los dos lados.

## Vídeo

- Pantalla `screen`: raster, 320x224 visibles, rotación 0, 59.185606 Hz.
- Reloj de píxel 6000000 Hz; total 384x264; horizontal visible 0 a 320, vertical visible 16 a 240.
- IRQ de nivel 1 en la línea 240, hasta que el juego la reconoce.
- IRQ de nivel 2, que pide un chip de la placa.
- Perro guardián de 3 s.
- Línea en la que se pide la IRQ de vídeo: la 240, al empezar el vblank. El primer vblank cae a un periodo de cuadro del reinicio. La de nivel
  2 es la FIRQ: sale 128 ciclos después del vblank, si el K053246 copió los sprites y el bit 2 de 0x1FC2 la deja pasar, y se suelta 1024
  ciclos más tarde o al cerrar ese bit (medido en MAME 0.289).
- **La imagen (G4)** se dibuja entera al terminar el vblank, en la línea 16 (`VIDEO_UPDATE_AFTER_VBLANK` en MAME), con las losetas, el
  desplazamiento y la paleta de ese momento y los sprites que se copiaron al empezarlo. Ahí empieza el cuadro de `simpsonsrun` y ahí se leen
  los mandos. Las 16 columnas de cada lado casi siempre son negras: en el monitor quedaban tapadas.
- Chips: K052109 y K051962 (tiles), K053246 y K053247 (sprites con zoom) y K053251 (prioridad), en `nucleos/`.

## Almacenamiento

- Según MAME: `er5911_8`.
- Imagen de fábrica que trae el set: `simpsons.12c.nv`.
- Interruptores DIP: ninguno según MAME. Los ajustes del operador están en la EEPROM; qué byte es cada uno, en `src/simpsons_ajustes.c`.

## Entradas

- Jugadores: 4; monedas: 4; servicio: sí.
- Control `joy`, 8 vías, 2 botones: jugadores 1, 2, 3, 4.
- MAME le da a `simpsons2p2` los controles de cuatro jugadores, aunque su título dice dos. La placa le pone dos.
- Entrada de prueba del oráculo: la misma en `mame/entrada.lua` y en `simpsonsrun`, por fotograma. Moneda 1 en los fotogramas 300-302 de cada
  500, Start 1 en los 330-332, y el mando 1 con un control distinto cada 40 fotogramas, los 8 primeros: `((k / 40) * 7 + semilla) mod 6`
  (izquierda, derecha, arriba, abajo y los dos botones).
- **La partida (G6):** `simpsonsrun --avanzar --jugadores N` y, en MAME, `MAME_ENTRADA=avanzar` y `MAME_JUGADORES=N`: cada jugador camina a la
  derecha, golpea y salta, y mete otra moneda cada 600 fotogramas. Con cuatro, vencen al primer jefe hacia el fotograma 12 000 y al segundo hacia
  el 29 000. El nivel está en 0x4867 (0, el primero).
- **El modo de prueba:** `simpsonsrun --prueba` y `MAME_PRUEBA=1` pulsan el interruptor en los fotogramas 600-609 y recorren sus menús. Si está
  puesto al encender, el juego repone la EEPROM y espera a que se suelte sin tocar el perro guardián, que reinicia la placa; en MAME pasa
  lo mismo.

## Cuadro del oráculo

- IRQ de la CPU principal que cuenta como cuadro: la del K052109 (vector 0xFFF8). Un cuadro es una entrada a ella; los fotogramas sin IRQ no
  cuentan. El juego la abre después de comprobar sus ROM: la primera cae en el fotograma 609.
- Punto de muestra: con el contexto ya apilado, antes de la primera instrucción del manejador. En MAME, la lectura del vector; en
  `simpsonsrun`, al atenderla (`konami_int_ack`).

## Regiones del oráculo

Una línea por región, con el formato de `# region` del volcado: `- nombre fuente dirección tamaño` (hexadecimal).
Debe haber una región sin la cima de la pila (nombre terminado en `_sin_pila`) o una línea `Sin pila: no aplica porque …`.
Si la pila queda en medio de la RAM, un tramo por cada lado (por ejemplo `ram_baja_sin_pila` y `ram_alta_sin_pila`); anota aquí el rango de cada pila.

- ram main 4000 2000
- zram audio f000 800
- ram_sin_pila main 4000 1db0

La pila está al final de la RAM de trabajo: 0x5DB0-0x5FFF. Tampoco ahí hay diferencias con MAME.

## Procedencia

| Componente | Origen | Licencia | Versión fijada |
|---|---|---|---|
| CPU principal (KONAMI CPU) | Código propio, [`nucleos/konami`](../../nucleos/konami/PROCEDENCIA.md) | MIT (este repo) | MAME 0.289 como referencia |
| Recompilador de la CPU Konami | Código propio, [`nucleos/konami_gen`](../../nucleos/konami_gen/PROCEDENCIA.md) | MIT (este repo) | Este repo |
| Zilog Z80 | [`nucleos/z80`](../../nucleos/z80/PROCEDENCIA.md): copia sin cambios de `shared/` de retrorecomp | MIT (retrorecomp, mismo titular) | retrorecomp `e6ec57a29983ef8dedec2348b8579d193115470e` |
| YM2151 OPM | [`nucleos/ym2151`](../../nucleos/ym2151/PROCEDENCIA.md): port a C de ymfm | BSD-3-Clause (ymfm, Aaron Giles), con su aviso completo | ymfm de MAME 0.289 |
| Konami 053260 KDSC | [`nucleos/k053260`](../../nucleos/k053260/PROCEDENCIA.md): port a C de `k053260.cpp` de MAME | BSD-3-Clause (Ernesto Corvi, Alex W. Jackson), con su aviso completo | MAME 0.289 |
| Chips de vídeo y de E/S | [`k052109`](../../nucleos/k052109/PROCEDENCIA.md), [`k053247`](../../nucleos/k053247/PROCEDENCIA.md) y [`k053251`](../../nucleos/k053251/PROCEDENCIA.md) de `nucleos/`, y el mapa en `src/simpsons_bus.c`, código propio | Las de cada uno; el mapa, MIT (este repo) | MAME 0.289 como referencia |
| Placa de sonido | [`nucleos/konami_sonido`](../../nucleos/konami_sonido/PROCEDENCIA.md), código propio | MIT (este repo) | MAME 0.289 como referencia |
| Mezcla del audio | [`nucleos/remuestreo`](../../nucleos/remuestreo/PROCEDENCIA.md) de este repo, port a C del remuestreador de MAME | BSD-3-Clause | MAME 0.289 |
| Cargador de sets y EEPROM | El común ([`placas/comun`](../../placas/comun/README.md)) y [`nucleos/er5911`](../../nucleos/er5911/PROCEDENCIA.md) | MIT (este repo) | Este repo |

**Búsqueda de código con licencia MIT (2026-12-25).** No hay un núcleo ni un recompilador de la CPU Konami con licencia MIT: el de MAME es
BSD-3-Clause y está escrito para su marco. [`vs-sr-dev/pc-mikie`](https://github.com/vs-sr-dev/pc-mikie) (MIT) recompila el MC6809 normal, que
tiene otros códigos y otros ciclos. Los dos se escribieron aquí.
