# HAL de D3D (`S2KDLL.DLL`): caps, `STL` y T&L software

## Resumen

El HAL de D3D **no usa el S3TL**. Anuncia T&L por hardware solo si se fuerza
el cap, pero la transformación y la iluminación las hace la CPU con x87. El
registro `STL` únicamente activa el bit de cap **software**
`D3DDEVCAPS_HWTRANSFORMANDLIGHT` (`0x10000`); no programa ningún registro del
S3TL.

## Gate de caps

| Dirección | Descripción |
|---|---|
| `0xb00c3330` | Gate que decide si se activa el cap de T&L |
| `0xb0109df0` | `ReadTandLSetting()`: lee el DWORD `STL` del registro |
| `0xb0159634` | Template de caps (`D3DDEVICEDESC7`) |
| `0xb0159640` | `dwDevCaps` del template |

Valor del template:

```
dwDevCaps = 0x0002be11
```

No incluye:

- `D3DDEVCAPS_HWTRANSFORMANDLIGHT` = `0x00010000`
- `D3DDEVCAPS_HWRASTERIZATION`     = `0x00080000`

Otros campos relevantes del template:

| Campo | Valor |
|---|---|
| `dlc.dwNumLights` | `8` |
| `dlc.dwMaxBufferSize` | `0` |
| `dlc.dwMaxVertexCount` | `0x8000` |

Con `STL=1`, el cap pasa a `0x0003be11` (se añade `0x10000`), pero **sigue sin
`HWRASTERIZATION`**.

## Registro `STL`

- DWORD `STL` bajo la clave del driver.
- Clave por aplicación:
  `HKLM\<driver-string>\schemes99\<profile>\settings`
- `ReadTandLSetting()` (`0xb0109df0`) devuelve 1 si `STL != 0`.
- Efecto real: activar el cap software `0x10000`. **No** programa el S3TL.

## T&L software

| Dirección | Descripción |
|---|---|
| `0xb00f9860` | Función de transformación T&L: **`ret`** (stub) |
| `0xb00ee951` | Transformación x87 de vértices |
| `0xb00d4ac0` | Función llamada desde la transformación |
| `0xb00eec3b` | Iluminación (parte 1) |
| `0xb00f1e60` | Iluminación (parte 2) |

Las matrices se quedan en el contexto del HAL; no se suben a ningún bloque
`0x4000`/`0x4100` del S3TL.

## Ruta 3D del HAL

El HAL ya escribe en el bloque `0x4000` para su rasterizador:

```asm
; alrededor de 0xb00d0716
or ebx,0x96004000
```

También usa el bloque `0x5000` para display/page-flip:

- `0xb00bd764`
- `0xb00bd96c`

Esto es importante: el bloque `0x4000` está **multiplexado** entre el
rasterizador del HAL y las luces del S3TL del ICD. La conmutación de modo no
está identificada.

## Parches de caps

Los offsets son **file offsets** en `S2KDLL.DLL`
(`file offset = VA - 0xb00b0000`).

| Parche | Offset | Original | Nuevo | Efecto |
|---|---:|---|---|---|
| A | `0x0133a9` | `74 08` | `90 90` | Fuerza `or edx,0x10000` |
| B | `0x01339c` | `e8 4f 6a 04 00` | `b8 01 00 00 00` | `ReadTandLSetting()` devuelve 1 |
| C | `0x0133ad` | `00 00 01 00` | `00 00 09 00` | Añade `HWRASTERIZATION` en caps (requiere A/B) |
| D | `0x0a9640` | `11 be 02 00` | `11 be 0a 00` | Añade `HWRASTERIZATION` en el template |

### Qué hacen y qué no

- **Sí:** hacen que D3D crea que el dispositivo tiene T&L hardware.
- **No:** añaden código para subir luces/matrices al S3TL.
- **No:** añaden el *vertex feed* al S3TL.
- **No:** implementan el contrato de `DrawPrimitive` con vértices sin
  transformar.

Consecuencia: el runtime de D3D enviará vértices **sin transformar** y el HAL
seguirá aplicando su ruta software (o fallará). Los parches no “arreglan” el
T&L hardware; solo cambian lo que se anuncia.

## Contrato de D3D con T&L hardware

Si el cap `HWTRANSFORMANDLIGHT` está activo, el runtime:

1. deja de transformar en la CPU,
2. envía vértices en espacio de objeto con un **FVF**,
3. espera que el driver transforme, ilumine, recorte y rasterice.

El HAL actual está escrito para vértices **ya transformados** (nunca anunció
T&L hardware). Por eso no basta con el cap: hay que bifurcar la ruta de
`DrawPrimitive`/`DrawIndexedPrimitive` y añadir el backend T&L.

Ver `docs/08-parches-y-viabilidad-d3d.md` para el análisis de viabilidad.
