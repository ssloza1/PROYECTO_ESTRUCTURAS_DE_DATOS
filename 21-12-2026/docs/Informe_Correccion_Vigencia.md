# Informe de corrección: vigencia temporal del historial

Fecha: 17/12/2026. Una auditoría independiente encontró cuatro errores en el ZIP anterior, que tenía
135 pruebas aprobadas. Antes de cambiar nada se guardó la copia `respaldo_v3_antes_correccion_historial.zip`.
Primero se escribieron 5 pruebas de regresión. Las 5 **fallaban** con el código anterior, lo que confirma los
cuatro errores (135 aprobadas, 5 fallidas). Después se corrigió el código.

## Causa común

Las reglas de horario (máximo 3 franjas, cruces y aulas) y la marcación solo miraban las asignaciones
**vigentes**. Una asignación terminada sigue cubriendo **su último día, inclusive**, pero esas reglas no la
tenían en cuenta. Las consultas sí la mostraban, por eso aparecían 4 franjas o dos clases a la misma hora.

## Lógica única de vigencia

`NRC::asignacionEn(fecha)` es la única regla para saber **quién tenía el NRC ese día**: la asignación vigente, una
del historial o ninguna. Ahora la usan las consultas, la marcación, el menú y la validación de horarios y aulas.

- **Inicio de una asignación nueva** (`inicioDeNuevaAsignacion`): es hoy. Si el mismo NRC tuvo otro periodo hasta
  hoy, empieza el día siguiente, y el mensaje lo dice. Los conflictos se evalúan **desde ese inicio real**.
- **Conflictos en fechas concretas** (`conflictoEnFechasConcretas`, llamado desde `validarConflictoHorario`):
  primero se busca el último día que cubre alguna asignación terminada del **mismo docente** o de la **misma
  aula** y que todavía llega a la fecha de inicio. Luego se revisa cada fecha concreta, desde el inicio hasta ese
  día, que sea **laborable** y caiga en uno de los días de la nueva asignación. En cada una se cuenta lo que
  `asignacionEn` dice de cada NRC (máximo 3 franjas por docente) y se buscan cruces de horario y de aula.
  - **No se cuenta todo el historial:** los periodos que terminaron antes del inicio, los anulados y los días que
    no coinciden se ignoran.
  - Si hay un conflicto en la fecha de inicio, **se rechaza** con el motivo y la fecha. Las fechas no se cambian
    para esquivarlo.
- **Marcación** (`registrarMarcacion`, `flujoMarcacion`): se permite si `asignacionEn(fecha)` pertenece al docente.
  Si es una asignación del historial que termina ese día, se usan **sus** días, franja, ventanas, materia y aula, y
  la copia histórica del registro se toma de ella. El docente nuevo solo marca desde su inicio efectivo. El menú
  lista al docente anterior el NRC que termina hoy, con un aviso.

## Los cuatro errores

| Error | Antes | Ahora | Prueba |
|---|---|---|---|
| 1. Cuarta franja el lunes 16/11 | Se aceptaba y la consulta mostraba 4 franjas | Rechazado: "El Lunes 16/11/2026 Fernando Solís todavía tiene tres franjas asignadas…". El 17/11 se acepta | `Vigencia_error1_no_cuarta_franja_el_dia_que_termina_una_asignacion` |
| 2. Cruce del mismo docente | Dos clases simultáneas | Rechazado: "Cruce de horario el Lunes 16/11/2026: el NRC 32500 (…asignación que termina el 16/11/2026)…". Se aceptan otro día de la semana y el día siguiente | `Vigencia_error2_no_cruce_del_mismo_docente_el_dia_que_termina` |
| 3. Cruce de aula A-101 | Se aceptaban ambas | Rechazado: "El aula A-101 está ocupada el Lunes 16/11/2026 por el NRC 32500…". Se aceptan otra aula y otro día | `Vigencia_error3_no_cruce_de_aula_con_asignacion_que_termina_ese_dia` |
| 4. Salida de Fernando a las 10:55 | "El NRC no pertenece a este docente" | Salida registrada: registro COMPLETO, 09:00-11:00, A-101. Se respetan las ventanas y no se aceptan duplicados. Felipe no marca el 16/11 y sí desde el 23/11 | `Vigencia_error4_docente_anterior_completa_su_salida_el_ultimo_dia`, `Vigencia_error4_consola_permite_la_salida_del_docente_anterior`, `Vigencia_consola_nuevo_docente_no_marca_antes_de_su_inicio` |

Cada prueba comprueba el resultado **antes y después de guardar y reiniciar**, sin avisos de carga.

## Archivos y funciones modificados

| Archivo | Funciones |
|---|---|
| `src/InterfazConsola.h` | Declaraciones privadas `inicioDeNuevaAsignacion` y `conflictoEnFechasConcretas` |
| `src/InterfazConsola.cpp` | `validarConflictoHorario`, `validarAsignacion`, `asignarDocenteNRC`, `registrarMarcacion`, y los dos métodos nuevos |
| `src/InterfazConsola_Menu.cpp` | `flujoMarcacion` |
| `tests/test_unidad2.cpp` | 6 pruebas `Vigencia_*` |

No se cambiaron `NRC`, las otras clases, el formato de persistencia (sigue siendo la versión 3) ni ninguna otra
funcionalidad. No se agregaron clases ni struct. Siguen siendo diez clases.

## Resultados reales (Ubuntu 24.04, g++ 13.3, 17/12/2026)

| Medición | Antes | Después |
|---|---|---|
| Pruebas existentes | 135/135, 2926 comprobaciones | 135/135, sin cambios en esas pruebas |
| Con las pruebas nuevas, antes de corregir | 135 aprobadas, **5 fallidas** | — |
| Total | — | **141 aprobadas, 0 fallidas, 3009 comprobaciones** |
| ASan + UBSan | 135/0 | **141/0, sin errores** |
| CMake Release | 135/0 | **141/0** |
| `make all` (−Wall −Wextra −Wpedantic) | 0 advertencias | 0 advertencias |
| MinGW-w64 (Windows) | compila | compila sin advertencias (no se ejecutó) |
| Señales con PTY | 5/5 | 5/5 |

## Limitaciones pendientes

- Los conflictos con asignaciones terminadas se revisan solo en días **laborables**: un choque que solo caería en un
  feriado se acepta, porque ese día no hay clase.
- El resumen semanal `franjasDelDocenteEnDia` sigue contando solo las asignaciones vigentes (carga actual). El
  control por fecha concreta está en la validación y en las consultas.
- Windows solo se compiló. El 09/10/2029 sigue PENDIENTE de confirmación oficial.

## Corrección adicional: límite de 400 días en `conflictoEnFechasConcretas`

**Caso reportado.** Fernando Solís; reloj en 10/01/2028; se asigna el NRC 32500 (lunes 09–11) y se libera el
mismo día. Se regresa el reloj al 16/11/2026 y se asigna el NRC 32501 al mismo docente, lunes 09–11. Al consultar
el 10/01/2028 aparecían dos clases simultáneas.

**Causa.** La revisión recorría el calendario día por día con un tope de 400 vueltas. Desde el 16/11/2026, el
10/01/2028 queda a más de 400 días, así que nunca se revisaba y la asignación se aceptaba.

**Corrección (solo en `InterfazConsola::conflictoEnFechasConcretas`).** Se eliminó el tope. El conjunto de
asignaciones activas de los otros NRC solo cambia en los bordes de sus periodos (inicio de un periodo, día siguiente
a su fin, fecha de asignación vigente). Se ordenan esos cortes con el Merge Sort propio y, para cada tramo y cada
día de la semana de la nueva clase, se revisa solo la **primera fecha laborable** del tramo con la misma lógica de
antes (cruce del docente, aula ocupada, máximo tres franjas). El trabajo depende del número de periodos, no de los
días transcurridos. No hay ciclos infinitos: los años sin calendario cargado se saltan completos y la búsqueda se
detiene en el año 9999. Ninguna fecha se modifica: si hay conflicto, la asignación se rechaza con la fecha exacta
y el motivo. Único cambio de texto: los mensajes dicen "La nueva asignacion ya estaria vigente ese dia".

Sin cambios en las diez clases, el formato de persistencia v3 ni las demás funciones.

**Pruebas de regresión nuevas (`tests/test_unidad2.cpp`).**

| Prueba | Qué comprueba |
|---|---|
| `Vigencia_salto_mayor_400_dias_no_permite_cruce_del_mismo_docente` | Caso reportado: se rechaza con "Cruce de horario" y la fecha 10/01/2028; otra franja sí se acepta; conteos correctos antes y después de reiniciar |
| `Vigencia_salto_mayor_400_dias_respeta_aula_y_tres_franjas` | A más de 400 días: rechaza la cuarta franja y el aula ocupada; acepta otra aula y otro día; conteos tras reiniciar |
| `Vigencia_salto_de_varios_anios_termina_rapido_y_sin_mover_fechas` | Periodo en 2030: se rechaza, la revisión termina rápido y la fecha de asignación no cambia |

**Resultados reales (Ubuntu 24.04, g++ 13.3, 17/12/2026).**

| Medición | Resultado |
|---|---|
| Pruebas nuevas con el código anterior | 141 aprobadas, **3 fallidas** (se reprodujo el error) |
| `make all` + `./bin/pruebas` | **144 aprobadas, 0 fallidas, 3050 comprobaciones** (≈1,6 s) |
| ASan + UBSan | 144/0, sin errores |
| CMake Release | 144/0 |
| MinGW-w64 (Windows) | `asistencia.exe` y `pruebas.exe` compilan sin advertencias (no se ejecutaron) |
| Señales con PTY | 5/5 |
