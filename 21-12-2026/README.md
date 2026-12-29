# Asistencia docente · Unidad 2 · v3.3

Abra esta carpeta en Antigravity. En PowerShell ejecute `.\compilar.bat` y después `.\bin\asistencia.exe prueba_final.txt`. El archivo de ensayo se crea automáticamente.

La entrada y la salida admiten diez minutos antes y después de la hora correspondiente, incluidos ambos extremos. Para las pruebas, consulte [Auditoría funcional](AUDITORIA_FUNCIONAL_FINAL.md). Las auditorías anteriores se conservan como antecedentes.


Autores: Allauca y Loza. Materia: Estructura de Datos. Lenguaje: C++17, sin bibliotecas externas.

Esta versión parte del código de la Unidad 1 (base) y adapta las ideas de la Unidad 2 de referencia sin
añadir clases ni `struct` nuevos. Se conservan las diez clases del UML: `Persona`, `Docente`, `NRC`,
`FranjaHoraria`, `Fecha`, `Tiempo`, `RegistroAsistencia`, `Nodo<T>`, `ListaDoble<T>` e `InterfazConsola`.

La versión del 18/12/2026 incorpora las veinte correcciones aprobadas (E01 a E20). El detalle de cada una,
con su evidencia, está en `docs/Informe_Cumplimiento_E01_E20.md`.

La versión del 20/12/2026 corrige los tres fallos de la auditoría independiente (guardado tras una carga
parcial, cancelación al actualizar un docente inactivo y desempate del correo E08), separa las altas nuevas de
la lectura de archivos antiguos (E13 y E15) y añade el dibujo del grafo en consola (E20). Detalle en
`docs/Informe_Auditoria_Independiente.md`.

**Archivo con líneas ilegibles:** si al abrir el archivo de datos alguna línea no se puede leer, el programa
avisa y no vuelve a escribir ese archivo. Los cambios se guardan en `<nombre>_recuperado.txt`, en la misma
carpeta.

## Demostración de la versión 3.3

Conserve su archivo anterior y copie `prueba_final.txt` en esta carpeta con el programa cerrado. Para ensayar con datos ficticios, ejecute en PowerShell

```powershell
.\bin\asistencia.exe ejemplos\prueba_bplus_3_niveles.txt
```

- **4 → 6** dibuja el índice real con 18 asistencias, tres niveles y seis hojas. Si la ventana es estrecha, se usan abreviaturas o se presenta cada rama por separado.
- **4 → 5** identifica las hojas recorridas y las claves que coinciden. Entre el 21 y el 23 de diciembre de 2026, Estructura de Datos devuelve K04, K05, K08 y K09.
- **4 → 1** muestra el horario semanal por NRC. **3 → 5** muestra las posiciones ocupadas de la tabla hash.
- **4 → 8** calcula la próxima clase del horario asignado a partir del reloj actual. Se incluye la clase de hoy hasta el instante de inicio. La opción 1 permite buscar después de una fecha, sin incluir ese día.
- **3 → 4** agrupa cada asignación en tres renglones y conserva el historial al final.

## Teclado

En los campos numéricos interactivos se ignoran las letras, incluso c y s. Retroceso quita el último dígito visible. Para usar salir o cancelar, deje vacío el campo, escriba el comando completo y pulse Enter. El comando aparece cuando se confirma. Se siguen rechazando cantidades negativas, decimales y números con exceso de cifras. Los archivos y las entradas redirigidas se validan completos.

## Contenido

| Carpeta / archivo | Qué contiene |
|---|---|
| `src/` | Código fuente (10 clases + funciones libres en `Ordenamiento.h`, `MapaRutas.*`, `Fecha_Calendario.cpp`) |
| `tests/` | Pruebas automáticas (`mini_test.h`, 190 pruebas) y `tests/senales/` (señales con PTY, solo Linux) |
| `calendario/feriados_ecuador.txt` | Calendario nacional 2026 (verificado) y 2027–2030 (programado) |
| `docs/` | Informe de la auditoría independiente, informe E01–E20, cambios por archivo, guía de defensa, informe de pruebas, fuentes del calendario, `ejemplos_consola/` y `registros_pruebas/` |
| `UML/` | Diagrama de las 10 clases en dos versiones: completa (`Diagrama_Clases_U2`) y de defensa (`Diagrama_Clases_U2_Defensa`), cada una en PlantUML, PNG, SVG y PDF; guía PowerDesigner; versión anterior del UML y el modelo original (solo referencia) |
| `ejemplos/` | Archivos de datos ficticios (`datos_ejemplo_ficticio.txt` y `prueba_bplus.txt`) |
| `CMakeLists.txt`, `Makefile`, `compilar.bat` | Compilación en Ubuntu, Windows y Eclipse CDT |

El ZIP no incluye datos reales, binarios ni carpetas de compilación. El programa crea `datos.txt` en la
carpeta actual la primera vez que se guarda.

## Ubuntu (22.04 / 24.04)

```bash
sudo apt install g++ make cmake          # una sola vez
unzip ALLAUCA_LOZA_U2_CORREGIDO.zip
cd ALLAUCA_LOZA_U2_CORREGIDO

# Opción A: Makefile
make all                 # genera bin/asistencia y bin/pruebas
./bin/pruebas            # ejecuta las 190 pruebas (desde la carpeta del proyecto)
./bin/asistencia         # usa datos.txt de la carpeta actual
./bin/asistencia ejemplos/datos_ejemplo_ficticio.txt   # (mejor sobre una copia)
make sanitizers          # opcional: pruebas con AddressSanitizer y UBSan
python3 tests/senales/prueba_senales_pty.py bin/asistencia ejemplos/datos_ejemplo_ficticio.txt  # opcional: señales
make limpiar

# Opción B: CMake
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/pruebas
./build/asistencia
```

## Windows (MSYS2 / MinGW-w64, GCC 9 o superior)

1. Instale MSYS2 y, en la consola "MSYS2 UCRT64": `pacman -S mingw-w64-ucrt-x86_64-gcc`.
2. Agregue `C:\msys64\ucrt64\bin` al `PATH`.
3. En `cmd` o PowerShell, dentro de la carpeta del proyecto:

```bat
compilar.bat             :: genera bin\asistencia.exe y bin\pruebas.exe
compilar.bat pruebas     :: compila y ejecuta las pruebas
bin\asistencia.exe
```

Para ver tildes correctamente use la terminal de Windows con UTF-8 (`chcp 65001`); el programa ya lo
configura al iniciar.

Con CMake en Windows: `cmake -S . -B build -G "MinGW Makefiles"` y luego `cmake --build build`.

## Eclipse CDT

1. File > New > C/C++ Project > **C++ Managed Build** > Empty Project, toolchain *Linux GCC* o *MinGW GCC*.
2. Copie `src/` y `tests/` dentro del proyecto (o use File > Import > File System).
3. Project > Properties > C/C++ Build > Settings:
   - GCC C++ Compiler > Dialect: **ISO C++17 (-std=c++17)**.
   - GCC C++ Compiler > Includes: agregue `"${workspace_loc:/${ProjName}/src}"`.
4. Para el **programa**: en Properties > Resource Configurations > Exclude from Build, excluya la carpeta
   `tests`. Compile con Ctrl+B y ejecute `asistencia`.
5. Para las **pruebas**: cree una segunda configuración de compilación (Manage Configurations > New,
   nombre "Pruebas") donde se excluye `src/main.cpp` y se incluye `tests`. Ejecute el binario resultante.

Alternativa: importar como proyecto CMake (File > New > C/C++ Project > CMake Project, apuntando al
`CMakeLists.txt`), que ya define los objetivos `asistencia` y `pruebas`.

## Uso rápido (caso Fernando Solís)

Menú principal: 1 Docentes, NRC y horarios · 2 Registrar entrada o salida · 3 Listados · 4 Consultas y rutas ·
0 Guardar y salir. Los menús aceptan un solo dígito. En cualquier dato, escriba 0 o `cancelar` para volver
sin guardar nada de esa operación. En los submenús y selectores, 9 guarda y cierra el sistema. Escriba `salir` en cualquier campo para salir sin confirmar los datos parciales.

1. `1 > 1` Registrar docente: cédula, nombres, apellidos, dirección, teléfono y carné (L0040 + 4 dígitos).
   El correo se genera automáticamente y se muestra antes de confirmar.
2. `1 > 4` Generar NRC: cantidad (1 a 50) y la materia de cada uno. Los códigos empiezan en 32500.
3. `1 > 5` Asignar: cédula, NRC disponible, días, franja (1 a 4) y aula del catálogo (G404, G405, G406, G407,
   Laboratorio 1). Máximo tres franjas por día.
4. `2 > 1` o `2 > 2` Marcar: el docente escribe su cédula y el programa le muestra la clase habilitada a esa hora.

La transcripción real de esta demostración está en `docs/ejemplos_consola/sesion_demo_solis.txt`.

## Documentación

- `docs/Informe_Cumplimiento_E01_E20.md`: cumplimiento de E01 a E20, evidencia, decisiones y pendientes.
- `docs/ejemplos_consola/`: salidas reales del programa para E13–E17, E19, E20 y la demostración de Solís.

- `docs/Informe_Correccion_Vigencia.md`: corrección de vigencia temporal (cuatro errores del historial).
- `docs/Informe_Historial_Asignaciones.md`: historial de asignaciones (diseño, pruebas y resultados).
- `docs/Informe_Auditoria_Final.md`: errores encontrados y corregidos, antes y después, pendientes.
- `docs/Cambios_por_archivo.md`: qué cambió en cada archivo y tabla requisito → función → prueba.
- `docs/Guia_Defensa.md`: explicación para la defensa, complejidades y ejemplos.
- `docs/Informe_Pruebas.md`: comandos, entorno, resultados por plataforma y limitaciones.
- `docs/Calendario_Feriados.md`: fuentes de los feriados y cómo actualizar el calendario sin conexión.
- `UML/Guia_PowerDesigner.md`: cómo pasar el diagrama revisado a PowerDesigner.
