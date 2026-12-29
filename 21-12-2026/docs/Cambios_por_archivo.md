# Cambios por archivo

Base: código de la Unidad 1 (`ALLAUCA_LOZA_PROYECTO_ASISTENCIA(1).zip`). Referencia: Unidad 2
(`ALLAUCA_LOZA_PROYECTO_ASISTENCIA_UNIDAD_2 (1).zip`). Los dos ZIP originales no se modificaron. Antes de
editar se guardó un respaldo del código U1. Se trabajó en una carpeta nueva.

## Qué se conservó de la Unidad 1 y qué se adaptó de la Unidad 2

**Se conservó de U1:** las diez clases y sus responsabilidades; las cuatro listas doblemente enlazadas
(`ListaDoble<T>` de docentes, franjas, NRC y asistencias) como fuente de datos; validaciones de cédula,
correo y nombres; reloj del equipo; tolerancia de 10 minutos; guardado seguro (archivo temporal y
renombrado); el framework `mini_test.h` y las pruebas existentes, ajustadas solo donde las reglas nuevas lo exigen.

**Se adaptó de U2 (idea, no código):** Merge Sort, tabla hash por cédula, búsqueda binaria, árbol B+ de
orden 4, Dijkstra con ruta alternativa, calendario de feriados y menú por submenús. En U2 estas piezas eran clases
nuevas (`TablaHash`, `ArbolBPlus`, `Grafo`, etc.), y eso rompe la restricción de las diez clases. Aquí se implementan como
funciones libres en namespaces (`ordenamiento`, `mapa`) o como vectores de posiciones dentro de
`InterfazConsola`, sin ninguna clase ni `struct` nuevo.

## Archivos modificados

| Archivo | Cambio |
|---|---|
| `src/FranjaHoraria.h/.cpp` | Catálogo de **7 franjas** (07, 09, 11, 13, 15, 17 y 19 h), de 2 horas y con 10 min de tolerancia. U1 tenía 4. |
| `src/NRC.h/.cpp` | Constantes `NRC_MINIMO=10000`, `NRC_MAXIMO=99999`, `NRC_INICIAL=32500`. Estado Disponible/Ocupado (`estaDisponible`, `liberar`). `fechaAsignacion` opcional. Un NRC puede crearse sin días. |
| `src/RegistroAsistencia.h/.cpp` | **Copia histórica** de cédula, NRC, materia, aula y horario de la clase. La clave usa la cédula y el código guardados, así el historial no depende del NRC vivo. Si faltan datos se muestra "sin datos de horario". |
| `src/Fecha.h/.cpp` | `operator<=`, `diasDesdeEpoca`, `siguiente`, `esFinDeSemana`, `domingoPascua` y la API del calendario (`esFeriado`, `esLaborable`, `motivoNoLaborable`, `feriadosEntre`, `siguienteDiaHabil`, cobertura y carga desde archivo). |
| `src/InterfazConsola.h` | Métodos nuevos de generación, asignación, liberación, consultas, hash y B+. Estado del hash y del B+ guardado en vectores `mutable`. |
| `src/InterfazConsola.cpp` | La búsqueda por cédula usa el hash. El registro mínimo pide cédula, nombres y apellidos. Generar, asignar, liberar y reasignar son todo o nada. Hay un **máximo de 3 franjas por docente y día**, y se comprueban cruces de horario y de aula. La marcación se bloquea en fines de semana y feriados. |
| `src/InterfazConsola_Persistencia.cpp` | Formato **v2** (`[META]` con `siguienteNRC`; NRC con 7 campos y asistencias con 10). Sigue leyendo el formato v1. El contador se calcula como max(32500, guardado, mayor código + 1). Carga el calendario externo opcional. Ahora se comprueba `close()` al guardar. |
| `src/InterfazConsola_Menu.cpp` | Menú con 4 submenús. Los flujos de registro, generación, asignación, liberación y consultas siguen los pasos del enunciado. Cancelar devuelve al submenú. |
| `CMakeLists.txt`, `Makefile`, `compilar.bat` | Fuentes y prueba nuevas, `-Isrc`. |
| `tests/test_franja_nrc_registro.cpp` | Ahora hay 7 franjas válidas (la 8 falla). La clave del registro se mantiene aunque los punteros sean nulos. |
| `tests/test_interfaz_integracion.cpp` | Se movieron fechas que caían en feriado (2 y 3/11/2026), se fijó el reloj del escenario, hay 7 franjas, la reasignación conserva el historial y se usa el menú nuevo. La prueba que leía el `datos.txt` real se sustituyó por una copia v1 ficticia. Se añadió la regla de tres franjas. |

## Archivos nuevos

| Archivo | Contenido |
|---|---|
| `src/Fecha_Calendario.cpp` | Calendario integrado (igual a `calendario/feriados_ecuador.txt`) en vectores paralelos de ámbito de archivo. Valida el archivo en dos pasadas y reemplaza el calendario año por año. |
| `src/Ordenamiento.h` | `ordenamiento::mergeSort` (estable, sin `std::sort`), `limiteInferior` y `limiteSuperior` (búsqueda binaria que cuenta los pasos). |
| `src/MapaRutas.h/.cpp` | Mapa ficticio fijo de 7 lugares y 10 aristas. `mapa::dijkstra` (O(V²)) y `mapa::rutaAlternativa`. |
| `src/InterfazConsola_Busquedas.cpp` | Listados ordenados, clases programadas, próxima clase habitual, búsqueda binaria, hash y árbol B+ con su verificador. |
| `tests/test_unidad2.cpp` | 24 pruebas de la Unidad 2: aceptación y 7 casos independientes. |
| `calendario/feriados_ecuador.txt`, `docs/Calendario_Feriados.md` | Feriados con fuentes. |
| `UML/*` | PlantUML, PNG, guía PowerDesigner y el original marcado como REFERENCIA. |

## Decisiones de diseño

- **7 franjas:** el enunciado habla de un catálogo de siete franjas, pero la base tenía cuatro. Se extendió de 07:00 a 21:00 con la misma duración y tolerancia.
- **Aula opcional:** si se indica, se valida que no haya cruce de aula.
- **`registrarNRC`** con código explícito se mantiene solo para importar y para las pruebas. No aparece en el menú y también actualiza el contador.
- **`fechaAsignacion`** es la fecha del reloj del equipo. En datos v1 queda desconocida.
- **Reasignar en el mismo día** produce registros separados, porque la clave es cédula + NRC + fecha.
- **Registros históricos en feriado** (datos antiguos) no se borran. Se cargan con advertencia y se marcan para revisión.
- `InterfazConsola` conserva sus clases anidadas `Resultado`, `EntradaFinalizada` y `OperacionCancelada`, que ya existían en U1. No se añadió ninguna.

## Auditoría final (17/12/2026)

El detalle completo está en `docs/Informe_Auditoria_Final.md`. Resumen: `NRC::vigenteEn` (no se marca antes de
la asignación), regla de correo con sufijo para cualquier prefijo repetido, mensajes corregidos, Merge Sort en
lugar de los dos `std::sort` heredados, calendario 2028–2030 programado, 6 pruebas de regresión y la prueba de
señales con PTY.

## Historial de asignaciones (17/12/2026)

`NRC` guarda las asignaciones terminadas en vectores paralelos; `InterfazConsola` las usa al liberar, reasignar,
consultar y guardar (formato v3). El detalle está en `docs/Informe_Historial_Asignaciones.md`.

## Tabla requisito → función → prueba

| Requisito | Función principal | Prueba(s) |
|---|---|---|
| Registro mínimo (cédula, nombres, apellidos) | `InterfazConsola::registrarDocente(3 args)` | `U2_registro_minimo_docente_sin_carga_y_duplicados` |
| Homónimos se distinguen por cédula | `buscarDocenteHash` | `U2_homonimos_se_distinguen_por_cedula` |
| NRC automáticos desde 32500, contador persistente | `generarNRC`, `getSiguienteCodigoNRC`, `cargarMeta` | `U2_generar_NRC_validaciones_y_todo_o_nada`, `U2_Aceptacion_Solis_...` |
| Agotamiento de códigos | `generarNRC`, `codigosNRCDisponibles` | `U2_agotamiento_de_codigos_y_inicio_seguro_al_importar` |
| Asignación todo o nada, Disponible/Ocupado | `validarAsignacion`, `asignarDocenteNRC` | `U2_asignacion_rechazos_basicos`, `U2_consola_asignacion_y_generacion_con_cancelacion` |
| Máximo 3 franjas por día, sin máximo semanal | `validarConflictoHorario`, `franjasDelDocenteEnDia` | `U2_Aceptacion_Solis_...`, `U2_asignarNRC_directo_valida_regla_de_tres_franjas` |
| Liberar conserva código, materia y contador | `liberarNRC`, `NRC::liberar` | `U2_liberar_NRC_conserva_codigo_materia_y_contador` |
| Reasignar conserva el historial | `reasignarNRC`, copia en `RegistroAsistencia` | `U2_reasignarNRC_no_salta_controles`, `Integracion_reasignacion_restringida_con_historial` |
| Calendario nacional, traslados y cambio de año | `Fecha::esFeriado`, `feriadosEntre`, `siguienteDiaHabil` | `U2_calendario_feriados_1_enero_a_3_marzo_2026`, `U2_calendario_traslados_...` |
| Actualizar calendario sin conexión | `Fecha::cargarCalendario` | `U2_calendario_actualizable_sin_conexion` |
| No marcar antes de la fecha de asignación | `NRC::vigenteEn`, `registrarMarcacion`, `flujoMarcacion` | `Auditoria_no_se_marca_antes_de_la_fecha_de_asignacion`, `Auditoria_consola_bloquea_marcacion_antes_de_la_asignacion` |
| Correo institucional único | `decidirCorreo` | `Auditoria_correo_unico_para_prefijo_repetido_y_cedula_con_cero` |
| Bloquear marcación en fin de semana o feriado | `registrarMarcacion`, `Fecha::motivoNoLaborable` | `U2_marcacion_bloqueada_en_feriado_y_fin_de_semana` |
| Próxima clase saltando feriados | `proximaClaseHabitual` | `U2_lunes_feriado_martes_libre_proxima_clase_miercoles` |
| Historial en feriado se conserva | `cargarDatos` (advertencia) | `U2_registro_historico_en_feriado_se_conserva_para_revision` |
| Merge Sort | `ordenamiento::mergeSort`, `docentesOrdenados` | `U2_merge_sort_estable_y_correcto` |
| Hash por cédula | `posicionHash`, `construirHash`, `buscarDocenteHash` | `U2_hash_colisiones_y_cedula_completa` |
| Búsqueda binaria fecha + hora | `buscarClasesPorHorario`, `limiteInferior` | `U2_busqueda_binaria_por_fecha_y_hora` |
| Árbol B+ orden 4 de abajo hacia arriba | `construirIndiceBPlus`, `consultarAsistenciasBPlus`, `verificarArbolBPlus` | `U2_arbol_BPlus_vacio_...`, `..._varios_niveles_...`, `..._ocupacion_...` |
| Dijkstra con ruta alternativa | `mapa::dijkstra`, `mapa::rutaAlternativa` | `U2_grafo_dijkstra_ruta_alternativa_y_casos_borde` |
| Guardado seguro | `guardarDatos` | `U2_guardado_fallido_no_confirma_ni_pierde_datos` |
| Historial de asignaciones sin superposición | `NRC::terminarAsignacion`, `NRC::asignacionEn`, `liberarNRC`, `reasignarNRC`, `clasesProgramadasEn` | `Historial_*` (7 pruebas) |
| Formato v1 sigue cargando | `cargarDatos` | `Persistencia_lee_copia_antigua_version_1_ficticia` |

## Correcciones E01 a E20 (18/12/2026)

| Archivo | Cambios | Ítems |
|---|---|---|
| `src/Validaciones.h/.cpp` | `esOpcionMenu`, `esCantidadNRC`, `esNombreMateria` (regla nueva), `esNombreMateriaHeredado` (carga de datos antiguos), `normalizarMateria`, `normalizarNombrePropio`, `contarCaracteres`, `esCaracterDeNombre` | E01, E02, E05, E06, E09, E10, E11 |
| `src/Consola.h/.cpp` | Entrada interactiva con límites silenciosos, tipos de campo `CAMPO_LIBRE`, `CAMPO_DIGITOS` y `CAMPO_NOMBRE`, Backspace por carácter visible y `anchoTerminal()` | E04, E05, E18, E19 |
| `src/Docente.h/.cpp` | Regla del correo documentada; `prefijosCorreo`, `asignarCorreoInstitucional(prefijo, sufijo)`; "Sin asignar" al mostrar | E07, E08 |
| `src/FranjaHoraria.h/.cpp` | `NUM_FRANJAS_ASIGNABLES = 4`, `esFranjaAsignable` | E12 |
| `src/MapaRutas.h/.cpp` | Catálogo `aulas()`, alias (g4, lab1…), `aulaDelCatalogo`, `sumaDeTramos`, `rutaUsaArista` | E13, E20 |
| `src/InterfazConsola.h/.cpp` | `decidirCorreo` nuevo, `registrarDocente` con 6 datos, `correoPropuesto`, `altaDocente`; franjas 1–4; validación y normalización de materias | E06, E08, E10, E12, E15 |
| `src/InterfazConsola_Menu.cpp` | Reescrito: `leerOpcion`, cancelación, registro E15, ficha resumida, menú de aulas, aviso temprano, marcación filtrada, tablas ajustadas al ancho, `imprimirAjustado`, grafo con marcas | E01–E05, E09, E13–E20 |
| `src/InterfazConsola_Busquedas.cpp` | Etiquetas del historial y dibujo jerárquico del árbol B+ | E03, E19 |
| `src/InterfazConsola_Persistencia.cpp` | Las materias antiguas se cargan con la regla heredada | E10 |
| `tests/test_correcciones_e01_e20.cpp` | 25 pruebas nuevas (E01–E20 y escenarios de aceptación 1–5) | todos |
| `tests/*.cpp` existentes | 33 pruebas adaptadas a las reglas nuevas, cada una con un comentario. No se eliminó ninguna comprobación | — |
| `tests/mini_test.h`, `tests/main_pruebas.cpp` | Carpeta temporal única por ejecución, que se borra al terminar | — |
| `Makefile`, `CMakeLists.txt`, `compilar.bat` | Agregan `tests/test_correcciones_e01_e20.cpp` | — |
| `UML/` | PlantUML y PNG actualizados (`Diagrama_Clases_U2_Corregido.png`), guía de PowerDesigner ampliada | — |
| `ejemplos/` | Se agregó `prueba_bplus.txt` (ficticio). Se quitaron las transcripciones antiguas, que mostraban menús que ya no existen; la nueva está en `docs/ejemplos_consola/sesion_demo_solis.txt` | — |

## Auditoría independiente (20/12/2026)

| Archivo | Cambios | Fallo / ítem |
|---|---|---|
| `src/InterfazConsola.h` | `asignarDocenteNRC` y `validarAsignacion` exigen el aula (sin valor por omisión). La sobrecarga de 3 datos de `registrarDocente` y `registrarNRC` pasan a privadas (`registrarDocenteHeredado`, `registrarNRC`). Nuevos privados `validarAsignacionInterna`, `asignarInterno`, `protegerArchivoOriginal` y miembros `archivoProtegido`, `rutaGuardado`, `lineasConProblema`; públicos `archivoOriginalProtegido`, `getRutaGuardado` | Fallo 1, E13, E15 |
| `src/InterfazConsola.cpp` | `decidirCorreo`: al agotar las letras del nombre añade letras en orden alfabético (anasolisa); el número solo para homónimos completos. Aula del catálogo obligatoria en altas nuevas; la reasignación conserva el aula histórica | Fallo 3, E13 |
| `src/InterfazConsola_Persistencia.cpp` | Cuenta las líneas descartadas; si hay alguna, o el archivo no se pudo leer, protege el original y guarda en `<nombre>_recuperado.txt` | Fallo 1 |
| `src/InterfazConsola_Menu.cpp` | Avisos de carga parcial al iniciar y al salir; `solicitarActualizarDocente` pregunta "¿Desea reactivarlo?" antes de escribir; dibujo del mapa (`dibujarMapa`) antes de la lista de conexiones | Fallo 1, Fallo 2, E20 |
| `tests/acceso_pruebas.h` (nuevo) | `AccesoPruebas` compartido por las pruebas: altas heredadas y asignaciones con aula antigua para los casos de compatibilidad | E13, E15 |
| `tests/test_auditoria_independiente.cpp` (nuevo) | 6 pruebas de regresión (R1 a R5). 5 fallan con la versión recibida | todos |
| `tests/test_unidad2.cpp`, `tests/test_interfaz_integracion.cpp`, `tests/test_correcciones_e01_e20.cpp` | Las llamadas que usaban altas incompletas o aulas fuera del catálogo pasan por `AccesoPruebas` (mismos datos y comprobaciones) | E13, E15 |
| `Makefile`, `CMakeLists.txt`, `compilar.bat` | Agregan `tests/test_auditoria_independiente.cpp` | — |
| `UML/` | PlantUML, PNG y guía de PowerDesigner actualizados | — |
| `docs/` | Guía de defensa (G404/Laboratorio 1, regla E08 unificada, nuevas secciones), informe E01–E20 (decisiones 1, 3 y 4 sustituidas), informe de pruebas, nuevo `Informe_Auditoria_Independiente.md` | — |

## Actualización del UML (20/12/2026, autorizada por el usuario)

No se modificó el código fuente ni las pruebas.

| Archivo | Cambios |
|---|---|
| `UML/Diagrama_Clases_U2.puml` | Versión completa. Incluye las 10 clases con todos los atributos y sus tipos; los métodos públicos, privados y protegidos; constructores y destructores (también los `= default` y `= delete`); getters y setters; operadores; constantes y miembros estáticos; y parámetros con tipos de retorno. Las relaciones salen de los punteros, vectores y valores que declara cada clase (herencia, composición, agregación de los índices, asociaciones con multiplicidad y la amistad `InterfazConsola`→`Docente`). Notas nuevas de NRC (códigos, asignación, historial, máximo 3 franjas) y de la tolerancia de 10 minutos |
| `UML/Diagrama_Clases_U2_Defensa.puml` (nuevo) | Versión de exposición: atributos y métodos principales, sin getters, setters ni constructores |
| `UML/*.png`, `UML/*.svg`, `UML/*.pdf` | Exportaciones de ambos diagramas (PNG a 150 ppp; PDF vectorial) |
| `UML/version_anterior_2026-12-20/` (nuevo) | Copia del PlantUML, el PNG y la guía anteriores. `Diagrama_Clases_U2_Corregido.png` se movió aquí |
| `UML/Guia_PowerDesigner.md` | Nombres de las imágenes nuevas y estado del `.oom` (todavía por actualizar) |

