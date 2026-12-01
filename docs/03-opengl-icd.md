# ICD de OpenGL (`S2KICD.DLL`)

## Cabecera PE

| Campo | Valor |
|---|---|
| `ImageBase` | `0x69500000` |
| `.text` VA | `0x69501000` |
| `.text` raw | `0x1000` |
| `.text` size | `0xa3566` |
| Regla de offset | `file offset = VA - 0x69500000` (en `.text`) |

`S2KICD.DLL` se extrae de `S2KICD.DL_` (SZDD): 774 144 bytes,
MD5 `937d915255477f3c83e4f125b3773a30`.

## Exports

Son las funciones `Drv*` del modelo ICD de Microsoft. Las direcciones son RVAs;
hay que sumar `0x69500000` para obtener la VA.

| Export | RVA | VA |
|---|---:|---:|
| `DllMain` | `0x5e5b0` | `0x6955e5b0` |
| `DrvCopyContext` | `0x5cce0` | `0x6955cce0` |
| `DrvCreateContext` | `0x5ce10` | `0x6955ce10` |
| `DrvCreateLayerContext` | `0x5cd00` | `0x6955cd00` |
| `DrvDeleteContext` | `0x5c9c0` | `0x6955c9c0` |
| `DrvDescribeLayerPlane` | `0x5ccf0` | `0x6955ccf0` |
| `DrvDescribePixelFormat` | `0x5ced0` | `0x6955ced0` |
| `DrvGetLayerPaletteEntries` | `0x5ce20` | `0x6955ce20` |
| `DrvGetProcAddress` | `0x5ce90` | `0x6955ce90` |
| `DrvRealizeLayerPalette` | `0x5ce50` | `0x6955ce50` |
| `DrvReleaseContext` | `0x5cbe0` | `0x6955cbe0` |
| `DrvSetContext` | `0x5ca40` | `0x6955ca40` |
| `DrvSetLayerPaletteEntries` | `0x5ce80` | `0x6955ce80` |
| `DrvSetPixelFormat` | `0x5cf30` | `0x6955cf30` |
| `DrvShareLists` | `0x5cc80` | `0x6955cc80` |
| `DrvSwapBuffers` | `0xa54b0` | `0x695a54b0` |
| `DrvSwapLayerBuffers` | `0xa5530` | `0x695a5530` |
| `DrvValidateVersion` | `0x5cea0` | `0x6955cea0` |

`DrvCreateContext` (`0x6955ce10`) llama a `DrvCreateLayerContext`
(`0x6955cd00`).

## Imports

| DLL | Función | IAT |
|---|---|---:|
| `ADVAPI32` | `RegCloseKey` | `0x695a8000` |
| `ADVAPI32` | `RegQueryValueExA` | `0x695a8004` |
| `ADVAPI32` | `RegOpenKeyExA` | `0x695a8008` |
| `GDI32` | `ExtEscape` | `0x695a806c` |
| `DDRAW` | `DirectDrawCreate` | `0x695a8018` |
| `DDRAW` | `DDHAL32_VidMemAlloc` / `Free` | — |
| `NDL` | `ndlContext_*` | `0x695a816c`–`0x695a8170` |
| `NDL` | `ndlSurface_*` | `0x695a8174`–`0x695a817c` |

## Cadena de extensiones

```
GL_ARB_multitexture
GL_ARB_texture_env_add
GL_EXT_abgr
GL_EXT_bgra
GL_EXT_blend_subtract
GL_EXT_clip_volume_hint
GL_EXT_compiled_vertex_array
GL_EXT_fog_coord
GL_EXT_packed_pixels
GL_EXT_point_parameters
GL_EXT_paletted_texture
GL_EXT_shared_texture_palette
GL_EXT_stencil_wrap
GL_EXT_texture_env_add
GL_EXT_texture_lod_bias
GL_EXT_vertex_array
GL_KTX_buffer_region
GL_NV_blend_square
GL_S3_s3tc
GL_SGIS_multitexture
GL_WIN_swap_hint
```

**No** hay extensiones de *vertex program* ni de T&L programable
(`GL_ARB_vertex_program`, `NV_vertex_program`, etc.). El T&L es
**fixed-function**: 8 luces, matrices fijas, sin *shaders*.

## `DrvGetProcAddress`

- Usa una tabla de 130 entradas en `0x695adc90`–`0x695ae0a0`.
- Cada entrada son 8 bytes: puntero a nombre + puntero a función.
- Solo contiene **extensiones**; las funciones core de GL no están en esa
  tabla.

## Wrappers de extensión

Los wrappers están en `0x69563ba0`–`0x69563f00`. No implementan nada: saltan a
través de una tabla por hilo.

```asm
mov eax, fs:0x18
add eax, [0x695d2dec]
mov eax, [eax]
jmp DWORD PTR [eax+0x1720]
```

Offsets observados:

| Offset | Función |
|---:|---|
| `0x1720` | `glArrayElementEXT` |
| `0x1724` | `glColorPointerEXT` |
| `0x1728` | `glDrawArraysEXT` |
| `0x1738` | `glNormalPointerEXT` |
| `0x1740` | `glVertexPointerEXT` |

## Contexto

- `ctx+0x30c4`: puntero a callback del ICD, fijado en `0x6953028d` y llamado
  desde la función de viewport (`0x6954753c`).
- `ctx+0x32b4`: estructura del buffer BCI.
  - `[ctx+0x32b4 + 0x28]`: base del buffer.
  - `[ctx+0x32b4 + 0x2c]`: puntero de escritura.
  - `[ctx+0x32b4 + 0x34]`: límite/end.
- `ctx+0x32e8`: máscara de estado (bits de “sucio”).
- `ctx+0x32ec`, `ctx+0x32ee`: bytes de estado sucio.
- `ctx+0x1e88`: superficie destino actual (no es un vertex buffer).
- `ctx+0x2f8c`: modo de display / superficie.

## Bloques principales

| Bloque | Contenido |
|---|---|
| `0x3000` | 2D |
| `0x4000` | Luces S3TL (8 × 20 dwords) + ambiente/control |
| `0x4100` | Matrices S3TL, viewport, ojo, niebla, control + estado de rasterizador/texturas |
| `0x5000` | Display / page-flip / 2D |

## Volcado de estado

| Dirección | Descripción |
|---|---|
| `0x69547840`–`0x69547edb` | Volcado de estado mapeado (viewport, matrices, texturas) |
| `0x69548290`–`0x695486c0` | Volcado T&L: luces, matrices, ojo, niebla, control |
| `0x69547380` | Viewport/scissor: calcula campos fixed-point y escribe `0x4168` / `0x417c` |
| `0x69547560` | Inicialización de estado por defecto del contexto |
| `0x69549300` | Estado de parámetros de textura (filtros `0x2600`/`0x2700`) |

Ver los documentos `04`–`07` para el detalle de cada bloque.
