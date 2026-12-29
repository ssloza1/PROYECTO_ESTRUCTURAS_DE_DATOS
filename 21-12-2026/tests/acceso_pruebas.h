// Acceso de las pruebas a operaciones privadas de InterfazConsola (amiga declarada
// en InterfazConsola.h). Solo existe en el proyecto de pruebas.
#ifndef ACCESO_PRUEBAS_H
#define ACCESO_PRUEBAS_H

#include "../src/InterfazConsola.h"

#include <string>
#include <vector>

// Acceso a las operaciones privadas del UML (amiga declarada en
// InterfazConsola.h).
class AccesoPruebas {
public:
  static Docente *buscarDocente(InterfazConsola &i, const std::string &c) {
    return i.buscarDocentePorCedula(c);
  }
  static NRC *buscarNRC(InterfazConsola &i, int c) { return i.buscarNRC(c); }
  static bool asignar(InterfazConsola &i, const std::string &c, int n) {
    return i.asignarNRC(c, n);
  }
  static bool conflicto(InterfazConsola &i, const std::string &c, int n) {
    return i.validarConflictoHorario(c, n);
  }
  static RegistroAsistencia *buscarRegistro(InterfazConsola &i,
                                            const std::string &c, int n,
                                            const Fecha &f) {
    return i.buscarRegistroAsistencia(c, n, f);
  }
  // ---- Compatibilidad con datos anteriores (privadas desde la auditoria del
  // 18/12/2026): las pruebas de reglas antiguas siguen usandolas, pero ya no son
  // parte de la interfaz publica, asi que ninguna alta nueva puede saltarse E13/E15.
  static InterfazConsola::Resultado altaHeredada(InterfazConsola &i, const std::string &c,
                                                 const std::string &n, const std::string &a) {
    return i.registrarDocenteHeredado(c, n, a);
  }
  static InterfazConsola::Resultado registrarNRC(InterfazConsola &i, int codigo, const std::string &materia,
                                                 const std::string &aula, const std::vector<int> &dias,
                                                 int idFranja, const std::string &cedula) {
    return i.registrarNRC(codigo, materia, aula, dias, idFranja, cedula);
  }
  static InterfazConsola::Resultado asignarHeredado(InterfazConsola &i, const std::string &c, int codigo,
                                                    const std::vector<int> &dias, int idFranja,
                                                    const std::string &aula = "") {
    return i.asignarInterno(c, codigo, dias, idFranja, aula, true);
  }
};

#endif
