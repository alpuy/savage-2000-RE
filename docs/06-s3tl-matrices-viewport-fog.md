# S3TL: matrices, viewport, ojo y niebla

> **Nivel de evidencia:** el bloque `0x4100` no está documentado públicamente.
> La interpretación como “matrices + viewport + ojo + niebla + control” es
> **inferida** a partir de los tamaños (16, 9, 5, 4 dwords), de las funciones
> de OpenGL que los alimentan y del pipeline esperado.

## Vista general

La función `0x69548290` emite, después de las luces:

| Comando | Dwords | Registro | Origen | Interpretación |
|---|---:|---:|---|---|
| `0x960f4100` | 16 | `0x4100` | `ctx+0x3734` | Matriz A (modelview) |
| `0x96084110` | 9 | `0x4110` | `ctx+0x3774` | Viewport |
| `0x960f411c` | 16 | `0x411c` | `ctx+0x3798` | Matriz B (proyección) |
| `0x9604412c` | 5 | `0x412c` | `ctx+0x37d8` | Ojo + niebla |
| `0x9603413c` | 4 | `0x413c` | constantes | Constantes de niebla |
| `0x960f4140` | 16 | `0x4140` | `ctx+0x3310` | Matriz C (textura) |
| `0x96004164` | 1 | `0x4164` | `ctx+0x3730` | Control T&L |
| `0x9603416e` | 4 | `0x416e` | `ctx+0x37ec` | Color de niebla |

## Matriz A: `0x4100` (modelview)

Origen: `ctx+0x3734` (16 dwords).

Se copia en `0x6954487b`:

```asm
6954487b: lea eax,[esi+0x3734]        ; destino
69544881: mov ecx,edi
69544883: mov edx,0x4
69544888: mov ebx,[esi+0x2750]        ; matriz actual (modelview)
6954488e: mov ebx,[ecx+ebx]
69544891: mov [eax],ebx
... 16 elementos
695448b0: or BYTE PTR [esi+0x32ec],0x8  ; dirty bit "matriz A"
```

- `ctx+0x2750` es la **matriz modelview actual** (la de la pila de OpenGL).
- El bit `0x8` de `ctx+0x32ec` marca “matriz A sucia”.
- La matriz se sube a `0x4100`.

**Interpretación:** matriz **modelview** (objeto → ojo). Es la que el S3TL
aplica primero a cada vértice.

## Matriz B: `0x411c` (proyección)

Origen: `ctx+0x3798` (16 dwords).

Se copia en `0x695449f5`:

```asm
695449f5: lea eax,[esi+0x3798]        ; destino
695449fb: mov ebx,0x4
69544a00: mov ecx,edi                 ; edi = [esi+0x3118] o [esi+0x3110]
69544a02: mov edx,0x4
69544a07: mov ebp,[ecx]
69544a09: mov [eax],ebp
... 16 elementos
69544ab8: or BYTE PTR [esi+0x32ec],0x10 ; dirty bit "matriz B"
```

- `[esi+0x3110]` / `[esi+0x3118]` apuntan a la **matriz de proyección** (o a la
  concatenación view·projection).
- El bit `0x10` de `ctx+0x32ec` marca “matriz B sucia”.
- La matriz se sube a `0x411c`.

**Interpretación:** matriz de **proyección** (ojo → clip). El S3TL la aplica
después de la iluminación.

> **Matiz:** el código de `0x6954498c`–`0x69544aac` modifica parte de la matriz
> B (`ctx+0x37b8`..`0x37c4`, fila 2) usando la posición de ojo
> (`ctx+0x3090`) y los coeficientes `ctx+0x37c8`..`0x37d4`. Eso sugiere que la
> matriz B puede ser una **matriz compuesta** (proyección + ajuste de niebla o
> clip), no la proyección “pura”. En cualquier caso, es la segunda matriz del
> pipeline.

## Matriz C: `0x4140` (textura)

Origen: `ctx+0x3310` (16 dwords).

```asm
695485ea: mov DWORD PTR [ebx],0x960f4140
695485f0: mov eax,[ebp+0x3310]
... 16 dwords
```

- `ctx+0x3310` se inicializa a **cero** en `0x695475b2`–`0x69547615`.
- No se ha encontrado otra función que escriba esa matriz (las escrituras de
  bytes en `0x6954c3ec` son generación de la tabla de niebla, no la matriz).
- Se sube a `0x4140`.

**Interpretación más prudente:** es la **matriz de textura**
(`GL_TEXTURE` matrix). Si el driver no soporta transformación de coordenadas de
textura en hardware, queda a cero. No se puede descartar que sea otra matriz
auxiliar.

## Viewport: `0x4110` / `0x4168` / `0x417c`

Origen: `ctx+0x3774` (9 dwords), calculado a partir del objeto de estado:

```asm
69544b34: mov ecx,[eax+0x60]
69544b37: mov [esi+0x3774],ecx
69544b3d: mov edx,[eax+0x70]
69544b40: mov [esi+0x3778],edx
69544b46: mov ecx,[eax+0x80]
69544b4c: mov [esi+0x377c],ecx
69544b52: mov edx,[eax+0x64]
69544b55: mov [esi+0x3780],edx
69544b5b: mov ecx,[eax+0x74]
...
```

La función `0x69547380` calcula los campos **fixed-point** del viewport y del
scissor a partir de las dimensiones de la superficie (`[esi+0x1e88]`) y del
modo de display (`[esi+0x2f8c]`), y escribe:

- `0x96034168` (4 dwords): viewport,
- `0x9601417c` (2 dwords): scissor.

**Interpretación:** viewport + scissor en formato fixed-point, con origen en
coordenadas de superficie.

## Ojo y niebla: `0x412c`

Origen: `ctx+0x37d8` (5 dwords).

```asm
69548515: mov ecx,[ebp+0x3090]        ; objeto cámara/ojo
6954851b: mov eax,[ecx]               ; eye.x
6954851d: mov [ebp+0x37d8],eax
69548523: mov eax,[ecx+0x10]          ; eye.w
6954852c: mov [ebp+0x37dc],eax
69548532: mov eax,[ecx+0x4]           ; eye.y
69548535: mov [ebp+0x37e0],eax
6954853b: mov [ebp+0x37e4],edx        ; 0
69548544: fld DWORD PTR [ecx+0x8]     ; eye.z
69548568: fmul DWORD PTR [ecx+0x8]
6954856b: fstp DWORD PTR [ebp+0x37e8] ; niebla
69548571: mov DWORD PTR [ebx],0x9604412c
```

**Interpretación:** posición del ojo (x, y, z, w) + un parámetro de niebla. El
S3TL lo necesita para:

- el **especular** (vector ojo → vértice),
- la **niebla eye-linear**.

## Niebla: `0x413c` y `0x416e`

- `0x413c` recibe 4 constantes fixed-point. Hay dos juegos:
  - `0xd682959f`, `0x959fa607`, `0xa607d682`, `0x88778877`
  - `0x6db6db6d`, `0xb6db6db6`, `0xdb6db6db`, `0x55555555`
  Se eligen según `ctx+0x3358 & 0x1000000`.
- `0x416e` recibe 4 dwords desde `ctx+0x37ec` (color de niebla).

La función `0x6954bea0` es la que **calcula** la tabla/parámetros de niebla;
las escrituras de bytes a `[ebx+edi+0x3310]` en `0x6954c3ec` parecen pertenecer
a esa tabla y no a la matriz `ctx+0x3310` (**inferido**; `ebx`/`edi` apuntan a
un buffer de tabla, no al contexto).

## Control: `0x4164`

Origen: `ctx+0x3730` (1 dword).

- Se inicializa con `0xd4000080` en `0x69547791`.
- Incluye bits de modo de iluminación, niebla, etc.
- Es el candidato más probable para el **bit de modo** que conmuta el bloque
  `0x4000` entre “rasterizador” y “luces T&L”.

## Control de 3 dwords: `0x4175`

```asm
695482e9: mov DWORD PTR [ebx],0x96024175
695482ef: mov ecx,[ebp+0x32fc]
695482f8: mov eax,[ebp+0x3300]
69548301: mov ecx,[ebp+0x3304]
```

No es un vértice. Los valores por defecto se fijan en `0x6954779c`:

```asm
; ctx+0x32fc = (old & 0xc8c6c6c0) | 0x08060600
; ctx+0x3300 = (old & 0xffffffc4) | 0x00000004
; ctx+0x3304 = 0x03401188   ; 832.0 en fixed-point
; ctx+0x32f4 = 1
; ctx+0x3368 = 0x7fff0000
```

Parece un registro de **clip / guard-band / control de rasterizado**, no el
vértice. El *vertex feed* sigue sin identificar.

## Pipeline inferido

```text
vértice en espacio de objeto
        │
        ├─ 0x4100  matriz modelview      → espacio de ojo
        ├─ 0x4000  8 luces + 0x40f8 ambiente
        │           + 0x412c ojo (especular)
        ├─ 0x411c  matriz proyección     → clip space
        ├─ 0x413c / 0x416e niebla
        ├─ 0x4110  viewport
        └─ rasterizador (0x4167/0x417a/0x4180/0x4183…)
```

## Preguntas abiertas

- ¿`0x4100` es modelview “pura” o world·view? El origen (`ctx+0x2750`) sugiere
  la matriz actual de OpenGL, que ya es modelview combinada.
- ¿`0x411c` es proyección pura o view·projection? El ajuste con la posición de
  ojo sugiere una matriz compuesta.
- ¿`0x4140` es la matriz de textura o una tercera matriz de mundo? No se ha
  encontrado un escritor claro.
- ¿Qué bit de `0x4164` conmuta el modo T&L?
