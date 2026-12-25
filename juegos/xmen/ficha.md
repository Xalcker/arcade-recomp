# Ficha: xmen

Datos de MAME 0.289 (mame0289) (`mame -listxml`), generados con `tools/alta/ficha_desde_mame.py`. Lo marcado con POR COMPLETAR se rellena a mano; `tools/alta/validar_juego.py` dice qué falta.

## id

xmen

## Sets

Padre: xmen — X-Men (4 Players ver EBA) (1992, Konami).
Driver en MAME: `konami/xmen.cpp` (estado `imperfect`).

| Set | Padre | Año | Fabricante | Jugadores | Botones | Título |
|---|---|---|---|---|---|---|
| xmen | - | 1992 | Konami | 4 | 3 | X-Men (4 Players ver EBA) |
| xmen2pa | xmen | 1992 | Konami | 2 | 3 | X-Men (2 Players ver AAA) |
| xmen2pe | xmen | 1992 | Konami | 2 | 3 | X-Men (2 Players ver EAA) |
| xmen2pj | xmen | 1992 | Konami | 2 | 3 | X-Men (2 Players ver JAA) |
| xmen2pu | xmen | 1992 | Konami | 2 | 3 | X-Men (2 Players ver UAB) |
| xmena | xmen | 1992 | Konami | 4 | 3 | X-Men (4 Players ver AEA) |
| xmenaa | xmen | 1992 | Konami | 4 | 3 | X-Men (4 Players ver ADA) |
| xmenj | xmen | 1992 | Konami | 4 | 3 | X-Men (4 Players ver JBA) |
| xmenja | xmen | 1992 | Konami | 4 | 3 | X-Men (4 Players ver JEA) |
| xmenu | xmen | 1992 | Konami | 4 | 3 | X-Men (4 Players ver UBB) |
| xmenua | xmen | 1992 | Konami | 4 | 3 | X-Men (4 Players ver UEB) |

### xmen (padre)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 065-eba04.10d | 131072 | 3588c5ec | 7966e7259038468845dafd19e5f7fc576c2901fa | maincpu | 0 | good | - |
| 065-eba05.10f | 131072 | 79ce32f8 | 1a21b38d4a82103d78e246aca68ed3e4afaf60f3 | maincpu | 1 | good | - |
| 065-a02.9d | 262144 | b31dc44c | 4bdac05826b4d6d4fe46686ede5190e2f73eefc5 | maincpu | 80000 | good | - |
| 065-a03.9f | 262144 | 13842fe6 | b61f094eb94336edb8708d3437ead9b853b2d6e6 | maincpu | 80001 | good | - |
| 065-a01.6f | 131072 | 147d3a4d | a14409fe991e803b9e7812303e3a9ebd857d8b01 | audiocpu | 0 | good | - |
| 065-a08.15l | 1048576 | 6b649aca | 2595f314517738e8614facf578cc951a6c36a180 | k052109 | 0 | good | - |
| 065-a07.16l | 1048576 | c5dc8fc4 | 9887cb002c8b72be7ce933cb397f00cdc5506c8c | k052109 | 2 | good | - |
| 065-a09.2h | 1048576 | ea05d52f | 7f2c14f907355856fb94e3a67b73aa1919776835 | k053246 | 0 | good | - |
| 065-a10.2l | 1048576 | 96b91802 | 641943557b59b91f0edd49ec8a73cef7d9268b32 | k053246 | 2 | good | - |
| 065-a12.1h | 1048576 | 321ed07a | 5b00ed676daeea974bdce6701667cfe573099dad | k053246 | 4 | good | - |
| 065-a11.1l | 1048576 | 46da948e | 168ac9178ee5bad5931557fb549e1237971d7839 | k053246 | 6 | good | - |
| 065-a06.1f | 2097152 | 5adbcee0 | 435feda697193bc51db80eba46be474cbbc1de4b | k054539 | 0 | good | - |
| xmen_eba.nv | 128 | 37f8e77a | 0b92caba33486c6fd104806aa96f735743bb2221 | eeprom | 0 | good | - |

### xmen2pa (clon de xmen)

X-Men (2 Players ver AAA)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 065-aaa04.10d | 131072 | 7f8b27c2 | 052db1f47671564a440544a41fc397a19d1aff3a | maincpu | 0 | good | - |
| 065-aaa05.10f | 131072 | 841ed636 | 33f96022ce3dae9b49eb51fd4e8f7387a1777002 | maincpu | 1 | good | - |
| 065-a02.9d | 262144 | b31dc44c | 4bdac05826b4d6d4fe46686ede5190e2f73eefc5 | maincpu | 80000 | good | 065-a02.9d |
| 065-a03.9f | 262144 | 13842fe6 | b61f094eb94336edb8708d3437ead9b853b2d6e6 | maincpu | 80001 | good | 065-a03.9f |
| 065-a01.6f | 131072 | 147d3a4d | a14409fe991e803b9e7812303e3a9ebd857d8b01 | audiocpu | 0 | good | 065-a01.6f |
| 065-a08.15l | 1048576 | 6b649aca | 2595f314517738e8614facf578cc951a6c36a180 | k052109 | 0 | good | 065-a08.15l |
| 065-a07.16l | 1048576 | c5dc8fc4 | 9887cb002c8b72be7ce933cb397f00cdc5506c8c | k052109 | 2 | good | 065-a07.16l |
| 065-a09.2h | 1048576 | ea05d52f | 7f2c14f907355856fb94e3a67b73aa1919776835 | k053246 | 0 | good | 065-a09.2h |
| 065-a10.2l | 1048576 | 96b91802 | 641943557b59b91f0edd49ec8a73cef7d9268b32 | k053246 | 2 | good | 065-a10.2l |
| 065-a12.1h | 1048576 | 321ed07a | 5b00ed676daeea974bdce6701667cfe573099dad | k053246 | 4 | good | 065-a12.1h |
| 065-a11.1l | 1048576 | 46da948e | 168ac9178ee5bad5931557fb549e1237971d7839 | k053246 | 6 | good | 065-a11.1l |
| 065-a06.1f | 2097152 | 5adbcee0 | 435feda697193bc51db80eba46be474cbbc1de4b | k054539 | 0 | good | 065-a06.1f |
| xmen_aaa.nv | 128 | 750fd447 | 27884c1ceb0b5174f7d06e1e06bbbd6d6c5b47e7 | eeprom | 0 | good | - |

### xmen2pe (clon de xmen)

X-Men (2 Players ver EAA)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 065-eaa04.10d | 131072 | 502861e7 | f96aab2d2006703065de5bd7e341f929d04f5f60 | maincpu | 0 | good | - |
| 065-eaa05.10f | 131072 | ca6071bf | 454ddc3b598389e960e87e577a01a7de71d1f591 | maincpu | 1 | good | - |
| 065-a02.9d | 262144 | b31dc44c | 4bdac05826b4d6d4fe46686ede5190e2f73eefc5 | maincpu | 80000 | good | 065-a02.9d |
| 065-a03.9f | 262144 | 13842fe6 | b61f094eb94336edb8708d3437ead9b853b2d6e6 | maincpu | 80001 | good | 065-a03.9f |
| 065-a01.6f | 131072 | 147d3a4d | a14409fe991e803b9e7812303e3a9ebd857d8b01 | audiocpu | 0 | good | 065-a01.6f |
| 065-a08.15l | 1048576 | 6b649aca | 2595f314517738e8614facf578cc951a6c36a180 | k052109 | 0 | good | 065-a08.15l |
| 065-a07.16l | 1048576 | c5dc8fc4 | 9887cb002c8b72be7ce933cb397f00cdc5506c8c | k052109 | 2 | good | 065-a07.16l |
| 065-a09.2h | 1048576 | ea05d52f | 7f2c14f907355856fb94e3a67b73aa1919776835 | k053246 | 0 | good | 065-a09.2h |
| 065-a10.2l | 1048576 | 96b91802 | 641943557b59b91f0edd49ec8a73cef7d9268b32 | k053246 | 2 | good | 065-a10.2l |
| 065-a12.1h | 1048576 | 321ed07a | 5b00ed676daeea974bdce6701667cfe573099dad | k053246 | 4 | good | 065-a12.1h |
| 065-a11.1l | 1048576 | 46da948e | 168ac9178ee5bad5931557fb549e1237971d7839 | k053246 | 6 | good | 065-a11.1l |
| 065-a06.1f | 2097152 | 5adbcee0 | 435feda697193bc51db80eba46be474cbbc1de4b | k054539 | 0 | good | 065-a06.1f |
| xmen_eaa.nv | 128 | 1cbcb653 | a86b4ad34ccbd868662ff8c61eb21ec07e8bf8b1 | eeprom | 0 | good | - |

### xmen2pj (clon de xmen)

X-Men (2 Players ver JAA)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 065-jaa04.10d | 131072 | 66746339 | 8cc5f5deb4178b0444ffc5974940a30cb003114e | maincpu | 0 | good | - |
| 065-jaa05.10f | 131072 | 1215b706 | b746dedab9c509b5cd941f0f4ddd3709e8a58cce | maincpu | 1 | good | - |
| 065-a02.9d | 262144 | b31dc44c | 4bdac05826b4d6d4fe46686ede5190e2f73eefc5 | maincpu | 80000 | good | 065-a02.9d |
| 065-a03.9f | 262144 | 13842fe6 | b61f094eb94336edb8708d3437ead9b853b2d6e6 | maincpu | 80001 | good | 065-a03.9f |
| 065-a01.6f | 131072 | 147d3a4d | a14409fe991e803b9e7812303e3a9ebd857d8b01 | audiocpu | 0 | good | 065-a01.6f |
| 065-a08.15l | 1048576 | 6b649aca | 2595f314517738e8614facf578cc951a6c36a180 | k052109 | 0 | good | 065-a08.15l |
| 065-a07.16l | 1048576 | c5dc8fc4 | 9887cb002c8b72be7ce933cb397f00cdc5506c8c | k052109 | 2 | good | 065-a07.16l |
| 065-a09.2h | 1048576 | ea05d52f | 7f2c14f907355856fb94e3a67b73aa1919776835 | k053246 | 0 | good | 065-a09.2h |
| 065-a10.2l | 1048576 | 96b91802 | 641943557b59b91f0edd49ec8a73cef7d9268b32 | k053246 | 2 | good | 065-a10.2l |
| 065-a12.1h | 1048576 | 321ed07a | 5b00ed676daeea974bdce6701667cfe573099dad | k053246 | 4 | good | 065-a12.1h |
| 065-a11.1l | 1048576 | 46da948e | 168ac9178ee5bad5931557fb549e1237971d7839 | k053246 | 6 | good | 065-a11.1l |
| 065-a06.1f | 2097152 | 5adbcee0 | 435feda697193bc51db80eba46be474cbbc1de4b | k054539 | 0 | good | 065-a06.1f |
| xmen_jaa.nv | 128 | 849a9e19 | bd335a2d33bf4433de4fd57b8108b216eb3a2cf1 | eeprom | 0 | good | - |

### xmen2pu (clon de xmen)

X-Men (2 Players ver UAB)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 065-uab04.10d | 131072 | ff003db1 | b8aeb98dc0a38f0bda152d893fb60679bbdbadb3 | maincpu | 0 | good | - |
| 065-uab05.10f | 131072 | 4e99a943 | 66b47de497a116b2002cc5496c1a3f4173a55bc5 | maincpu | 1 | good | - |
| 065-a02.9d | 262144 | b31dc44c | 4bdac05826b4d6d4fe46686ede5190e2f73eefc5 | maincpu | 80000 | good | 065-a02.9d |
| 065-a03.9f | 262144 | 13842fe6 | b61f094eb94336edb8708d3437ead9b853b2d6e6 | maincpu | 80001 | good | 065-a03.9f |
| 065-a01.6f | 131072 | 147d3a4d | a14409fe991e803b9e7812303e3a9ebd857d8b01 | audiocpu | 0 | good | 065-a01.6f |
| 065-a08.15l | 1048576 | 6b649aca | 2595f314517738e8614facf578cc951a6c36a180 | k052109 | 0 | good | 065-a08.15l |
| 065-a07.16l | 1048576 | c5dc8fc4 | 9887cb002c8b72be7ce933cb397f00cdc5506c8c | k052109 | 2 | good | 065-a07.16l |
| 065-a09.2h | 1048576 | ea05d52f | 7f2c14f907355856fb94e3a67b73aa1919776835 | k053246 | 0 | good | 065-a09.2h |
| 065-a10.2l | 1048576 | 96b91802 | 641943557b59b91f0edd49ec8a73cef7d9268b32 | k053246 | 2 | good | 065-a10.2l |
| 065-a12.1h | 1048576 | 321ed07a | 5b00ed676daeea974bdce6701667cfe573099dad | k053246 | 4 | good | 065-a12.1h |
| 065-a11.1l | 1048576 | 46da948e | 168ac9178ee5bad5931557fb549e1237971d7839 | k053246 | 6 | good | 065-a11.1l |
| 065-a06.1f | 2097152 | 5adbcee0 | 435feda697193bc51db80eba46be474cbbc1de4b | k054539 | 0 | good | 065-a06.1f |
| xmen_uab.nv | 128 | 79b76593 | f9921a2963f249fa341bfb57cc9e213e2efed9b9 | eeprom | 0 | good | - |

### xmena (clon de xmen)

X-Men (4 Players ver AEA)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 065-aea04.10d | 131072 | 0e8d2e98 | f58613bd8719566ae04d4b5f03864524a7c86a65 | maincpu | 0 | good | - |
| 065-aea05.10f | 131072 | 0b742a4e | ed9c986261e72af7a80b44f9c2c576c265807e90 | maincpu | 1 | good | - |
| 065-a02.9d | 262144 | b31dc44c | 4bdac05826b4d6d4fe46686ede5190e2f73eefc5 | maincpu | 80000 | good | 065-a02.9d |
| 065-a03.9f | 262144 | 13842fe6 | b61f094eb94336edb8708d3437ead9b853b2d6e6 | maincpu | 80001 | good | 065-a03.9f |
| 065-a01.6f | 131072 | 147d3a4d | a14409fe991e803b9e7812303e3a9ebd857d8b01 | audiocpu | 0 | good | 065-a01.6f |
| 065-a08.15l | 1048576 | 6b649aca | 2595f314517738e8614facf578cc951a6c36a180 | k052109 | 0 | good | 065-a08.15l |
| 065-a07.16l | 1048576 | c5dc8fc4 | 9887cb002c8b72be7ce933cb397f00cdc5506c8c | k052109 | 2 | good | 065-a07.16l |
| 065-a09.2h | 1048576 | ea05d52f | 7f2c14f907355856fb94e3a67b73aa1919776835 | k053246 | 0 | good | 065-a09.2h |
| 065-a10.2l | 1048576 | 96b91802 | 641943557b59b91f0edd49ec8a73cef7d9268b32 | k053246 | 2 | good | 065-a10.2l |
| 065-a12.1h | 1048576 | 321ed07a | 5b00ed676daeea974bdce6701667cfe573099dad | k053246 | 4 | good | 065-a12.1h |
| 065-a11.1l | 1048576 | 46da948e | 168ac9178ee5bad5931557fb549e1237971d7839 | k053246 | 6 | good | 065-a11.1l |
| 065-a06.1f | 2097152 | 5adbcee0 | 435feda697193bc51db80eba46be474cbbc1de4b | k054539 | 0 | good | 065-a06.1f |
| xmen_aea.nv | 128 | d73d4f20 | b39906eb59ecf8f1e8141b467021e0a581186d47 | eeprom | 0 | good | - |

### xmenaa (clon de xmen)

X-Men (4 Players ver ADA)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 065-ada04.10d | 131072 | b8276624 | 5b601393faa4bf578d84b590eb2360ad400368a5 | maincpu | 0 | good | - |
| 065-ada05.10f | 131072 | c68582ad | d2ca23cc0ad08e7f3d5c533f6fe43d4c215c114e | maincpu | 1 | good | - |
| 065-a02.9d | 262144 | b31dc44c | 4bdac05826b4d6d4fe46686ede5190e2f73eefc5 | maincpu | 80000 | good | 065-a02.9d |
| 065-a03.9f | 262144 | 13842fe6 | b61f094eb94336edb8708d3437ead9b853b2d6e6 | maincpu | 80001 | good | 065-a03.9f |
| 065-a01.6f | 131072 | 147d3a4d | a14409fe991e803b9e7812303e3a9ebd857d8b01 | audiocpu | 0 | good | 065-a01.6f |
| 065-a08.15l | 1048576 | 6b649aca | 2595f314517738e8614facf578cc951a6c36a180 | k052109 | 0 | good | 065-a08.15l |
| 065-a07.16l | 1048576 | c5dc8fc4 | 9887cb002c8b72be7ce933cb397f00cdc5506c8c | k052109 | 2 | good | 065-a07.16l |
| 065-a09.2h | 1048576 | ea05d52f | 7f2c14f907355856fb94e3a67b73aa1919776835 | k053246 | 0 | good | 065-a09.2h |
| 065-a10.2l | 1048576 | 96b91802 | 641943557b59b91f0edd49ec8a73cef7d9268b32 | k053246 | 2 | good | 065-a10.2l |
| 065-a12.1h | 1048576 | 321ed07a | 5b00ed676daeea974bdce6701667cfe573099dad | k053246 | 4 | good | 065-a12.1h |
| 065-a11.1l | 1048576 | 46da948e | 168ac9178ee5bad5931557fb549e1237971d7839 | k053246 | 6 | good | 065-a11.1l |
| 065-a06.1f | 2097152 | 5adbcee0 | 435feda697193bc51db80eba46be474cbbc1de4b | k054539 | 0 | good | 065-a06.1f |
| xmen_ada.nv | 128 | a77a3891 | 84ec257790d5c1859ffcbc9371a72ea99d7f8928 | eeprom | 0 | good | - |

### xmenj (clon de xmen)

X-Men (4 Players ver JBA)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 065-jba04.10d | 131072 | d86cf5eb | 8bf67eb6cdb7187142557c27b058282886984a61 | maincpu | 0 | good | - |
| 065-jba05.10f | 131072 | abbc8126 | 482a3c9be45b9d77460bd3df94e3c6cf285e63a2 | maincpu | 1 | good | - |
| 065-a02.9d | 262144 | b31dc44c | 4bdac05826b4d6d4fe46686ede5190e2f73eefc5 | maincpu | 80000 | good | 065-a02.9d |
| 065-a03.9f | 262144 | 13842fe6 | b61f094eb94336edb8708d3437ead9b853b2d6e6 | maincpu | 80001 | good | 065-a03.9f |
| 065-a01.6f | 131072 | 147d3a4d | a14409fe991e803b9e7812303e3a9ebd857d8b01 | audiocpu | 0 | good | 065-a01.6f |
| 065-a08.15l | 1048576 | 6b649aca | 2595f314517738e8614facf578cc951a6c36a180 | k052109 | 0 | good | 065-a08.15l |
| 065-a07.16l | 1048576 | c5dc8fc4 | 9887cb002c8b72be7ce933cb397f00cdc5506c8c | k052109 | 2 | good | 065-a07.16l |
| 065-a09.2h | 1048576 | ea05d52f | 7f2c14f907355856fb94e3a67b73aa1919776835 | k053246 | 0 | good | 065-a09.2h |
| 065-a10.2l | 1048576 | 96b91802 | 641943557b59b91f0edd49ec8a73cef7d9268b32 | k053246 | 2 | good | 065-a10.2l |
| 065-a12.1h | 1048576 | 321ed07a | 5b00ed676daeea974bdce6701667cfe573099dad | k053246 | 4 | good | 065-a12.1h |
| 065-a11.1l | 1048576 | 46da948e | 168ac9178ee5bad5931557fb549e1237971d7839 | k053246 | 6 | good | 065-a11.1l |
| 065-a06.1f | 2097152 | 5adbcee0 | 435feda697193bc51db80eba46be474cbbc1de4b | k054539 | 0 | good | 065-a06.1f |
| xmen_jba.nv | 128 | 7439cea7 | d34b8ed0549b0457362159098e5c86b1356e35d0 | eeprom | 0 | good | - |

### xmenja (clon de xmen)

X-Men (4 Players ver JEA)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 065-jea04.10d | 131072 | 655a61d6 | 30a50b0a13205252d1cec6b6a6300e25c2f376c6 | maincpu | 0 | good | - |
| 065-jea05.10f | 131072 | 7ea9fc84 | 767f957c0c2f6a2d938d9e37388a17a6bce01dd8 | maincpu | 1 | good | - |
| 065-a02.9d | 262144 | b31dc44c | 4bdac05826b4d6d4fe46686ede5190e2f73eefc5 | maincpu | 80000 | good | 065-a02.9d |
| 065-a03.9f | 262144 | 13842fe6 | b61f094eb94336edb8708d3437ead9b853b2d6e6 | maincpu | 80001 | good | 065-a03.9f |
| 065-a01.6f | 131072 | 147d3a4d | a14409fe991e803b9e7812303e3a9ebd857d8b01 | audiocpu | 0 | good | 065-a01.6f |
| 065-a08.15l | 1048576 | 6b649aca | 2595f314517738e8614facf578cc951a6c36a180 | k052109 | 0 | good | 065-a08.15l |
| 065-a07.16l | 1048576 | c5dc8fc4 | 9887cb002c8b72be7ce933cb397f00cdc5506c8c | k052109 | 2 | good | 065-a07.16l |
| 065-a09.2h | 1048576 | ea05d52f | 7f2c14f907355856fb94e3a67b73aa1919776835 | k053246 | 0 | good | 065-a09.2h |
| 065-a10.2l | 1048576 | 96b91802 | 641943557b59b91f0edd49ec8a73cef7d9268b32 | k053246 | 2 | good | 065-a10.2l |
| 065-a12.1h | 1048576 | 321ed07a | 5b00ed676daeea974bdce6701667cfe573099dad | k053246 | 4 | good | 065-a12.1h |
| 065-a11.1l | 1048576 | 46da948e | 168ac9178ee5bad5931557fb549e1237971d7839 | k053246 | 6 | good | 065-a11.1l |
| 065-a06.1f | 2097152 | 5adbcee0 | 435feda697193bc51db80eba46be474cbbc1de4b | k054539 | 0 | good | 065-a06.1f |
| xmen_jea.nv | 128 | df5b6bc6 | 42fff0793bb1488bcdd69c39a8c5f58cdf39e1ff | eeprom | 0 | good | - |

### xmenu (clon de xmen)

X-Men (4 Players ver UBB)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 065-ubb04.10d | 131072 | f896c93b | 0bee89fe4d36a9b2ded864770198eb2df6903580 | maincpu | 0 | good | - |
| 065-ubb05.10f | 131072 | e02e5d64 | 9838c1cf9862db3ca70a23ef5f3c5883729c4e0c | maincpu | 1 | good | - |
| 065-a02.9d | 262144 | b31dc44c | 4bdac05826b4d6d4fe46686ede5190e2f73eefc5 | maincpu | 80000 | good | 065-a02.9d |
| 065-a03.9f | 262144 | 13842fe6 | b61f094eb94336edb8708d3437ead9b853b2d6e6 | maincpu | 80001 | good | 065-a03.9f |
| 065-a01.6f | 131072 | 147d3a4d | a14409fe991e803b9e7812303e3a9ebd857d8b01 | audiocpu | 0 | good | 065-a01.6f |
| 065-a08.15l | 1048576 | 6b649aca | 2595f314517738e8614facf578cc951a6c36a180 | k052109 | 0 | good | 065-a08.15l |
| 065-a07.16l | 1048576 | c5dc8fc4 | 9887cb002c8b72be7ce933cb397f00cdc5506c8c | k052109 | 2 | good | 065-a07.16l |
| 065-a09.2h | 1048576 | ea05d52f | 7f2c14f907355856fb94e3a67b73aa1919776835 | k053246 | 0 | good | 065-a09.2h |
| 065-a10.2l | 1048576 | 96b91802 | 641943557b59b91f0edd49ec8a73cef7d9268b32 | k053246 | 2 | good | 065-a10.2l |
| 065-a12.1h | 1048576 | 321ed07a | 5b00ed676daeea974bdce6701667cfe573099dad | k053246 | 4 | good | 065-a12.1h |
| 065-a11.1l | 1048576 | 46da948e | 168ac9178ee5bad5931557fb549e1237971d7839 | k053246 | 6 | good | 065-a11.1l |
| 065-a06.1f | 2097152 | 5adbcee0 | 435feda697193bc51db80eba46be474cbbc1de4b | k054539 | 0 | good | 065-a06.1f |
| xmen_ubb.nv | 128 | 52f334ba | 171c22b5ac41bcbbcfc31528cf49c096f6829a72 | eeprom | 0 | good | - |

### xmenua (clon de xmen)

X-Men (4 Players ver UEB)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 065-ueb04.10d | 131072 | eee4e7ef | 72fe588bc58c692e7f9891f3e89c7d6fcc28c480 | maincpu | 0 | good | - |
| 065-ueb05.10f | 131072 | c3b2ffde | 27b32429c8c35cf15d1e5437535c4c335eee2118 | maincpu | 1 | good | - |
| 065-a02.9d | 262144 | b31dc44c | 4bdac05826b4d6d4fe46686ede5190e2f73eefc5 | maincpu | 80000 | good | 065-a02.9d |
| 065-a03.9f | 262144 | 13842fe6 | b61f094eb94336edb8708d3437ead9b853b2d6e6 | maincpu | 80001 | good | 065-a03.9f |
| 065-a01.6f | 131072 | 147d3a4d | a14409fe991e803b9e7812303e3a9ebd857d8b01 | audiocpu | 0 | good | 065-a01.6f |
| 065-a08.15l | 1048576 | 6b649aca | 2595f314517738e8614facf578cc951a6c36a180 | k052109 | 0 | good | 065-a08.15l |
| 065-a07.16l | 1048576 | c5dc8fc4 | 9887cb002c8b72be7ce933cb397f00cdc5506c8c | k052109 | 2 | good | 065-a07.16l |
| 065-a09.2h | 1048576 | ea05d52f | 7f2c14f907355856fb94e3a67b73aa1919776835 | k053246 | 0 | good | 065-a09.2h |
| 065-a10.2l | 1048576 | 96b91802 | 641943557b59b91f0edd49ec8a73cef7d9268b32 | k053246 | 2 | good | 065-a10.2l |
| 065-a12.1h | 1048576 | 321ed07a | 5b00ed676daeea974bdce6701667cfe573099dad | k053246 | 4 | good | 065-a12.1h |
| 065-a11.1l | 1048576 | 46da948e | 168ac9178ee5bad5931557fb549e1237971d7839 | k053246 | 6 | good | 065-a11.1l |
| 065-a06.1f | 2097152 | 5adbcee0 | 435feda697193bc51db80eba46be474cbbc1de4b | k054539 | 0 | good | 065-a06.1f |
| xmen_ueb.nv | 128 | db85fef4 | 9387d2f4dbb3cb5cdf59d2304393ac50b3c12ebe | eeprom | 0 | good | - |

## CPU principal

- Modelo según MAME: Motorola MC68000 (`maincpu`).
- Reloj del dispositivo en MAME: 16000000 Hz. Puede ser un múltiplo del reloj efectivo del bus.
- Reloj efectivo del bus: 16 MHz, el que declara MAME para el dispositivo (`mame -listxml`). Cada acceso al bus cuenta 4
  ciclos del 68000; los ciclos contra MAME se miden en G2.
- Mapa de memoria (ROM, RAM, E/S y chips, con direcciones): medido en MAME 0.289 con scripts de Lua (mapa de direcciones del
  dispositivo, accesos del programa y lecturas de prueba); el código de MAME no se copia. Las direcciones sin dispositivo y
  las de solo escritura se leen como 0 (medido en 0x040000, 0x105000, 0x10C000, 0x114000, 0x198000, 0x200000, 0x400000,
  0x800000 y 0xFFFFFE).

  | Direcciones | Qué es | Compuerta |
  |---|---|---|
  | 0x000000-0x0FFFFF | ROM, 1 MB: dos archivos propios de cada set entrelazados por byte en 0x000000, un hueco de ceros desde 0x040000 y los dos comunes en 0x080000. La del cargador es, byte a byte, la que ve MAME en los 11 sets | G1 (hecha) |
  | 0x100000-0x100FFF | RAM de sprites del K053247, 4 KB | G1 (hecha) |
  | 0x101000-0x101FFF | RAM, 4 KB | G1 (hecha) |
  | 0x104000-0x104FFF | RAM de paleta, 4 KB | G1 (hecha) |
  | 0x108000-0x108001 | Registro de control (escritura) | G2 |
  | 0x108020-0x108027 | Registros del K053246 (escritura, por bytes) | G2 y G4 |
  | 0x108040-0x108049 | K054321: activar, reiniciar y subir el volumen | G5 (hecha) |
  | 0x10804C y 0x10804E | Latches de sonido hacia el Z80 (byte bajo) | G2 y G5 (hecha) |
  | 0x108050 | K054321: ocupado (lectura) | G5 (hecha) |
  | 0x108054 | Latch de sonido que deja el Z80 (lectura, byte bajo) | G2 y G5 (hecha) |
  | 0x108060-0x10807F | Registros del K053251 (escritura, byte bajo) | G4 |
  | 0x10A000-0x10A001 | Lectura: puerto de los jugadores 2 y 4. Escritura: perro guardián | G2 |
  | 0x10A002-0x10A003 | Puerto de los jugadores 1 y 3 | G2 |
  | 0x10A004-0x10A005 | Puerto de la EEPROM: Start 1P a 4P, servicio y el dato de la ER5911 | G2 |
  | 0x10A00C-0x10A00D | Lectura de la ROM de sprites a través del K053246 | G2 |
  | 0x110000-0x113FFF | RAM de trabajo, 16 KB | G1 (hecha) |
  | 0x18C000-0x197FFF | K052109, solo los bytes impares (los pares se leen como 0 y no escriben) | G1 (la RAM), G4 |

- Vector y nivel de la IRQ de vídeo: dos autovectores. Nivel 3 (vector 27, dirección 0x6C) al empezar el VBlank, en la línea
  240; nivel 5 (vector 29, dirección 0x74) en la línea 0. En el padre apuntan a 0x003072 y 0x003042. La primera llega en
  torno al cuadro 896, después de que el programa compruebe su ROM.

## CPU de sonido y chips

- Zilog Z80 (`audiocpu`, cpu): 8000000 Hz.
- YM2151 OPM (`ymsnd`, audio): 4000000 Hz.
- Konami 054539 ADPCM (`k054539`, audio): 18432000 Hz.
- Dispositivos según MAME: `m68000`, `timer`, `er5911_8`, `k052109`, `k053247`, `k053251`, `z80`, `k054321`, `generic_latch_8`, `generic_latch_8`, `generic_latch_8`, `ym2151`, `k054539`.
- Mapa de memoria de la CPU de sonido y de los chips (medido en MAME 0.289: mapa de direcciones del dispositivo; no tiene
  espacio de puertos):

  | Del Z80 | Qué es | Compuerta |
  |---|---|---|
  | 0x0000-0x7FFF | ROM (`065-a01.6f`, la misma en los 11 sets) | G1 (cargada), G5 (hecha) |
  | 0x8000-0xBFFF | ROM con banco | G5 (hecha) |
  | 0xC000-0xDFFF | RAM, 8 KB | G5 (hecha) |
  | 0xE000-0xE22F | K054539 | G5 (hecha) |
  | 0xE800-0xE801 (espejo en 0xEC00) | YM2151 | G5 (hecha) |
  | 0xF000 | Latch hacia el 68000 (escritura) | G5 (hecha) |
  | 0xF002 y 0xF003 | Latches que dejó el 68000 (lectura) | G5 (hecha) |
  | 0xF800 | Banco de ROM (escritura) | G5 (hecha) |

  Las escrituras a 0x108000-0x108001 con el bit 10 en su flanco de subida piden la IRQ del Z80 (de retención, `HOLD_LINE` en
  MAME) y el bit 11 a 0 calla la salida. El NMI no se usa: MAME no conecta el temporizador del K054539.

- **Audio (G5):** estéreo a 48 000 Hz como MAME. El YM2151 (62 500 Hz) pasa por el remuestreador `lofi` y entra a 0,20; la salida
  0 de cada chip va al canal derecho y la 1 al izquierdo; el K054321 pone el volumen de cada canal (`2^((v - 40) / 10)`). El WAV
  es el de MAME muestra a muestra, salvo que MAME pierde 388 muestras al reprogramarse el volumen (t = 15,13 s), antes del
  primer sonido.

## Vídeo

- Pantalla `screen`: raster, 304x224 visibles, rotación 0, 59.185606 Hz.
- Reloj de píxel 6000000 Hz; total 384x264; horizontal visible 8 a 312, vertical visible 16 a 240.
- IRQ de nivel 5 en la línea 0, hasta que la CPU la atiende.
- IRQ de nivel 3 en la línea 240, hasta que la CPU la atiende.
- Perro guardián de 3 s.
- Línea en la que se pide la IRQ de vídeo: la 240 (nivel 3, inicio del VBlank); otra de nivel 5 en la línea 0.
- **Tiles (G4):** el K052109, con tres capas (FIX, A y B). La RAM extra de 0x4000-0x57FF lleva el byte alto del código de cada
  tile; el byte bajo está en 0x2000 y el atributo en 0x0000. El número de color es `(atributo & 0xF0) >> 4` en la capa FIX y
  `(atributo & 0x7C) >> 2` en las A y B; los dos bits de banco del chip no se sustituyen (0x1C00 = 0x50).
- **Mezcla (G4):** el K053251 da la base de color y la prioridad de cada entrada: CI3 capa FIX, CI0 capa A, CI2 capa B, CI1
  sprites y CI4 el fondo (la pluma `16·base + 1`). Las capas se dibujan de la de más valor de prioridad a la de menos. Un sprite
  queda detrás de las capas según `(atributo & 0xE0) >> 4` y su color es `base + (atributo & 0x1F)`.
- **Sprites (G4):** el K053246/K053247 lee directamente la RAM que escribe el 68000 (0x100000, 256 de 16 bytes), sin el DMA con
  filtro de Simpsons: los de orden 0 también se dibujan (la flecha de «MOVE ON»). Desplazamientos (53, -2) como en MAME (en el
  núcleo, `dx` = 53 − 96). El zoom toma los píxeles como MAME (`muestreo_mame`); la sombra es el color por 0,6.
- **Paleta:** xBGR de 5 bits (8 bits = c·8 + c/4). Una entrada que el juego no ha escrito se ve en MAME con su color inicial (los
  tres bits bajos de su número como R, G y B): así salen rojos los fotogramas 1-147.
- **Qué imagen sale:** la del fotograma k usa el estado al terminar ese fotograma.

## Almacenamiento

- Según MAME: `er5911_8`.
- Imagen de fábrica que trae el set: `xmen_eba.nv`.
- Líneas (medidas en MAME 0.289): registro de control 0x108000, byte bajo, DI en el bit 2, CLK en el 3 y CS en el 4; el
  puerto 0x10A004 da la salida de la EEPROM en el bit 6 y la de listo en el 7. Al escribir, la línea de listo baja 1750 µs
  (como MAME): sin eso, el modo de prueba, que graba las 128 celdas, va adelantado hasta 39 fotogramas.
- Interruptores DIP: ninguno según MAME (los ajustes viven en la EEPROM o no existen).

## Entradas

- Jugadores: 4; monedas: 4; servicio: sí.
- Control `joy`, 8 vías, 3 botones: jugadores 1, 2, 3, 4.
- Puertos, activos bajos (medidos en MAME 0.289): 0x10A002, P1 en el byte bajo (arriba 0x01, abajo 0x02, izquierda 0x04,
  derecha 0x08, B1 0x10, B2 0x20, B3 0x40 y moneda 0x80) y P3 en el alto; 0x10A000, P2 y P4 igual; 0x10A004, Start 1P a 4P
  (0x0100, 0x0200, 0x0400 y 0x0800), servicio 1 a 4 (0x0001 a 0x0008) y el modo de prueba (0x4000).
- Entrada de prueba del oráculo (moneda, start, botones y en qué cuadro), por fotograma k desde el reset: moneda 1 en los
  fotogramas 300-302 de cada 500, start 1 en los 330-332, y P1 con un mando distinto cada 40 fotogramas, pulsado los 8
  primeros (`((k // 40) * 7 + 1) % 8`: bits 0-6; el 7 no pulsa nada). El arranque dura hasta el fotograma 896, así que la
  primera moneda que cuenta es la del 1300.

## Cuadro del oráculo

- IRQ de la CPU principal que cuenta como cuadro: la de nivel 3 (vector 0x6C), al empezar el vblank. Las dos IRQ (3 y 5)
  solo llegan con las del K052109 habilitadas (bit 2 de 0x1D00 en el chip).
- Punto de muestra (el contexto ya apilado, antes de la primera instrucción del manejador): la lectura del vector 0x6C.

## Regiones del oráculo

Una línea por región, con el formato de `# region` del volcado: `- nombre fuente dirección tamaño` (hexadecimal).
Debe haber una región sin la cima de la pila (nombre terminado en `_sin_pila`) o una línea `Sin pila: no aplica porque …`.
Si la pila queda en medio de la RAM, un tramo por cada lado (por ejemplo `ram_baja_sin_pila` y `ram_alta_sin_pila`); anota aquí el rango de cada pila.

- ram main 110000 4000
- ram2 main 101000 1000
- pal main 104000 1000
- zram audio c000 2000
- ram_sin_pila main 110000 3d00

`zram` (G5) es la RAM del Z80, 8 KB, la del instante del vblank y no la de la lectura del vector: entre los dos el Z80 sigue
corriendo.

Pilas (6000 fotogramas, `xmenrun --pila`): la de usuario nace en 0x113E00 y baja hasta 0x113DCA; la de supervisor nace en
0x114000 y baja hasta 0x113FB2. La región sin pila acaba en 0x113D00.

## Procedencia

| Componente | Origen | Licencia | Versión fijada |
|---|---|---|---|
| CPU principal (Motorola MC68000) | [`nucleos/m68k`](../../nucleos/m68k/PROCEDENCIA.md) de este repo, sin cambios; el recompilador es [`nucleos/m68k_gen`](../../nucleos/m68k_gen/PROCEDENCIA.md) | MIT (retrorecomp y este repo, mismo titular) | retrorecomp `5ba5ae2ac22db1c28ff2ba7958d28154b9764b1f`; este repo (G1) |
| Zilog Z80 | [`nucleos/z80`](../../nucleos/z80/PROCEDENCIA.md) de este repo, sin cambios | MIT (retrorecomp, mismo titular) | retrorecomp `e6ec57a29983ef8dedec2348b8579d193115470e` |
| YM2151 OPM | [`nucleos/ym2151`](../../nucleos/ym2151/PROCEDENCIA.md) de este repo | BSD-3-Clause (ymfm, Aaron Giles), con su aviso completo | El de este repo |
| Konami 054539 ADPCM | [`nucleos/k054539`](../../nucleos/k054539/PROCEDENCIA.md): no hay núcleo MIT, es un port a C de `src/devices/sound/k054539.cpp` de MAME, con su aviso | BSD-3-Clause (MAME) | `mame0289` |
| Chips de vídeo | [`nucleos/k052109`](../../nucleos/k052109/PROCEDENCIA.md), [`nucleos/k053247`](../../nucleos/k053247/PROCEDENCIA.md) y [`nucleos/k053251`](../../nucleos/k053251/PROCEDENCIA.md) de este repo. MAME 0.289 solo como referencia de datos y comportamiento | MIT (este repo, mismo titular que `simpsons-arcade-recomp`) | Este repo |
| K054321 (volumen y latches) | [`nucleos/k054321`](../../nucleos/k054321/PROCEDENCIA.md), port de `src/devices/sound/k054321.cpp` de MAME, con su aviso | BSD-3-Clause (MAME) | `mame0289` |
| Cargador de sets y EEPROM | El común ([`placas/comun`](../../placas/comun/README.md)) con `src/xmen_load.c`, [`nucleos/sha1`](../../nucleos/sha1/PROCEDENCIA.md) y `nucleos/crc32`. EEPROM: [`nucleos/er5911`](../../nucleos/er5911/PROCEDENCIA.md) (G2) | MIT (este repo; `sha1` es de retrorecomp, mismo titular) | Este repo (G1); er5911 de Sunset `86f05bd` |

**Búsqueda de código con licencia MIT antes de escribir núcleos (2026-12-23).**
- **K054539:** no apareció ningún núcleo MIT (búsqueda de repos y de código en GitHub y búsqueda web). Lo que hay son MAME y sus
  forks y ports (BSD-3-Clause, `src/devices/sound/k054539.cpp`), reproductores VGM que solo leen la cabecera, y FPGA en Verilog
  sin licencia declarada o GPL (`jotego/jtcores`).
- **K054321:** no apareció nada; es un enlace de latches y un volumen, y va como port del de MAME (BSD-3-Clause).
- **K052109, K053246/K053247 y K053251:** no apareció ninguno MIT (`RndMnkIII/k052109_verilog` es Verilog sin licencia). Ya estaban
  en este repo y pasaron a `nucleos/` en lugar de copiarse.
- **Recompilador de X-Men:** no apareció ninguno MIT. El del 68000 es `nucleos/m68k_gen`, de este repo.

## Sets que no se soportan

- **`xmen6p` y `xmen6pu`** (6 jugadores, dos pantallas de 288x224): no caben en `frontal`, que tiene 4 jugadores
  (`ARCADE_JUGADORES`) y una sola imagen. Quedan en la lista de revisión final.
- **`xmenabl`** (pirata): otro hardware según `mame -listxml` (sin Z80 ni YM2151, con un OKI MSM6295).
