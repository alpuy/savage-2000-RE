# Parches de caps y viabilidad de adaptar el S3TL a D3D

## 1. Los parches de caps

Offsets de **archivo** en `S2KDLL.DLL` (`offset = VA - 0xb00b0000`):

| Parche | Offset | Original | Nuevo | Efecto |
|---|---:|---|---|---|
| A | `0x0133a9` | `74 08` | `90 90` | Fuerza `or edx,0x10000` |
| B | `0x01339c` | `e8 4f 6a 04 00` | `b8 01 00 00 00` | `ReadTandLSetting()` devuelve 1 |
| C | `0x0133ad` | `00 00 01 00` | `00 00 09 00` | Añade `HWRASTERIZATION` (requiere A/B) |
| D | `0x0a9640` | `11 be 02 00` | `11 be 0a 00` | Añade `HWRASTERIZATION` al template |

### Qué consiguen

- El template de caps pasa de `0x2be11` a `0x3be11` (A/B) y luego a
  `0xbbe11` (C/D añaden `HWRASTERIZATION`, `0x80000`).
- D3D anuncia `HWTRANSFORMANDLIGHT` y, opcionalmente, `HWRASTERIZATION`.

### Qué **no** consiguen

- No suben luces al bloque `0x4000`.
- No suben matrices al bloque `0x4100`.
- No configuran viewport/ojo/niebla del S3TL.
- No envían vértices en espacio de objeto al S3TL.
- No implementan el contrato de `DrawPrimitive` con T&L hardware.

**Conclusión:** los parches solo cambian lo que el driver **dice** que hace. No
habilitan el T&L hardware real.

## 2. ¿Se puede reutilizar la ruta del ICD?

**Sí, el protocolo es reutilizable.** El S3TL no sabe si lo programa OpenGL o
D3D; los comandos `0x96…` y el layout de `0x4000`/`0x4100` son de hardware. El
ICD es una referencia válida.

**No, no es copiar y pegar.** El código del ICD está acoplado a:

- su contexto (`ctx+0x32b4` buffer BCI, `ctx+0x3734` matriz modelview,
  `ctx+0x349c` luces, `ctx+0x3310` matriz de textura…),
- su modelo de estado (máscaras `ctx+0x32e8`, bytes sucios `ctx+0x32ec`),
- su buffer de comandos y su función de crecimiento `0x69544040`,
- sus estructuras de luz y de matriz.

Llamar a `0x69548290` desde `S2KDLL.DLL` no funciona: asume `ebp = contexto del
ICD`.

Lo reutilizable es el **formato de los comandos y el layout de los registros**,
no las funciones tal cual.

## 3. Lo que habría que construir en el HAL

### a) Seguimiento de estado

- Copia de luces D3D (`D3DLIGHT7`).
- Matrices world/view/projection.
- Viewport, niebla, material, render states.

### b) Conversión de luces

`D3DLIGHT7` → bloque de 20 dwords del S3TL. La referencia es `0x69544d40`
(`glLightfv`), pero D3D y OpenGL **no son idénticos**:

| Aspecto | D3D | OpenGL |
|---|---|---|
| Rango | `Range` | — |
| Caída | `Falloff` | — |
| Atenuación | `Attenuation0/1/2` | `GL_CONSTANT/LINEAR/QUADRATIC_ATTENUATION` |
| Spot | `Theta`, `Phi` | `GL_SPOT_EXPONENT`, `GL_SPOT_CUTOFF` |
| Material | `D3DMATERIAL7` | `glMaterial*` |

Hay que mapear y, en los casos que no encajen, caer a software.

### c) Conversión de matrices

D3D tiene **world, view y projection separadas**; OpenGL tiene una
**modelview combinada**. El S3TL parece tener dos matrices principales
(`0x4100`, `0x411c`) más una tercera (`0x4140`):

```text
modelview_s3tl = world * view
projection_s3tl = projection
```

Además hay que corregir las **convenciones de espacio de clip**:

- D3D: z en `[0, 1]`, típicamente left-handed.
- OpenGL: z en `[-1, 1]`, right-handed.

Si el S3TL espera el formato de OpenGL (probable, porque el ICD es OpenGL), hay
que premultiplicar la proyección por una matriz de escala/sesgo en z y ajustar
la mano. Es el error clásico de los wrappers D3D→OpenGL.

### d) El bloque `0x4000` está multiplexado

El HAL ya escribe en `0x4000` para su rasterizador:

```asm
; 0xb00d0716
or ebx,0x96004000
```

El ICD lo usa para las luces. Es el mismo bloque con dos interpretaciones según
un **modo**. Hay que:

1. descubrir el bit de modo (candidato: `0x4164`),
2. conmutar el bloque,
3. evitar que el rasterizador del HAL lo pise.

No está documentado.

### e) La pieza que falta: el *vertex feed*

Hemos identificado el **estado** (luces, matrices, ojo, niebla), pero **no** el
comando con el que el ICD envía los vértices en espacio de objeto al S3TL. Sin
eso, el hardware tiene las luces y las matrices, pero **no los vértices**.

Posibilidades:

- un registro FIFO en `0x4100`/`0x4200`,
- un comando `0xc0…` con un buffer de vértices,
- una DMA a memoria de vídeo,
- o que el ICD **no** use el S3TL para transformar (solo para iluminar, o
  nada).

El código x87 (`0x69533100`, `0x69537d80`) es una señal de alarma: puede ser
clipping, generación de coordenadas de textura o un **fallback software**. Sin
traza dinámica no se puede separar con certeza.

### f) Integración con el pipeline D3D

Con `HWTRANSFORMANDLIGHT` activo, el runtime de D3D:

1. deja de transformar en la CPU,
2. envía vértices **sin transformar** con un **FVF**,
3. espera que el driver transforme, ilumine, recorte y rasterice.

El HAL actual está escrito para vértices **ya transformados**. Habría que:

- bifurcar `DrawPrimitive`/`DrawIndexedPrimitive`,
- interpretar el FVF (posición, normal, diffuse, specular, texcoords, blend
  weights),
- enviar los vértices al S3TL,
- dejar que el S3TL produzca los vértices transformados/iluminados,
- pasarlos al rasterizador.

Además:

- **clipping** y guard-band,
- **fog** (vertex fog vs table fog),
- **especular** y **two-sided lighting**,
- **skinning** (`D3DVTXPCAPS` con blend weights): el S3TL es fixed-function de
  1999, probablemente no soporta skinning; habría que caer a software,
- **state blocks** y render states.

## 4. Veredicto

| Pregunta | Respuesta |
|---|---|
| ¿Se pueden reutilizar los comandos? | Sí |
| ¿Se pueden copiar las funciones? | No, están acopladas al contexto del ICD |
| ¿Basta con los parches A/B/C/D? | No |
| ¿Falta algo crítico? | Sí: el *vertex feed* al S3TL |
| ¿Está verificado que el ICD transforme en el S3TL? | No; hay código x87 que podría ser el transform real |
| ¿Es un parche o un proyecto? | Un **backend T&L nuevo** para el HAL |

Esfuerzo realista: **semanas o meses** de ingeniería inversa y pruebas en
hardware real (Win98 + Savage2000), con la posibilidad de que los bugs del
S3TL hagan que no merezca la pena.

## 5. Alternativas

### A) Wrapper D3D → OpenGL

Interceptar D3D (D3DIM7) y traducir a OpenGL, usando el ICD que ya funciona.
Ventaja: reutiliza toda la ruta T&L del ICD. Inconveniente: es otro proyecto
grande (mapeo de estados, FVF, texturas, render targets) y no todos los juegos
lo toleran. Ejemplos de la época: GLDirect.

### B) Aceptar T&L software en D3D

Es lo que hace el driver actual. Para juegos con T&L, usar OpenGL (Quake 3 y
compañía), que es donde el S3TL está programado.

### C) Hack específico para un juego

Interceptar las draw calls de un juego concreto y alimentar el S3TL con estado
fijo. Es frágil y no sirve como driver general, pero es mucho menos trabajo que
un backend completo.

## 6. Próximo paso técnico

Antes de escribir el backend, resolver tres incógnitas:

1. **Vertex feed del ICD.** Mapear la tabla de dispatch de funciones GL
   (candidata en `0x695ab6ac`, 402 punteros) para localizar `glVertex3f`,
   `glDrawArrays`, `glBegin/glEnd`, y seguir el buffer de comandos hasta el
   registro/comando que recibe los vértices.
2. **Bit de modo del bloque `0x4000`.** Comparar lo que escribe el ICD
   (`0x69548290`) con lo que escribe el HAL (`0xb00d0716`).
3. **Verificar que el ICD transforma en hardware.** Ver si el path de
   `glVertex` usa el S3TL o el x87.

Ver `docs/09-pendientes-y-referencias.md`.
