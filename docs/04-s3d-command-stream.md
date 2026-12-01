# Formato de comandos S3D

## Comando de escritura de registros

El ICD y el HAL hablan con la GPU mediante comandos BCI de 32 bits:

```
0x96 0N RRRR
```

| Campo | Bits | Significado |
|---|---|---|
| `0x96` | 31:24 | Opcode “escribe registros” |
| `N` | 23:16 | Número de dwords − 1 |
| `RRRR` | 15:0 | Registro destino |

El comando va seguido de `N+1` dwords de datos.

### Ejemplos reales

| Comando | Dwords | Registro | Uso |
|---|---:|---:|---|
| `0x96004164` | 1 | `0x4164` | Control T&L |
| `0x960040fc` | 1 | `0x40fc` | Máscara de luces |
| `0x96014180` | 2 | `0x4180` | Viewport (2 dwords) |
| `0x96034168` | 4 | `0x4168` | Viewport (4 dwords) |
| `0x9603413c` | 4 | `0x413c` | Constantes de niebla |
| `0x9604412c` | 5 | `0x412c` | Ojo + niebla |
| `0x96084110` | 9 | `0x4110` | Viewport (9 dwords) |
| `0x96094185` | 10 | `0x4185` | Etapa de textura |
| `0x960f4100` | 16 | `0x4100` | Matriz 4×4 |
| `0x960f411c` | 16 | `0x411c` | Matriz 4×4 |
| `0x960f4140` | 16 | `0x4140` | Matriz 4×4 |
| `0x96134000` | 20 | `0x4000` | Bloque de luz 0 |
| `0x96134020` | 20 | `0x4020` | Bloque de luz 1 |
| `0x961340e0` | 20 | `0x40e0` | Bloque de luz 7 |
| `0x960d4167` | 14 | `0x4167` | Viewport/scissor/fog |
| `0x9603417a` | 4 | `0x417a` | Viewport/scissor |
| `0x9603416e` | 4 | `0x416e` | Color de niebla |
| `0x96024175` | 3 | `0x4175` | Control (clip/guard-band) |

## Otros comandos observados

| Comando | Dónde | Significado |
|---|---|---|
| `0xc0030000` | ICD `0x695482d0` | Cabecera de bloque de estado 3D |
| `0xc0020000` | ICD `0x69547f20` | Cabecera de bloque de estado 2D |
| `0xc0040000` | HAL | Cabecera de bloque de estado 3D |
| `0x4bcc0c40` | ICD `0x695573d0` | Subida de paleta de textura (512 bytes) |
| `0x4bcc0d40` | S2KDLL | Blit 2D |
| `0x4bcc8c00` | S2KDLL | Blit 2D |
| `0x96005070` | ICD `0x695a5305`, HAL `0xb00bd764` | Page-flip / display |
| `0x96005071` | ICD `0x695a5315`, HAL `0xb00bd96c` | Offset de display |

## Bloques de registros

| Bloque | Contenido | Documentación |
|---|---|---|
| `0x3000` | 2D | — |
| `0x4000` | Luces S3TL (8 × 20 dwords) + ambiente global + máscara | Inferido |
| `0x4100` | Matrices S3TL, viewport, ojo, niebla, control + rasterizador/texturas | Inferido |
| `0x5000` | Display / page-flip / 2D | Parcial (manual Savage3D) |

## Comandos `0x96` del volcado T&L

La función `0x69548290` emite, en este orden:

```text
0xc0030000                      ; cabecera de estado 3D
0x96024175 + 3 dwords           ; control (si ctx+0x32f4 != 0)
0x96134000 + 20 dwords          ; luz 0
0x96134020 + 20 dwords          ; luz 1
0x96134040 + 20 dwords          ; luz 2
0x96134060 + 20 dwords          ; luz 3
0x96134080 + 20 dwords          ; luz 4
0x961340a0 + 20 dwords          ; luz 5
0x961340c0 + 20 dwords          ; luz 6
0x961340e0 + 20 dwords          ; luz 7
0x960340f8 + 4 dwords           ; ambiente global
0x960040fc + 1 dword            ; máscara de luces
0x960f4100 + 16 dwords          ; matriz A (modelview)
0x96084110 + 9 dwords           ; viewport
0x960f411c + 16 dwords          ; matriz B (proyección)
0x9604412c + 5 dwords           ; ojo + niebla
0x9603413c + 4 dwords           ; constantes de niebla
0x960f4140 + 16 dwords          ; matriz C (textura)
0x96004164 + 1 dword            ; control T&L
```

Después continúa con el estado del rasterizador y de las etapas de textura
(`0x4167`, `0x417a`, `0x4180`, `0x4183…`).

## Notas

- El campo de registro es de 16 bits, así que el bloque `0x4000` y el `0x4100`
  son espacios de registros distintos dentro del mismo comando.
- El comando `0x96` no distingue entre “rasterizador” y “T&L”: el significado
  del bloque depende del **modo** activo.
- El bloque `0x4000` está multiplexado: el HAL lo usa para su rasterizador
  (`0xb00d0716`) y el ICD para las luces. La conmutación no está documentada.
