# Verificación de la versión 3.3

En Linux con g++ y C++17 pasaron [190 pruebas con 4088 comprobaciones](docs/evidencias_v3_3/pruebas.log). Los tres casos nuevos cubren el reloj y la fecha opcional, el horario semanal y la tabla hash, y la correspondencia entre la traza y las claves del B+. Se actualizaron las expectativas de presentación del mapa, el menú de aulas, el árbol y los feriados.

En una terminal virtual de Linux se verificaron [teclado y retroceso](docs/evidencias_v3_3/pty33.log) y [cinco escenarios de señales](docs/evidencias_v3_3/signals33.log). La suspensión efectiva por Ctrl+Z depende del grupo de procesos. En el entorno de prueba el núcleo la ignoró.

Se reprodujo el guardado y la reapertura con dos docentes ficticios y seis NRC, incluido el 32505 reasignado tras liberar su horario. El [listado recuperado](docs/evidencias_v3_3/ver33.log) se obtuvo con reloj de prueba el 20 de diciembre. No se usó el archivo personal del usuario. No se ejecutaron binarios de Windows.

## Antecedentes de la versión 3.2



Se trabajó sobre una copia de ALLAUCA_LOZA_U2_CORREGIDO_v3.zip. Se mantuvieron las diez clases del modelo. Las ventanas de marcación se ampliaron sin modificar los intervalos de las clases. El gestor de menús utiliza una orden interna para guardar y salir sin incorporar atributos al UML.

## Alcance

Se compiló en Linux con g++ C++17, -Wall -Wextra -Wpedantic -O2. El registro de compilación quedó sin advertencias. De las **187 pruebas, se aprobaron las 187 con 4076 comprobaciones**. Se conservaron los 175 casos de la v3, adaptando expectativas que cambiaron, y se incorporaron doce casos para la nueva versión. Esta batería es independiente de la versión de Antigravity que indicaba 3718 comprobaciones. El script de señales aprobó sus cinco casos. El núcleo ignoró la suspensión de Ctrl+Z en la terminal de prueba.

Los registros de [evidencias_v3_1](docs/evidencias_v3_1/) tienen el número del bloque, entradas y respuestas. Se usaron copias de datos de ensayo. Para el bloque 09 se enlazaron los mismos módulos con un lanzador externo que fija fecha y hora mediante setReloj y el ancho mediante setAnchoConsola. Las pruebas restantes usan el programa compilado con entrada redirigida. Queda pendiente confirmar el teclado y la compilación con MinGW en Windows.

## Corrección del teclado en v3.2

Se repitió la batería completa y se añadieron dos pruebas del lector interactivo. En una terminal Linux simulada con PTY se ejecutó un alta real con letras y retroceso en el menú, cédula, teléfono y carné. Se verificaron los datos guardados, la cancelación y la salida. Se puede repetir en Linux con Python y pexpect ejecutando `python3 tests/senales/prueba_teclado_pty.py` desde la raíz. El informe del recorrido está en docs/evidencias_v3_2/teclado.log. No se ejecutó en Windows.

## Casos funcionales de la base v3.1


| Bloque | Entrada y resultado observado | Estado |
|---|---|---|
| 01. Alta | Se corrigieron la cédula 123, la dirección ab y un teléfono inválido antes de guardar. | Aprobado |
| 02. Identificación | Dos homónimos reciben fsolis y fsolis1. Se rechazaron la cédula y el carné repetidos. | Aprobado |
| 03. Cambios y baja | Se actualizó la dirección. Se eliminó al docente sin historial y se desactivó al docente con asignación. | Aprobado |
| 04. NRC | La materia 123 se rechazó. Se generaron cinco códigos, 32500 a 32504. | Aprobado |
| 05. Asignación | Se asignaron 32500 en G404 y 32501 en G405 en clases consecutivas. | Aprobado |
| 06. Conflictos | Se rechazaron la misma franja del docente y el uso simultáneo de G404 por otro docente. | Aprobado |
| 07. Carga | El docente con tres clases el lunes no pudo recibir una cuarta. Hay cuatro franjas operativas. | Aprobado |
| 08. Reasignación | Se liberó 32500 y se asignó a otro docente. La vigencia anterior termina el 20/12 y la nueva empieza el 21/12. | Aprobado |
| 09. Asistencia | Se comprobaron los límites, las clases consecutivas, los duplicados, el domingo y Navidad. | Aprobado |
| 10. Calendario | La próxima clase del viernes después del 18/12/2026 resulta el 08/01/2027. Se consultaron las clases del 18/12. | Aprobado |
| 11. Búsquedas | Ambos listados con Merge Sort, consulta por cédula con hash y búsqueda binaria del 21/12 a las 09:00. | Aprobado |
| 12. Árbol B+ | Once registros y cuatro hojas. Estructura de Datos entre 21/12 y 23/12 devolvió cuatro resultados. | Aprobado |
| 13. Rutas | Desde Entrada, las distancias a G404, G405, G406, G407 y Laboratorio 1 fueron 80, 55, 80, 50 y 65 metros. Son distancias del mapa de ejemplo. | Aprobado |
| 14. Navegación | 0 y cancelar vuelven. 9 en submenús y salir en datos guardan lo confirmado y descartan el alta parcial. | Aprobado |
| 15. Persistencia | Una fila dañada generó una copia recuperada. Se conservó el original y se mostró la ruta real. El archivo válido se volvió a guardar sin cambios. | Aprobado |

## Marcaciones del 21 de diciembre de 2026

En el primer turno, 06:49:59 y 07:10:01 quedaron fuera de la entrada. Tanto 06:50 como 07:10 se aceptaron. Una segunda entrada se rechazó.

| Franja | Primer segundo válido de salida | Fin de la clase | Último segundo válido | Primer rechazo posterior |
|---|---|---|---|---|
| 07:00–09:00 | 08:50:00 | 09:00:00 | 09:10:00 | 09:10:01 |
| 09:00–11:00 | 10:50:00 | 11:00:00 | 11:10:00 | 11:10:01 |
| 11:00–13:00 | 12:50:00 | 13:00:00 | 13:10:00 | 13:10:01 |
| 13:00–15:00 | 14:50:00 | 15:00:00 | 15:10:00 | 15:10:01 |

- P9.5. A las 08:55 se permitió la salida sin entrada. La asistencia queda incompleta.
- P9.6a y P9.6b. En ejecuciones separadas, a las 09:00 y a las 09:10, quedaron dos registros independientes, salida del 32500 y entrada del 32501. Véanse 09doble90000.txt y 09doble91000.txt.
- P9.6c. A las 09:10:01 no se guardó la salida del 32500.
- P9.7. La consulta de 80 columnas conserva los horarios y el estado en una tabla horizontal. Los nombres, la materia y el aula aparecen debajo de cada fila. Un guion representa una marcación ausente. Véase 09tabla.log.

Los diagramas de clase completos y de defensa muestran la regla vigente. Se actualizaron las notas de PlantUML y los SVG de la v3. A partir de los SVG se exportaron los PDF y PNG. Los archivos de PowerDesigner de la Unidad 1 siguen como referencia.
