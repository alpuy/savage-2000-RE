# Pendientes, próximos pasos y referencias

## Incógnitas abiertas

### 1. El *vertex feed* del S3TL

Es el bloqueo principal. Sabemos que el ICD sube:

- 8 luces a `0x4000`,
- matrices a `0x4100`/`0x411c`/`0x4140`,
- viewport, ojo y niebla.

Pero **no** hemos identificado el comando/registro con el que el ICD envía los
vértices en espacio de objeto al S3TL. Sin eso no se puede completar un backend
T&L para D3D.

Candidatos descartados:

- `0x96024175` (3 dwords): es un registro de control/clip, no un vértice.
  Los valores por defecto (`0x08060600`, `0x00000004`, `0x03401188` = 832.0
  fixed-point) no son coordenadas de un vértice.
- `0x960d4167` (14 dwords): estado de viewport/scissor/fog.
- `0x1e88`: superficie destino, no vertex buffer.

Líneas de investigación:

1. Mapear la tabla de dispatch de funciones GL. Candidata: el mayor tramo de
   punteros a `.text` en `.data`, en `0x695ab6ac` (402 punteros).
   Primeras entradas: `0x69599020`, `0x6950dbe0`, `0x69599030`,
   `0x6955cce0`, …
2. Localizar `glVertex3f`, `glVertex3fv`, `glDrawArrays`, `glBegin/glEnd` y
   seguir el buffer de comandos (`ctx+0x32b4`).
3. Buscar comandos `0xc0…` con contador de vértices o un FIFO en
   `0x4100`/`0x4200`/`0x4800`.
4. Si hay VM Win98: traza con un wrapper que registre los dwords escritos al
   puerto/MMIO del BCI.

### 2. El bit de modo del bloque `0x4000`

El HAL escribe `0x96004000` para su rasterizador (`0xb00d0716`); el ICD lo usa
para luces. Hay un modo que conmuta la interpretación. Candidato: un bit de
`0x4164` (`ctx+0x3730`, inicializado a `0xd4000080`).

Líneas:

1. Comparar la secuencia de inicialización del ICD (`0x69547760`) con la del
   HAL.
2. Ver qué bits de `0x4164` cambian entre el path 2D, el path 3D y el path
   T&L.
3. Buscar un registro global de “modo T&L” / “S3TL enable”.

### 3. ¿El ICD transforma en el S3TL o en x87?

El ICD contiene código x87 de transformación/iluminación:

- `0x69533100`
- `0x69537d80`

Puede ser:

- clipping,
- generación de coordenadas de textura,
- un **fallback software**,
- o el transform real, con el S3TL usado solo para iluminar (o nada).

Sin traza dinámica no se puede separar con certeza. Es el segundo bloqueo
conceptual: si el ICD no transforma en hardware, no hay nada que portar.

### 4. Semántica exacta de las tres matrices

- `0x4100`: modelview (origen `ctx+0x2750`, matriz actual).
- `0x411c`: proyección o view·projection (origen `ctx+0x3110`/`0x3118`, con
  ajuste por posición de ojo).
- `0x4140`: textura (origen `ctx+0x3310`, inicializada a cero, sin escritor
  claro).

Falta confirmar el orden y si el S3TL espera modelview o world·view.

### 5. Diferencias D3D ↔ OpenGL

Para un port habría que resolver:

- mano y rango de z (`[0,1]` vs `[-1,1]`),
- `D3DLIGHT7` vs `glLight`,
- FVF y skinning,
- fog de vértice vs fog de tabla,
- two-sided lighting,
- state blocks.

## Próximos pasos sugeridos

| Prioridad | Tarea | Herramienta |
|---:|---|---|
| 1 | Mapear la tabla de dispatch GL y localizar `glVertex*` / `glDrawArrays` | objdump + Python |
| 2 | Seguir el buffer BCI desde `glVertex` hasta el S3TL | objdump |
| 3 | Identificar el bit de modo de `0x4000` | comparar ICD/HAL |
| 4 | Confirmar si el path de `glVertex` usa S3TL o x87 | estático + (ideal) traza |
| 5 | Documentar el formato exacto de una luz (20 dwords) | `0x69544d40` |
| 6 | Evaluar un wrapper D3D→OpenGL como alternativa | diseño |

## Bloqueos

- **No hay especificación pública del S3TL.** El `re037b.pdf` es del Savage3D.
- **No hay VM Win98** ni traza dinámica.
- **El driver está sin firmar** y el paquete no trae catálogo.
- **El S3TL era conocido por ser buggy**; puede que el esfuerzo no compense.

## Referencias

### Documentos locales

| Documento | Contenido | Notas |
|---|---|---|
| `re037b.pdf` | Manual de registros del **Savage3D** (266 páginas) | Texto extraído en `/tmp/opencode/re037b.txt`; registros 3D en `0x48500` |
| `d3dhal.h` | Layouts/opcodes del DDI de D3D (DX7) | Referencia para el HAL |
| `d3dcaps.h` | Bits de caps de D3D | `HWTRANSFORMANDLIGHT`, `HWRASTERIZATION` |
| `savage2000.txt` | Volcado de features OpenGL/D3D de un driver posterior | No es spec de registros |
| `savage3d.txt` | Volcado de features del Savage3D | No es spec de registros |
| `s3dhr.pdf` | 4 páginas de marketing | No es spec de registros |

### Registros del Savage3D (`0x48500`, BCI `0x00`–`0x39`)

| MMIO | BCI | Uso |
|---:|---:|---|
| `0x48500`–`0x4855c` | `0x00`–`0x16` | Vértices 0/1/2 (8 dwords: X,Y,Z,W,diffuse,specular,U,V) |
| `0x48560` | `0x18` | Dirección de paleta de textura |
| `0x48564` | `0x19` | Color transparente de textura |
| `0x48568` | `0x1a` | Dirección de datos de textura |
| `0x4856c` | `0x1b` | Alto/ancho de textura |
| `0x48570` | `0x1c` | Control de textura |
| `0x485c0` | `0x30` | Color de niebla |
| `0x485c4` | `0x31` | Control de draw |
| `0x485c8` | `0x32` | Control de Z-buffer |
| `0x485cc` | `0x33` | Offset de Z-buffer |
| `0x485d0` | `0x34` | Offset de destino |
| `0x485d4` | `0x35` | Scissor izquierdo |
| `0x485d8` | `0x36` | Scissor derecho |
| `0x485dc` | `0x37` | Watermarks |
| `0x485e0` | `0x38` | Watermark de escritura de destino |

### Notas de la web / comunidad

- El S3TL se lanzó **no funcional / con bugs**.
- El T&L por hardware solo se usaba en **OpenGL** (por ejemplo, Quake 3), y
  aun así con problemas.
- Existía un **tweak de registro** para activarlo.
- El white paper del Savage2000 describe el pipeline:
  espacio de objeto → espacio de vista → iluminación → espacio de ojo →
  perspectiva → clipping, con 8 luces de OpenGL.

> Estas notas son contexto histórico, no documentación de registros. No se han
> podido verificar en hardware.

### Scripts de análisis

| Script | Uso |
|---|---|
| `analysis/szdd.py` | Descompresión SZDD (`.DL_`) |
| `analysis/pe_info.py` | Cabeceras PE, secciones, exports/imports |
| `analysis/ne_info.py` | Cabeceras NE (VxD) |
| `analysis/refs.py` | Búsqueda de referencias |
| `analysis/xref.py` | Referencias cruzadas |
| `analysis/strrange.py` | Extracción de cadenas por rango |
| `analysis/opcodes.py` | Utilidades de opcodes |

## Estado del análisis

| Área | Estado |
|---|---|
| Paquete y binarios | Completo |
| Caps y `STL` de D3D | Completo |
| T&L software de D3D | Completo |
| Formato de comandos S3D | Completo |
| 8 luces del S3TL | Completo (semántica inferida) |
| Matrices/viewport/ojo/niebla | Completo (semántica inferida) |
| Etapas de textura | Completo |
| Display / page-flip | Completo |
| Parches de caps | Completo |
| *Vertex feed* del S3TL | **Pendiente** |
| Bit de modo de `0x4000` | **Pendiente** |
| Verificación dinámica | **Bloqueada** (sin VM) |
