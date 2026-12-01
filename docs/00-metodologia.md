# Metodología

## Alcance

Análisis **estático** de los binarios del driver S3 Savage 2000 para Windows 9x,
versión **9.51.14**, con el objetivo de entender:

1. cómo se implementa (o no) el T&L por hardware,
2. cómo el ICD de OpenGL programa el bloque **S3TL**,
3. qué haría falta para que D3D usara ese mismo hardware.

No se ha ejecutado el driver en una VM Windows 98. No hay traza dinámica, ni
captura de comandos BCI en tiempo real, ni lectura de registros del chip.

## Herramientas

| Herramienta | Uso |
|---|---|
| `objdump -d -M intel` | Desensamblado principal |
| Capstone | Desensamblado auxiliar y comprobación de instrucciones |
| `pefile` | Cabeceras PE, secciones, exports, imports, IAT |
| `strings` | Cadenas (extensiones GL, nombres de registros) |
| Python | Scripts de extracción, hashes, búsqueda de referencias |
| `analysis/szdd.py` | Descompresión de archivos `.DL_` (formato SZDD) |
| `analysis/pe_info.py` | Información PE |
| `analysis/ne_info.py` | Información NE (VxD) |
| `analysis/refs.py`, `analysis/xref.py` | Búsqueda de referencias |
| `analysis/strrange.py`, `analysis/opcodes.py` | Utilidades de análisis |

## Convención de direcciones

Los binarios son PE de 32 bits. Se usa la **dirección virtual (VA)** tal como
aparece en `objdump`, no el RVA.

| Binario | ImageBase | Regla de offset de archivo |
|---|---:|---|
| `S2KICD.DLL` | `0x69500000` | En `.text`: `offset = VA - 0x69500000` |
| `S2KDLL.DLL` | `0xb00b0000` | `offset = VA - 0xb00b0000` |
| `NDL.DLL` | `0x10000000` | `offset = VA - 0x10000000` (aproximado; verificar por sección) |

Para direcciones fuera de `.text` (por ejemplo `.data`), el offset se calcula
con la sección correspondiente:

```python
offset = seccion.PointerToRawData + (VA - ImageBase - seccion.VirtualAddress)
```

## Niveles de evidencia

Cada hallazgo se clasifica implícitamente en uno de estos niveles:

- **Verificado:** leído directamente en el desensamblado o en la cabecera PE.
- **Inferido:** deducido del patrón de escritura, del tamaño del bloque o de
  las constantes de OpenGL que lo alimentan, sin documentación pública.
- **Hipótesis:** propuesto como explicación probable, pendiente de confirmar
  dinámicamente.

En los documentos se indica explícitamente cuándo algo es **inferido** o
**hipótesis**.

## Limitaciones

1. **No hay especificación pública del S3TL.** El `re037b.pdf` es el manual del
   **Savage3D**, no del Savage2000/S3TL. Los bloques `0x4000` y `0x4100` del
   ICD no aparecen documentados.
2. **No hay VM Windows 98.** No se puede verificar qué comandos llegan realmente
   al chip, ni si el S3TL transforma o solo ilumina.
3. **El ICD contiene código x87** de transformación/iluminación. Sin traza
   dinámica no se puede separar con certeza qué hace el hardware y qué la CPU.
4. **El driver está sin firmar** y el paquete no incluye `savage2k.cat`.

## Cómo se ha reconstruido el flujo

1. Se localizan las funciones que escriben el **buffer de comandos BCI** del
   ICD (`ctx+0x32b4`).
2. Se identifican los comandos `0x96…` y se decodifica el formato
   `0x96 0N RRRR`.
3. Se sigue cada escritura hasta su origen en el contexto (`ctx+0x…`).
4. Se localizan las funciones de OpenGL que llenan esas estructuras
   (`glLightfv`, `glLoadMatrix`, `glViewport`, `glFog`).
5. Se comparan los tamaños y la periodicidad de los bloques con las estructuras
   de OpenGL (8 luces, matrices 4×4, viewport de 9 dwords, etc.).
6. Se contrasta con el manual del Savage3D (`re037b.pdf`) para los registros
   documentados (vértices, texturas, fog, draw control).

## Reproducción rápida

```bash
# Volcado del estado T&L del ICD
objdump -d -M intel --start-address=0x69548290 \
        --stop-address=0x695486c0 S2KICD.DLL

# Copia de la matriz modelview
objdump -d -M intel --start-address=0x69544830 \
        --stop-address=0x69544b00 S2KICD.DLL

# Gate de caps del HAL
objdump -d -M intel --start-address=0xb00c3300 \
        --stop-address=0xb00c3380 S2KDLL.DLL
```
