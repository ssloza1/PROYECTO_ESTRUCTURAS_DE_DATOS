# Calendario nacional de feriados de Ecuador

El sistema usa el calendario **nacional** de días de descanso obligatorio de Ecuador. No incluye fiestas exclusivamente locales (cantonales o provinciales), como la fundación de Quito o los feriados de Esmeraldas y Loja del 19/11/2026.

## Dónde están los datos

| Archivo | Uso |
|---|---|
| `calendario/feriados_ecuador.txt` | Datos locales actualizables (UTF-8, campos separados por `|`). |
| `src/Fecha_Calendario.cpp` (`CALENDARIO_INTEGRADO`) | Copia integrada idéntica: el programa funciona sin conexión y sin el archivo. Una prueba comprueba que ambos coinciden. |

Al iniciar, `InterfazConsola::cargarDatos()` restablece la copia integrada y luego aplica, si existe, `feriados_ecuador.txt` o `calendario/feriados_ecuador.txt` ubicado junto al archivo de datos. El archivo reemplaza **por año** los años que declara en `[COBERTURA]`. Si tiene un error, no se aplica nada y se muestra un aviso al iniciar.

## Años cubiertos

| Año | Estado | Contenido |
|---|---|---|
| 2026 | verificado | Feriados de ley y días de descanso nacional decretados: Decretos Ejecutivos 249 (02/01), 354 (30/04), 431 (26/06) y 507 (20/11). |
| 2027 | programado | Calendario oficial publicado para 2027. Puede cambiar si se emiten decretos posteriores. |
| 2028, 2029, 2030 | programado | Agregados en la auditoría final, tomados del calendario 2026-2030 del Viceministerio de Turismo (01/09/2025) tal como lo reproduce Expreso. Son **proyectados**: todavía pueden salir decretos que agreguen o muevan días. |

"verificado" quiere decir confirmado con decretos del año. "programado" quiere decir planificado por el Gobierno, pero sin confirmar.

Cualquier otro año **no está cubierto**. Para esas fechas `Fecha::esLaborable()` devuelve `false`, `motivoNoLaborable()` explica que falta el calendario, no se aceptan marcaciones y la consulta de feriados avisa que el informe está incompleto, indicando qué años faltan.

## Reglas aplicadas

- Feriados de ley: Año Nuevo, Carnaval (lunes y martes), Viernes Santo, Día del Trabajo, Batalla de Pichincha, Primer Grito de Independencia, Independencia de Guayaquil, Día de los Difuntos, Independencia de Cuenca y Navidad.
- Traslados (Ley Orgánica Reformatoria a la LOSEP y al Código del Trabajo, R.O. Suplemento 906 de 20/12/2016): martes al lunes anterior; miércoles y jueves al viernes; sábado al viernes anterior; domingo al lunes siguiente. No se trasladan el 1 de enero, el 25 de diciembre ni el martes de Carnaval. **El programa no calcula los traslados con esa regla.** Guarda la fecha efectiva publicada en el calendario oficial, porque el Gobierno puede aplicar excepciones. Por ejemplo, en 2027 el calendario publicado traslada Cuenca al 01/11.
- Fechas móviles: Carnaval = domingo de Pascua − 48 y − 47 días; Viernes Santo = Pascua − 2. `Fecha::domingoPascua()` implementa el cómputo gregoriano y las pruebas comprueban que los datos de 2026 a 2030 coinciden con él (el Carnaval de 2028 cae el 28 y el 29 de febrero, en año bisiesto).

## Fuentes consultadas (17/12/2026)

| Dato | Fuente |
|---|---|
| Calendario 2026-2030 del Viceministerio de Turismo (publicado el 01/09/2025) | [Primicias](https://www.primicias.ec/sociedad/calendario-feriados-ecuador-del2026al2030-viceministerio-turismo-104184/), [El Comercio 2026](https://www.elcomercio.com/actualidad/negocios/ecuador-define-el-calendario-oficial-de-feriados-nacionales-para-2026/) |
| Decreto Ejecutivo 249: 02/01/2026 | [Primicias](https://www.primicias.ec/sociedad/feriado-obligatorio-ano-nuevo-ecuador-daniel-noboa-decreto-2enero2026-112014/), [Lexis](https://www.lexis.com.ec/noticias/gobierno-suspende-jornada-laboral-del-2-de-enero-de-2026-para-fomentar-el-turismo-interno) |
| Decreto Ejecutivo 354: 30/04/2026 | [Lexis](https://www.lexis.com.ec/noticias/ecuador-suspende-jornada-laboral-del-30-de-abril-de-2026-mediante-decreto-354) |
| Decreto Ejecutivo 431: 26/06/2026 (texto del decreto) | [PDF del decreto](https://www.primicias.ec/uploads/files/2026/06/25/Decreto_Ejecutivo_No._431.pdf) |
| Decreto Ejecutivo 507: 20/11/2026 | [Vicepresidencia de la República (gob.ec)](https://www.vicepresidencia.gob.ec/el-feriado-nacional-del-20-de-noviembre-se-mantiene-esmeraldas-y-loja-tendran-un-dia-adicional-de-descanso/) |
| Calendario 2027 | [Primicias 2027](https://www.primicias.ec/sociedad/feriados-ecuador2027-calendario-turismo-carnaval-semana-santa-136547/), [El Comercio 2027](https://www.elcomercio.com/actualidad/ecuador/calendario-de-feriados-2027-en-ecuador-dias-libres-puentes-2026/) |
| Calendario 2028-2030 (fechas en texto) | [Expreso](https://www.expreso.ec/actualidad/calendario-de-feriados-en-ecuador-fechas-y-dias-de-descanso-hasta-el-2030-255534.html); confirmación de que existe el calendario oficial 2026-2030: [Primicias](https://www.primicias.ec/sociedad/calendario-feriados-ecuador-del2026al2030-viceministerio-turismo-104184/), [El Comercio](https://www.elcomercio.com/actualidad/ecuador/ecuador-estrena-calendario-feriados-hasta-2030/) |
| Regla de traslados | [Asamblea Nacional](https://www.asambleanacional.gob.ec/es/noticia/47054-los-ecuatorianos-tendran-11-dias-de-descanso-obligatorio), [R.O. 906](https://derechoecuador.com/registro-oficial-no-906-martes-20-de-diciembre-de-2016-suplemento/) |

**Limitación de verificación:** se leyó directamente el texto del Decreto 431 y la publicación oficial de la Vicepresidencia sobre el Decreto 507. El calendario del Viceministerio de Turismo solo se pudo leer en las reproducciones de prensa, porque las imágenes oficiales no fueron accesibles desde el entorno de desarrollo. Para 2027, El Comercio presenta una explicación incoherente sobre el 1 y el 2 de noviembre. Se adoptó la lista publicada por Primicias y El Comercio (lunes 01/11 y martes 02/11), que coincide entre ambas. Antes de la defensa conviene confirmar estos datos con la publicación oficial vigente.

**Observaciones sobre 2027 a 2030 (auditoría final):**
- Para 2027, Expreso asigna los nombres al revés: Difuntos el 01/11 y Cuenca el 02/11. Las **fechas** no cambian (lunes 01/11 y martes 02/11), así que el bloqueo de marcaciones es el mismo. Se conservaron los nombres que ya estaban en el archivo.
- 2028 a 2030 solo se encontraron en texto en una fuente (Expreso). Las otras dos publican el calendario como imagen.
- **09/10/2029 PENDIENTE.** Según Expreso, ese martes no se traslada. Eso no sigue la regla general (martes al lunes anterior). El 17/12/2026 se volvió a buscar en fuentes oficiales y no se encontró el texto del calendario: el Viceministerio de Turismo solo lo publica como imagen y su sitio no apareció en las búsquedas. Se mantiene la fecha publicada, identificada como PENDIENTE en `calendario/feriados_ecuador.txt`. No se usó el lunes 08/10/2029 porque eso sería suponer un traslado sin fuente.
- Primicias corrige el calendario oficial de 2030: el 24/05/2030 cae en viernes y no se traslada.
- Ningún año después de 2030 tiene calendario publicado. Calcularlo con la regla de la ley sería **inventar** fechas, porque el Gobierno aplica excepciones. Por eso esos años siguen sin cobertura.

## Cómo actualizar

1. Edite `calendario/feriados_ecuador.txt`. Agregue el año en `[COBERTURA]` con `verificado` o `programado` y la fuente, y luego sus feriados en `[FERIADOS]` con el formato `fechaEfectiva|fechaOriginal o -|nombre|base`.
2. Copie el archivo junto al archivo de datos (`datos.txt`) o déjelo en `calendario/`.
3. Si un decreto agrega un día de descanso nacional, añádalo como una línea más del año correspondiente.
4. Para fijar los datos sin conexión, copie el mismo contenido en `CALENDARIO_INTEGRADO` (`src/Fecha_Calendario.cpp`) y ejecute las pruebas. La prueba `U2_calendario_actualizable_sin_conexion` verifica que ambas copias coincidan.
