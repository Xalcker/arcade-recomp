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
- Mapa de memoria (ROM, RAM, E/S y chips, con direcciones), según `src/machine/simpsons.c`:

  | Direcciones | Qué hay |
  |---|---|
  | 0x0000-0x0FFF | K052109, o la RAM de paleta (bit 0 de la ventana de vídeo) |
  | 0x1000-0x1FFF | K052109, con la E/S en 0x1F80-0x1FCF |
  | 0x2000-0x3FFF | K052109, o la RAM de sprites y RAM (bit 1 de la ventana de vídeo) |
  | 0x4000-0x5FFF | RAM de trabajo, 8 KB |
  | 0x6000-0x7FFF | ROM con banco (`SETLN` & 0x3F) |
  | 0x8000-0xFFFF | ROM fija (desde 0x78000 de la región) |

  E/S: monedas (0x1F80, lectura), servicio y EEPROM (0x1F81), jugadores (0x1F90-0x1F93), K053246 (0x1FA0-0x1FA7 y 0x1FC8-0x1FC9), K053251 (0x1FB0-0x1FBF), control de vídeo (0x1FC0), EEPROM, ventana de vídeo y FIRQ (0x1FC2), IRQ del Z80 (lectura de 0x1FC4), puertos del K053260 (0x1FC6-0x1FC7) y vigilancia (0x1FCA, que solo se lee: la placa no la hace caducar).
- Vector y nivel de la IRQ de vídeo: IRQ (vector 0xFFF8), la pide el K052109 en el vblank; la FIRQ (vector 0xFFF6) la pide el K053246 al copiar los sprites.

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

- La INT la pide la CPU principal al leer 0x1FC4 y el NMI, el K053260 cada 64 ciclos después del rearme; la IRQ del YM2151 no está conectada. Mezcla de la placa: YM2151 a 0,5 (solo su salida izquierda, que llega a los dos lados) y K053260 a 0,5 por lado; 55 930 muestras por segundo.

## Vídeo

- Pantalla `screen`: raster, 320x224 visibles, rotación 0, 59.185606 Hz.
- Reloj de píxel 6000000 Hz; total 384x264; horizontal visible 0 a 320, vertical visible 16 a 240.
- Línea en la que se pide la IRQ de vídeo: la 240, al empezar el vblank. El primer vblank cae a un periodo de cuadro del reinicio.
- La placa entrega 288x224, que se muestra a 4:3 (con la pantalla ancha, 384x224 a 16:9). No coincide con las 320 columnas que da `-listxml`, y en este repo no se compararon capturas contra MAME.
- Chips: K052109 y K051962 (tiles), K053246 y K053247 (sprites con zoom) y K053251 (prioridad), en `src/video/`.

## Almacenamiento

- Según MAME: `er5911_8`.
- Imagen de fábrica que trae el set: `simpsons.12c.nv`.
- Interruptores DIP: ninguno según MAME (los ajustes viven en la EEPROM o no existen).

## Entradas

- Jugadores: 4; monedas: 4; servicio: sí.
- Control `joy`, 8 vías, 2 botones: jugadores 1, 2, 3, 4.
- Entrada de prueba del oráculo (moneda, start, botones y en qué cuadro): ninguna. Se comparan el arranque y la demostración, sin monedas ni botones (`mame/volcado_cuadros.lua` no inyecta entradas).

## Cuadro del oráculo

- IRQ de la CPU principal que cuenta como cuadro: la del K052109 (vector 0xFFF8). Un cuadro es una entrada a ella; los fotogramas sin IRQ no cuentan.
- Punto de muestra (el contexto ya apilado, antes de la primera instrucción del manejador): en MAME, la lectura del vector; en `simpsons-cli`, al atender la IRQ (`k_irq_taken`). El intérprete acepta la IRQ entre dos instrucciones y el código recompilado, entre dos bloques.

## Regiones del oráculo

Una línea por región, con el formato de `# region` del volcado: `- nombre fuente dirección tamaño` (hexadecimal).
Debe haber una región sin la cima de la pila (nombre terminado en `_sin_pila`) o una línea `Sin pila: no aplica porque …`.
Si la pila queda en medio de la RAM, un tramo por cada lado (por ejemplo `ram_baja_sin_pila` y `ram_alta_sin_pila`); anota aquí el rango de cada pila.

- ram main 4000 2000
- zram audio f000 800
- ram_sin_pila main 4000 1db0

La pila está al final de la RAM de trabajo: se deja fuera 0x5DB0-0x5FFF. Por qué hace falta, en [`docs/SIMPSONS-DIVERGENCIA.md`](../../docs/SIMPSONS-DIVERGENCIA.md).

## Procedencia

| Componente | Origen | Licencia | Versión fijada |
|---|---|---|---|
| CPU principal (KONAMI CPU) | Código propio (`src/cpu/` y el recompilador, `tools/recomp/`), con MAME 0.289 solo como referencia de datos y comportamiento | MIT | `simpsons-arcade-recomp` `d75fee6` |
| Zilog Z80 | [`nucleos/z80`](../../nucleos/z80/PROCEDENCIA.md): copia sin cambios de `shared/` de retrorecomp | MIT (retrorecomp, mismo titular) | retrorecomp `5ba5ae2ac22db1c28ff2ba7958d28154b9764b1f` |
| YM2151 OPM | [`nucleos/ym2151`](../../nucleos/ym2151/PROCEDENCIA.md): port a C de ymfm; el adaptador de la placa es `src/sound/ym2151.c` | BSD-3-Clause (ymfm, Aaron Giles), con su aviso completo | ymfm de MAME 0.289 |
| Konami 053260 KDSC | [`nucleos/k053260`](../../nucleos/k053260/PROCEDENCIA.md): port a C de `k053260.cpp` de MAME; los puertos con la CPU principal son `src/sound/k053260.c` | BSD-3-Clause (Ernesto Corvi, Alex W. Jackson), con su aviso completo | MAME 0.289 |
| Chips de vídeo y de E/S | Código propio (`src/video/`, `src/machine/simpsons.c`), con MAME 0.289 solo como referencia de datos y comportamiento | MIT | `simpsons-arcade-recomp` `d75fee6` |
| Cargador de sets y EEPROM | Código propio (`src/machine/romsets.*`, `eeprom.*`). La EEPROM es la de este juego, no [`nucleos/er5911`](../../nucleos/er5911/PROCEDENCIA.md) | MIT | `simpsons-arcade-recomp` `d75fee6` |
