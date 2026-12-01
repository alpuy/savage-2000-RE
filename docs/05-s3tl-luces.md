# S3TL: las 8 luces

> **Nivel de evidencia:** el bloque `0x4000` del S3TL no está documentado
> públicamente. La interpretación como “8 luces de 20 dwords” es **inferida**
> a partir de:
>
> - el número de bloques (8, igual que el máximo de luces de OpenGL),
> - la periodicidad (`0x20` dwords = 32 dwords por luz, 20 usados),
> - la función `glLightfv` que los alimenta,
> - el tamaño y el contenido fixed-point de cada bloque.

## Layout en el contexto

Cada luz ocupa **20 dwords** (80 bytes) en el contexto del ICD:

| Luz | Base en el contexto |
|---:|---:|
| 0 | `ctx+0x349c` |
| 1 | `ctx+0x34ec` |
| 2 | `ctx+0x353c` |
| 3 | `ctx+0x358c` |
| 4 | `ctx+0x35dc` |
| 5 | `ctx+0x362c` |
| 6 | `ctx+0x367c` |
| 7 | `ctx+0x36cc` |

Paso: `0x50` bytes (20 dwords).

## Subida al hardware

La función `0x69548313`–`0x695483f0` emite los 8 comandos:

```asm
69548313: mov DWORD PTR [ebx],0x96134000   ; 20 dwords -> 0x4000
6954832a: mov ecx,0x14
6954832f: rep movs DWORD PTR es:[edi],DWORD PTR ds:[esi]  ; ctx+0x349c
...
69548331: mov DWORD PTR [ebx-4],0x96134020 ; 20 dwords -> 0x4020
...
695483d9: mov DWORD PTR [ebx-4],0x961340e0 ; 20 dwords -> 0x40e0
```

Es decir:

```
0x4000 + n*0x20  <-  20 dwords desde ctx+0x349c + n*0x50
```

El registro `0x4000` es el bloque de **constantes de luz** del S3TL. El paso
`0x20` dwords (32 dwords) deja 12 dwords de hueco por luz; probablemente son
campos reservados o de alineación.

## Origen: `glLightfv`

La función `0x69544d40` escribe una luz concreta:

- Calcula la base: `ctx + 0x349c + index*0x50`.
- Copia 20 dwords desde el objeto de luz de OpenGL.
- Marca la luz como “sucia” en el array de flags `ctx+0x345c + index*8`.
- Convierte posiciones/colores a **fixed-point** (se ven `fld`/`fmul`/`fistp`
  y constantes de escala).

Los `pname` de `glLightfv` se comprueban en:

| Dirección | `pname` | Constante GL |
|---|---:|---|
| `0x69514da8` | `0x1200` | `GL_AMBIENT` |
| `0x69514f13` | `0x1201` | `GL_DIFFUSE` |
| `0x69518a17` | `0x1202` | `GL_SPECULAR` |
| `0x69582bc2` | — | (otra ruta) |
| `0x6958e423` | — | (otra ruta) |

La posición (`GL_POSITION`, `0x1203`), la dirección del spot
(`GL_SPOT_DIRECTION`, `0x1204`), el exponente/cutoff y las atenuaciones se
procesan en la misma función o en funciones cercanas.

## Contenido probable de cada bloque

Por analogía con OpenGL y con el tamaño de 20 dwords:

| Offset | Campo probable |
|---:|---|
| `0x00`–`0x0c` | posición / dirección (4 dwords) |
| `0x10`–`0x1c` | ambiente (4 dwords) |
| `0x20`–`0x2c` | difusa (4 dwords) |
| `0x30`–`0x3c` | especular (4 dwords) |
| `0x40`–`0x4c` | spot / atenuación (4 dwords) |

> **Inferido.** El orden exacto no está confirmado; habría que trazar la
> función `0x69544d40` campo a campo y contrastarlo con un volcado dinámico.

## Ambiente global y máscara

| Registro | Origen | Significado |
|---|---|---|
| `0x40f8` | `ctx+0x371c`..`0x3728` (4 dwords) | Ambiente global (`GL_LIGHT_MODEL_AMBIENT`) |
| `0x40fc` | `ctx+0x372c` (1 dword) | Máscara de luces / control del modelo de iluminación |

La función `0x69544c00` implementa `glLightModelfv`:

- Escribe `ctx+0x371c`..`0x3728` (ambiente global).
- Escribe `ctx+0x372c` (control; incluye bits de modelo de iluminación y
  posiblemente el enable de `GL_LIGHTING`).
- Marca el byte `ctx+0x32ec` bit `0x1`.

El volcado emite:

```asm
695483f2: mov DWORD PTR [ebx],0x960340f8   ; 4 dwords
6954841f: mov DWORD PTR [ebx],0x960040fc   ; 1 dword
```

## Relación con OpenGL

```text
glLightfv(GL_LIGHTn, GL_AMBIENT/DIFFUSE/SPECULAR/POSITION, ...)
        -> 0x69544d40
        -> ctx+0x349c + n*0x50  (20 dwords)
        -> 0x9613 (0x4000 + n*0x20)  (20 dwords)

glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ...)
        -> 0x69544c00
        -> ctx+0x371c..0x3728
        -> 0x960340f8  (4 dwords)

glEnable(GL_LIGHTING) / glEnable(GL_LIGHTn)
        -> máscara en ctx+0x372c
        -> 0x960040fc  (1 dword)
```

## Consecuencia

El S3TL recibe **8 luces completas** con posición, colores y atenuación. Eso es
lo que permite el T&L fixed-function de OpenGL. El HAL de D3D **no** tiene esta
ruta: sus luces se procesan en x87 y nunca llegan a `0x4000`.

## Preguntas abiertas

- ¿La máscara `0x40fc` es solo “luces activas” o incluye también el bit de
  “modo T&L” que conmuta el bloque `0x4000`?
- ¿El S3TL usa las 8 luces a la vez o hay un límite efectivo menor?
- ¿Cómo se representa exactamente una luz **direccional** (w=0) frente a una
  **puntual** (w=1)? El formato fixed-point debería permitirlo, pero no está
  verificado.
