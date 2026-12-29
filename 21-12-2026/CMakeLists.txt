cmake_minimum_required(VERSION 3.16)
project(SistemaAsistenciaDocente LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
  # /utf-8: fuentes y literales en UTF-8 (nombres con tildes en pruebas).
  add_compile_options(/W4 /utf-8 /EHsc)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

set(FUENTES_DOMINIO
  src/Validaciones.cpp src/Consola.cpp src/Reloj.cpp
  src/Tiempo.cpp src/Fecha.cpp src/FranjaHoraria.cpp
  src/Persona.cpp src/Docente.cpp src/NRC.cpp src/RegistroAsistencia.cpp
  src/InterfazConsola.cpp src/InterfazConsola_Menu.cpp src/InterfazConsola_Persistencia.cpp src/InterfazConsola_Busquedas.cpp src/Fecha_Calendario.cpp src/MapaRutas.cpp)

add_library(asistencia_nucleo STATIC ${FUENTES_DOMINIO})
target_include_directories(asistencia_nucleo PUBLIC src)

add_executable(asistencia src/main.cpp)
target_link_libraries(asistencia PRIVATE asistencia_nucleo)

add_executable(pruebas
  tests/main_pruebas.cpp
  tests/test_tiempo_fecha.cpp
  tests/test_franja_nrc_registro.cpp
  tests/test_persona_docente_validaciones.cpp
  tests/test_nodo_lista.cpp
  tests/test_interfaz_integracion.cpp
  tests/test_unidad2.cpp
  tests/test_correcciones_e01_e20.cpp
  tests/test_auditoria_independiente.cpp)
target_link_libraries(pruebas PRIVATE asistencia_nucleo)

enable_testing()
add_test(NAME pruebas_unitarias_e_integracion COMMAND pruebas)
