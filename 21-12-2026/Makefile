# Linux / macOS / MSYS2:  make  |  make pruebas  |  make sanitizers  |  make limpiar
CXX ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -O2 -Isrc
FUENTES = src/Validaciones.cpp src/Consola.cpp src/Reloj.cpp src/Tiempo.cpp src/Fecha.cpp \
          src/FranjaHoraria.cpp src/Persona.cpp src/Docente.cpp src/NRC.cpp \
          src/RegistroAsistencia.cpp src/InterfazConsola.cpp src/InterfazConsola_Menu.cpp \
          src/InterfazConsola_Persistencia.cpp src/InterfazConsola_Busquedas.cpp src/Fecha_Calendario.cpp src/MapaRutas.cpp
PRUEBAS = tests/main_pruebas.cpp tests/test_tiempo_fecha.cpp tests/test_franja_nrc_registro.cpp \
          tests/test_persona_docente_validaciones.cpp tests/test_nodo_lista.cpp \
          tests/test_interfaz_integracion.cpp tests/test_unidad2.cpp \
          tests/test_correcciones_e01_e20.cpp tests/test_auditoria_independiente.cpp

all: bin/asistencia bin/pruebas

bin/asistencia: $(FUENTES) src/main.cpp src/*.h
	@mkdir -p bin
	$(CXX) $(CXXFLAGS) $(FUENTES) src/main.cpp -o $@

bin/pruebas: $(FUENTES) $(PRUEBAS) src/*.h tests/*.h
	@mkdir -p bin
	$(CXX) $(CXXFLAGS) $(FUENTES) $(PRUEBAS) -o $@

pruebas: bin/pruebas
	./bin/pruebas

sanitizers:
	@mkdir -p bin
	$(CXX) -std=c++17 -Isrc -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer $(FUENTES) $(PRUEBAS) -o bin/pruebas_asan
	./bin/pruebas_asan

limpiar:
	rm -rf bin build

.PHONY: all pruebas sanitizers limpiar
