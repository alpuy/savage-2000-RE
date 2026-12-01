# Savage 2000 — Ingeniería inversa del driver Windows 9x 9.51.14

Análisis estático del paquete `s2k-win9x-95114.zip` (driver S3 Savage 2000 para
Windows 9x, versión **9.51.14**), centrado en:

- la implementación de **Transform & Lighting (T&L)** en el HAL de D3D
  (`S2KDLL.DLL`),
- el uso del bloque de hardware **S3TL** desde el ICD de OpenGL
  (`S2KICD.DLL`),
- la viabilidad de **portar la ruta S3TL de OpenGL a D3D**.

> **Aviso de método:** todo el análisis es **estático** (objdump, Capstone,
> `pefile`). No se ha ejecutado el driver en una VM Windows 98 ni se ha hecho
> traza dinámica. Los bloques de registros `0x4000` / `0x4100` del S3TL **no
> están documentados públicamente**; su semántica es **inferida** a partir de
> los valores que escribe el ICD y de las constantes de OpenGL que los
> alimentan. Cada afirmación inferida está marcada como tal.

---

## Conclusiones principales

1. **El T&L de D3D es software.** El HAL `S2KDLL.DLL` no programa el S3TL:
   - `0xb00f9860` es un simple `ret` (función de transformación T&L vacía),
   - la transformación real es x87 en `0xb00ee951` con `call 0xb00d4ac0`,
   - el template de caps (`0xb0159640`) vale `0x2be11` y **no** incluye
     `HWTRANSFORMANDLIGHT` (`0x10000`) ni `HWRASTERIZATION` (`0x80000`),
   - el registro `STL` solo activa el cap **software** `0x10000`.
2. **El ICD de OpenGL sí programa el S3TL.** Sube 8 bloques de luz a
   `0x4000 + n*0x20`, tres matrices 4×4 a `0x4100` / `0x411c` / `0x4140`,
   viewport a `0x4110`, posición de ojo a `0x412c`, niebla a `0x413c` /
   `0x416e` y control a `0x4164`.
3. **Los parches de caps no arreglan el T&L hardware de D3D.** Los parches
   A/B/C/D solo cambian los bits de caps; no añaden la ruta que sube luces,
   matrices y vértices al S3TL.
4. **Portar la ruta del ICD al HAL es posible en principio, pero no es un
   parche.** El protocolo `0x96…` es reutilizable, pero el código del ICD está
   acoplado a su contexto y a su buffer BCI. Falta además identificar el
   **comando de alimentación de vértices** al S3TL (el *vertex feed*), que es
   el bloqueo principal.
5. **El bloque `0x4000` está multiplexado.** El HAL de D3D ya escribe en
   `0x4000` para su rasterizador (`0xb00d0716: or ebx,0x96004000`), mientras
   que el ICD lo usa para las luces. Hay un bit/modo de conmutación que aún no
   está identificado.

---

## Mapa del repositorio

| Documento | Contenido |
|---|---|
| [`docs/00-metodologia.md`](docs/00-metodologia.md) | Método, herramientas, convenciones de direcciones y límites del análisis |
| [`docs/01-paquete-y-binarios.md`](docs/01-paquete-y-binarios.md) | Contenido del paquete, versiones, hashes, INF, VDD |
| [`docs/02-d3d-hal-tl.md`](docs/02-d3d-hal-tl.md) | HAL de D3D: caps, `STL`, T&L software, parches |
| [`docs/03-opengl-icd.md`](docs/03-opengl-icd.md) | ICD de OpenGL: PE, exports, imports, extensiones, contexto |
| [`docs/04-s3d-command-stream.md`](docs/04-s3d-command-stream.md) | Formato de comandos S3D `0x96…`, bloques y comandos observados |
| [`docs/05-s3tl-luces.md`](docs/05-s3tl-luces.md) | Las 8 luces del S3TL: layout, origen, `glLightfv`, ambiente global |
| [`docs/06-s3tl-matrices-viewport-fog.md`](docs/06-s3tl-matrices-viewport-fog.md) | Matrices, viewport, ojo, niebla y control T&L |
| [`docs/07-texturas-rasterizador-display.md`](docs/07-texturas-rasterizador-display.md) | Etapas de textura, rasterizador y bloque de display `0x5000` |
| [`docs/08-parches-y-viabilidad-d3d.md`](docs/08-parches-y-viabilidad-d3d.md) | Parches de caps y viabilidad de adaptar el S3TL a D3D |
| [`docs/09-pendientes-y-referencias.md`](docs/09-pendientes-y-referencias.md) | Incógnitas abiertas, próximos pasos, referencias |
| [`docs/10-apendice-direcciones.md`](docs/10-apendice-direcciones.md) | Tablas de direcciones, exports, imports, offsets y bits |

---

## Demo de diagnóstico T&L

En [`demo/`](demo/) hay una demo Win32/OpenGL 1.1 para probar el S3TL en una
máquina con Savage 2000 y Windows 9x:

- cubo y rejilla girando, con FPS y gráfica de frame times,
- 10 presets que pasan transform, lighting, proyección, clipping, fog y texture
  matrix de SW a HW,
- split-screen contra una referencia software,
- comparación numérica con captura de PPM y diff amplificado,
- auto-test por pares de etapas y benchmark sin vsync.

Ver [`demo/README.md`](demo/README.md) para compilar, teclas y cómo interpretar
los resultados.

---

## Artefactos analizados

| Archivo | Tamaño | MD5 |
|---|---:|---|
| `S2KICD.DLL` | 774 144 B | `937d915255477f3c83e4f125b3773a30` |
| `S2KDLL.DLL` | 729 088 B | `d00eb2190eda14ecadc8e9e3e8cf4ce3` |
| `NDL.DLL` | 159 744 B | — |
| `S2KVDD.VXD` | — | — |

Los binarios **no** están incluidos en este repositorio; se obtienen del
paquete original `s2k-win9x-95114.zip`.

---

## Estado

- [x] Identificación de paquete, versión y binarios.
- [x] Localización del gate de caps T&L y del registro `STL`.
- [x] Confirmación de que el T&L de D3D es software.
- [x] Mapa del volcado de estado del ICD hacia `0x4000` / `0x4100`.
- [x] Confirmación de las 8 luces y de las tres matrices.
- [x] Identificación de las 4 etapas de textura (`0x4183…`).
- [x] Parches de caps A/B/C/D y su alcance real.
- [ ] Identificar el **vertex feed** del S3TL (comando/registro de vértices).
- [ ] Confirmar el bit de modo del bloque `0x4000` (rasterizador vs luces).
- [ ] Verificar dinámicamente si el ICD transforma en el S3TL o en x87.
- [ ] Evaluar un backend T&L para el HAL o un wrapper D3D→OpenGL.

---

## Reproducción

```bash
# Descomprimir el paquete
unzip s2k-win9x-95114.zip

# Descomprimir el ICD (formato SZDD)
python3 analysis/szdd.py S2KICD.DL_ S2KICD.DLL

# Verificar hashes
md5sum S2KICD.DLL S2KDLL.DLL

# Desensamblar una función del ICD
objdump -d -M intel --start-address=0x69548290 \
        --stop-address=0x695486c0 S2KICD.DLL
```

Convención de direcciones:

- `S2KICD.DLL`: `ImageBase = 0x69500000`; en `.text`,
  `file offset = VA - 0x69500000`.
- `S2KDLL.DLL`: `ImageBase = 0xb00b0000`;
  `file offset = VA - 0xb00b0000`.
