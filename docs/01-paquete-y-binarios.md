# Paquete y binarios

## Paquete

| Campo | Valor |
|---|---|
| Archivo | `s2k-win9x-95114.zip` |
| Driver | S3 Savage 2000 para Windows 9x |
| Versión de driver | `9.51.14` |
| Versión interna | `4.12.01.9017-9.51.14` |
| Dispositivo | `PCI\VEN_5333&DEV_9102` (S3 Savage 2000) |
| Firma | **No firmado**; falta `savage2k.cat` |

## Binarios principales

| Archivo | Tamaño | MD5 | Rol |
|---|---:|---|---|
| `S2KICD.DLL` | 774 144 B | `937d915255477f3c83e4f125b3773a30` | ICD de OpenGL (implementación GL + S3D) |
| `S2KDLL.DLL` | 729 088 B | `d00eb2190eda14ecadc8e9e3e8cf4ce3` | HAL de D3D / DDraw |
| `NDL.DLL` | 159 744 B | — | Librería 2D de superficies (`ndlSurface_*`, `ndlContext_*`) |
| `S2KVDD.VXD` | — | — | Mini-VDD; IOCTL `0xd` vía `\\.\S2KVDD.VXD` |
| `SAVAGE2K.INF` | — | — | Instalación; copia DLLs a DIRID 51; registro de OpenGL |

`S2KICD.DLL` viaja comprimido como `S2KICD.DL_` (formato SZDD). Se descomprime
con `analysis/szdd.py`:

```bash
python3 analysis/szdd.py S2KICD.DL_ S2KICD.DLL
md5sum S2KICD.DLL
# 937d915255477f3c83e4f125b3773a30
```

## `NDL.DLL`

- `ImageBase = 0x10000000`.
- Librería de superficies 2D usada por el ICD.
- Exports relevantes: `ndlSurface_*`, `ndlContext_*`.
- El ICD importa:
  - `ndlContext_*` en `0x695a816c`–`0x695a8170`,
  - `ndlSurface_*` en `0x695a8174`–`0x695a817c`.

## `S2KVDD.VXD`

- Mini-VDD de soporte.
- Expone `\\.\S2KVDD.VXD` con IOCTL `0xd`.
- Se usa para operaciones privilegiadas (acceso a vídeo, mapeos, etc.).
- No se ha profundizado en su interior; no parece contener lógica T&L.

## `SAVAGE2K.INF`

- Copia `S2KDLL.DLL` y `S2KICD.DLL` a `DIRID 51` (system).
- Registra el ICD de OpenGL para el dispositivo.
- No contiene parámetros de T&L; el toggle `STL` se lee del registro en tiempo
  de ejecución (ver `docs/02-d3d-hal-tl.md`).

## Observaciones

- El paquete es de la época (1999–2000) y **no está firmado**.
- La ausencia de `savage2k.cat` es relevante para instalar en Windows 98/ME
  actualizado: puede requerir desactivar la comprobación de firma.
- El driver **no** incluye documentación de registros del S3TL.
