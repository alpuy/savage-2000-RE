# Apéndice: direcciones y tablas

## Convenciones

- `S2KICD.DLL`: `ImageBase = 0x69500000`; en `.text`,
  `file offset = VA - 0x69500000`.
- `S2KDLL.DLL`: `ImageBase = 0xb00b0000`;
  `file offset = VA - 0xb00b0000`.

## S2KDLL.DLL — funciones clave

| VA | Descripción |
|---:|---|
| `0xb00c3330` | Gate de caps T&L |
| `0xb00d0716` | `or ebx,0x96004000` (rasterizador del HAL) |
| `0xb00d4ac0` | Función llamada por la transformación x87 |
| `0xb00eec3b` | Iluminación (parte 1) |
| `0xb00ee951` | Transformación x87 de vértices |
| `0xb00f1e60` | Iluminación (parte 2) |
| `0xb00f9860` | Función T&L: `ret` (stub) |
| `0xb0109df0` | `ReadTandLSetting()` |
| `0xb0159634` | Template de caps |
| `0xb0159640` | `dwDevCaps` del template (`0x2be11`) |
| `0xb00bd764` | Page-flip (display) |
| `0xb00bd96c` | Page-flip (display) |

## S2KDLL.DLL — parches

| Parche | File offset | Original | Nuevo |
|---|---:|---|---|
| A | `0x0133a9` | `74 08` | `90 90` |
| B | `0x01339c` | `e8 4f 6a 04 00` | `b8 01 00 00 00` |
| C | `0x0133ad` | `00 00 01 00` | `00 00 09 00` |
| D | `0x0a9640` | `11 be 02 00` | `11 be 0a 00` |

## S2KICD.DLL — exports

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

## S2KICD.DLL — funciones internas clave

| VA | Descripción |
|---:|---|
| `0x69514da8` | Comprobación `GL_AMBIENT` (`0x1200`) |
| `0x69514f13` | Comprobación `GL_DIFFUSE` (`0x1201`) |
| `0x69518a17` | Comprobación `GL_SPECULAR` (`0x1202`) |
| `0x6953028d` | Fija `ctx+0x30c4` |
| `0x69544c00` | `glLightModelfv` / ambiente global |
| `0x69544d40` | `glLightfv`: escribe `ctx+0x349c + n*0x50` |
| `0x6954487b` | Copia matriz A a `ctx+0x3734` |
| `0x695449f5` | Copia matriz B a `ctx+0x3798` |
| `0x69544b34` | Copia viewport a `ctx+0x3774` |
| `0x6954498c` | Niebla: `ctx+0x37ec`… |
| `0x69547380` | Viewport/scissor fixed-point |
| `0x69547560` | Inicialización de estado del contexto |
| `0x69547760` | Inicialización de control T&L (`0xd4000080`) |
| `0x69547840` | Volcado de estado (viewport/matrices/texturas) |
| `0x69548290` | Volcado T&L (luces + matrices + ojo + niebla) |
| `0x69548313` | 8 × `0x96134000 + n*0x20` |
| `0x695483f2` | `0x960340f8` (ambiente global) |
| `0x6954841f` | `0x960040fc` (máscara de luces) |
| `0x69548431` | `0x960f4100` (matriz A) |
| `0x6954844c` | `0x96084110` (viewport) |
| `0x695484fd` | `0x960f411c` (matriz B) |
| `0x69548571` | `0x9604412c` (ojo + niebla) |
| `0x6954858c` | `0x9603413c` (constantes de niebla) |
| `0x695485ea` | `0x960f4140` (matriz C) |
| `0x69548680` | `0x96004164` (control T&L) |
| `0x69548693` | Estado del rasterizador (`0x4167`…) |
| `0x69549300` | Estado de parámetros de textura |
| `0x6954bea0` | Cálculo de niebla |
| `0x6954c3ec` | Escritura de tabla de niebla (no matriz) |
| `0x695573d0` | Subida de paleta |
| `0x6955a450` | Conversión de paleta de 256 entradas |
| `0x6955ce10` | `DrvCreateContext` |
| `0x6955cd00` | `DrvCreateLayerContext` |
| `0x69563ba0`–`0x69563f00` | Wrappers de extensión |

## S2KICD.DLL — imports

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

## Contexto del ICD — offsets

| Offset | Campo |
|---:|---|
| `0x1e88` | Superficie destino actual |
| `0x2750` | Matriz modelview actual |
| `0x2f8c` | Modo de display / superficie |
| `0x3090` | Objeto cámara/ojo |
| `0x3110` / `0x3118` | Matriz de proyección |
| `0x32b4` | Estructura del buffer BCI |
| `0x32e8` | Máscara de estado |
| `0x32ec` / `0x32ee` | Bytes de estado sucio |
| `0x32f4` | Flag de control `0x4175` |
| `0x32fc` / `0x3300` / `0x3304` | Control `0x4175` |
| `0x330c` | Control |
| `0x3310`–`0x334c` | Matriz C (textura) |
| `0x3350`–`0x335c` | Viewport (4 dwords) |
| `0x3360` | Control |
| `0x3364`–`0x336c` | Viewport/scissor |
| `0x3370`–`0x337c` | Viewport/scissor |
| `0x3380` / `0x3384` | Control |
| `0x3388` | Control |
| `0x338c`–`0x33b8` | Etapa de textura 0 |
| `0x33bc`–`0x33e8` | Etapa de textura 1 |
| `0x33ec`–`0x3418` | Etapa de textura 2 |
| `0x341c`–`0x3448` | Etapa de textura 3 |
| `0x344c`–`0x3458` | Bloque final de textura (`0x41b3`) |
| `0x345c`–`0x3498` | Flags de luces (8 × 8 bytes) |
| `0x349c`–`0x371b` | 8 bloques de luz (8 × 20 dwords) |
| `0x371c`–`0x3728` | Ambiente global |
| `0x372c` | Control del modelo de iluminación |
| `0x3730` | Control T&L (`0x4164`) |
| `0x3734`–`0x3773` | Matriz A (modelview) |
| `0x3774`–`0x3797` | Viewport (9 dwords) |
| `0x3798`–`0x37d7` | Matriz B (proyección) |
| `0x37d8`–`0x37eb` | Ojo + niebla (5 dwords) |
| `0x37ec`–`0x37fb` | Color de niebla (4 dwords) |
| `0x3804` | Control `0x4167` |

## Máscara de estado `ctx+0x32e8`

| Bit | Registro afectado |
|---:|---|
| `0x00000001` | `0x417a` |
| `0x00000002` | `0x4183` |
| `0x00000004` | `0x4184` |
| `0x00000008` | `0x4185` |
| `0x00000010` | `0x418f` |
| `0x00000020` | `0x4190` |
| `0x00000040` | `0x4191` |
| `0x00000080` | `0x419b` |
| `0x00000100` | `0x419c` |
| `0x00000200` | `0x419d` |
| `0x00000400` | `0x41a7` |
| `0x00000800` | `0x41a8` |
| `0x00001000` | `0x41a9` |
| `0x00002000` | `0x41b3` |
| `0x00010000` | `0x4140` |
| `0x00020000` | `0x4172` |
| `0x00040000` | `0x4174` |
| `0x00080000` | `0x416d` |
| `0x00100000` | `0x416c` |
| `0x02000000` | `0x4173` |
| `0x04000000` | `0x4182` |
| `0x08000000` | `0x417b` |
| `0x10000000` | Viewport |
| `0x20000000` | `0x4164` |
| `0x40000000` | — |
| `0x80000000` | `0x413c` |

## Comandos `0x96` — tabla rápida

| Comando | Dwords | Registro |
|---|---:|---:|
| `0x960040f8` | 4 | `0x40f8` |
| `0x960040fc` | 1 | `0x40fc` |
| `0x96004164` | 1 | `0x4164` |
| `0x96004167` | 14 | `0x4167` |
| `0x9600416c` | 1 | `0x416c` |
| `0x9600416d` | 1 | `0x416d` |
| `0x96004172` | 1 | `0x4172` |
| `0x96004173` | 1 | `0x4173` |
| `0x96004174` | 1 | `0x4174` |
| `0x96024175` | 3 | `0x4175` |
| `0x9600417a` | 1 | `0x417a` |
| `0x9600417b` | 1 | `0x417b` |
| `0x9601417c` | 2 | `0x417c` |
| `0x96014180` | 2 | `0x4180` |
| `0x96004182` | 1 | `0x4182` |
| `0x96004183` | 1 | `0x4183` |
| `0x96004184` | 1 | `0x4184` |
| `0x96094185` | 10 | `0x4185` |
| `0x9600418f` | 1 | `0x418f` |
| `0x96004190` | 1 | `0x4190` |
| `0x96094191` | 10 | `0x4191` |
| `0x9600419b` | 1 | `0x419b` |
| `0x9600419c` | 1 | `0x419c` |
| `0x9609419d` | 10 | `0x419d` |
| `0x960041a7` | 1 | `0x41a7` |
| `0x960041a8` | 1 | `0x41a8` |
| `0x960941a9` | 10 | `0x41a9` |
| `0x960341b3` | 4 | `0x41b3` |
| `0x9603413c` | 4 | `0x413c` |
| `0x96034168` | 4 | `0x4168` |
| `0x9603416e` | 4 | `0x416e` |
| `0x9604412c` | 5 | `0x412c` |
| `0x96084110` | 9 | `0x4110` |
| `0x960f4100` | 16 | `0x4100` |
| `0x960f411c` | 16 | `0x411c` |
| `0x960f4140` | 16 | `0x4140` |
| `0x96134000` | 20 | `0x4000` |
| `0x96134020` | 20 | `0x4020` |
| `0x96134040` | 20 | `0x4040` |
| `0x96134060` | 20 | `0x4060` |
| `0x96134080` | 20 | `0x4080` |
| `0x961340a0` | 20 | `0x40a0` |
| `0x961340c0` | 20 | `0x40c0` |
| `0x961340e0` | 20 | `0x40e0` |

## Cadenas y extensiones

```
GL_ARB_multitexture GL_ARB_texture_env_add GL_EXT_abgr GL_EXT_bgra
GL_EXT_blend_subtract GL_EXT_clip_volume_hint GL_EXT_compiled_vertex_array
GL_EXT_fog_coord GL_EXT_packed_pixels GL_EXT_point_parameters
GL_EXT_paletted_texture GL_EXT_shared_texture_palette GL_EXT_stencil_wrap
GL_EXT_texture_env_add GL_EXT_texture_lod_bias GL_EXT_vertex_array
GL_KTX_buffer_region GL_NV_blend_square GL_S3_s3tc GL_SGIS_multitexture
GL_WIN_swap_hint
```

No hay extensiones de vertex program.
