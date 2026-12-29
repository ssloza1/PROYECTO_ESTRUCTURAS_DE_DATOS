# Informe de pruebas · v3.3

El resultado actual es de **190 pruebas aprobadas, 0 fallidas y 4088 comprobaciones**. Véanse [los 15 bloques](../AUDITORIA_FUNCIONAL_FINAL.md) y [el registro de ejecución](evidencias_v3_3/pruebas.log). Las cifras siguientes corresponden a versiones anteriores.

## Historial de pruebas

## Auditoría independiente (20/12/2026)

Ejecuciones reales del 20/12/2026, en Ubuntu 24.04 con g++ 13.3. Los registros de `docs/registros_pruebas/`
corresponden a esta ronda. Para los detalles, ver `Informe_Auditoria_Independiente.md`.

| Verificación | Resultado |
|---|---|
| Pruebas R1–R5 contra la versión recibida | 1 aprobada y 5 fallidas, como se esperaba (`regresion_contra_version_recibida.txt`) |
| `make limpiar && make all` | 0 advertencias |
| `./bin/pruebas` | **175 aprobadas, 0 fallidas, 3507 comprobaciones** |
| `make sanitizers` | 175 aprobadas, sin errores de ASan ni UBSan |
| CMake Release | 0 advertencias, 175 aprobadas |
| `COLUMNS=40` y `COLUMNS=250` | 175 aprobadas |
| Señales (PTY) | 5 aprobadas, 0 fallidas |
| Windows (MinGW-w64, cruzado) | Compila sin advertencias. **No se ejecutó** |
| Eclipse CDT | No se probó |

La tabla siguiente es de la ronda anterior y se conserva como historial (sus registros fueron reemplazados
por los de esta ronda).

## Ronda E01–E20 (18/12/2026)

Todo lo de esta sección salió de ejecuciones reales hechas el 18/12/2026, en Ubuntu 24.04 con g++ 13.3. Los
registros completos están en `docs/registros_pruebas/`.

| Verificación | Comando | Resultado | Registro |
|---|---|---|---|
| Línea base (sin cambios) | `make all && ./bin/pruebas` | 144 aprobadas, 0 fallidas, 3050 comprobaciones | — |
| Compilación | `make limpiar && make all` | 0 advertencias | `ubuntu_make_all.txt` |
| Pruebas | `./bin/pruebas` | **169 aprobadas, 0 fallidas, 3440 comprobaciones** | `ubuntu_make_pruebas.txt` |
| Sanitizers | `make sanitizers` | **169 aprobadas, 0 fallidas**, sin errores de ASan ni UBSan | `ubuntu_sanitizers.txt` |
| CMake Release | `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build` | 0 advertencias, **169 aprobadas** | `ubuntu_cmake_release.txt` |
| Windows | MinGW-w64 13 (cruzado) | `asistencia.exe` y `pruebas.exe` compilan sin advertencias. **No se ejecutaron** | `windows_mingw_solo_compilacion.txt` |
| Señales (PTY, procesos hijos) | `python3 tests/senales/prueba_senales_pty.py …` | 5 aprobadas, 0 fallidas | `linux_senales_pty.txt` |
| Entrada silenciosa en una terminal real | guion PTY (letras, signos, exceso, Backspace con ñ) | El registro se guardó correcto: `…|Ñúñez Vega|Quito|0991234565|L00400001|snunez@…` | `linux_pty_entrada_silenciosa.txt` |
| Ancho de terminal | `COLUMNS=40 ./bin/pruebas` y `COLUMNS=250 ./bin/pruebas` | 169 aprobadas en ambos casos | — |

Notas:
- Ejecute las pruebas desde la carpeta del proyecto. La prueba del calendario compara además
  `calendario/feriados_ecuador.txt` cuando lo encuentra; si se ejecuta desde otra carpeta, esas 2
  comprobaciones no corren (3438 en lugar de 3440).
- Las pruebas usan solo datos ficticios, en una carpeta temporal propia de cada ejecución.

## Rondas anteriores (17/12/2026)

Fecha de ejecución: 17/12/2026 (actualizado después de la auditoría final y del historial de asignaciones). Todas las cifras de este informe salen de ejecuciones hechas ese día sobre una
**extracción limpia** del paquete final. No se borró ni se desactivó ninguna prueba para mejorar las cifras.
Solo se usaron datos ficticios: el `datos.txt` real de U1 no se usó en ninguna prueba ni conversión.

## Entorno

| Elemento | Valor |
|---|---|
| Sistema | Ubuntu 24.04.5 LTS (contenedor x86_64, kernel 6.18) |
| Compilador | g++ 13.3.0, `-std=c++17 -Wall -Wextra -Wpedantic -O2` |
| CMake | 3.28.3 |
| Compilador cruzado Windows | x86_64-w64-mingw32-g++ 13 (posix) |
| Framework | `tests/mini_test.h` (propio del proyecto) |

## Comandos y resultados por plataforma

### Ubuntu: Makefile

```bash
make all          # 0 advertencias
./bin/pruebas
```
Resultado: **144 pruebas aprobadas, 0 fallidas, 3050 comprobaciones.** Código de salida 0. El registro
completo está en `docs/registros_pruebas/ubuntu_make_pruebas.txt`.

### Ubuntu: CMake (Release)

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j
./build/pruebas
```
Resultado: **144 aprobadas, 0 fallidas, 3050 comprobaciones.**

### Ubuntu: AddressSanitizer + UndefinedBehaviorSanitizer

```bash
make sanitizers
```
Resultado: **144 aprobadas, 0 fallidas**, sin errores de memoria ni de comportamiento indefinido.

### Señales en procesos hijos aislados (Linux, PTY)

```bash
python3 tests/senales/prueba_senales_pty.py bin/asistencia ejemplos/datos_ejemplo_ficticio.txt
```
Resultado: **5 aprobadas, 0 fallidas**. Casos: Ctrl+C en el menú, Ctrl+C a mitad de un registro, Ctrl+Z con
SIGCONT, SIGTERM y SIGHUP. Cada caso corre en un proceso hijo con su propio PTY, con un tiempo máximo y
recuperación. Nunca se envía una señal al proceso de pruebas. El detalle está en `docs/Informe_Auditoria_Final.md`.

### Windows

```bash
x86_64-w64-mingw32-g++ -std=c++17 -Wall -Wextra -O2 -Isrc <fuentes> src/main.cpp -o asistencia.exe -static
x86_64-w64-mingw32-g++ -std=c++17 -Wall -Wextra -O2 -Isrc <fuentes> tests/*.cpp -o pruebas.exe -static
```
Resultado: **compila sin advertencias ni errores**. **No se ejecutó** en Windows: no había una máquina Windows
disponible y Wine falla en el contenedor incluso con un programa trivial. Por eso no se reportan cifras de
ejecución en Windows. Para obtenerlas, ejecute en Windows `compilar.bat pruebas`.

### Eclipse CDT

No se probó en un IDE. Los pasos del README usan el mismo `CMakeLists.txt` o las mismas opciones de compilación
ya verificadas.

## Línea base (antes de los cambios, para comparar)

| Proyecto | Resultado | Observación |
|---|---|---|
| U1 original, aislado y sin `datos.txt` real | 96 aprobadas, 1 fallida (817 comprobaciones) | La fallida necesita el `datos.txt` real, que no se usa. |
| U2 de referencia | 152 aprobadas, 3 fallidas (1728 comprobaciones) | Fallan la prueba con `datos.txt` real, la prueba de señales con PTY y la carga del archivo U1. |

U2 tenía más pruebas porque probaba las clases que añadía, como `TablaHash`, `ArbolBPlus` y `Grafo`. Esas clases no
se trajeron, porque la regla prohíbe clases nuevas. Sus casos equivalentes están en `tests/test_unidad2.cpp`.

## Cobertura funcional

- 97 pruebas heredadas de U1, ajustadas solo donde cambió una regla (7 franjas, fechas que caían en feriado,
  reasignación con historial y menú nuevo). La prueba que leía el `datos.txt` real se sustituyó por una copia v1
  ficticia. Además hay 1 prueba nueva en el archivo de integración (`U2_asignarNRC_directo_valida_regla_de_tres_franjas`).
- 24 pruebas nuevas de la Unidad 2: aceptación del caso Solís y 7 casos independientes, registro mínimo, homónimos,
  generación y agotamiento de NRC, liberación, rechazos, consola con cancelación, calendario (feriados del
  01/01 al 03/03/2026, traslados, cambio de año, cobertura, Pascua y actualización sin conexión), bloqueo de
  marcación, próxima clase después de feriados, historial en feriado, colisiones del hash, Merge Sort,
  búsqueda binaria, árbol B+ (vacío, una hoja, varios niveles, n de 1 a 70 comparado con una búsqueda lineal),
  Dijkstra con ruta alternativa y guardado fallido.
- 6 pruebas de la auditoría final (`Auditoria_*`): no se marca antes de la asignación (lógica y menú), datos
  antiguos sin fecha, la reasignación no atribuye clases anteriores, correo único con sufijo y cédula con cero, y
  mensaje de rechazo correcto.
- 7 pruebas del historial de asignaciones (`Historial_*`); el detalle está en `docs/Informe_Historial_Asignaciones.md`.
- 6 pruebas de vigencia temporal (`Vigencia_*`): ver `docs/Informe_Correccion_Vigencia.md`.
- Una demostración manual con el programa real (caso Solís y reinicio) está en `ejemplos/`.

## Limitaciones

- **Windows:** solo se compiló, no se ejecutó.
- **Señales:** se probaron solo en Linux, en procesos hijos con PTY. Ctrl+C en la consola de Windows no se probó.
- **Calendario:** 2026 está verificado; 2027 a 2030 son programados y pueden cambiar por decreto. Otros años no
  están cubiertos y el programa lo advierte. Algunas fuentes son notas de prensa que citan al Viceministerio de
  Turismo y los decretos (ver `docs/Calendario_Feriados.md`).
- **Clases programadas:** se calculan con la asignación vigente del NRC, que no guarda un historial de horarios
  pasados. Las marcaciones sí guardan su propio horario histórico.
- **Modelo PowerDesigner:** el `.oom` no se editó. Se entrega el PlantUML y una guía de pasos.
