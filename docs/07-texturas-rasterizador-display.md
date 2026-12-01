# Texturas, rasterizador y display

## Etapas de textura: `0x4183`–`0x41b3`

El rango `0x4183`–`0x41b3` **no son luces**: son **4 etapas de textura**, cada
una de **12 dwords** (0x30 bytes).

| Etapa | Base en el contexto | Registros |
|---:|---:|---|
| 0 | `ctx+0x338c` | `0x4183`, `0x4184`, `0x4185` + 10 dwords |
| 1 | `ctx+0x33bc` | `0x418f`, `0x4190`, `0x4191` + 10 dwords |
| 2 | `ctx+0x33ec` | `0x419b`, `0x419c`, `0x419d` + 10 dwords |
| 3 | `ctx+0x341c` | `0x41a7`, `0x41a8`, `0x41a9` + 10 dwords |

Cada etapa tiene:

- 1 dword de control (`0x4183`, `0x418f`, `0x419b`, `0x41a7`),
- 1 dword adicional (`0x4184`, `0x4190`, `0x419c`, `0x41a8`),
- 10 dwords de parámetros (`0x4185`…),
- y un bloque final de 4 dwords en `0x41b3` (desde `ctx+0x344c`).

### Identificación

La función `0x69549300` procesa parámetros de textura y compara con las
constantes de filtros de OpenGL:

| Constante | Valor | Filtro |
|---|---:|---|
| `GL_NEAREST` | `0x2600` | Filtro |
| `GL_LINEAR` | `0x2601` | Filtro |
| `GL_NEAREST_MIPMAP_NEAREST` | `0x2700` | Filtro mipmap |
| `GL_LINEAR_MIPMAP_NEAREST` | `0x2701` | Filtro mipmap |
| `GL_NEAREST_MIPMAP_LINEAR` | `0x2702` | Filtro mipmap |
| `GL_LINEAR_MIPMAP_LINEAR` | `0x2703` | Filtro mipmap |

También manipula los grupos `ctx+0x338c`, `0x33bc`, `0x33ec`, `0x341c` y usa el
bit `0x800000` del primer dword de cada grupo (`and [esi+0x338c],0xff7fffff`).
Eso confirma que son **etapas de textura**, no luces.

### Controles por defecto

En la inicialización del contexto (`0x69547560`):

| Etapa | Control inicial |
|---:|---:|
| 0 | `0` |
| 1 | `0x21000000` |
| 2 | `0x06000000` |
| 3 | `0x27000000` |

Son valores de **blend/color op** de las etapas.

## Estado del rasterizador: `0x4167`, `0x417a`, `0x4180`

Después de las matrices, el volcado emite:

| Comando | Dwords | Registro | Origen | Uso |
|---|---:|---:|---|---|
| `0x960d4167` | 14 | `0x4167` | `ctx+0x3804`, `0x3350`..`0x335c`, `0x330c`, `0x3360`, `0x37ec`..`0x37f8`, `0x3364`..`0x336c` | Viewport/scissor/fog |
| `0x9603417a` | 4 | `0x417a` | `ctx+0x3370`..`0x337c` | Viewport/scissor |
| `0x96014180` | 2 | `0x4180` | `ctx+0x3380`, `0x3384` | Estado adicional |
| `0x96004183` | 1 + 10 | `0x4183` | `ctx+0x338c`.. | Etapa de textura 0 |

El bloque de 14 dwords de `0x4167` es el **estado combinado** de viewport,
scissor y niebla. Es el que usa el rasterizador para saber dónde y cómo dibujar.

## Viewport / scissor

La función `0x69547380`:

1. Lee las dimensiones de la superficie destino (`ctx+0x1e88`) y el modo de
   display (`ctx+0x2f8c`).
2. Calcula campos **fixed-point** en:
   - `ctx+0x3350`..`0x335c` (4 dwords),
   - `ctx+0x3378`..`0x337c` (2 dwords),
   - `ctx+0x3364`..`0x336c` (3 dwords),
   - `ctx+0x3370`..`0x3374` (2 dwords).
3. Emite `0x96034168` (4 dwords) y `0x9601417c` (2 dwords).

En el volcado T&L, el bloque `0x4167` incluye parte de estos valores.

## Display / page-flip: `0x5000`

El bloque `0x5000` es de **display / 2D**, no de T&L.

| Registro | Dónde | Uso |
|---|---|---|
| `0x5070` | ICD `0x695a5305`, HAL `0xb00bd764` | Page-flip |
| `0x5071` | ICD `0x695a5315`, HAL `0xb00bd96c` | Offset de display |

Aparecen en:

- la ruta de `DrvSwapBuffers` / WGL (`0x695a5305`, `0x695a5315`),
- la ruta de page-flip de D3D (`0xb00bd764`, `0xb00bd96c`).

No tienen relación con el T&L.

## Paleta y blits 2D

| Comando | Dónde | Uso |
|---|---|---|
| `0x4bcc0c40` | ICD `0x695573d0` | Subida de paleta de textura (512 bytes) |
| `0x4bcc0d40` | S2KDLL | Blit 2D |
| `0x4bcc8c00` | S2KDLL | Blit 2D |

La función `0x6955a450` convierte 256 entradas de paleta de 16 bits y llama a
`0x695573d0`, que emite el comando con:

- `[eax+4] = count`
- `[eax+8] = 0x10100100`
- `[eax+0xc] = 0`
- `[eax+0x10] = 0x10100`
- copia 512 bytes desde `[esi+0x10c]`
- tamaño `0x214`

## Resumen

- `0x4183`–`0x41b3`: **4 etapas de textura**, 12 dwords cada una.
- `0x4167`/`0x417a`/`0x4180`: **estado del rasterizador** (viewport, scissor,
  fog).
- `0x5000`: **display / page-flip / 2D**, no T&L.
- `0x4bcc0c40`: **paleta**, no T&L.
