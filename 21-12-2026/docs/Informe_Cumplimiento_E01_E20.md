# Informe de cumplimiento de las correcciones E01 a E20

Proyecto: Sistema de Control de Asistencia Docente, Unidad 2. Autores: Allauca y Loza.
Fecha: 18/12/2026. Base: `ALLAUCA_LOZA_U2_SIN_MARCADOR(1).zip` (sha256 `1da8349f…1cfb`), que se conservó sin cambios
como copia de seguridad.

## Resumen

| Medición | Antes (base) | Después |
|---|---|---|
| Pruebas automáticas (Ubuntu, `make pruebas`) | 144 aprobadas, 0 fallidas, 3050 comprobaciones | **169 aprobadas, 0 fallidas, 3440 comprobaciones** |
| Advertencias de compilación (`-Wall -Wextra -Wpedantic`) | 0 | 0 |
| AddressSanitizer + UBSan | 144 aprobadas | **169 aprobadas, sin errores** |
| CMake Release | 144 aprobadas | **169 aprobadas** |
| Windows (MinGW-w64, compilación cruzada) | compila | **compila sin advertencias; NO se ejecutó** |
| Señales en procesos hijos con PTY | 5/5 | **5/5** |
| Clases del UML | 10 | **10** (sin clases ni `struct` nuevos, sin `std::list`) |

Cuando se agregaron las reglas nuevas, 33 pruebas antiguas fallaron porque esperaban el comportamiento
anterior. Por ejemplo, esperaban el aviso "Tope", el correo `fsolis1` para Felipe Solís, la franja 5 y el aula
escrita a mano. No eran regresiones: eran expectativas que E01–E20 cambian. Se adaptaron una por una y cada
cambio lleva un comentario `E0x (18/12/2026)` que explica el motivo. **No se eliminó ninguna prueba ni ninguna
comprobación.** Se agregaron 25 pruebas nuevas en `tests/test_correcciones_e01_e20.cpp`.

Los registros reales están en `docs/registros_pruebas/`. Los ejemplos de consola salieron del programa real
(con reloj fijo) y están en `docs/ejemplos_consola/`.

## Tabla E01 a E20

Estado: **Implementada y probada** significa que una prueba automática la comprueba. **Probada a mano** significa
que se verificó en una terminal real (PTY).

| Ítem | Archivos y funciones | Evidencia | Resultado | Pendiente real |
|---|---|---|---|---|
| E01 Rechazar 01 y 0001; solo el 0 aislado vuelve | `Validaciones.cpp: esOpcionMenu`; `InterfazConsola_Menu.cpp: leerOpcion` (todos los menús) | `E01_E02_opciones_de_menu_de_un_solo_digito` (11 entradas inválidas en el menú principal, 01 en Listados, 0 sí sale) | Implementada y probada | — |
| E02 Menús de un dígito | Igual que E01. `leerOpcion` lee un solo carácter; en la terminal el segundo dígito no aparece | La misma prueba: 9, 99, -1, 1.5, letras, símbolos, espacios, Enter vacío y 3000 dígitos | Implementada y probada | — |
| E03 Etiquetas del historial | `InterfazConsola_Busquedas.cpp: historialAsignaciones`; `InterfazConsola_Menu.cpp: estadoAsignacionTexto` | `E03_historial_programada_vigente_cerrado_y_anulado`, `Aceptacion_3_…` | Implementada y probada: "Programada desde … (reservada: aún no se puede marcar)", "Vigente desde", "DD/MM/AAAA al DD/MM/AAAA (cerrado, incluye el último día)", "Anulada" y "fecha de inicio desconocida". Nunca se muestra "a hoy" | — |
| E04 Límites silenciosos | `Consola.cpp: EstadoLineaInteractiva` (rechazar, retroceder, finalizar) | `E04_limites_…`, las tres `ConsolaInteractiva_*` adaptadas y `docs/registros_pruebas/linux_pty_entrada_silenciosa.txt` | Implementada, probada y **probada a mano en PTY**. -5 y 1.5 nunca se convierten en 5 o 15: la línea se rechaza y se pide corregir | — |
| E05 Filtro de nombres | `Consola.cpp` (`CAMPO_NOMBRE`); `Validaciones.cpp: esCaracterDeNombre`, `esNombrePropio` | `E05_filtro_de_nombres_al_escribir` y la PTY (`Steven123` → `Steven`; Backspace sobre `ñ` sin dañar UTF-8) | Implementada, probada y probada a mano | — |
| E06 Mayúscula inicial | `Validaciones.cpp: normalizarNombrePropio`; `InterfazConsola.cpp: altaDocente`, `actualizarDocente` | `E06_nombres_con_mayuscula_inicial_al_crear_y_actualizar` | Implementada y probada. No se aplica a correos, cédulas ni carnés | Las partículas (de, del, la…) quedan en minúscula si no son la primera palabra |
| E07 "Sin asignar" | `Docente.cpp: operator<<`; `InterfazConsola_Menu.cpp: mostrarDocenteYNRC` | `E07_carne_vacio_…` (se ve "Sin asignar" y el archivo no lo contiene) | Implementada y probada | — |
| E08 Correo institucional | `Docente.cpp: prefijosCorreo`, `asignarCorreoInstitucional`; `InterfazConsola.cpp: decidirCorreo`, `correoPropuesto` | `E08_tabla_de_correos_aprobada_y_cedula_duplicada` (ssolis, sasolis, sesolis, fsolis, fsolis1, fsolis2) y pruebas de correo adaptadas | Implementada y probada. La cédula duplicada se rechaza antes de calcular el correo y no consume `fsolis1`. Los correos guardados no cambian | Caso que el seguimiento dejó sin definir: ver "Decisiones" |
| E09 Cantidad de NRC | `Validaciones.cpp: esCantidadNRC`; `InterfazConsola_Menu.cpp: flujoGenerarNRC` | `E09_…`, `Aceptacion_1_…` (cancelar mantiene 32500; 5 NRC → 32505 tras reiniciar) | Implementada y probada | — |
| E10 Nombre de materia | `Validaciones.cpp: esNombreMateria`, `normalizarMateria`; `InterfazConsola.cpp: generarNRC`, `registrarNRC` | `E10_E11_nombres_de_materia` | Implementada y probada: se rechazan 123456, @@@, ---, ESTRUCTURAS123 y 123Estructuras; se aceptan Programación 2, Cálculo 1 y POO; eStrUCtUra De DaTos → Estructura de Datos | Los datos antiguos se cargan con la regla anterior (`esNombreMateriaHeredado`) para no perder NRC |
| E11 Longitud 2–80 caracteres | `Validaciones.cpp: contarCaracteres`, `esNombreMateria` | Misma prueba (80 "á" = 160 bytes se acepta; 81 no; UTF-8 inválido no) | Implementada y probada | — |
| E12 Solo franjas 1–4 | `FranjaHoraria.h/.cpp: NUM_FRANJAS_ASIGNABLES`, `esFranjaAsignable`; `InterfazConsola.cpp: asegurarCatalogoFranjas`, `registrarFranjaAutorizada`, `cambiarEstadoFranja`, `validarAsignacion` | `E12_…`, `Aceptacion_2_…` (3,1,3,1,3) | Implementada y probada. Los archivos antiguos con 7 franjas se siguen leyendo; las franjas 5–7 aparecen como historial | — |
| E13 Catálogo de aulas | `MapaRutas.cpp: aulas`, `aulaDelCatalogo`, `indiceUbicacion`; `InterfazConsola_Menu.cpp: seleccionarAula`, `ocupacionAula` | `E13_E14_E16_…` (menú exacto, Enter rechazado, aula ocupada, la misma aula en otra franja) y `docs/ejemplos_consola/E13_E14_E16_asignacion.txt` | Implementada y probada. A-101 y similares no se renombran | Ver "Decisiones": la lógica sin consola acepta aulas antiguas |
| E14 Ficha resumida | `InterfazConsola_Menu.cpp: mostrarFichaResumida` | La prueba de E13 comprueba que no aparecen teléfono, dirección ni carné | Implementada y probada | — |
| E15 Registro en una operación | `InterfazConsola_Menu.cpp: flujoRegistroDocente`, `leerCarnet`; `InterfazConsola.cpp: registrarDocente` (6 datos), `altaDocente` | `E15_registro_completo_…` y `docs/ejemplos_consola/E15_registro_docente.txt` | Implementada y probada. Muestra el correo real antes de confirmar; con "n" no guarda nada. El registro desde la marcación usa el mismo formulario | — |
| E16 Aviso temprano | `InterfazConsola_Menu.cpp: solicitarAsignacionNRC` (paso 3) | La prueba de E13 ("ya tiene tres franjas el Lunes" antes de pedir la franja) | Implementada y probada | — |
| E17 Marcación filtrada | `InterfazConsola_Menu.cpp: flujoMarcacion`; `FranjaHoraria` (ventanas) | `E17_ventanas_de_entrada_y_salida`, `E17_consola_…` y los ejemplos `E17_marcacion_*.txt` | Implementada y probada: a las 08:55 conviven la salida de 07-09 y la entrada de 09-11; 07:11 se rechaza; 07:10 y 08:59:59 se aceptan; 09:00 y 09:10 se aceptan, 09:10:01 se rechaza; salida sin entrada → INCOMPLETO. Al confirmar se vuelve a validar con la hora de ese momento | La lista con varias clases a la vez existe, pero con franjas que no se solapan no se presenta en la práctica |
| E18 Cancelación universal | `InterfazConsola_Menu.cpp: leerLinea` (0 y "cancelar"), `leerSiNo` | `E18_cancelacion_universal_…` (3 cancelaciones sin cambios; una cédula con 0 inicial sí se registra; el 0 del menú principal guarda y sale) | Implementada y probada | — |
| E19 Tablas y árbol B+ | `InterfazConsola_Menu.cpp: imprimirTabla`, `imprimirAjustado`, `anchoActual`; `Consola.cpp: anchoTerminal`; `InterfazConsola_Busquedas.cpp: describirArbolBPlus` | `E19_tablas_…`, `E19_todas_las_pantallas_…` (barrido de menús a 80, 100 y 120 columnas), `E19_dibujo_del_arbol_BPlus_…` y `Aceptacion_4_…` | Implementada y probada. Árbol vacío, de una hoja y de varios niveles. Con prueba_bplus: altura 2, 4 hojas (3,3,3,2) y 3 separadores en la raíz | Cuando la consola es un archivo o una prueba, el ancho es fijo (120) |
| E20 Grafo y Dijkstra | `MapaRutas.cpp: matrizEjemplo`, `sumaDeTramos`, `rutaUsaArista`; `InterfazConsola_Menu.cpp: flujoRutas` | `E20_grafo_con_pesos_y_rutas_marcadas`, `U2_grafo_dijkstra_…` y `docs/ejemplos_consola/E20_grafo_y_rutas.txt` | Implementada y probada: Entrada→G404 = 35 + 20 + 25 = 80 m; la alternativa = 35 + 30 + 40 = 105 m; marcas [*], [+] y [*+] con leyenda | — |

## Escenarios de aceptación del prompt

| Escenario | Prueba | Resultado |
|---|---|---|
| 1. Base limpia, cancelar un lote, generar 5 y reiniciar (32505) | `Aceptacion_1_base_limpia_cancelar_lote_y_generar_cinco` | Aprobado |
| 2. Carga 3,1,3,1,3; NRC ocupado; aula; cruce; sin mutación parcial | `Aceptacion_2_carga_3_1_3_1_3_y_rechazos_sin_cambios` | Aprobado |
| 3. Liberar y reasignar el 18/12/2026; el nuevo periodo empieza el 19; consulta del 08/01/2027 | `Aceptacion_3_liberar_y_reasignar_el_18_12_2026` | Aprobado (se saltan 25/12 y 01/01; las marcaciones anteriores no se transfieren) |
| 4. prueba_bplus.txt (11 registros) | `Aceptacion_4_prueba_bplus_altura_hojas_y_consultas` | Aprobado (Estructura de Datos del 21 al 23/12 = 4 registros; búsqueda vacía; rango invertido; orden por apellido y por cédula) |
| 5. Actualizar a Fernando, borrar a Ana, desactivar a Fernando (11 registros), guardar y reabrir; archivo dañado | `Aceptacion_5_actualizar_…`, `Aceptacion_5_archivo_con_errores_…` | Aprobado (aulas A-101 y franja 7 conservadas; el original dañado no se sobrescribe al abrirlo) |
| 6. make all, pruebas, sanitizers y señales | `docs/registros_pruebas/` | Aprobado en Ubuntu. Windows: solo compilado |

## Decisiones tomadas (documentadas para la defensa)

1. **E08, desempate.** Primero se prueban más letras del nombre (s → sa → san…), luego los nombres completos más
   letras del segundo apellido. Los números (fsolis1, fsolis2) solo se usan para un homónimo completo, es
   decir, mismos nombres y apellidos. El seguimiento dejó sin definir el caso en que dos personas distintas
   agotan todas las letras. En ese caso extremo se numeraba el último candidato. **Corregido el 20/12/2026 tras
   la auditoría independiente:** ahora se añade una letra en orden alfabético (anasolis → anasolisa) y el número
   queda solo para homónimos completos (anasolisa1). Ver `Informe_Auditoria_Independiente.md`. Las partículas
   del apellido se unen: "De la Cruz" da `delacruz`.
2. **E10, siglas.** Una palabra de 2 a 5 letras escrita toda en mayúsculas se conserva como sigla (POO, TIC),
   salvo que sea un conector (DE, LA, Y…) o que todo el texto esté en mayúsculas con varias palabras ("ESTRUCTURA
   DE DATOS" pasa a "Estructura de Datos"). Los números romanos como "II" se tratan igual que las siglas.
3. **E13, compatibilidad.** La consola obliga a elegir un aula del catálogo. Las funciones de lógica
   (`asignarDocenteNRC`, `registrarNRC`), que usan las pruebas y las importaciones, siguen aceptando aulas
   antiguas como A-101 para no perder datos históricos. **Sustituido el 20/12/2026:** la interfaz pública
   (`asignarDocenteNRC`, `validarAsignacion`) exige ahora un aula del catálogo. Las aulas antiguas solo entran
   por la lectura de archivos y por la reasignación, mediante métodos privados.
4. **E15, compatibilidad.** Se conserva la sobrecarga `registrarDocente(cedula, nombres, apellidos)` solo para
   pruebas y datos heredados. La consola usa siempre la versión de seis datos. **Sustituido el 20/12/2026:** la
   sobrecarga de tres datos ya no es pública; solo la usa la lectura de archivos (`registrarDocenteHeredado`).
5. **E12, franjas antiguas.** `NUM_FRANJAS_AUTORIZADAS` sigue en 7 para leer los archivos anteriores. Las franjas
   5 a 7 no se pueden registrar, activar ni asignar.
6. **E19, ancho.** El ancho se detecta en la terminal (ioctl o GetConsoleScreenBufferInfo, luego $COLUMNS, luego 80).
   Si la salida no es la terminal, se usa un ancho fijo de 120 para que el resultado sea reproducible.

## Cambios de formato

No hubo cambios en el formato de `datos.txt`: sigue en la versión 3. Los archivos antiguos se leen igual.

## Otras correcciones encontradas en la auditoría

- En un campo numérico, escribir "ABC" dejaba ver la C, porque se tomaba como el inicio de "cancelar". Ahora,
  si la línea ya tiene un carácter rechazado, ya no se acepta el inicio de "cancelar".
- El barrido de anchos encontró líneas largas que no eran tablas: la traza del B+, las marcaciones de la
  búsqueda binaria, la leyenda del mapa, el resumen de asignación, la próxima clase y los mensajes [OK]/[X].
  Ahora se ajustan sin cortar datos.
- Las pruebas compartían la carpeta temporal entre dos ejecuciones simultáneas. Cuando `make sanitizers` y
  CMake corrían a la vez, eso causó un fallo intermitente. Ahora cada ejecución usa su propia carpeta.
- Los mensajes de E17 explican la fecha de inicio de una asignación futura: "le fue asignado el 17/11/2026;
  desde ese día podrá marcar".

## Lo que no se pudo verificar

- **Windows:** solo se compiló con MinGW-w64 (cruzado). No se ejecutó: no hay un equipo Windows disponible. Para
  ejecutar las pruebas en Windows: `compilar.bat pruebas`.
- **Eclipse CDT:** no se abrió en el IDE. Usa el mismo `CMakeLists.txt` o las mismas opciones ya verificadas.
- **Ctrl+C en la consola de Windows:** no se probó.
- **Calendario:** el 09/10/2029 sigue PENDIENTE, porque no hay una fuente oficial en texto.
- **Modelo PowerDesigner (.oom):** no se editó. Se entrega el PlantUML actualizado, su PNG y la guía de pasos.
