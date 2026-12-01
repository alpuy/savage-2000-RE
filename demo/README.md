# Savage 2000 S3TL test demo

Demo Win32/OpenGL para probar el T&L hardware del Savage 2000 (S3TL) en Windows 9x.

La idea no es hacer un motor de juego, sino una herramienta de diagnóstico:

- Un cubo (y una rejilla de cubos) girando.
- Contador de FPS y gráfica de tiempos de frame.
- Varios **presets de pipeline** que van pasando etapas de SW a HW una a una.
- Comparación visual y numérica entre el preset actual y la referencia software.
- Split-screen: pipeline actual a la izquierda, referencia SW a la derecha.
- Captura de pantalla y volcado de diferencias.
- Auto-test que recorre los pares de presets y escribe un informe.
- Benchmark que mide el preset actual contra la referencia SW sin vsync.

## Requisitos

- Windows 95/98/ME (pensado para Windows 98 SE).
- Tarjeta Savage 2000 con el ICD OpenGL de S3 instalado (`S2KICD.DLL`).
- OpenGL 1.1 como mínimo. No usa shaders ni D3D.
- Compilador: MSVC 6.0, MinGW 32 bits o MinGW-w64 32 bits.

Si el driver no está instalado, el programa puede arrancar con el renderizador
software de Microsoft (`GDI Generic`), pero entonces no está probando el S3TL.
Mira la primera línea de `tl_test.log` o el HUD: debe aparecer el renderer de S3.

## Compilar

### MSVC 6

```bat
build.bat
```

o, desde una consola de Visual C++:

```bat
cl /nologo /O2 /W3 /EHsc /D_CRT_SECURE_NO_WARNINGS /Fe:tl_test.exe ^
   src\main.cpp src\app.cpp src\hud.cpp src\render.cpp src\scene.cpp src\tl_sw.cpp ^
   opengl32.lib gdi32.lib user32.lib /link /SUBSYSTEM:WINDOWS
```

### MinGW 32 bits

```sh
make
```

### Cross-compilar desde Linux

```sh
make CXX=i686-w64-mingw32-g++
```

El binario que genera un MinGW moderno puede depender de una `msvcrt`/runtime
más nueva y no arrancar en Win9x. Para el binario final de la máquina de pruebas
es más seguro MSVC 6 o un MinGW antiguo. El código es C++98 y no usa STL, para
maximizar compatibilidad.

## Ejecutar

```bat
tl_test.exe
```

Ficheros que crea en el directorio actual:

- `tl_test.log`: estado, renderer GL, cambios de preset, comparaciones y benchmark.
- `tl_test.csv`: una fila por comparación, fácil de abrir con Excel.
- `capture_XXXX_hw.ppm`, `capture_XXXX_sw.ppm`, `capture_XXXX_diff.ppm`: capturas de la tecla `C`.
- `screenshot_XXXX.ppm`: captura de la tecla `P`.

Los PPM se abren con GIMP, IrfanView o se convierten a PNG. El diff está
amplificado x4.

## Controles

| Tecla | Acción |
|---|---|
| `F1` | Ayuda en pantalla |
| `Tab` / `Shift+Tab` | Siguiente / anterior preset |
| `0`..`9` | Ir directamente al preset 0..9 |
| `F` | Fog on/off |
| `S` | Specular on/off |
| `T` | Textura on/off |
| `M` | Texture matrix on/off |
| `B` | Two-sided lighting on/off |
| `V` | Local viewer on/off |
| `L` | Número de luces: 1..8 |
| `G` | Suelo on/off |
| `K` | Triángulo de test de clipping on/off |
| `+` / `-` | Tamaño de la rejilla de cubos (0..9) |
| `F10` | Split-screen: actual / referencia SW |
| `F11` | Volver a pantalla completa |
| `C` | Capturar y comparar el preset actual contra el preset 0 |
| `D` | Ver la última imagen de diferencias |
| `P` | Screenshot del frame actual (con HUD) |
| `F8` | Auto-test de pares de presets |
| `F9` | Benchmark actual vs referencia SW |
| `Space` | Pausar el giro |
| `W` | Wireframe |
| `R` | Reset |
| `Esc` | Salir |

## Presets

En el preset 0 la referencia software hace en CPU transform, lighting, fog,
texture matrix y clipping; el hardware solo rasteriza. Los presets híbridos
fuerzan que el hardware haga unas etapas y la CPU otras.

| # | Transform | Lighting | Projection | Clipping | Fog | Texture matrix |
|---|---|---|---|---|---|---|
| 0 | SW | SW | SW | SW | SW | SW |
| 1 | SW | SW | SW | HW | SW | SW |
| 2 | SW | SW | HW | HW | SW | SW |
| 3 | SW | SW | HW | HW | HW | SW |
| 4 | SW | HW | HW | HW | HW | SW |
| 5 | SW | HW | HW | HW | HW | HW |
| 6 | HW | HW | HW | HW | HW | HW |
| 7 | HW | HW | HW | SW | HW | HW |
| 8 | HW | SW | HW | HW | HW | HW |
| 9 | HW | HW | HW | HW | HW | SW |

La progresión recomendada es `0 -> 1 -> 2 -> 3 -> 4 -> 5 -> 6`:

- `0` es la referencia. Si el cubo ya se ve mal aquí, el problema está en el
  renderer software de la demo o en el rasterizador, no en el T&L hardware.
- `1` añade solo el clipper hardware. Si falla, sospecha del clipping HW.
- `2` añade proyección HW. Si `1` va bien y `2` falla, sospecha de la
  proyección/viewport HW.
- `3` añade fog HW (con lighting SW). Si `2` va bien y `3` falla, sospecha
  del fog HW.
- `4` añade lighting HW. Si `3` va bien y `4` falla, sospecha del lighting HW.
- `5` añade texture matrix HW. Si `4` va bien y `5` falla, sospecha de la
  texture matrix HW.
- `6` añade transform HW. Si `5` va bien y `6` falla, sospecha del transform HW.

Los presets `7`, `8` y `9` son variantes de reversión sobre el baseline `6`:

- `7` es todo HW salvo clipping SW. Compara `6` y `7` para aislar el clipper.
- `8` es todo HW salvo lighting SW. Compara `6` y `8` para aislar el lighting.
- `9` es todo HW salvo texture matrix SW. Compara `6` y `9` para aislar la
  texture matrix.

Así, cada paso de `0` a `6` y cada reversión `6->7`, `6->8`, `6->9` cambia una
sola etapa. No todas las combinaciones son posibles en OpenGL: por ejemplo, con
lighting HW el fog debe ser HW, porque el fog fijo se aplica después del
lighting; por eso el fog pasa a HW antes que el lighting. El driver decide
internamente qué etapas hace el S3TL. Estos presets no programan registros del
S3TL; cambian el *vertex feed* y el estado GL para forzar que una etapa tenga
que hacerse en CPU o en GPU. Es una prueba de caja negra.

## Comparación (`C`)

`C` renderiza el preset actual a pantalla completa, lee el back buffer, renderiza
el preset 0 con la misma escena y compara píxel a píxel:

- `mean`: error absoluto medio por canal RGB.
- `max`: diferencia máxima de un canal.
- `pct>8`: % de píxeles con algún canal con diferencia > 8.
- `pct>32`: % de píxeles con algún canal con diferencia > 32.

Guarda `capture_XXXX_hw.ppm`, `capture_XXXX_sw.ppm` y
`capture_XXXX_diff.ppm`, y escribe una línea en `tl_test.log` y `tl_test.csv`.

Interpretación rápida:

- `mean` bajo y `pct>32` casi 0: la etapa HW probada se comporta como la SW.
- `pct>32` alto pero la geometría coincide: probablemente lighting, specular,
  fog o precisión de color.
- La geometría se deforma, aparecen triángulos que faltan o se ven a través del
  near plane: clipping, proyección o transform.
- El dibujo desaparece o sale desplazado: transform/viewport/proyección.

Para aislar mejor, repite `C` con `T` (textura off), `F` (fog off), `S`
(specular off) y `L` (1 luz). Así reduces variables.

## Split-screen (`F10`)

La mitad izquierda usa el preset actual; la derecha usa el preset 0 (referencia
SW). Es la forma más rápida de ver a ojo si el problema es de color, geometría o
clipping. El HUD indica `CURRENT` y `SW REFERENCE`.

## Auto-test (`F8`)

Recorre estos pares y escribe el resultado en `tl_test.log` / `tl_test.csv`:

```text
0-1  HW clip
1-2  HW projection
2-3  HW fog
3-4  HW lighting
4-5  HW texture matrix
5-6  HW transform
6-7  SW clip sobre baseline full-HW
6-8  SW lighting sobre baseline full-HW
6-9  SW texture matrix sobre baseline full-HW
0-6  full HW vs full SW
```

Salvo el último, cada par cambia una sola etapa, así que el primer par con error
grande señala la etapa sospechosa. El auto-test pausa el giro para que las dos
capturas usen exactamente la misma geometría.

## Benchmark (`F9`)

Mide 3 segundos el preset actual y 3 segundos el preset 0. Durante la medición
no hace `SwapBuffers`, para evitar el límite de vsync; al final hace `glFinish`.
El resultado se escribe en el log:

```text
[BENCH] preset=6 hw_fps=... sw_fps=... speedup=...
```

Ten en cuenta que el preset actual puede ser híbrido. Para comparar “todo HW”,
usa el preset 6; para “todo SW”, el 0 básicamente.

## Limitaciones

- El lighting software es una aproximación de la ecuación fija de OpenGL. No
  pretende ser bit-exacto; sirve para detectar errores grandes.
- El fog SW usa `abs(z)` en espacio de ojo y se mezcla en el color de vértice
  antes de modular la textura; el fog HW se aplica por fragmento después de la
  textura. Por eso, para comparar solo fog, apaga la textura con `T`. Puede
  haber diferencias pequeñas aunque el fog HW esté bien.
- En el preset 0 el clipping SW se hace en espacio de clip; al interpolar `eye`
  para fog/lighting en el borde recortado se usa una aproximación. El triángulo
  de clipping es unlit, así que el efecto es pequeño. Para aislar geometría,
  apaga fog/lighting/suelo y deja el triángulo `K`; el preset 7 recorta en
  object space, pero su orden respecto al lighting HW no es idéntico al pipeline
  real (ver el punto siguiente).
- En el preset 7 el clipping SW ocurre antes del lighting HW: los vértices
  nuevos se iluminan después de recortar. Un pipeline HW real recorta después
  del lighting e interpola colores ya calculados. Si hay geometría iluminada
  parcialmente fuera de la pantalla, los bordes pueden diferir aunque el clipper
  funcione. El triángulo de test es unlit y el suelo por defecto queda dentro de
  la vista, así que el efecto es pequeño.
- El driver puede elegir internamente un camino distinto para matrices
  identidad o para vértices ya transformados. Los presets híbridos son la mejor
  aproximación posible desde OpenGL 1.1 sin acceso a los registros del S3TL.
- El binario generado con MinGW moderno puede no arrancar en Win9x; compila con
  MSVC 6 o MinGW antiguo para la máquina real.
- No hay soporte de shaders, multitextura ni formatos comprimidos: la demo usa
  OpenGL 1.1 y estado fijo, que es lo que expone el ICD del Savage 2000.

## Qué enviar si algo falla

Adjunta:

- `tl_test.log`
- `tl_test.csv`
- Los `capture_*.ppm` del preset que falla
- Una captura del HUD (`screenshot_*.ppm`) indicando preset, flags y número de
  luces

Con eso se puede ver si el fallo aparece al añadir proyección, lighting, transform
o clipping, y si es de geometría o de color.
