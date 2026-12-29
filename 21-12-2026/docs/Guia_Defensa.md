# Guía de defensa, Unidad 2

## 1. Idea general

El sistema registra docentes, genera NRC, asigna horarios y controla las marcaciones de entrada y salida. Los datos
viven en **cuatro listas doblemente enlazadas** (`ListaDoble<T>`): docentes, franjas, NRC y asistencias. Las
estructuras de búsqueda de la Unidad 2 (hash, índice ordenado y árbol B+) **no copian los datos**. Guardan
posiciones o punteros a los nodos de esas listas y se reconstruyen cuando la lista cambia. Esa reconstrucción
se activa con `invalidarIndices()`.

Restricción académica: solo existen las diez clases del UML. Los algoritmos nuevos son funciones libres
(`ordenamiento::`, `mapa::`) o métodos de `InterfazConsola` que usan `std::vector<int>` como arreglos.

## 2. Ejemplo de aceptación: Fernando Solís

1. Registrar a Fernando Solís (cédula ficticia 1700000027). Solo se piden cédula, nombres y apellidos.
2. Generar 5 NRC: Matemáticas (32500), Estructura de Datos (32501), Estructura de Datos (32502), POO
   (32503) y Fundamentos de Programación (32504).
3. Asignar:

| NRC | Días | Franja |
|---|---|---|
| 32501 | Lunes, Miércoles, Viernes | 09:00–11:00 |
| 32502 | Lunes, Miércoles, Viernes | 07:00–09:00 |
| 32503 | Lunes, Martes, Miércoles, Jueves | 11:00–13:00 |
| 32504 | Viernes | 11:00–13:00 |

4. Resultado: **Lun=3, Mar=1, Mie=3, Jue=1, Vie=3**. Son 11 franjas a la semana. No hay máximo semanal.
5. Intentar asignar 32500 el lunes de 13:00 a 15:00 da este mensaje: "El Lunes ya tiene tres franjas asignadas.
   Revise el horario de Fernando Solís. El NRC 32500 sigue disponible." No cambia nada (todo o nada).
6. Al cerrar y abrir el programa los totales son los mismos. El siguiente código generado es **32505**, porque el
   contador se guarda en `[META] siguienteNRC`.

Lo prueban `U2_Aceptacion_Solis_cuatro_NRC_totales_y_reinicio` y los 7 casos independientes de
`U2_Aceptacion_casos_independientes_desde_copia`. Cada caso parte de una copia limpia: (1) cuarta franja del
lunes rechazada; (2) martes 07–09 aceptado aunque sea el quinto NRC de la semana; (3) cruce con POO rechazado;
(4) lunes y martes 13–15 rechazado por completo, sin guardar el martes; (5) NRC ocupado no se entrega a otro;
(6) otro docente en la misma franja con un aula libre es aceptado, pero con un aula ocupada se rechaza;
(7) marcar, liberar, reasignar y reiniciar conserva la marcación con el docente y el horario originales.

## 3. Búsquedas y complejidades

n = elementos de la lista. k = resultados.

| Técnica | Dónde se usa | Construcción | Consulta | Nota |
|---|---|---|---|---|
| **Merge Sort** | Listados por apellidos o cédula, asistencias por fecha | O(n log n) tiempo, O(n) memoria | — | Estable: si hay empate se respeta el orden original. No usa `std::sort`. |
| **Hash por cédula** | Buscar docente (consultas, asignación, marcación) | O(n) | O(1) promedio, O(n) peor caso | `h = (h·10 + dígito) mod cap`. `cap` es un primo ≥ max(11, 2n+1). Colisiones por encadenamiento con arreglos `hashCabeza` y `hashSiguiente`. Siempre se compara la cédula completa. |
| **Búsqueda binaria** | Clases por fecha y hora | O(n log n) para ordenar | O(log n + k) | `limiteInferior` y `limiteSuperior` sobre el vector ordenado. Muestra el número de pasos. |
| **Árbol B+ orden 4** | Asistencias por rango de fechas (y materia opcional) | O(n log n) para ordenar y O(n) para construir de abajo hacia arriba | O(log n + k) | Máx. 3 claves por hoja y 4 hijos por nodo interno. Las hojas están enlazadas. `verificarArbolBPlus` comprueba la profundidad, la ocupación, los separadores y el orden. |
| **Dijkstra** | Ruta entre bloques (mapa ficticio fijo) | — | O(V²) con V = 7 | La ruta alternativa quita por turno cada arista de la ruta corta y se queda con la mejor (Yen con k = 2). |

**Construcción del B+:** se ordenan las asistencias por fecha. Se reparten en hojas de hasta 3 claves
(⌈n/3⌉ hojas, repartidas de forma pareja) y se enlazan. Luego se agrupan de 4 en 4 para formar cada nivel
interno, hasta que queda una sola raíz. Cada separador es la primera clave del subárbol hijo. Para consultar se
baja desde la raíz contando los separadores menores que la fecha inicial y después se recorren las hojas
enlazadas hasta pasar la fecha final.

**Mapa:** G404–G405 25 m, G404–Laboratorio 1 40, G405–G406 60, G405–Pasillo 20, G406–G407 30,
G407–Pasillo 25, G407–Entrada 50, Laboratorio 1–Pasillo 30, Laboratorio 1–Entrada 80, Pasillo–Entrada 35. De
G404 a la Entrada, la ruta corta es G404 → G405 → Pasillo → Entrada (80 m) y la alternativa es G404 →
Laboratorio 1 → Pasillo → Entrada (105 m). Al escribir se aceptan abreviaturas (g4, lab1), pero en pantalla y
en los datos siempre aparecen los nombres del catálogo: G404, G405, G406, G407 y Laboratorio 1.

## 4. Feriados

- El calendario nacional de Ecuador está integrado en el programa (`Fecha_Calendario.cpp`) y también en
  `calendario/feriados_ecuador.txt`. Ese archivo se puede actualizar sin conexión: basta con copiarlo junto al
  archivo de datos.
- 2026 está **verificado**. Incluye los traslados y los decretos 249, 354, 431 y 507. 2027 a 2030 son
  **programados**, según el calendario oficial 2026-2030, y pueden cambiar por decreto.
- No se incluyen feriados locales, salvo el traslado nacional de Independencia de Cuenca que el calendario
  nacional publica.
- `Fecha::motivoNoLaborable` devuelve "sábado", "domingo" o el nombre del feriado. `registrarMarcacion` lo
  revisa **antes** que cualquier otra regla, así que no se puede marcar en un día no laborable.
- `proximaClaseHabitual` salta feriados y fines de semana. Ejemplo: si el lunes 02/11/2026 y el martes 03/11 son
  feriados y la clase es lunes y miércoles, la próxima clase es el **miércoles 04/11/2026**.
- Si un año no está en el calendario, el programa no puede certificar sus días como laborables. Bloquea la
  marcación con el mensaje "Actualice calendario/feriados_ecuador.txt", y el informe de feriados se marca
  como INCOMPLETO.

## 5. Historial

- **Historial de asignaciones:** al liberar o reasignar un NRC, la asignación vigente pasa a vectores paralelos dentro
  de `NRC`, con docente, materia, días, aula, horario y periodo [desde, hasta]. No se usan clases nuevas. Los periodos no se
  superponen: si se reasigna el mismo día, el nuevo docente empieza al día siguiente. La consulta por fecha usa
  `NRC::asignacionEn(fecha)` para mostrar al docente de **ese** día. La misma regla valida horarios y aulas en fechas concretas (una asignación que termina hoy todavía cuenta hoy) y permite que el docente anterior complete su salida el último día. Lo programado (horario) se ve aparte de lo
  real (marcaciones).

- `RegistroAsistencia` guarda una **copia** de la cédula, el NRC, la materia, el aula y la franja que tenía la clase
  el día de la marcación.
- Si se libera o reasigna un NRC, las marcaciones anteriores siguen a nombre del docente original con su
  horario de ese momento. El NRC conserva su código y su materia, y el contador no retrocede.
- Si un archivo antiguo (v1) no tiene horario, el registro muestra "sin datos de horario" y se carga con
  una advertencia. Si un registro antiguo cae en feriado, no se borra: queda marcado para revisión.

## 6. Reglas confirmadas en la auditoría final

- **La asignación no es retroactiva.** Un NRC asignado el 16/11/2026 no acepta marcaciones del 09/11/2026.
  `NRC::vigenteEn(fecha)` es la única regla, y la usan la marcación, la consulta por fecha y la próxima clase. Si los
  datos son antiguos y no tienen fecha, no se inventa ninguna: la asignación se acepta en cualquier fecha.
- **Correo único:** esta regla fue sustituida por E08 (ver "Correcciones E01 a E20" más abajo). El número
  solo se usa para un homónimo completo (mismo nombre y apellido, otra cédula): fsolis1. Una persona con otro
  nombre nunca recibe un número.
- **Clases suspendidas:** si una clase cae en feriado no se marca, no cuenta como falta y no se reprograma. La
  recurrencia semanal sigue igual.

## 7. Preguntas probables

- *¿Por qué no hay clase `TablaHash`?* Porque la regla prohíbe clases nuevas. El hash son dos vectores de enteros
  dentro de `InterfazConsola`.
- *¿Por qué reconstruir el índice?* Las listas son la fuente de verdad. Reconstruir es O(n) o O(n log n) y evita
  índices desincronizados.
- *¿Qué pasa si se acaban los códigos?* El último código posible es 99999. Si se piden más códigos de los que quedan, se informa cuántos quedan y no se genera ninguno.
- *¿Dónde se usa cada estructura?* La lista doble guarda los datos. Merge Sort ordena los listados. El hash
  busca docentes por cédula en cada operación. La búsqueda binaria encuentra las clases de una fecha y hora. El
  B+ consulta asistencias por rango de fechas, bajando desde la raíz por los nodos internos y recorriendo las
  hojas enlazadas. Dijkstra calcula la ruta más corta entre bloques y la ruta alternativa.
- *¿Cómo se sabe que el B+ está bien?* `verificarArbolBPlus` comprueba que todas las hojas estén a la misma
  profundidad, la ocupación de cada nodo, los separadores y el orden de las hojas. Una prueba lo ejecuta para
  n = 1 a 70 y compara cada consulta con una búsqueda lineal.

## Correcciones E01 a E20: qué explicar en la defensa

- **Entrada (E01, E02, E04, E05, E18).** Cada campo sabe qué acepta. Una tecla que no corresponde no se
  escribe. Si el dato quedó ambiguo (por ejemplo `-5` o `1.5`), se pide de nuevo: nunca se convierte en otro
  número. En cualquier dato, `0` o `cancelar` deshace la operación completa. Los menús aceptan un solo dígito.
- **Correo (E08).** Inicial del primer nombre + primer apellido. Si otra persona ya tiene ese correo, se
  agregan letras del nombre (sasolis, sesolis). El número se usa solo para un homónimo completo (fsolis1).
  **Desempate cuando se acaban las letras del nombre** (corregido tras la auditoría independiente): se añade
  una letra al último candidato en orden alfabético (a, b, … z, luego aa, ab…), y se usa la primera libre.
  Ejemplo: Andrea, Antonio, Anabel y Ana Solis reciben asolis, ansolis, anasolis y **anasolisa** (antes
  anasolis1). Una segunda Ana Solis con otra cédula sí es homónima completa: recibe anasolisa1. Los correos ya
  emitidos no cambian: se leen del archivo tal como están. Demostración: `E08_tabla_de_correos_aprobada_y_cedula_duplicada`
  y `R3_correo_sin_numero_para_nombres_distintos_que_agotan_letras`.
- **Horario (E12, E13, E16).** Cuatro franjas de 07:00 a 15:00, máximo tres por día. El aula sale del mismo
  catálogo que usa el grafo. Si el día ya está lleno, se avisa antes de pedir la franja.
- **Marcación (E17).** El docente solo escribe su cédula. El programa filtra los NRC por vigencia, día, hora
  y operación pendiente. Ventana de entrada: inicio ±10 min. Salida: fin ±10 min, incluidos los extremos. Para 07:00–09:00 se acepta la salida de 08:50:00 a 09:10:00. A las 09:10:01 se rechaza. Ejemplo real: `docs/ejemplos_consola/E17_marcacion_0855.txt`.
- **Árbol B+ (E19).** La opción 6 dibuja la estructura real: raíz con separadores y hojas numeradas y enlazadas.
  La opción 5 muestra la traza de una búsqueda por rango. Con `ejemplos/prueba_bplus.txt`: altura 2, cuatro
  hojas (3, 3, 3 y 2 claves) y 3 separadores. Complejidad de la búsqueda: O(log n + k).
- **Grafo (E20).** Matriz de adyacencia de 7 vértices y Dijkstra O(V²). Entrada→G404: 35 + 20 + 25 = 80 m.
  La alternativa se obtiene quitando por turnos cada arista de la ruta mínima: 35 + 30 + 40 = 105 m.

## Correcciones de la auditoría independiente (20/12/2026)

- **Carga parcial (fallo 1).** Si alguna línea del archivo no se pudo leer tal como está, el programa avisa al
  iniciar cuántas líneas tienen problema y **no vuelve a escribir ese archivo**. Los cambios de la sesión se
  guardan en `<nombre>_recuperado.txt` (o `_recuperado_2`, `_3`… si ya existe) junto al original. Esto vale
  para el guardado automático, para la opción 0 del menú principal, 9 en submenús, el comando salir y el fin de entrada (EOF). Al salir se muestra dónde quedó
  todo y que el original no cambió. Los avisos de calendario no son registros descartados; las líneas mal
  formadas sí. Si el archivo se lee completo, se guarda en su ruta normal como antes. Pruebas: `R1_*`.
- **Actualizar un docente inactivo (fallo 2, E18).** Primero se piden todos los datos y la decisión de
  reactivar; solo después se escribe. `0` o `cancelar` en "¿Desea reactivarlo?" no guarda nada. `n` guarda los
  datos nuevos y el docente sigue inactivo. `s` guarda y lo reactiva. Prueba: `R2_*`.
- **E13 y E15: altas nuevas separadas de la lectura de archivos antiguos.** La interfaz pública solo permite
  altas completas: `registrarDocente` exige los seis datos y `asignarDocenteNRC` exige un aula del catálogo
  (se guarda con su nombre oficial: "laboratorio 1" queda "Laboratorio 1"). La lectura de archivos antiguos usa
  métodos privados (`registrarDocenteHeredado`, `asignarInterno` con aula heredada) para no perder datos
  viejos. Una reasignación conserva el aula histórica del NRC. Prueba: `R4_*`.
- **Dibujo del grafo (E20).** La opción de rutas dibuja el mapa en consola con los siete vértices en su
  posición y el peso en cada arista. Al calcular, la ruta mínima se marca con `*`, la alternativa con `o` y el
  tramo común con `@`. Debajo se detallan solo los tramos usados y sus sumas. El dibujo mide 68 columnas.
  Ejemplo: `docs/ejemplos_consola/E20_grafo_y_rutas.txt`. Prueba: `R5_*`.

```
         [G404]******* 25 *******[G405]------- 60 -------[G406]
            o                       *                       |
            o 40 m                  * 20 m                  | 30 m
            o                       *                       |
     [Laboratorio 1]oooo 30 oooo[Pasillo]------ 25 ------[G407]
            |                       @                       |
            |                       @ 35 m                  |
            |                       @                       |
            +------- 80 --------[Entrada]-------- 50 -------+
```

## Demostración de consola v3.3

El archivo `ejemplos/prueba_bplus_3_niveles.txt` permite explicar la raíz, dos nodos internos y seis hojas. Los separadores guían la búsqueda y cada hoja enlaza a la siguiente. Las etiquetas K identifican posiciones en el índice ordenado y pueden cambiar si se agregan registros. No son códigos NRC.

Para mostrar la tabla hash, use Listados → 5. Las posiciones empiezan en cero. En la consulta por cédula se muestra el número de comparaciones realizadas en la cadena correspondiente.
