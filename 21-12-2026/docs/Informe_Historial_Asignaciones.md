# Informe de modificaciones: historial de asignaciones

Fecha: 17/12/2026. Lo autorizó el usuario a partir de la propuesta de la sección 6 de
`Informe_Auditoria_Final.md`. Antes de cambiar nada se guardó la copia `respaldo_v2_antes_historial.zip`.

## Alcance respetado

- Se conservan las **diez clases** del UML. **No** se agregaron clases ni `struct`.
- Los cambios estructurales están en **NRC** (atributos y métodos del historial) e **InterfazConsola** (operaciones,
  consultas y persistencia). Las otras ocho clases no cambian.
- No se hizo ningún otro cambio fuera de este alcance. Única excepción relacionada: `eliminarDocente` ahora tiene
  en cuenta el historial, para que no se pueda borrar a un docente que aparece en él (condición 9).

## Diseño

**Datos (condición 4).** Cada NRC guarda sus asignaciones terminadas en **vectores paralelos**: la posición *k* de
cada vector es la asignación *k*.

| Vector | Contenido |
|---|---|
| `histCedula` | docente (cédula, que es su identidad estable) |
| `histMateria`, `histAula` | materia y aula de ese periodo |
| `histDias` | días de clase |
| `histIdFranja`, `histHoraInicio`, `histHoraFin` | franja y horario exactos |
| `histDesde`, `histHasta` | fecha de inicio (puede ser desconocida) y de fin; las dos inclusive |

El código del NRC es el del propio objeto. La asignación **vigente** sigue en los atributos de siempre
(`docente`, `diasClase`, `franjaHoraria`, `aula`, `fechaAsignacion`).

**Operaciones.**
- **Liberar (condición 5):** `terminarAsignacion(hoy, ...)` copia la asignación vigente al historial con fecha de fin
  igual a hoy y deja el NRC disponible. El código y la materia se conservan.
- **Reasignar (condición 6):** termina la asignación anterior en el historial y registra la nueva aparte. Si la nueva
  no se puede asignar (cruce, cuarta franja, etc.), `quitarUltimaAsignacionHistorica()` deshace todo.
- **Sin superposición (condición 7):** una asignación nueva empieza **hoy**, salvo que el NRC haya tenido otro
  periodo que termina hoy o después. En ese caso empieza **el día siguiente**. Así nunca hay dos docentes en el
  mismo NRC el mismo día.
- **Mismo día (condición 8):** si se libera y se vuelve a asignar el mismo día, ese día queda para el docente
  anterior y el nuevo empieza al día siguiente. El mensaje lo dice: *"Empieza el 10/11/2026, porque el NRC tuvo
  otro periodo de asignación hasta el 09/11/2026 (un NRC no tiene dos asignaciones el mismo día)"*. Si una
  asignación se libera antes de empezar, queda en el historial como **anulada antes de empezar** y no cubre
  ningún día.
- **Consultas (condiciones 9 y 10):** `NRC::asignacionEn(fecha)` devuelve qué asignación cubría ese día (la vigente,
  una del historial o ninguna). `clasesProgramadasEn` y `buscarClasesPorHorario` devuelven en paralelo esa
  asignación, así que la consulta por fecha muestra **al docente de ese día** con su franja y materia. Las columnas
  Entrada, Salida y Situación vienen de las **marcaciones reales** (`RegistroAsistencia`). Una clase programada sin
  marcación aparece como "Sin registro". Las marcaciones que no coinciden con la programación de ese día se listan
  aparte.
- **Feriados y horarios (condición 11):** las fechas no laborables no tienen clases programadas, tampoco en el
  historial. Las reglas de máximo 3 franjas, cruces y aula solo se aplican a las asignaciones **vigentes**, porque el
  historial es pasado.
- **Compatibilidad (condición 12):** el formato pasa a la **versión 3**, con la sección
  `[HISTORIAL_NRC]` (`nrc|cedula|materia|aula|dias|idFranja|horaInicio|horaFin|desde|hasta`). Los archivos v1 y v2 se
  leen igual que antes y **no se inventa historial**. Si un inicio es desconocido se guarda como `-`. Al cargar se
  omiten, con un aviso, las líneas inválidas o que se superponen con otro periodo o con la asignación vigente.
- **Listados:** "Listados > NRC" muestra el historial de cada NRC, del más antiguo al vigente.

## Archivos y funciones modificados

| Archivo | Cambios |
|---|---|
| `src/NRC.h/.cpp` | 9 vectores del historial, constantes `ASIGNACION_VIGENTE` y `SIN_ASIGNACION`, y los métodos `terminarAsignacion`, `agregarAsignacionHistorica`, `quitarUltimaAsignacionHistorica`, `getNumeroAsignacionesHistoricas`, `getFinUltimaAsignacion`, `asignacionEn` y los getters `get...Historica(k)` |
| `src/InterfazConsola.h` | Declaraciones nuevas y parámetro opcional `asignaciones` en `clasesProgramadasEn` y `buscarClasesPorHorario` |
| `src/InterfazConsola.cpp` | `asignarDocenteNRC` (fecha de inicio sin superposición), `liberarNRC`, `reasignarNRC`, `eliminarDocente` |
| `src/InterfazConsola_Busquedas.cpp` | `clasesProgramadasEn`, `buscarClasesPorHorario`, `cedulaProgramada`, `docenteProgramado`, `franjaProgramada`, `inicioProgramado`, `historialAsignaciones` |
| `src/InterfazConsola_Menu.cpp` | `consultarAsistenciaPorFecha`, `flujoBusquedaBinaria`, `flujoListados` |
| `src/InterfazConsola_Persistencia.cpp` | Versión 3, sección `[HISTORIAL_NRC]`, `cargarHistorialNRC`, `periodosSeSuperponen` |
| `calendario/feriados_ecuador.txt`, `src/Fecha_Calendario.cpp` | El 09/10/2029 queda marcado **PENDIENTE** (condición 13) |
| `tests/test_unidad2.cpp` | 7 pruebas `Historial_*` |
| `tests/test_interfaz_integracion.cpp` | La prueba de lectura v1 ahora espera `version|3` al guardar |
| `UML/Diagrama_Clases_U2.puml`, PNG, `Guia_PowerDesigner.md` | Atributos, métodos y composiciones del historial |

## Fecha pendiente 09/10/2029 (condición 13)

Se volvió a buscar en fuentes oficiales, pero el calendario 2026-2030 del Viceministerio de Turismo solo está
publicado como imagen, y su sitio no apareció en las búsquedas. La única fuente con el texto (Expreso) indica que ese
martes **no** se traslada, lo cual no sigue la regla general. **No se pudo confirmar.** Se deja la fecha publicada,
marcada como PENDIENTE en el calendario y en `docs/Calendario_Feriados.md`. No se cambió al 08/10 porque sería
suponer un traslado sin fuente.

## Resultados reales (Ubuntu 24.04, g++ 13.3, 17/12/2026)

| Medición | Antes de este cambio | Después |
|---|---|---|
| `make all` | 0 advertencias | 0 advertencias |
| `bin/pruebas` | 128 aprobadas, 0 fallidas, 2822 comprobaciones | **135 aprobadas, 0 fallidas, 2926 comprobaciones** |
| ASan + UBSan | 128/0 | **135/0, sin errores** |
| CMake Release | 128/0 | **135/0** |
| MinGW-w64 (Windows) | compila | **compila sin advertencias ni errores (no se ejecutó)** |
| Señales con PTY | 5/5 | **5/5** |

Las 128 pruebas existentes se ejecutaron de nuevo y todas pasan. Solo se cambió una comprobación existente, porque
cambió el formato: la que esperaba `version|2` ahora espera `version|3`.

Pruebas nuevas:
1. `Historial_liberar_conserva_todos_los_datos_de_la_asignacion`: los 9 datos del periodo se conservan después de reiniciar.
2. `Historial_reasignar_no_sobrescribe_y_consulta_muestra_docente_de_cada_fecha`: el 09/11 muestra a Solís con su
   marcación real, el 16/11 muestra a Diana y el 23/11 muestra "Sin registro".
3. `Historial_reasignacion_el_mismo_dia_y_liberacion_antes_de_empezar`: el nuevo periodo empieza al día siguiente,
   la asignación anulada no cubre ningún día y nunca hay dos docentes el mismo día.
4. `Historial_respeta_feriados_y_reglas_de_horario`.
5. `Historial_eliminar_docente_con_asignaciones_anteriores_lo_desactiva`.
6. `Historial_archivos_anteriores_y_lineas_invalidas`: v2 sin historial inventado; v3 con superposiciones y líneas
   inválidas omitidas con 4 avisos.
7. `Historial_reasignacion_fallida_deja_el_historial_como_estaba`.

## Limitaciones

- Las asignaciones liberadas **antes** de esta versión no tienen historial: no se puede reconstruir sin inventar
  datos. Sus marcaciones siguen correctas, porque cada una guarda su propio docente y horario.
- Windows: solo se compiló, no se ejecutó (`compilar.bat pruebas` en Windows).
- Calendario: 2027 a 2030 son programados; el 09/10/2029 está pendiente de confirmación oficial.
