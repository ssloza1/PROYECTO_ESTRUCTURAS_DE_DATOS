# Guía para actualizar el modelo en PowerDesigner

El modelo original (`original_unidad_1_REFERENCIA/Control_Asistencia1.0.oom`, `.oob` y `Diseño_UML.png`)
se entrega **sin cambios**, solo como referencia. **El .oom no se editó**: no había PowerDesigner disponible.
El diagrama que corresponde al código es `Diagrama_Clases_U2.puml` (versión completa), con sus exportaciones
`Diagrama_Clases_U2.png`, `.svg` y `.pdf`. Para la exposición está `Diagrama_Clases_U2_Defensa.puml` (PNG, SVG y
PDF). La versión anterior del UML se conserva en `version_anterior_2026-12-20/`. Todo lo de esta guía se
comprobó en los encabezados `src/*.h`.

**Estado de PowerDesigner (20/12/2026): el `.oom` y el `.oob` todavía necesitan actualización.** Son los de la
Unidad 1 y no contienen nada de la Unidad 2 (por ejemplo `NRC_INICIAL`, el historial `hist*`, `prefijosCorreo`
ni `archivoProtegido`). `Diseño_UML.png` también es de la Unidad 1. Use esta guía y
`Diagrama_Clases_U2.png` como referencia para copiar los cambios a mano en una copia del modelo.

## Preparación

1. Copie `Control_Asistencia1.0.oom` como `Control_Asistencia_U2.oom` y trabaje solo en la copia.
2. Abra la copia y el diagrama de clases.
3. **No cree clases nuevas.** Siguen siendo diez: Persona, Docente, NRC, FranjaHoraria, Fecha, Tiempo,
   RegistroAsistencia, Nodo<T>, ListaDoble<T> e InterfazConsola. `Ordenamiento.h`, `MapaRutas.h` y
   `Fecha_Calendario.cpp` son funciones libres; si quiere mostrarlas, use una **nota** unida a InterfazConsola.

## Atributos que se agregan

| Clase | Atributo | Tipo | Visibilidad / notas |
|---|---|---|---|
| NRC | `NRC_MINIMO`, `NRC_MAXIMO`, `NRC_INICIAL` | int = 10000, 99999, 32500 | público, Static, Frozen |
| NRC | `fechaAsignacion` | Fecha, multiplicidad 0..1 | privado; vacío = desconocida (datos antiguos) |
| NRC | `ASIGNACION_VIGENTE` = −1, `SIN_ASIGNACION` = −2 | int | público, Static, Frozen |
| NRC | `histCedula`, `histMateria`, `histAula` | String, multiplicidad 0..* | privado; historial en vectores paralelos |
| NRC | `histDias` | vector de int, 0..* | privado; días de cada asignación terminada |
| NRC | `histIdFranja` | int, 0..* | privado |
| NRC | `histHoraInicio`, `histHoraFin` | Tiempo, 0..* | privado; horario de cada asignación terminada |
| NRC | `histDesde` | Fecha 0..1 por posición, 0..* | privado; inicio (puede ser desconocido) |
| NRC | `histHasta` | Fecha, 0..* | privado; fin inclusive |
| RegistroAsistencia | `cedulaDocente` | String | privado, copia histórica |
| RegistroAsistencia | `codigoNRC` | int | privado, copia histórica |
| RegistroAsistencia | `materia`, `aula` | String | privado, copia histórica |
| RegistroAsistencia | `horaInicioClase`, `horaFinClase` | Tiempo 0..1 | privado, horario histórico |
| InterfazConsola | `siguienteCodigoNRC` | int | privado, contador persistente |
| InterfazConsola | `hashCabeza`, `hashSiguiente` | vector<int> | privado, tabla hash por posiciones |
| InterfazConsola | `hashRefs` | vector<Docente*> | privado |
| InterfazConsola | `bpRefs`, `bpEsHoja`, `bpClaves`, `bpHijos`, `bpSiguiente`, `bpRaiz`, `bpAltura` | vectores e int | privado, árbol B+ en arreglos |

En **FranjaHoraria**, cambie el valor de `NUM_FRANJAS_AUTORIZADAS` de 4 a **7**.

## Métodos que se agregan

| Clase | Métodos |
|---|---|
| NRC | `estaDisponible(): bool`, `liberar(): void`, `getFechaAsignacion()`, `setFechaAsignacion(f)`, **`vigenteEn(fecha: Fecha): bool`** |
| NRC (historial) | `terminarAsignacion(hasta, cedula, inicio, fin, idFranja): void`, `agregarAsignacionHistorica(cedula, materia, aula, dias, idFranja, inicio, fin, desde, hasta): void`, `quitarUltimaAsignacionHistorica(): void`, `getNumeroAsignacionesHistoricas(): int`, `getFinUltimaAsignacion(): Fecha [0..1]`, `asignacionEn(fecha): int`, `getCedulaHistorica(k)`, `getMateriaHistorica(k)`, `getAulaHistorica(k)`, `getDiasHistoricos(k)`, `getIdFranjaHistorica(k)`, `getInicioHistorico(k)`, `getFinHistorico(k)`, `getDesdeHistorico(k)`, `getHastaHistorico(k)` |
| InterfazConsola (historial) | Públicos: `cedulaProgramada(n, asignacion)`, `docenteProgramado(n, asignacion)`, `franjaProgramada(n, asignacion)`, `inicioProgramado(n, asignacion)`, `historialAsignaciones(codigoNRC)`. Privado: `cargarHistorialNRC(campos, linea)` |
| RegistroAsistencia | `getCedulaDocente()`, `getCodigoNRC()`, `getMateria()`, `getAula()`, `getHoraInicioClase()`, `getHoraFinClase()`, `setDatosClase(...)`, `tieneDatosDeHorario(): bool`, `franjaComoTexto(): String` |
| Fecha | `operator<=`, `diasDesdeEpoca(): long`, `siguiente(): Fecha`, `esFinDeSemana()`, `esFeriado(...)`, `esLaborable()`, `motivoNoLaborable()`, `siguienteDiaHabil()`. Estáticos: `domingoPascua`, `cargarCalendario`, `cargarCalendarioDesdeTexto`, `restablecerCalendarioIntegrado`, `anioCubierto`, `aniosCubiertos`, `estadoCobertura`, `fuenteCobertura`, `aniosSinCobertura`, `feriadosEntre` |
| InterfazConsola (públicos) | `generarNRC`, `getSiguienteCodigoNRC`, `codigosNRCDisponibles`, `validarAsignacion`, `asignarDocenteNRC`, `liberarNRC`, `solicitarLiberacionNRC`, `franjasDelDocenteEnDia`, `clasesProgramadasEn`, `proximaClaseHabitual`, `docentesOrdenados`, `asistenciasOrdenadas`, `buscarClasesPorHorario`, `posicionHash` (estático), `getCapacidadHash`, `buscarDocenteHash`, `describirHash`, `construirIndiceBPlus`, `consultarAsistenciasBPlus`, `describirArbolBPlus`, `verificarArbolBPlus`, `getAlturaBPlus`, `getNumeroHojasBPlus` (la sobrecarga `registrarDocente(cedula, nombre, apellidos)` dejó de ser pública el 20/12/2026: ver la última sección) |
| InterfazConsola (privados, vigencia) | `inicioDeNuevaAsignacion(n): Fecha`, `conflictoEnFechasConcretas(cedula, candidato, inicio): String` |
| InterfazConsola (privados) | `asegurarCatalogoFranjas`, `invalidarIndices`, `construirHash`, `nombreDocente`, `cargarMeta`, `mostrarCargaSemanal`, `leerFecha`, `submenu`, `flujoGenerarNRC`, `flujoDocentesOrdenados`, `flujoFeriados`, `flujoBusquedaBinaria`, `flujoArbolBPlus`, `flujoRutas`, `flujoProximaClase` |

## Métodos que se modifican (misma firma, otro comportamiento)

| Clase | Método | Cambio |
|---|---|---|
| NRC | constructor, `setDiasClase` | Un NRC puede existir sin días (disponible). Los días se ordenan con Merge Sort. |
| FranjaHoraria | `crearAutorizada` | Acepta las franjas 1 a 7. |
| RegistroAsistencia | constructor, `setDocente`, `setNrc`, `mismaClave`, `operator==` | Copian y comparan la cédula y el código guardados, no los punteros. |
| InterfazConsola | `registrarMarcacion` | Bloquea fines de semana, feriados y fechas fuera de la asignación de ese día. Usa `asignacionEn`, así que el docente anterior completa sus marcaciones el último día de su periodo. |
| InterfazConsola | `validarConflictoHorario` | También revisa fechas concretas en las que una asignación terminada todavía coincide (franjas, cruces y aula). |
| InterfazConsola | `validarConflictoHorario`, `asignarNRC` | Máximo 3 franjas por día, cruce de horario y de aula. |
| InterfazConsola | `reasignarNRC` | Todo o nada. Termina la asignación anterior en el historial y registra la nueva aparte; si falla, deshace ambas. |
| InterfazConsola | `liberarNRC` | Pasa la asignación vigente al historial con fecha de fin = hoy. |
| InterfazConsola | `asignarDocenteNRC` | La nueva asignación empieza hoy o el día siguiente al último periodo, para que nunca haya superposición (por ejemplo, en una reasignación del mismo día). |
| InterfazConsola | `eliminarDocente` | Si el docente aparece en asignaciones anteriores, se desactiva en lugar de borrarse. |
| InterfazConsola | `clasesProgramadasEn(fecha, asignaciones = nulo)` | **Parámetro nuevo opcional.** Incluye las asignaciones terminadas que cubrían esa fecha. |
| InterfazConsola | `buscarClasesPorHorario(..., pasos, asignaciones = nulo)` | **Parámetro nuevo opcional**, con el mismo sentido. |
| InterfazConsola | `decidirCorreo` | Si el prefijo ya existe, usa el siguiente sufijo libre (1, 2, …), sea homónimo o no. |
| InterfazConsola | `buscarDocentePorCedula`, `consultarDocente` | Usan la tabla hash. |
| InterfazConsola | `cargarDatos`, `guardarDatos` | Formato v3: `[META]` y `[HISTORIAL_NRC]`. Sigue leyendo v1 y v2 sin inventar historial. |
| InterfazConsola | `mostrarMenu`, `ejecutar` y los `solicitar...` | Menú en 4 submenús. |

## Métodos que se eliminan

**Ninguno.** Se compararon los encabezados de la Unidad 1 con los actuales y no se quitó ningún método.

## Relaciones y multiplicidades (tal como están en el código)

| Relación | Tipo en PowerDesigner | Multiplicidad | Atributo que la implementa |
|---|---|---|---|
| Docente → Persona | **Generalización** (herencia pública) | — | `class Docente : public Persona` |
| InterfazConsola ◆ ListaDoble | **Composición** | 1 a 4 | `listaDocentes`, `listaNRC`, `listaAsistencia`, `listaFranjas` (por valor) |
| ListaDoble ◆ Nodo | **Composición** | 1 a 0..* | `cabeza`, `cola`; la lista crea y borra los nodos |
| Nodo → Nodo | Asociación reflexiva | 0..1 siguiente, 0..1 anterior | `siguiente`, `anterior` |
| NRC → Docente | Asociación (puntero, no propietaria) | 0..* NRC a 0..1 Docente | `docente` (nulo = disponible) |
| NRC → FranjaHoraria | Asociación | 0..* a 0..1 | `franjaHoraria` |
| NRC ◆ Fecha | **Composición** | 1 a 0..1 | `fechaAsignacion` (por valor, opcional) |
| NRC ◆ Fecha | **Composición** | 1 a 0..* | `histDesde`, `histHasta` (por valor) |
| NRC ◆ Tiempo | **Composición** | 1 a 0..* | `histHoraInicio`, `histHoraFin` (por valor) |
| RegistroAsistencia → Docente | Asociación | 0..* a 1 | `docente` + copia `cedulaDocente` |
| RegistroAsistencia → NRC | Asociación | 0..* a 1 | `nrc` + copia `codigoNRC` |
| RegistroAsistencia ◆ Fecha | **Composición** | 1 a 1 | `fecha` |
| RegistroAsistencia ◆ Tiempo | **Composición** | 1 a 0..4 | `horaLogueo`, `horaSalida`, `horaInicioClase`, `horaFinClase` |
| FranjaHoraria ◆ Tiempo | **Composición** | 1 a 2 | `horaInicio`, `horaFin` |
| FranjaHoraria — Fecha | Asociación bidireccional | 0..* a 0..* | `FranjaHoraria::fechas` (valores) y `Fecha::franjaHorarias` (punteros) |

No hay agregaciones "débiles" (rombo blanco) en el código: las listas son dueñas de sus datos y los demás
vínculos son punteros no propietarios, que se modelan como asociaciones simples. El historial guarda la
**cédula** del docente (texto), no un puntero, así que **no** se dibuja una asociación nueva NRC–Docente para él.
Documéntelo con una nota en NRC: "historial en vectores paralelos; periodos [desde, hasta] inclusive, sin
superposición". Escriba la restricción
"máximo 3 franjas por docente y día" como nota en la asociación NRC–Docente.

## Cierre

1. Tools > Check Model (F4) y corrija las advertencias.
2. Compare con `Diagrama_Clases_U2.png` (o `Diagrama_Clases_U2.pdf`).
3. Para exportar la imagen: clic derecho en el diagrama > Export Image > PNG.

## Cambios de las correcciones E01 a E20 (18/12/2026)

Siguen siendo las mismas diez clases. No se agregó ninguna clase ni struct. Copie estos cambios en la
copia del .oom (el archivo original no se modificó).

| Clase | Elemento | Tipo / notas |
|---|---|---|
| Persona | `direccion`, `telefono` | Nota: obligatorios en las altas nuevas (E15). Pueden estar vacíos en registros antiguos. |
| Docente | `idCarnet` | Nota: obligatorio en las altas nuevas (E15). Si está vacío, la consola muestra "Sin asignar" (E07). |
| Docente | `prefijosCorreo(): vector<String>` | público. Candidatos de correo en orden (E08). |
| Docente | `asignarCorreoInstitucional(prefijo: String, sufijo: int): void` | público (E08). |
| FranjaHoraria | `NUM_FRANJAS_ASIGNABLES: int = 4` | público, Static, Frozen (E12). `NUM_FRANJAS_AUTORIZADAS` sigue en 7 solo para leer datos antiguos. |
| FranjaHoraria | `esFranjaAsignable(idFranja: int): bool` | público, Static (E12). |
| InterfazConsola | `anchoConsola: int` | privado. 0 = detectar el ancho de la terminal (E19). |
| InterfazConsola | `registrarDocente(cedula, nombre, apellidos, direccion, telefono, idCarnet): Resultado` | público. Alta completa (E15). |
| InterfazConsola | `correoPropuesto(nombre, apellidos): String` | público (E08/E15). |
| InterfazConsola | `setAnchoConsola(columnas: int): void` | público (E19). |
| InterfazConsola | `altaDocente(d: Docente): Resultado` | privado. |
| InterfazConsola | `decidirCorreo(nuevo, prefijo, sufijo): Resultado` | privado. Cambió de firma (E08). |
| InterfazConsola | `leerOpcion(indicacion, maximo): int` | privado (E01/E02). |
| InterfazConsola | `mostrarFichaResumida(d: Docente): void` | privado (E14). |
| InterfazConsola | `estadoAsignacionTexto(n: NRC): String` | privado (E03). |
| InterfazConsola | `seleccionarAula(...)`, `ocupacionAula(...)` | privados (E13). |
| InterfazConsola | `anchoActual(): int` | privado (E19). |

## Cambios de la auditoría independiente (20/12/2026)

Siguen las diez clases, sin clases ni struct nuevos. Solo cambia `InterfazConsola`:

| Elemento | Tipo / notas |
|---|---|
| `archivoProtegido: bool` | privado. Verdadero si la carga fue parcial; el original no se reescribe. |
| `rutaGuardado: String` | privado. Ruta normal o `<nombre>_recuperado.txt`. |
| `lineasConProblema: int` | privado. |
| `archivoOriginalProtegido(): bool` | público. |
| `getRutaGuardado(): String` | público. |
| `asignarDocenteNRC(cedula, codigo, dias, idFranja, aula): Resultado` | público. El aula ya no es opcional y debe ser del catálogo (E13). |
| `validarAsignacion(cedula, codigo, dias, idFranja, aula): String` | público. El aula ya no es opcional (E13). |
| `registrarDocente(cedula, nombre, apellidos): Resultado` | **quitado de la parte pública** (E15). Pasa a `registrarDocenteHeredado`, privado. |
| `registrarNRC(...)` | pasa a privado (solo lectura de archivos). |
| `validarAsignacionInterna(..., aulaHeredada: bool): String` | privado. |
| `asignarInterno(..., aulaHeredada: bool): Resultado` | privado. |
| `protegerArchivoOriginal(): void` | privado. |

Hay funciones libres nuevas en los namespaces `validacion`, `consola` y `mapa`. No son clases. Si quiere
mostrarlas, use la nota "Funciones auxiliares" del diagrama PlantUML.

Para volver a generar las imágenes (el diagrama completo supera el límite de 4096 píxeles de PlantUML):

```
java -DPLANTUML_LIMIT_SIZE=30000 -jar plantuml.jar -tpng Diagrama_Clases_U2.puml Diagrama_Clases_U2_Defensa.puml
java -DPLANTUML_LIMIT_SIZE=30000 -jar plantuml.jar -tsvg Diagrama_Clases_U2.puml Diagrama_Clases_U2_Defensa.puml
```

Los PDF se generaron desde el SVG (vectoriales, con las fuentes incrustadas).
