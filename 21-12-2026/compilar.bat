@echo off
REM ===================================================================
REM  Compilacion en Windows con g++ (MSYS2 / MinGW-w64, GCC 9 o superior)
REM  Uso: compilar.bat          -> compila programa y pruebas
REM       compilar.bat pruebas  -> ademas ejecuta las pruebas
REM ===================================================================
setlocal
cd /d "%~dp0" || exit /b 1
set FLAGS=-std=c++17 -Wall -Wextra -O2 -Isrc
set FUENTES=src\Validaciones.cpp src\Consola.cpp src\Reloj.cpp src\Tiempo.cpp src\Fecha.cpp src\FranjaHoraria.cpp src\Persona.cpp src\Docente.cpp src\NRC.cpp src\RegistroAsistencia.cpp src\InterfazConsola.cpp src\InterfazConsola_Menu.cpp src\InterfazConsola_Persistencia.cpp src\InterfazConsola_Busquedas.cpp src\Fecha_Calendario.cpp src\MapaRutas.cpp
set PRUEBAS=tests\main_pruebas.cpp tests\test_tiempo_fecha.cpp tests\test_franja_nrc_registro.cpp tests\test_persona_docente_validaciones.cpp tests\test_nodo_lista.cpp tests\test_interfaz_integracion.cpp tests\test_unidad2.cpp tests\test_correcciones_e01_e20.cpp tests\test_auditoria_independiente.cpp

if not exist bin mkdir bin
echo Compilando programa...
g++ %FLAGS% %FUENTES% src\main.cpp -o bin\asistencia.exe || goto error
echo Compilando pruebas...
g++ %FLAGS% %FUENTES% %PRUEBAS% -o bin\pruebas.exe || goto error
echo Listo: bin\asistencia.exe y bin\pruebas.exe
if /I "%1"=="pruebas" (
  bin\pruebas.exe
  if errorlevel 1 exit /b 1
)
goto fin
:error
echo *** Error de compilacion ***
exit /b 1
:fin
endlocal
