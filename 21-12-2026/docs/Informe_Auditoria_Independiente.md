# Informe de corrección de la auditoría independiente (20/12/2026)

Base: `ALLAUCA_LOZA_U2_CORREGIDO.zip` (sha256 `e751f089677ed9080df1ebc2dfb4db2906e65cd529e4b2bb575861e4d9432d82`).
Se trabajó sobre una copia. El ZIP recibido no se modificó.
Se mantienen las diez clases del UML. No hay clases ni `struct` nuevos, y se conservan las reglas aprobadas en
E01–E20. El formato de datos sigue en la versión 3.

## 1. Reproducción antes de editar

Los tres fallos se reprodujeron con el programa recibido, compilado sin cambios, antes de tocar el código:

| Fallo | Pasos | Resultado observado en la versión recibida |
|---|---|---|
| 1. Guardado tras carga parcial | Archivo ficticio con la línea `1700000027\|99999\|xx/12/2026\|basura`; abrir y elegir `0` | La línea mala desapareció del archivo. Lo mismo pasó con el guardado automático y con el fin de entrada (EOF) |
| 2. E18, docente inactivo | Actualizar un docente inactivo (dirección Puembo) y responder `0` a "¿Desea reactivarlo?" | Se mostró "no se guardaron cambios", pero la dirección Puembo quedó guardada |
| 3. E08, desempate | Registrar Andrea, Antonio, Anabel y Ana Solis | asolis, ansolis, anasolis y **anasolis1**: Ana recibió un número sin ser homónima |

## 2. Correcciones

### Fallo 1: carga parcial

- Al leer, el programa cuenta las líneas que no pudo cargar tal como están: registros descartados o campos
  inválidos. También detecta un archivo que existe pero no se puede abrir, o que falla a mitad de la lectura.
- Los avisos de calendario no son registros descartados. Las líneas mal formadas sí.
- Si alguna línea falló, el archivo original queda **protegido**:
  - el programa avisa al iniciar cuántas líneas fallaron;
  - todo guardado (automático, opción `0` o EOF) va a `<nombre>_recuperado.txt`, junto al original;
  - si ese nombre ya existe, usa `_recuperado_2`, `_recuperado_3`, etc.;
  - al salir, muestra dónde quedaron los datos y confirma que el original no cambió.
- Si el archivo se leyó completo, se guarda en su ruta como siempre.
- Archivos: `InterfazConsola_Persistencia.cpp` (`cargarDatos`, `advertir`, `protegerArchivoOriginal`,
  `guardarDatos`) e `InterfazConsola_Menu.cpp` (`ejecutar`).

### Fallo 2: actualizar un docente inactivo (E18)

`solicitarActualizarDocente` reúne todas las decisiones antes de escribir. Primero pide los datos y luego
pregunta "¿Desea reactivarlo?". Solo después llama a `actualizarDocente`.

| Respuesta | Datos | Estado |
|---|---|---|
| `0` o `cancelar` | Sin cambios | Sin cambios |
| `n` | Guardados | Sigue inactivo |
| `s` | Guardados | Reactivado |

### Fallo 3: desempate del correo (E08)

Se mantiene la regla aprobada: primero se prueban más letras del nombre y luego los nombres completos con
letras del segundo apellido. Si aun así no hay un candidato libre:

- se añade una letra al último candidato en **orden alfabético** (a … z, luego aa, ab …) y se usa la primera libre;
- si ese correo con letra lo tiene un homónimo completo, se usa ese mismo prefijo con el primer número libre.

| Docente | Correo |
|---|---|
| Andrea Solis | asolis |
| Antonio Solis | ansolis |
| Anabel Solis | anasolis |
| Ana Solis | **anasolisa** |
| Ana Solis (segunda, con otra cédula; homónima completa) | **anasolisa1** |

Los correos ya emitidos no cambian, porque se leen del archivo tal como están. El orden es determinista: el
resultado solo depende de los correos que ya existen.

### E13 y E15: altas nuevas separadas de la lectura de archivos antiguos

**Interfaz pública (altas nuevas):**

- `registrarDocente` solo existe con los seis datos. La sobrecarga de tres datos dejó de ser pública.
- `asignarDocenteNRC` y `validarAsignacion` exigen el aula. Debe ser del catálogo: G404, G405, G406, G407 o
  Laboratorio 1. Se guarda con su nombre oficial, así que "laboratorio 1" queda "Laboratorio 1".
- Un aula vacía o fuera del catálogo (por ejemplo A-101) se rechaza con un mensaje.

**Compatibilidad (privada):**

- `registrarDocenteHeredado`, `registrarNRC` y `asignarInterno(..., aulaHeredada = true)` solo los usa la
  lectura de archivos, para no perder datos antiguos.
- La reasignación de un NRC conserva su aula histórica.
- Las pruebas que necesitan datos antiguos usan `tests/acceso_pruebas.h` (`AccesoPruebas`), con los mismos
  datos y las mismas comprobaciones de antes.

### E20: dibujo del grafo en consola

La opción "Mapa y ruta más corta" dibuja los siete vértices en su posición, con el peso de cada arista.

- Al calcular la ruta, la ruta mínima se marca con `*`, la alternativa con `o` y el tramo común con `@`.
- Se conservan debajo la lista de conexiones, las marcas `[*]`/`[+]` y las sumas.
- El dibujo mide 68 columnas.
- Ejemplo real: `docs/ejemplos_consola/E20_grafo_y_rutas.txt`.

### Guía de defensa

- G4/Lab1 se cambió por G404 y Laboratorio 1.
- La regla del correo de la sección 6 se unificó con E08: el número solo se usa para homónimos completos.
- Se agregó la sección "Correcciones de la auditoría independiente".

## 3. Pruebas de regresión (`tests/test_auditoria_independiente.cpp`)

| Prueba | Qué comprueba | Versión recibida | Versión corregida |
|---|---|---|---|
| `R1_carga_parcial_protege_el_original_en_todas_las_salidas` | Prueba cuatro salidas: `0`; un cambio y luego `0`; un cambio y luego EOF; EOF inmediato. Los bytes del original deben quedar idénticos, y el archivo `_recuperado` debe tener el docente nuevo y las 11 asistencias | **FALLA** | Aprobada (12 comprobaciones) |
| `R1_archivo_valido_se_sigue_guardando_en_su_ruta` | Un archivo sano se guarda en su ruta y no se crea `_recuperado` | Aprobada (no es un fallo) | Aprobada (3) |
| `R2_actualizar_docente_inactivo_cancelar_no_graba_nada` | Respuestas `0`, `cancelar`, `n` y `s` | **FALLA** | Aprobada (14) |
| `R3_correo_sin_numero_para_nombres_distintos_que_agotan_letras` | asolis, ansolis, anasolis, anasolisa y anasolisa1, también después de reabrir | **FALLA** | Aprobada (14) |
| `R4_interfaz_publica_exige_aula_del_catalogo_y_conserva_la_historica_al_reasignar` | Aula vacía o A-101 rechazadas; "laboratorio 1" normalizada; reasignación con A-101; alta con datos vacíos rechazada | **FALLA** | Aprobada (11) |
| `R5_mapa_dibuja_vertices_aristas_y_ruta_marcada` | Vértices, pesos, marcas `*`, `o` y `@`, lista y sumas conservadas, ancho máximo de 80 | **FALLA** | Aprobada (13) |

En la versión recibida: 1 aprobada y 5 fallidas, con 67 comprobaciones. El registro está en
`docs/registros_pruebas/regresion_contra_version_recibida.txt`.

## 4. Resultados reales (20/12/2026, Ubuntu 24.04, g++ 13.3)

| Verificación | Resultado | Registro |
|---|---|---|
| `make limpiar && make all` | 0 advertencias con `-Wall -Wextra -Wpedantic` | `ubuntu_make_all.txt` |
| `./bin/pruebas` (desde la carpeta del proyecto) | **175 aprobadas, 0 fallidas, 3507 comprobaciones** | `ubuntu_make_pruebas.txt` |
| `make sanitizers` (ASan + UBSan) | 175 aprobadas, 0 fallidas, sin errores | `ubuntu_sanitizers.txt` |
| CMake Release | 0 advertencias, 175 aprobadas | `ubuntu_cmake_release.txt` |
| `COLUMNS=40` y `COLUMNS=250` | 175 aprobadas en ambos casos | — |
| Señales en procesos hijos con PTY | 5 aprobadas, 0 fallidas | `linux_senales_pty.txt` |
| Entrada silenciosa en una terminal real (PTY) | Registro guardado correcto | `linux_pty_entrada_silenciosa.txt` |
| MinGW-w64 (compilación cruzada) | `asistencia.exe` y `pruebas.exe` compilan sin advertencias | `windows_mingw_solo_compilacion.txt` |

Ninguna prueba se eliminó ni se debilitó. Las 169 pruebas anteriores siguen y se agregaron 6.

## 5. Plataformas no ejecutadas

- **Windows:** solo se compiló, de forma cruzada, con MinGW-w64. Los `.exe` **no se ejecutaron** en Windows.
- **Eclipse CDT:** no se abrió ni se compiló dentro de Eclipse. El proyecto usa el mismo Makefile y el mismo
  `CMakeLists.txt` verificados en Ubuntu.
- **PowerDesigner:** el `.oom` no se modificó. Los cambios para copiarlo a mano están en `UML/Guia_PowerDesigner.md`.
