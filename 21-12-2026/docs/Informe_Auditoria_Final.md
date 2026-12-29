# Informe de auditoría final

Fecha: 17/12/2026. Se partió de la versión revisada entregada antes (122 pruebas aprobadas, 2746
comprobaciones). Antes de cambiar nada se guardó una copia (`respaldo_v1_antes_auditoria.zip`). El proyecto no se
reconstruyó: solo se corrigieron los errores comprobados. Las diez clases y las listas dobles propias se mantienen.

## 1. Errores encontrados, por gravedad

| # | Gravedad | Error comprobado | Estado |
|---|---|---|---|
| A1 | **Crítica** | `registrarMarcacion` aceptaba marcaciones con fecha **anterior a la asignación**. Ejemplo: NRC 32500 asignado el 16/11/2026, entrada aceptada el 09/11/2026 a las 08:55. Se reprodujo antes de corregir. | Corregido |
| A2 | Alta | `proximaClaseHabitual` podía devolver una fecha anterior a la asignación. Desde el 01/11 devolvía el 09/11, cuando la asignación era del 16/11. Eso era incoherente con las consultas. | Corregido |
| A3 | Alta | Una prueba de la entrega anterior (caso 7 de aceptación) **dependía del error A1**: marcaba el 10/11/2026 un NRC asignado con el reloj real (17/12/2026). Al corregir A1 fallaba. | Prueba corregida: se fijó el reloj de prueba; no se borró ninguna comprobación |
| A4 | Alta | Registro de docentes: con un prefijo de correo ya usado por otra persona, se **rechazaba** el registro. Ejemplo: Felipe Solís cuando ya existe fsolis. Además, el mensaje remitía a un archivo (`docs/DECISIONES_PENDIENTES.md`) que no venía en el paquete. | Corregido con la regla elegida por el usuario: siguiente sufijo libre (fsolis1, fsolis2…) |
| A5 | Media | Al rechazar una asignación de un NRC **ocupado** o **inexistente**, el mensaje decía "El NRC sigue disponible", lo cual es contradictorio. | Corregido |
| A6 | Baja | Liberar decía "Las 0 marcacion(es) anteriores siguen…" y otro mensaje decía "(ver D3)", una referencia interna. | Corregido |
| A7 | Baja | Quedaban dos `std::sort` heredados de U1 (días del NRC y fechas de la franja). No incumplían ninguna regla, pero podían confundir en la defensa porque se pide Merge Sort manual. | Reemplazados por `ordenamiento::mergeSort` |
| A8 | Mejora | El calendario cubría solo 2026 y 2027. | 2028 a 2030 agregados como **programado**, con fuente, y comprobados contra el cálculo de Pascua |

Revisado **sin errores**: cédulas inválidas, duplicadas, con letras o demasiado largas; ceros iniciales
(se conservan y siguen así después de reiniciar); homónimos; campos vacíos o solo con espacios; nombres con
caracteres especiales o de más de 100 caracteres (se rechazan); docentes sin materias; desactivación cuando hay
historial; docentes inactivos (no pueden asignar ni marcar); cancelación. En NRC: empiezan en 32500, son
secuenciales, de 5 dígitos y únicos, y el contador sobrevive al reinicio; una materia puede repetirse; no se puede
asignar un NRC inexistente u ocupado; hay más de 3 NRC por semana pero como máximo 3 franjas por día; se
rechazan los cruces; se aceptan franjas consecutivas (07–09 y luego 09–11); dos docentes comparten franja si el
aula es distinta; el rechazo de un día anula toda la asignación; liberar conserva el código y la materia; reasignar
no traslada el historial. **Caso Solís: 3, 1, 3, 1 y 3 antes y después de reiniciar.**

## 2. Corrección del error A1: diseño

- Nuevo método **`NRC::vigenteEn(fecha)`**. Devuelve verdadero si el NRC tiene docente y la fecha no es anterior a
  `fechaAsignacion`. Es un método de una clase existente; no se agregó ninguna clase.
- **Lógica de negocio:** `registrarMarcacion` lo comprueba después de confirmar que el NRC pertenece al docente
  y **antes** de crear el registro. Así no queda ningún registro a medias, ni de entrada ni de salida.
- **Interfaz:** `flujoMarcacion` usa la fecha del reloj (real o de prueba) y, si el NRC aún no estaba vigente,
  avisa con la fecha de inicio. La ficha del docente muestra una columna **"Desde"**.
- **Consultas coherentes:** `clasesProgramadasEn` y `proximaClaseHabitual` usan el mismo `vigenteEn`.
- **Datos antiguos (v1) sin fecha:** la fecha queda **desconocida** (no se inventa) y la asignación se acepta en
  cualquier fecha, como antes. En la ficha se ve "desconocida". Prueba:
  `Auditoria_datos_antiguos_sin_fecha_de_asignacion_siguen_marcando`.
- El historial anterior no cambia: no se borra ni se recalcula ningún registro.

## 3. Archivos y funciones modificados en esta auditoría

| Archivo | Funciones |
|---|---|
| `src/NRC.h/.cpp` | `vigenteEn` (nuevo); `setDiasClase` (Merge Sort) |
| `src/FranjaHoraria.cpp` | `agregarFecha` (Merge Sort) |
| `src/InterfazConsola.cpp` | `registrarMarcacion`, `decidirCorreo`, `actualizarDocente` (mensaje), `asignarDocenteNRC` (mensaje), `liberarNRC` (mensaje) |
| `src/InterfazConsola_Busquedas.cpp` | `clasesProgramadasEn`, `proximaClaseHabitual` |
| `src/InterfazConsola_Menu.cpp` | `flujoMarcacion`, `mostrarDocenteYNRC` (columna Desde) |
| `src/Fecha_Calendario.cpp`, `calendario/feriados_ecuador.txt` | Años 2028 a 2030 (programado) |
| `tests/test_unidad2.cpp` | 6 pruebas nuevas `Auditoria_*`; caso 7 con reloj fijo; calendario hasta 2030 |
| `tests/test_interfaz_integracion.cpp` | 2 pruebas de correo adaptadas a la regla nueva: ahora esperan el sufijo en vez del rechazo |
| `tests/senales/prueba_senales_pty.py` | Nuevo: señales en procesos hijos con PTY |
| `UML/*` | `vigenteEn`, composición NRC–Fecha y guía de PowerDesigner completa |

## 4. Resultados: antes y después (Ubuntu 24.04, g++ 13.3)

| Medición | Antes | Después |
|---|---|---|
| `make all` (−Wall −Wextra −Wpedantic) | 0 advertencias | 0 advertencias |
| `bin/pruebas` | 122 aprobadas, 0 fallidas, 2746 comprobaciones | **128 aprobadas, 0 fallidas, 2822 comprobaciones** |
| ASan + UBSan (`make sanitizers`) | 122/0, sin errores | **128/0, sin errores de memoria ni comportamiento indefinido** |
| CMake Release | 122/0 | **128/0** |
| MinGW-w64 (compilación cruzada para Windows) | sin errores | **sin errores ni advertencias** (no se ejecutó) |
| Señales en procesos hijos con PTY | no se probó | **5 de 5** |
| Caso del error A1 | entrada aceptada | **rechazada con mensaje claro** |

Ninguna prueba se borró ni se desactivó. Las únicas comprobaciones que cambiaron de sentido son las dos de
correo, porque la regla cambió por decisión del usuario.

## 5. Pruebas de resistencia

- Números enormes, letras en lugar de números, Enter repetido y valores negativos en los menús: se piden otra vez
  sin cerrar el programa.
- Fechas inexistentes (32/13/2026, 00/00/0000, 29/02/2026): rechazadas. Rango invertido: se rechaza en el menú.
- Fin de la entrada (EOF): el programa guarda y sale.
- Backspace: lo procesa la terminal antes de que el programa lea la línea. Un carácter de control que llegue
  dentro del texto hace que la validación lo rechace.
- Archivos vacíos o dañados, y guardado sin permisos: lo cubren las pruebas existentes
  (`Persistencia_*` y `U2_guardado_fallido_no_confirma_ni_pierde_datos`). El guardado usa un temporal y luego
  renombra.
- **Señales** (`python3 tests/senales/prueba_senales_pty.py bin/asistencia ejemplos/datos_ejemplo_ficticio.txt`):
  cada caso usa una copia ficticia, un proceso hijo con su propio PTY, un tiempo máximo de 8 s y recuperación con
  SIGCONT/SIGKILL. Nunca se envía una señal al proceso de pruebas.
  - Ctrl+C en el menú y a mitad del registro: el programa termina, los datos no cambian y no queda ningún registro a medias.
  - Ctrl+Z: en un PTY sin shell con control de trabajos, el núcleo descarta la señal. Después de SIGCONT el
    programa sigue respondiendo y sale con código 0.
  - SIGTERM y SIGHUP: el programa termina y los datos quedan intactos.
  - Conclusión: **no hace falta un manejo nuevo de señales**, porque cada operación guarda al terminar.
    No se cambió nada.

## 6. Historial de asignaciones: propuesta original (luego autorizada e implementada; ver `Informe_Historial_Asignaciones.md`)

**Problema que queda:** un NRC guarda solo su asignación **vigente**, con su fecha de inicio. Las marcaciones
nunca se atribuyen al docente actual, porque cada una guarda su propia copia histórica (comprobado en
`Auditoria_reasignacion_no_atribuye_clases_anteriores_al_nuevo_docente`). Pero si se consulta una fecha antigua
de un NRC que fue liberado o reasignado, la clase **programada** del docente anterior no aparece. Por eso esa
consulta no puede mostrar "Sin registro" para él.

**Diseño propuesto, sin clases nuevas:**
- Agregar a `NRC` vectores paralelos para las asignaciones terminadas: `histCedula`, `histInicio`, `histFin`,
  `histDias`, `histFranja`. `liberar()` movería ahí la asignación vigente con fecha de fin = hoy.
- `clasesProgramadasEn(fecha)` buscaría además la asignación histórica que cubre esa fecha.
- Persistencia: una línea `HIST` por cada asignación terminada, en formato v3, que siga leyendo v1 y v2.

**Impacto:** cambia `NRC` (atributos y operaciones), `InterfazConsola` (consultas y persistencia), el UML y el
formato del archivo. **Ninguna otra de las diez clases cambia.** Se estima en unas 150 líneas y 5 pruebas. No se
aplicó porque es un cambio estructural que requiere su autorización.

## 7. Limitaciones que siguen

- **Windows:** solo se compiló con MinGW-w64. No se ejecutó porque no había una máquina Windows disponible.
  Ejecute `compilar.bat pruebas` en Windows.
- **Señales:** se probaron solo en Linux con PTY. Ctrl+C en la consola de Windows no se probó.
- **Calendario:** 2026 está verificado. 2027 a 2030 están programados y pueden cambiar por decreto. Los demás
  años no están cubiertos y bloquean la marcación con un aviso.
- **Historial de horarios programados:** implementado después; ver `Informe_Historial_Asignaciones.md`.
- **PowerDesigner:** el `.oom` no se editó. Se entrega la guía exacta.
