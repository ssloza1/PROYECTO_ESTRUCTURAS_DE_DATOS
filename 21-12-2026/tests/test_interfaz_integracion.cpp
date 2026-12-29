// Pruebas de integracion de InterfazConsola: CRUD, correo, NRC y conflictos,
// marcaciones con hora determinista, consultas, persistencia y menus.
#include "../src/Consola.h"
#include "../src/InterfazConsola.h"
#include "../src/Validaciones.h"
#include "mini_test.h"

#include <filesystem>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;

#include "acceso_pruebas.h"

namespace {
using T = InterfazConsola::TipoMarcacion;
const std::string C1 = "1712345675", C2 = "1700000019", C3 = "0102030400",
                  C4 = "0923456784";
const Fecha LUNES(9, 11, 2026), MARTES(10, 11, 2026), MIERCOLES(11, 11, 2026),
    SABADO(14, 11, 2026);

// Archivo temporal unico que se borra al terminar la prueba.
class ArchivoTemporal {
public:
  std::string ruta;
  explicit ArchivoTemporal(const std::string &nombre) {
    ruta =
        (fs::temp_directory_path() / ("asistencia_prueba_" + mini_test::sufijoEjecucion() + "_" + nombre + ".txt"))
            .string();
    std::error_code ec;
    fs::remove(ruta, ec);
    fs::remove(ruta + ".tmp", ec);
  }
  ~ArchivoTemporal() {
    std::error_code ec;
    fs::remove(ruta, ec);
    fs::remove(ruta + ".tmp", ec);
  }
  void escribir(const std::string &contenido) const {
    std::ofstream(ruta, std::ios::binary) << contenido;
  }
  std::string leer() const {
    std::ifstream f(ruta, std::ios::binary);
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
  }
};

// Escenario del enunciado: docente C1 con NRC 15477 (L/M/V 07-09), 15478 (L/M/V
// 09-11), 17896 (M/J 11-13).
void escenario(InterfazConsola &s) {
  // U2: las asignaciones guardan la fecha real de la operacion; se fija un reloj
  // anterior a las fechas de prueba para que la programacion aplique a ellas.
  s.setReloj([](Fecha &f, Tiempo &t) { f = Fecha(2, 11, 2026); t = Tiempo(8, 0, 0); });
  for (int id = 1; id <= 4; ++id)
    s.registrarFranjaAutorizada(id);
  s.registrarDocente(C1, "Juan Carlos", "Pérez Gómez", "Av. Amazonas N24",
                     "0991234567", "L00400001");
  s.registrarDocente(C2, "Ana Lucía", "Mora Vega", "Calle Sucre 12",
                     "0987654321", "L00400002");
  AccesoPruebas::registrarNRC(s,15477, "Programación II", "B-204", {1, 3, 5}, 1, C1);
  AccesoPruebas::registrarNRC(s,15478, "Programación II", "B-204", {1, 3, 5}, 2, C1);
  AccesoPruebas::registrarNRC(s,17896, "Estructura de Datos", "LAB-3", {2, 4}, 3, C1);
}

std::istringstream sinEntrada;
std::ostringstream sinSalida;
} // namespace

// ---------------- Docentes: CRUD ----------------
TEST(Integracion_registrar_docente_valido_y_correo) {
  ArchivoTemporal a("crud1");
  InterfazConsola s(a.ruta, sinEntrada, sinSalida);
  auto r = s.registrarDocente(C1, "Juan Carlos", "Pérez Gómez",
                              "Av. Amazonas N24", "0991234567", "L00400001");
  CHECK(r.exito);
  const Docente *d = s.consultarDocente(C1);
  CHECK(d != nullptr);
  // E08: inicial del primer nombre + primer apellido (antes jcperez).
  CHECK_EQ(d->getEmail(), std::string("jperez@espe.edu.ec"));
  CHECK(d->getActivo());
  CHECK(AccesoPruebas::buscarDocente(s, C1) == d);
  CHECK(AccesoPruebas::buscarDocente(s, C2) == nullptr);
}

TEST(Integracion_rechazos_de_registro_docente) {
  ArchivoTemporal a("crud2");
  InterfazConsola s(a.ruta, sinEntrada, sinSalida);
  CHECK(s.registrarDocente(C1, "Ana", "Mora", "Quito centro", "0991234567",
                           "L00400001")
            .exito);
  CHECK(!s.registrarDocente(C1, "Otra", "Persona", "Quito sur", "0991234568",
                            "L00400002")
             .exito); // cedula duplicada
  CHECK(!s.registrarDocente("1712345676", "Luis", "Paz", "Quito", "0991234568",
                            "L00400002")
             .exito); // cedula invalida
  CHECK(
      !s.registrarDocente(C2, "Luis", "Paz", "Quito", "0991234568", "L00400001")
           .exito); // carnet duplicado
  CHECK(!s.registrarDocente(C2, "Luis3", "Paz", "Quito", "0991234568",
                            "L00400002")
             .exito); // nombre con numero
  CHECK(
      !s.registrarDocente(C2, "Luis", "Paz", "Quito", "09912a4568", "L00400002")
           .exito); // telefono con letra
  CHECK(!s.registrarDocente(C2, "Luis", "", "Quito", "0991234568", "L00400002")
             .exito); // vacio
  CHECK_EQ(s.getListaDocentes().getTamano(), 1);
}

TEST(Integracion_actualizar_docente_conserva_correo_y_cedula) {
  ArchivoTemporal a("crud3");
  InterfazConsola s(a.ruta, sinEntrada, sinSalida);
  s.registrarDocente(C1, "Juan", "Pérez", "Quito centro", "0991234567",
                     "L00400001");
  auto r = s.actualizarDocente(C1, "Juana", "Pérez", "Nueva dirección 5",
                               "022345678", "L00400009");
  CHECK(r.exito);
  const Docente *d = s.consultarDocente(C1);
  CHECK_EQ(d->getNombre(), std::string("Juana"));
  CHECK_EQ(d->getDireccion(), std::string("Nueva dirección 5"));
  CHECK_EQ(d->getIdCarnet(), std::string("L00400009"));
  CHECK_EQ(d->getEmail(), std::string("jperez@espe.edu.ec")); // conservado
  CHECK(!s.actualizarDocente(C2, "X", "Y", "zzz", "0991234567", "L00400003")
             .exito);
  CHECK(!s.actualizarDocente(C1, "Juana", "Pérez", "Nueva", "abc", "L00400009")
             .exito);
}

TEST(Integracion_eliminar_docente_sin_referencias_borra) {
  ArchivoTemporal a("crud4");
  InterfazConsola s(a.ruta, sinEntrada, sinSalida);
  s.registrarDocente(C1, "Juan", "Pérez", "Quito centro", "0991234567",
                     "L00400001");
  CHECK(s.eliminarDocente(C1).exito);
  CHECK(s.consultarDocente(C1) == nullptr);
  CHECK(!s.eliminarDocente(C1).exito);
}

TEST(Integracion_eliminar_docente_con_historial_desactiva) {
  ArchivoTemporal a("crud5");
  InterfazConsola s(a.ruta, sinEntrada, sinSalida);
  escenario(s);
  CHECK(s.registrarMarcacion(C1, 15477, T::ENTRADA, LUNES, Tiempo(6, 55, 0))
            .exito);
  auto r = s.eliminarDocente(C1);
  CHECK(r.exito);
  const Docente *d = s.consultarDocente(C1);
  CHECK(d != nullptr);
  CHECK(!d->getActivo());
  CHECK_EQ(s.contarAsistenciasDocente(C1), 1);
  CHECK(s.consultarNRC(15477)->getDocente() == d); // referencias intactas
  CHECK(!s.registrarMarcacion(C1, 15477, T::SALIDA, LUNES, Tiempo(8, 55, 0))
             .exito); // inactivo
  CHECK(s.cambiarEstadoDocente(C1, true).exito);
  CHECK(s.registrarMarcacion(C1, 15477, T::SALIDA, LUNES, Tiempo(8, 55, 0))
            .exito);
  CHECK(!s.cambiarEstadoDocente(C1, true).exito);
}

TEST(Integracion_eliminar_docente_con_NRC_sin_asistencias_desactiva) {
  ArchivoTemporal a("crud6");
  InterfazConsola s(a.ruta, sinEntrada, sinSalida);
  escenario(s);
  CHECK(s.eliminarDocente(C1).exito);
  CHECK(s.consultarDocente(C1) != nullptr);
  CHECK(!s.consultarDocente(C1)->getActivo());
}

// ---------------- Correo institucional ----------------
TEST(Integracion_correo_homonimos_reciben_sufijo) {
  ArchivoTemporal a("mail1");
  InterfazConsola s(a.ruta, sinEntrada, sinSalida);
  CHECK(s.registrarDocente(C1, "Juan Carlos", "Pérez Gómez", "Quito centro",
                           "0991234567", "L00400001")
            .exito);
  CHECK(s.registrarDocente(C2, "JUAN CARLOS", "Perez Gomez", "Quito norte",
                           "0991234568", "L00400002")
            .exito);
  CHECK(s.registrarDocente(C3, "Juan Carlos", "Pérez Gómez", "Cuenca",
                           "0991234569", "L00400003")
            .exito);
  // E08: los homonimos completos con cedulas distintas reciben 1, 2...
  CHECK_EQ(s.consultarDocente(C1)->getEmail(),
           std::string("jperez@espe.edu.ec"));
  CHECK_EQ(s.consultarDocente(C2)->getEmail(),
           std::string("jperez1@espe.edu.ec"));
  CHECK_EQ(s.consultarDocente(C3)->getEmail(),
           std::string("jperez2@espe.edu.ec"));
}

TEST(Integracion_correo_colision_entre_no_homonimos_amplia_prefijo) {
  // Adaptada por E08 (18/12/2026). Reemplaza la regla de la auditoria anterior
  // ("cualquier prefijo repetido recibe numero"): entre personas de nombre
  // distinto se agregan letras del nombre; los numeros quedan para homonimos.
  ArchivoTemporal a("mail2");
  InterfazConsola s(a.ruta, sinEntrada, sinSalida);
  CHECK(s.registrarDocente(C1, "Juan Carlos", "Pérez Gómez", "Quito centro",
                           "0991234567", "L00400001")
            .exito);
  auto r = s.registrarDocente(C2, "José Cristóbal", "Pérez Ruiz", "Quito norte",
                              "0991234568", "L00400002");
  CHECK(r.exito);
  CHECK_EQ(s.consultarDocente(C2)->getEmail(), std::string("joperez@espe.edu.ec"));
  CHECK(s.registrarDocente(C3, "Juan Carlos", "Pérez", "Cuenca", "0991234569",
                           "L00400003")
            .exito);
  // "Juan Carlos Pérez" no es homonimo de "Juan Carlos Pérez Gómez": amplia a juperez.
  CHECK_EQ(s.consultarDocente(C3)->getEmail(), std::string("juperez@espe.edu.ec"));
  CHECK(s.registrarDocente(C4, "Jorge Camilo", "Perez", "Loja", "0991234560",
                           "L00400004")
            .exito);
  // jperez y joperez ya son de otras personas: Jorge sigue con jorperez.
  CHECK_EQ(s.consultarDocente(C4)->getEmail(), std::string("jorperez@espe.edu.ec"));
}

namespace {
// Cedula ecuatoriana valida (provincia 17) generada a partir de un entero
// pequeno.
std::string cedulaValida(int n) {
  const std::string num = std::to_string(n);
  const std::string base = "170" + std::string(6 - num.size(), '0') + num;
  const int coef[9] = {2, 1, 2, 1, 2, 1, 2, 1, 2};
  int suma = 0;
  for (int i = 0; i < 9; ++i) {
    int p = (base[i] - '0') * coef[i];
    if (p >= 10)
      p -= 9;
    suma += p;
  }
  return base + std::to_string((10 - suma % 10) % 10);
}
std::string carnetN(int n) { return "L0040" + std::to_string(1000 + n); }
} // namespace

TEST(Integracion_correo_casos_nombres_registro_real) {
  ArchivoTemporal a("mail3");
  InterfazConsola s(a.ruta, sinEntrada, sinSalida);
  const std::vector<std::vector<std::string>> casos = {
      {"Juan", "Pérez", "jperez@espe.edu.ec"},
      // E08: inicial del primer nombre y particulas unidas al primer apellido.
      {"María José", "López", "mlopez@espe.edu.ec"},
      {"Carlos", "García Sánchez", "cgarcia@espe.edu.ec"},
      {"José Antonio", "Peña Muñoz", "jpena@espe.edu.ec"},
      {"Ángela", "Núñez", "anunez@espe.edu.ec"},
      {"Úrsula", "Müller", "umuller@espe.edu.ec"},
      {"  Luis   Fernando ", "  Mora   Vega  ", "lmora@espe.edu.ec"},
      {"ROSA", "VEGA", "rvega@espe.edu.ec"},
      {"Ana", "De la Cruz", "adelacruz@espe.edu.ec"}};
  int i = 1;
  for (const auto &c : casos) {
    CHECK(s.registrarDocente(cedulaValida(i), c[0], c[1], "Quito centro",
                             "0991234567", carnetN(i))
              .exito);
    const Docente *d = s.consultarDocente(cedulaValida(i));
    CHECK(d != nullptr);
    if (d) {
      CHECK_EQ(d->getEmail(), c[2]);
      CHECK(d->validarEmail());
    }
    ++i;
  }
  // Nombres/apellidos de una sola letra se rechazan por la validacion
  // existente.
  CHECK(!s.registrarDocente(cedulaValida(70), "J", "Pérez", "Quito sur",
                            "0991234567", carnetN(70))
             .exito);
  CHECK_EQ(s.getListaDocentes().getTamano(), static_cast<int>(casos.size()));
}

TEST(Integracion_correo_homonimos_colision_y_unicidad_con_un_nombre) {
  ArchivoTemporal a("mail4");
  InterfazConsola s(a.ruta, sinEntrada, sinSalida);
  CHECK(s.registrarDocente(cedulaValida(1), "Juan", "Pérez", "Quito centro",
                           "0991234567", carnetN(1))
            .exito);
  CHECK(s.registrarDocente(cedulaValida(2), "JUAN", "PEREZ", "Quito sur",
                           "0991234567", carnetN(2))
            .exito);
  CHECK(s.registrarDocente(cedulaValida(3), "juan", "pérez", "Cuenca",
                           "0991234567", carnetN(3))
            .exito);
  CHECK_EQ(s.consultarDocente(cedulaValida(1))->getEmail(),
           std::string("jperez@espe.edu.ec"));
  CHECK_EQ(s.consultarDocente(cedulaValida(2))->getEmail(),
           std::string("jperez1@espe.edu.ec"));
  CHECK_EQ(s.consultarDocente(cedulaValida(3))->getEmail(),
           std::string("jperez2@espe.edu.ec"));
  // E08: una persona distinta con el mismo prefijo amplia letras del nombre.
  auto r = s.registrarDocente(cedulaValida(4), "José", "Pérez", "Loja",
                              "0991234567", carnetN(4));
  CHECK(r.exito);
  CHECK_EQ(s.consultarDocente(cedulaValida(4))->getEmail(),
           std::string("joperez@espe.edu.ec"));
  CHECK_EQ(s.getListaDocentes().getTamano(), 4);
  for (Nodo<Docente> *x = s.getListaDocentes().getCabeza(); x;
       x = x->getSiguiente())
    for (Nodo<Docente> *y = x->getSiguiente(); y; y = y->getSiguiente())
      CHECK(x->getDocente().getEmail() != y->getDocente().getEmail());
}

TEST(Integracion_correo_actualizar_un_nombre_y_un_apellido_conserva_correo) {
  ArchivoTemporal a("mail5");
  InterfazConsola s(a.ruta, sinEntrada, sinSalida);
  CHECK(s.registrarDocente(cedulaValida(1), "María José", "López",
                           "Quito centro", "0991234567", carnetN(1))
            .exito);
  CHECK(s.registrarDocente(cedulaValida(2), "Carlos", "García Sánchez",
                           "Quito norte", "0991234567", carnetN(2))
            .exito);
  // Reducir a un solo nombre / un solo apellido: sin error y el correo previo
  // no cambia.
  auto r1 = s.actualizarDocente(cedulaValida(1), "María", "López", "Quito sur",
                                "022390756", carnetN(1));
  CHECK(r1.exito);
  CHECK_EQ(s.consultarDocente(cedulaValida(1))->getNombre(),
           std::string("María"));
  CHECK_EQ(s.consultarDocente(cedulaValida(1))->getEmail(),
           std::string("mlopez@espe.edu.ec"));   // E08
  auto r2 = s.actualizarDocente(cedulaValida(2), "Carlos", "García",
                                "Quito norte", "0991234567", carnetN(2));
  CHECK(r2.exito);
  CHECK_EQ(s.consultarDocente(cedulaValida(2))->getApellidos(),
           std::string("García"));
  CHECK_EQ(s.consultarDocente(cedulaValida(2))->getEmail(),
           std::string("cgarcia@espe.edu.ec"));
  // Cambiar a un nombre totalmente distinto tampoco regenera el correo.
  CHECK(s.actualizarDocente(cedulaValida(2), "Pedro", "Mora", "Quito norte",
                            "0991234567", carnetN(2))
            .exito);
  CHECK_EQ(s.consultarDocente(cedulaValida(2))->getEmail(),
           std::string("cgarcia@espe.edu.ec"));
  // Nombre invalido en la actualizacion: se rechaza y no se altera nada.
  CHECK(!s.actualizarDocente(cedulaValida(1), "M", "López", "Quito sur",
                             "022390756", carnetN(1))
             .exito);
  CHECK_EQ(s.consultarDocente(cedulaValida(1))->getNombre(),
           std::string("María"));
}

TEST(Persistencia_correo_se_conserva_tras_guardar_y_recargar) {
  ArchivoTemporal a("mail6");
  std::vector<std::pair<std::string, std::string>> esperados;
  {
    InterfazConsola s(a.ruta, sinEntrada, sinSalida);
    CHECK(s.registrarDocente(cedulaValida(1), "Juan", "Pérez", "Quito centro",
                             "0991234567", carnetN(1))
              .exito);
    CHECK(s.registrarDocente(cedulaValida(2), "José Antonio", "Peña Muñoz",
                             "Quito norte", "0991234567", carnetN(2))
              .exito);
    CHECK(s.registrarDocente(cedulaValida(3), "JUAN", "PEREZ", "Cuenca",
                             "0991234567", carnetN(3))
              .exito);
    CHECK(s.actualizarDocente(cedulaValida(2), "José", "Peña", "Quito norte",
                              "0991234567", carnetN(2))
              .exito);
    CHECK(s.guardarDatos());
    for (Nodo<Docente> *x = s.getListaDocentes().getCabeza(); x;
         x = x->getSiguiente())
      esperados.push_back(
          {x->getDocente().getCedula(), x->getDocente().getEmail()});
  }
  CHECK_EQ(esperados.size(), static_cast<size_t>(3));
  InterfazConsola r(a.ruta, sinEntrada, sinSalida);
  CHECK(r.getAdvertenciasCarga().empty());
  CHECK_EQ(r.getListaDocentes().getTamano(), 3);
  for (const auto &e : esperados) {
    const Docente *d = r.consultarDocente(e.first);
    CHECK(d != nullptr);
    if (d)
      CHECK_EQ(d->getEmail(), e.second);
  }
  CHECK_EQ(r.consultarDocente(cedulaValida(2))->getEmail(),
           std::string("jpena@espe.edu.ec"));   // E08
  CHECK_EQ(r.consultarDocente(cedulaValida(3))->getEmail(),
           std::string("jperez1@espe.edu.ec"));
  // Tras recargar, la numeracion continua para homonimos y una persona distinta
  // amplia el prefijo (E08).
  CHECK(r.registrarDocente(cedulaValida(4), "Juan", "Pérez", "Loja",
                           "0991234567", carnetN(4))
            .exito);
  CHECK_EQ(r.consultarDocente(cedulaValida(4))->getEmail(),
           std::string("jperez2@espe.edu.ec"));
  CHECK(r.registrarDocente(cedulaValida(5), "José", "Pérez", "Loja",
                           "0991234567", carnetN(5))
            .exito);
  CHECK_EQ(r.consultarDocente(cedulaValida(5))->getEmail(),
           std::string("joperez@espe.edu.ec"));
}

// ---------------- Franjas ----------------
TEST(Integracion_franjas_registro_y_estado) {
  ArchivoTemporal a("franjas");
  InterfazConsola s(a.ruta, sinEntrada, sinSalida);
  // E12: una base nueva registra solo las cuatro franjas asignables (07:00-15:00).
  CHECK_EQ(s.getListaFranjas().getTamano(), 4);
  CHECK(!s.registrarFranjaAutorizada(5).exito); // franja del horario anterior
  CHECK(!s.registrarFranjaAutorizada(1).exito); // duplicada (ya en el catalogo)
  CHECK(!s.registrarFranjaAutorizada(8).exito); // no autorizada
  CHECK(!s.registrarFranjaAutorizada(0).exito);
  CHECK(s.cambiarEstadoFranja(1, false).exito);
  CHECK(!s.consultarFranja(1)->getActivo());
  CHECK(!s.cambiarEstadoFranja(1, false).exito);
  CHECK(!s.cambiarEstadoFranja(3, true).exito); // ya esta activa
  CHECK(!s.cambiarEstadoFranja(9, true).exito); // no existe
}

// ---------------- NRC y conflictos ----------------
TEST(Integracion_NRC_ejemplo_del_enunciado) {
  ArchivoTemporal a("nrc1");
  InterfazConsola s(a.ruta, sinEntrada, sinSalida);
  escenario(s);
  CHECK_EQ(s.getListaNRC().getTamano(),
           3); // consecutivos y misma materia aceptados
  auto r = AccesoPruebas::registrarNRC(s,12365, "Bases de Datos", "C-101", {1, 3, 5}, 1, C1);
  CHECK(!r.exito); // choca con 15477
  CHECK(r.mensaje.find("15477") != std::string::npos);
  CHECK(s.consultarNRC(12365) == nullptr); // se revirtio la insercion
  CHECK_EQ(s.nrcDeDocente(C1).size(), static_cast<size_t>(3));
}

TEST(Integracion_NRC_mismo_horario_en_dias_disjuntos_permitido) {
  ArchivoTemporal a("nrc2");
  InterfazConsola s(a.ruta, sinEntrada, sinSalida);
  escenario(s);
  CHECK(AccesoPruebas::registrarNRC(s,20001, "Bases de Datos", "C-101", {2, 4}, 1, C1)
            .exito); // 07-09 mar/jue
  CHECK(!AccesoPruebas::registrarNRC(s,20002, "Redes", "C-102", {4}, 3, C1)
             .exito); // jue 11-13 choca con 17896
  // U2: control de aula. Mismo horario y misma aula que 15477 -> rechazo.
  CHECK(!AccesoPruebas::registrarNRC(s,20003, "Programación II", "B-204", {1, 3, 5}, 1, C2)
             .exito);
  CHECK(AccesoPruebas::registrarNRC(s,20003, "Programación II", "B-205", {1, 3, 5}, 1, C2)
            .exito); // otro docente, mismo horario, aula libre
  CHECK(AccesoPruebas::registrarNRC(s,20004, "Redes", "C-102", {5}, 4, C1)
            .exito); // 13-15 viernes
}

TEST(Integracion_NRC_validaciones_de_datos) {
  ArchivoTemporal a("nrc3");
  InterfazConsola s(a.ruta, sinEntrada, sinSalida);
  escenario(s);
  CHECK(!AccesoPruebas::registrarNRC(s,15477, "Otra", "A1", {2}, 4, C2)
             .exito); // codigo duplicado
  CHECK(!AccesoPruebas::registrarNRC(s,30001, "Otra", "A1", {6}, 4, C2).exito);    // sabado
  CHECK(!AccesoPruebas::registrarNRC(s,30001, "Otra", "A1", {1, 1}, 4, C2).exito); // repetido
  CHECK(!AccesoPruebas::registrarNRC(s,30001, "Otra", "A1", {}, 4, C2).exito);     // sin dias
  CHECK(!AccesoPruebas::registrarNRC(s,30001, "Otra", "A1", {1}, 8, C2)
             .exito); // franja inexistente
  CHECK(!AccesoPruebas::registrarNRC(s,30001, "Otra", "A1", {1}, 4, C3)
             .exito); // docente inexistente
  CHECK(!AccesoPruebas::registrarNRC(s,0, "Otra", "A1", {1}, 4, C2).exito); // codigo invalido
  CHECK(
      !AccesoPruebas::registrarNRC(s,30001, "O;", "A1", {1}, 4, C2).exito); // materia invalida
  s.cambiarEstadoDocente(C2, false);
  CHECK(!AccesoPruebas::registrarNRC(s,30001, "Otra", "A1", {1}, 4, C2)
             .exito); // docente inactivo
  CHECK_EQ(s.getListaNRC().getTamano(), 3);
}

TEST(Integracion_validarConflictoHorario_y_asignarNRC_privados) {
  ArchivoTemporal a("nrc4");
  InterfazConsola s(a.ruta, sinEntrada, sinSalida);
  escenario(s);
  CHECK(!AccesoPruebas::conflicto(s, C1, 15478)); // consecutivo: sin conflicto
  CHECK(!AccesoPruebas::conflicto(s, C2, 15477)); // C2 no tiene NRC
  CHECK(AccesoPruebas::registrarNRC(s,40001, "Física", "F-1", {3}, 1, C2).exito);
  CHECK(AccesoPruebas::conflicto(
      s, C1, 40001)); // miercoles 07-09 choca con 15477 si fuera de C1
  CHECK(!AccesoPruebas::asignar(s, C1, 40001));
  CHECK(AccesoPruebas::buscarNRC(s, 40001)->getDocente() ==
        AccesoPruebas::buscarDocente(s, C2));
  CHECK(AccesoPruebas::buscarNRC(s, 99999) == nullptr);
}

TEST(Integracion_reasignacion_restringida_con_historial) {
  ArchivoTemporal a("nrc5");
  InterfazConsola s(a.ruta, sinEntrada, sinSalida);
  escenario(s);
  CHECK(s.reasignarNRC(17896, C2).exito); // sin asistencias: permitido
  CHECK(s.consultarNRC(17896)->getDocente()->getCedula() == C2);
  CHECK(s.registrarMarcacion(C1, 15477, T::ENTRADA, LUNES, Tiempo(7, 0, 0))
            .exito);
  // U2: la reasignacion con historial ya no se bloquea (politica D4 resuelta):
  // pasa por todas las validaciones y el historial sigue siendo de C1.
  auto r = s.reasignarNRC(15477, C2);
  CHECK(r.exito);
  CHECK(s.consultarNRC(15477)->getDocente()->getCedula() == C2);
  CHECK(s.consultarRegistro(C1, 15477, LUNES) != nullptr);
  CHECK(s.consultarRegistro(C1, 15477, LUNES)->getDocente() ==
        s.consultarDocente(C1));
  CHECK_EQ(s.contarAsistenciasDocente(C2), 0);
  CHECK(!s.reasignarNRC(15478, C1).exito); // ya es suyo
  CHECK(!s.reasignarNRC(55555, C2).exito); // NRC inexistente
}

// ---------------- Marcaciones ----------------
TEST(Integracion_marcacion_entrada_limites_exactos) {
  ArchivoTemporal a("mar1");
  InterfazConsola s(a.ruta, sinEntrada, sinSalida);
  s.setGuardadoAutomatico(false);
  escenario(s);
  CHECK(!s.registrarMarcacion(C1, 15477, T::ENTRADA, LUNES, Tiempo(6, 49, 59))
             .exito);
  CHECK(!s.registrarMarcacion(C1, 15477, T::ENTRADA, LUNES, Tiempo(7, 10, 1))
             .exito);
  CHECK_EQ(s.getListaAsistencia().getTamano(),
           0); // rechazos no crean registros
  CHECK(s.registrarMarcacion(C1, 15477, T::ENTRADA, LUNES, Tiempo(6, 50, 0))
            .exito);
  CHECK(s.registrarMarcacion(C1, 15477, T::ENTRADA, MIERCOLES, Tiempo(7, 10, 0))
            .exito);
}

TEST(Integracion_marcacion_salida_limites_exactos_y_estado) {
  ArchivoTemporal a("mar2");
  InterfazConsola s(a.ruta, sinEntrada, sinSalida);
  s.setGuardadoAutomatico(false);
  escenario(s);
  CHECK(s.registrarMarcacion(C1, 15478, T::ENTRADA, LUNES, Tiempo(9, 5, 0))
            .exito);
  CHECK(!s.registrarMarcacion(C1, 15478, T::SALIDA, LUNES, Tiempo(10, 49, 59))
             .exito);
  CHECK(!s.registrarMarcacion(C1, 15478, T::SALIDA, LUNES, Tiempo(11, 10, 1))
             .exito);
  CHECK(s.registrarMarcacion(C1, 15478, T::SALIDA, LUNES, Tiempo(10, 59, 59))
            .exito);
  const RegistroAsistencia *r = s.consultarRegistro(C1, 15478, LUNES);
  CHECK(r != nullptr);
  CHECK(r->getEstado());
  CHECK(*r->getHoraSalida() == Tiempo(10, 59, 59));
  CHECK(AccesoPruebas::buscarRegistro(s, C1, 15478, LUNES) == r);
}

TEST(Integracion_marcacion_duplicada_rechazada_un_registro_por_clave) {
  ArchivoTemporal a("mar3");
  InterfazConsola s(a.ruta, sinEntrada, sinSalida);
  s.setGuardadoAutomatico(false);
  escenario(s);
  CHECK(s.registrarMarcacion(C1, 15477, T::ENTRADA, LUNES, Tiempo(6, 58, 0))
            .exito);
  auto r = s.registrarMarcacion(C1, 15477, T::ENTRADA, LUNES, Tiempo(7, 2, 0));
  CHECK(!r.exito);
  CHECK(r.mensaje.find("Ya registró su") != std::string::npos);
  CHECK(s.registrarMarcacion(C1, 15477, T::SALIDA, LUNES, Tiempo(8, 51, 0))
            .exito);
  CHECK(!s.registrarMarcacion(C1, 15477, T::SALIDA, LUNES, Tiempo(8, 52, 0))
             .exito);
  CHECK_EQ(s.getListaAsistencia().getTamano(), 1);
  CHECK(*s.consultarRegistro(C1, 15477, LUNES)->getHoraLogueo() ==
        Tiempo(6, 58, 0));
}

TEST(Integracion_marcacion_salida_sin_entrada) {
  ArchivoTemporal a("mar4");
  InterfazConsola s(a.ruta, sinEntrada, sinSalida);
  s.setGuardadoAutomatico(false);
  escenario(s);
  auto r = s.registrarMarcacion(C1, 15477, T::SALIDA, LUNES, Tiempo(8, 55, 0));
  CHECK(r.exito);
  CHECK(r.mensaje.find("No registrada") != std::string::npos);
  const RegistroAsistencia *reg = s.consultarRegistro(C1, 15477, LUNES);
  CHECK(!reg->getHoraLogueo().has_value());
  CHECK(!reg->getEstado());
}

TEST(Integracion_marcacion_reglas_de_docente_NRC_dia_y_franja) {
  ArchivoTemporal a("mar5");
  InterfazConsola s(a.ruta, sinEntrada, sinSalida);
  s.setGuardadoAutomatico(false);
  escenario(s);
  CHECK(!s.registrarMarcacion(C1, 15477, T::ENTRADA, MARTES, Tiempo(7, 0, 0))
             .exito); // no es dia de clase
  CHECK(!s.registrarMarcacion(C1, 15477, T::ENTRADA, SABADO, Tiempo(7, 0, 0))
             .exito);
  CHECK(!s.registrarMarcacion(C2, 15477, T::ENTRADA, LUNES, Tiempo(7, 0, 0))
             .exito); // NRC ajeno
  CHECK(!s.registrarMarcacion(C3, 15477, T::ENTRADA, LUNES, Tiempo(7, 0, 0))
             .exito); // docente inexistente
  CHECK(!s.registrarMarcacion(C1, 99999, T::ENTRADA, LUNES, Tiempo(7, 0, 0))
             .exito); // NRC inexistente
  s.cambiarEstadoFranja(1, false);
  CHECK(!s.registrarMarcacion(C1, 15477, T::ENTRADA, LUNES, Tiempo(7, 0, 0))
             .exito); // franja inactiva
  s.cambiarEstadoFranja(1, true);
  CHECK(s.registrarMarcacion(C1, 15477, T::ENTRADA, LUNES, Tiempo(7, 0, 0))
            .exito);
  CHECK(s.registrarMarcacion(C1, 17896, T::ENTRADA, MARTES, Tiempo(11, 0, 0))
            .exito);
  CHECK_EQ(s.getListaAsistencia().getTamano(), 2);
}

TEST(Integracion_ventanas_superpuestas_de_clases_seguidas) {
  ArchivoTemporal a("mar6");
  InterfazConsola s(a.ruta, sinEntrada, sinSalida);
  s.setGuardadoAutomatico(false);
  escenario(s);
  // 08:55: salida de 15477 (07-09) y entrada de 15478 (09-11); se distinguen
  // por NRC y tipo.
  CHECK(s.registrarMarcacion(C1, 15477, T::ENTRADA, LUNES, Tiempo(6, 55, 0))
            .exito);
  CHECK(s.registrarMarcacion(C1, 15477, T::SALIDA, LUNES, Tiempo(8, 55, 0))
            .exito);
  CHECK(s.registrarMarcacion(C1, 15478, T::ENTRADA, LUNES, Tiempo(8, 55, 0))
            .exito);
  CHECK_EQ(s.getListaAsistencia().getTamano(), 2);
  CHECK(s.consultarRegistro(C1, 15477, LUNES)->getEstado());
  CHECK(!s.consultarRegistro(C1, 15478, LUNES)->getEstado());
}

TEST(Integracion_marcacion_actualiza_asociacion_fecha_franja) {
  ArchivoTemporal a("mar7");
  InterfazConsola s(a.ruta, sinEntrada, sinSalida);
  s.setGuardadoAutomatico(false);
  escenario(s);
  s.registrarMarcacion(C1, 15477, T::ENTRADA, LUNES, Tiempo(7, 0, 0));
  CHECK(s.consultarFranja(1)->tieneFecha(LUNES));
  CHECK(!s.consultarFranja(2)->tieneFecha(LUNES));
  const RegistroAsistencia *r = s.consultarRegistro(C1, 15477, LUNES);
  CHECK_EQ(r->getFecha().getFranjaHorarias().size(), static_cast<size_t>(1));
  CHECK(r->getFecha().getFranjaHorarias()[0] == s.consultarFranja(1));
}

// ---------------- Consulta por fecha ----------------
TEST(Integracion_consulta_por_fecha_no_modifica_datos) {
  ArchivoTemporal a("cons");
  std::ostringstream salida;
  InterfazConsola s(a.ruta, sinEntrada, salida);
  s.setGuardadoAutomatico(false);
  escenario(s);
  s.registrarMarcacion(C1, 15478, T::SALIDA, LUNES, Tiempo(10, 55, 0));
  s.registrarMarcacion(C1, 15477, T::ENTRADA, LUNES, Tiempo(7, 0, 0));
  const int antes = s.getListaAsistencia().getTamano();
  const auto lista = s.asistenciasPorFecha(LUNES);
  CHECK_EQ(lista.size(), static_cast<size_t>(2));
  CHECK_EQ(lista[0]->getNrc()->getNrc(), 15477); // ordenado por hora de inicio
  s.consultarAsistenciaPorFecha(LUNES);
  s.consultarAsistenciaPorFecha(MARTES);
  CHECK_EQ(s.getListaAsistencia().getTamano(), antes);
  const std::string texto = salida.str();
  CHECK(texto.find("No registrada") == std::string::npos);
  CHECK(texto.find("Solo salida") != std::string::npos);
  CHECK(texto.find("Sin registro") != std::string::npos); // martes 17896 sin marcar
  CHECK(s.asistenciasPorFecha(MARTES).empty());
}

// ---------------- Persistencia ----------------
TEST(Persistencia_sin_archivo_o_vacio_inicia_sin_registros) {
  ArchivoTemporal a("vacio");
  {
    InterfazConsola s(a.ruta, sinEntrada, sinSalida);
    CHECK(s.getListaDocentes().estaVacia());
    CHECK(s.getAdvertenciasCarga().empty());
  }
  a.escribir("");
  InterfazConsola s(a.ruta, sinEntrada, sinSalida);
  CHECK(s.getListaDocentes().estaVacia());
  CHECK(s.getListaNRC().estaVacia());
  CHECK(s.getAdvertenciasCarga().empty());
}

TEST(Persistencia_ida_y_vuelta_completa) {
  ArchivoTemporal a("idavuelta");
  {
    InterfazConsola s(a.ruta, sinEntrada, sinSalida);
    escenario(s);
    s.registrarDocente(C3, "Juan Carlos", "Pérez Gómez",
                       "Edif. Torre | Of. 3 \\ bis", "072345678", "L00400003");
    s.registrarMarcacion(C1, 15477, T::ENTRADA, LUNES, Tiempo(6, 55, 12));
    s.registrarMarcacion(C1, 15477, T::SALIDA, LUNES, Tiempo(8, 51, 0));
    s.registrarMarcacion(C1, 15478, T::SALIDA, LUNES,
                         Tiempo(10, 52, 0)); // sin entrada
    s.cambiarEstadoFranja(4, false);
    s.eliminarDocente(C1); // desactiva (historial)
  } // el destructor no guarda: cada operacion ya persistio
  CHECK(!fs::exists(a.ruta + ".tmp"));
  const std::string archivo = a.leer();
  CHECK(archivo.find("[DOCENTES]") != std::string::npos);
  CHECK(archivo.find("[FRANJAS]") != std::string::npos);
  CHECK(archivo.find("[NRC]") != std::string::npos);
  CHECK(archivo.find("[ASISTENCIAS]") != std::string::npos);
  CHECK(archivo.find("0x") == std::string::npos); // sin direcciones de memoria

  InterfazConsola s(a.ruta, sinEntrada, sinSalida);
  CHECK(s.getAdvertenciasCarga().empty());
  CHECK_EQ(s.getListaDocentes().getTamano(), 3);
  CHECK_EQ(s.getListaFranjas().getTamano(), 4);   // E12
  CHECK_EQ(s.getListaNRC().getTamano(), 3);
  CHECK_EQ(s.getListaAsistencia().getTamano(), 2);
  const Docente *d1 = s.consultarDocente(C1);
  CHECK(!d1->getActivo());
  CHECK_EQ(d1->getEmail(), std::string("jperez@espe.edu.ec"));   // E08
  CHECK_EQ(s.consultarDocente(C3)->getEmail(),
           std::string("jperez1@espe.edu.ec"));
  CHECK_EQ(s.consultarDocente(C3)->getDireccion(),
           std::string("Edif. Torre | Of. 3 \\ bis"));
  CHECK_EQ(s.consultarDocente(C2)->getNombre(), std::string("Ana Lucía"));
  const NRC *n = s.consultarNRC(15477);
  CHECK(n->getDocente() == d1); // puntero reconstruido al nodo cargado
  CHECK(n->getFranjaHoraria() == s.consultarFranja(1));
  CHECK(n->getDiasClase() == std::vector<int>({1, 3, 5}));
  CHECK_EQ(n->getNombreMateria(), std::string("Programación II"));
  CHECK(!s.consultarFranja(4)->getActivo());
  const RegistroAsistencia *r1 = s.consultarRegistro(C1, 15477, LUNES);
  CHECK(*r1->getHoraLogueo() == Tiempo(6, 55, 12));
  CHECK(*r1->getHoraSalida() == Tiempo(8, 51, 0));
  CHECK(r1->getEstado());
  const RegistroAsistencia *r2 = s.consultarRegistro(C1, 15478, LUNES);
  CHECK(!r2->getHoraLogueo().has_value());
  CHECK(!r2->getEstado());
  CHECK(s.consultarFranja(1)->tieneFecha(LUNES));
  // Guardar de nuevo produce exactamente el mismo archivo (estable).
  CHECK(s.guardarDatos());
  CHECK_EQ(a.leer(), archivo);
}

TEST(Persistencia_reapertura_conserva_reglas_de_duplicado) {
  ArchivoTemporal a("reapertura");
  {
    InterfazConsola s(a.ruta, sinEntrada, sinSalida);
    escenario(s);
    CHECK(s.registrarMarcacion(C1, 15477, T::ENTRADA, LUNES, Tiempo(7, 0, 0))
              .exito);
  }
  InterfazConsola s(a.ruta, sinEntrada, sinSalida);
  CHECK(!s.registrarMarcacion(C1, 15477, T::ENTRADA, LUNES, Tiempo(7, 1, 0))
             .exito); // sigue duplicada
  CHECK(s.registrarMarcacion(C1, 15477, T::SALIDA, LUNES, Tiempo(8, 50, 0))
            .exito);
  CHECK(!AccesoPruebas::registrarNRC(s,12365, "Bases de Datos", "C-101", {1, 3, 5}, 1, C1)
             .exito); // conflicto tras recargar
  CHECK(!s.registrarDocente(C1, "X", "Y", "zzz", "0991234567", "L00400009")
             .exito); // cedula ya cargada
}

TEST(Persistencia_entradas_malformadas_se_omiten_con_aviso) {
  ArchivoTemporal a("malformado");
  a
      .escribir(
          "basura antes de seccion\n"
          "[ASISTENCIAS]\n" // seccion fuera de orden: se procesa al final
                            // igualmente
          "1712345675|15477|09/11/2026|06:55:00|-|1\n" // estado incoherente ->
                                                       // se recalcula
          "1712345675|15477|09/11/2026|06:56:00|-|0\n" // duplicada
          "1712345675|15477|31/02/2026|06:55:00|-|0\n" // fecha inexistente
          "1712345675|15477|11/11/2026|-|-|0\n"        // sin horas
          "1712345675|15477|13/11/2026|08:55:00|07:00:00|1\n" // entrada despues
                                                              // de salida
          "1700000019|15477|13/11/2026|07:00:00|-|0\n" // no es el docente del
                                                       // NRC
          "[DOCENTES]\n"
          "1712345675|Juan|Pérez|Quito "
          "centro|0991234567|L00400001|jperez@espe.edu.ec|1\n"
          "1712345675|Repetido|Pérez|Quito|0991234567|L00400007|rperez@espe."
          "edu.ec|1\n" // cedula duplicada
          "1712345676|Mal|Cedula|Quito|0991234567|L00400008|mcedula@espe.edu."
          "ec|1\n" // cedula invalida
          "1700000019|Ana|Mora|Quito "
          "norte|0991234568|L00400002|amora@espe.edu.ec|1\n"
          "0102030400|Luis|Paz|Quito|0991234569|L00400003|correo-malo|1\n" // correo
                                                                           // invalido
          "0923456784|Solo|Tres|Campos\n" // campos incompletos
          "[FRANJAS]\n"
          "1|07:00:00|09:00:00|10|1\n"
          "1|07:00:00|09:00:00|10|1\n" // duplicada
          "5|15:00:00|17:00:00|10|1\n" // no autorizada
          "2|09:00:00|10:00:00|10|1\n" // horas distintas
          "3|11:00:00|13:00:00|15|x\n" // activo invalido
          "[NRC]\n"
          "15477|Programación II|B-204|1,3,5|1712345675|1\n"
          "15477|Duplicado|B-204|2|1700000019|1\n"        // codigo duplicado
          "12365|Bases de Datos|C-101|1,3|1712345675|1\n" // conflicto con 15477
          "20000|Redes|C-1|1,8|1700000019|1\n"            // dia invalido
          "20001|Redes|C-1|2|9999999999|1\n"              // docente inexistente
          "20002|Redes|C-1|2|1700000019|4\n"              // franja inexistente
          "[DESCONOCIDA]\n"
          "lo que sea\n");
  InterfazConsola s(a.ruta, sinEntrada, sinSalida);
  CHECK_EQ(s.getListaDocentes().getTamano(), 2);
  // E12: el catalogo completa las franjas 1-4; la franja 5 (15-17) del archivo se
  // conserva como historial (no se descarta) aunque ya no se asigne. 1, 5, 2, 3, 4.
  CHECK_EQ(s.getListaFranjas().getTamano(), 5);
  CHECK(s.consultarFranja(5) != nullptr);
  // U2: los NRC con datos de asignacion invalidos se conservan como DISPONIBLES
  // (no se pierde el codigo ni la materia); 20002 usa la franja 4 del catalogo.
  CHECK_EQ(s.getListaNRC().getTamano(), 5);
  CHECK(s.consultarNRC(12365)->estaDisponible());
  CHECK(s.consultarNRC(20000)->estaDisponible());
  CHECK(s.consultarNRC(20001)->estaDisponible());
  CHECK(!s.consultarNRC(20002)->estaDisponible());
  // U2: la marcacion historica de otro docente se conserva sin inventar horario.
  CHECK_EQ(s.getListaAsistencia().getTamano(), 2);
  CHECK(!s.consultarRegistro("1712345675", 15477, LUNES)->getEstado());
  CHECK(!s.consultarRegistro("1700000019", 15477, Fecha(13, 11, 2026))->tieneDatosDeHorario());
  CHECK(s.getAdvertenciasCarga().size() >= 18);
  // El docente omitido por correo invalido puede registrarse de nuevo
  // correctamente.
  CHECK(s.registrarDocente("0102030400", "Luis", "Paz", "Quito", "0991234569",
                           "L00400003")
            .exito);
  CHECK_EQ(s.consultarDocente("0102030400")->getEmail(),
           std::string("lpaz@espe.edu.ec"));
}

TEST(Persistencia_tolerancia_distinta_se_normaliza) {
  ArchivoTemporal a("tolerancia");
  a.escribir("[FRANJAS]\n2|09:00:00|11:00:00|25|1\n");
  InterfazConsola s(a.ruta, sinEntrada, sinSalida);
  CHECK_EQ(s.getListaFranjas().getTamano(), 4); // E12: catalogo de cuatro franjas
  CHECK_EQ(s.consultarFranja(2)->getToleranciaMinutos(), 10);
  CHECK_EQ(s.getAdvertenciasCarga().size(), static_cast<size_t>(1));
}

TEST(Persistencia_reinicio_borrando_el_archivo) {
  ArchivoTemporal a("reinicio");
  {
    InterfazConsola s(a.ruta, sinEntrada, sinSalida);
    escenario(s);
  }
  fs::remove(a.ruta);
  InterfazConsola s(a.ruta, sinEntrada, sinSalida);
  CHECK(s.getListaDocentes().estaVacia());
  CHECK(s.getListaNRC().estaVacia());
  s.cargarDatos(); // recargar un estado vacio es valido
  CHECK_EQ(s.getListaFranjas().getTamano(), 4); // E12: catalogo de cuatro franjas
  CHECK_EQ(s.getSiguienteCodigoNRC(), 32500);
}

// ---------------- Menus de consola (entrada simulada) ----------------
TEST(Consola_sesion_completa_con_reloj_fijo) {
  // U2: menu agrupado (1 registro y gestion, 2 marcaciones, 3 listados, 4 consultas).
  // Adaptada a E13, E15 y E17 (18/12/2026): el registro pide los seis datos en una
  // sola operacion con confirmacion, el aula se elige del catalogo (1 = G404) y la
  // marcacion ya no pide el NRC: muestra la clase habilitada y pide confirmacion.
  ArchivoTemporal a("consola1");
  std::istringstream entrada(
      "1\n"                                                         // registro y gestion
      "1\n1712345675\nJosé\nÑúñez Andrade\nQuito centro\n0991234567\n0001\ns\n" // registro completo
      "2\n1712345675\n\n\nQuito norte\n\n\n"                       // actualizar: Enter conserva
      "4\n1\nProgramación II\ns\n"                                  // generar NRC 32500
      "5\n1712345675\n32500\n1,3,5\n1\n1\ns\n"                    // asignar 07-09 en G404
      "0\n"
      "2\n1\n1712345675\ns\n" // marcar entrada
      "1\n1712345675\n"       // entrada duplicada: ya no hay clase habilitada
      "0\n"
      "4\n2\n09/11/2026\n0\n" // consultar fecha
      "3\n1\n0\n"             // listar docentes (recursivo)
      "0\n");
  std::ostringstream salida;
  InterfazConsola s(a.ruta, entrada, salida);
  s.setReloj([](Fecha &f, Tiempo &t) {
    f = Fecha(9, 11, 2026);
    t = Tiempo(6, 52, 30);
  });
  s.ejecutar();
  const std::string texto = salida.str();
  CHECK(texto.find("jnunez@espe.edu.ec") != std::string::npos);
  CHECK(texto.find("Programación II") != std::string::npos);
  CHECK(texto.find("Disponible") != std::string::npos);
  CHECK(texto.find("Clase habilitada: NRC 32500") != std::string::npos);
  CHECK(texto.find("Entrada registrada: 09/11/2026 06:52:30") != std::string::npos);
  CHECK(texto.find("ya registró su entrada") != std::string::npos);
  CHECK(texto.find("Solo entrada") != std::string::npos);
  CHECK(texto.find("Datos guardados") != std::string::npos);
  CHECK_EQ(s.getListaAsistencia().getTamano(), 1);
  InterfazConsola recargado(a.ruta, sinEntrada, sinSalida);
  CHECK_EQ(recargado.getListaAsistencia().getTamano(), 1);
  CHECK_EQ(recargado.consultarDocente("1712345675")->getApellidos(), std::string("Ñúñez Andrade"));
  CHECK_EQ(recargado.consultarDocente("1712345675")->getIdCarnet(), std::string("L00400001"));
  CHECK_EQ(recargado.consultarDocente("1712345675")->getDireccion(), std::string("Quito norte"));
  CHECK_EQ(recargado.consultarDocente("1712345675")->getTelefono(), std::string("0991234567"));
  CHECK_EQ(recargado.consultarNRC(32500)->getAula(), std::string("G404"));
  CHECK_EQ(recargado.getSiguienteCodigoNRC(), 32501);
}

TEST(Consola_entradas_invalidas_no_bloquean) {
  // Adaptada a E01, E02, E15 y E18 (18/12/2026): se agregan 01, 1.5 y 0001 como
  // opciones invalidas, el registro pide los seis datos y los mensajes cambiaron de
  // redaccion ("Opción incorrecta. Escriba un solo número...").
  ArchivoTemporal a("consola2");
  std::istringstream entrada(
      "abc\n99\n-1\n\n01\n1.5\n0001\n"                         // opciones invalidas
      "1\n1\n123\n1712345676\n1712345675\nJuan3\nJuan\nPérez\n" // cedulas invalidas y luego valida
      "ab\nQuito\n12ab\n0991234567\nL 1\n0001\ns\n"            // direccion, telefono y carne
      "0\n4\n1\n1712345675\n0\n" // consultar (hash)
      "1\n1\ncancelar\n"         // cancelar registro
      "3\n");                    // EOF a mitad: termina sin colgarse
  std::ostringstream salida;
  InterfazConsola s(a.ruta, entrada, salida);
  s.ejecutar();
  const std::string texto = salida.str();
  CHECK(texto.find("Opción incorrecta. Escriba un solo número del 0 al 4 o 9 para salir.") != std::string::npos);
  CHECK(texto.find("Cédula incorrecta") != std::string::npos);
  CHECK(texto.find("Use solo letras") != std::string::npos);
  CHECK(texto.find("Escriba una dirección de 3 a 120 caracteres") != std::string::npos);
  CHECK(texto.find("Teléfono incorrecto") != std::string::npos);
  CHECK(texto.find("Operación cancelada") != std::string::npos);
  CHECK(texto.find("Fin de la entrada") != std::string::npos);
  CHECK(texto.find("hash: posición") != std::string::npos);
  CHECK(s.consultarDocente("1712345675") != nullptr);
  if (!s.consultarDocente("1712345675")) return;
  CHECK_EQ(s.consultarDocente("1712345675")->getEmail(), std::string("jperez@espe.edu.ec"));
  CHECK_EQ(s.consultarDocente("1712345675")->getIdCarnet(), std::string("L00400001"));
  CHECK_EQ(s.consultarDocente("1712345675")->getDireccion(), std::string("Quito"));
  // Ninguna opcion invalida abrio un submenu por error: solo hay un docente.
  CHECK_EQ(s.getListaDocentes().getTamano(), 1);
}

TEST(Consola_docente_nuevo_puede_registrarse_al_marcar_y_eliminacion) {
  // Adaptada a E15 (18/12/2026): el registro ofrecido desde la marcacion usa el mismo
  // formulario completo (la cedula ya escrita no se vuelve a pedir) y confirmacion.
  ArchivoTemporal a("consola3");
  std::istringstream entrada("2\n1\n1700000019\ns\nAna\nMora\nQuito\n022345678\n0019\ns\n0\n" // no registrado -> registrar
                             "1\n3\n1700000019\ns\n0\n"            // eliminar (sin referencias)
                             "0\n");
  std::ostringstream salida;
  InterfazConsola s(a.ruta, entrada, salida);
  s.setReloj([](Fecha &f, Tiempo &t) { f = Fecha(9, 11, 2026); t = Tiempo(7, 0, 0); });
  s.ejecutar();
  CHECK(salida.str().find("Su cédula no está registrada") != std::string::npos);
  CHECK(salida.str().find("========== REGISTRAR DOCENTE ==========") != std::string::npos);
  CHECK(salida.str().find("amora@espe.edu.ec") != std::string::npos);
  CHECK(s.consultarDocente("1700000019") == nullptr);
}

TEST(Integracion_etapa3_validaciones_telefono_carnet_y_nrc) {
  ArchivoTemporal a("etapa3_int");
  InterfazConsola s(a.ruta, sinEntrada, sinSalida);
  s.registrarFranjaAutorizada(1);
  // Telefono convencional de 9 digitos (inicia en 0) y celular de 10 digitos
  // (inicia en 09)
  CHECK(s.registrarDocente(C1, "Ana", "Mora", "Quito centro", "022390756",
                           "L00401234")
            .exito);
  CHECK(s.registrarDocente(C2, "Luis", "Paz", "Quito norte", "0987654321",
                           "L00405678")
            .exito);
  // Telefono de 10 digitos que no inicia en 09 es rechazado
  CHECK(!s.registrarDocente(C3, "Rosa", "Vega", "Quito sur", "0223907560",
                            "L00409012")
             .exito);
  // Carnet sin prefijo L0040 o con menos/mas de 4 digitos es rechazado
  CHECK(!s.registrarDocente(C3, "Rosa", "Vega", "Quito sur", "0991234567",
                            "L001234")
             .exito);
  CHECK(!s.registrarDocente(C3, "Rosa", "Vega", "Quito sur", "0991234567",
                            "L0040123")
             .exito);
  CHECK(!s.registrarDocente(C3, "Rosa", "Vega", "Quito sur", "0991234567",
                            "L004012345")
             .exito);
  CHECK(
      !s.registrarDocente(C3, "Rosa", "Vega", "Quito sur", "0991234567", "1234")
           .exito);
  // Carnet duplicado es rechazado
  CHECK(!s.registrarDocente(C3, "Rosa", "Vega", "Quito sur", "0991234567",
                            "L00401234")
             .exito);
  // NRC de 4 o 6 digitos es rechazado; NRC de 5 digitos (10000..99999) es
  // aceptado
  CHECK(!AccesoPruebas::registrarNRC(s,9999, "Calculo", "A-101", {1, 3}, 1, C1).exito);
  CHECK(!AccesoPruebas::registrarNRC(s,100000, "Calculo", "A-101", {1, 3}, 1, C1).exito);
  CHECK(AccesoPruebas::registrarNRC(s,10000, "Calculo", "A-101", {1, 3}, 1, C1).exito);
  CHECK(AccesoPruebas::registrarNRC(s,99999, "Fisica", "A-102", {2, 4}, 1, C1).exito);
}

TEST(Consola_etapa3_carnet_L0040_actualizacion_nrc_y_cancelar) {
  // Adaptada a E13 y E15 (18/12/2026): telefono y carne se piden en el mismo registro
  // (antes se completaban despues con "Actualizar") y el aula sale del catalogo.
  // Se conservan todas las comprobaciones de rechazo, duplicado y cancelacion.
  ArchivoTemporal a("etapa3_con");
  std::istringstream entrada(
      "1\n"
      // Registrar C1: cedula de 11 digitos rechazada (no truncada); telefono de 10
      // digitos con 02 rechazado; carne 123 y 12345 rechazados; 1234 valido
      "1\n17123456750\n1712345675\nJuan\nPérez\nQuito centro\n0223456789\n022390756\n123\n12345\n1234\ns\n"
      // Registrar C2: carne duplicado 1234 rechazado, luego 5678
      "1\n1700000019\nAna\nMora\nQuito norte\n0987654321\n1234\n5678\ns\n"
      // Actualizar C1: Enter conserva telefono y carne
      "2\n1712345675\n\n\nNueva direccion 10\n\n\n"
      // Generar un NRC y asignarlo: rechaza 9999, 100000 y 01234
      "4\n1\nProgramación II\ns\n"
      "5\n1712345675\n9999\n100000\n01234\n32500\n1,3,5\n1\n1\ns\n"
      // Cancelar con CaNcElAr y cancelar (insensible a mayusculas/minusculas)
      "1\nCaNcElAr\n"
      "4\ncancelar\n"
      "0\n0\n");
  std::ostringstream salida;
  InterfazConsola s(a.ruta, entrada, salida);
  s.setReloj([](Fecha &f, Tiempo &t) { f = Fecha(9, 11, 2026); t = Tiempo(7, 0, 0); });
  s.ejecutar();
  const std::string texto = salida.str();
  CHECK(texto.find("L0040") != std::string::npos);
  CHECK(texto.find("ya pertenece al docente") != std::string::npos);
  CHECK(texto.find("5 dígitos") != std::string::npos);
  CHECK(texto.find("Operación cancelada") != std::string::npos);
  CHECK(s.consultarDocente(C1) != nullptr && s.consultarDocente(C2) != nullptr);
  if (!s.consultarDocente(C1) || !s.consultarDocente(C2)) return;
  CHECK_EQ(s.consultarDocente(C1)->getIdCarnet(), std::string("L00401234"));
  CHECK_EQ(s.consultarDocente(C1)->getTelefono(), std::string("022390756"));
  CHECK_EQ(s.consultarDocente(C1)->getDireccion(), std::string("Nueva direccion 10"));
  CHECK_EQ(s.consultarDocente(C2)->getIdCarnet(), std::string("L00405678"));
  CHECK(s.consultarNRC(32500) != nullptr);
  if (s.consultarNRC(32500)) CHECK(s.consultarNRC(32500)->getDocente() == s.consultarDocente(C1));
  CHECK_EQ(s.getSiguienteCodigoNRC(), 32501);   // la cancelacion no genero otro lote
}

// Adaptadas por E04 (aprobada el 18/12/2026): los limites son SILENCIOSOS. Antes estas
// pruebas exigian los avisos " Use solo digitos de 0-9" y " Tope: N" en pantalla; ahora
// se comprueba lo contrario (no aparece ningun aviso ni el caracter rechazado) y se
// mantienen todas las comprobaciones de rechazo, Backspace y cancelacion.
namespace {
bool sinAvisos(const std::string &eco) {
  return eco.find("Tope") == std::string::npos &&
         eco.find("[!]") == std::string::npos &&
         eco.find("Use solo") == std::string::npos &&
         eco.find('\a') == std::string::npos;
}
} // namespace

TEST(ConsolaInteractiva_D01_bloquea_letras_y_permite_cancelar) {
  std::string linea;
  // 1. Letras en campos numericos (cedula, telefono, carnet, NRC): no se ven, no
  //    hay aviso y la entrada sin cifras queda vacía.
  {
    std::ostringstream eco;
    CHECK(consola::procesarEntradaInteractiva("ABC\n", eco, linea, 10, true));
    CHECK_EQ(eco.str(), std::string("\n"));
    CHECK(sinAvisos(eco.str()));
    CHECK(!validacion::esCedulaEcuatoriana(linea));
    CHECK(!validacion::esTelefono(linea));
  }
  {
    std::ostringstream eco;
    CHECK(consola::procesarEntradaInteractiva("abc\n", eco, linea, 4, true));
    CHECK(eco.str().find("abc") == std::string::npos);
    CHECK(!validacion::esSufijoCarnet(linea));
  }
  {
    std::ostringstream eco;
    CHECK(consola::procesarEntradaInteractiva("xyz\n", eco, linea, 5, true));
    CHECK(eco.str().find("xyz") == std::string::npos);
    CHECK(!validacion::esCodigoNRC(linea));
  }
  // 2. Valores numericos validos: eco exacto y aceptacion por los validadores.
  {
    std::ostringstream eco;
    CHECK(consola::procesarEntradaInteractiva("1710034065\n", eco, linea, 10,
                                              true));
    CHECK_EQ(eco.str(), std::string("1710034065\n"));
    CHECK_EQ(linea, std::string("1710034065"));
    CHECK(validacion::esCedulaEcuatoriana(linea));
  }
  {
    std::ostringstream eco;
    CHECK(consola::procesarEntradaInteractiva("022390756\n", eco, linea, 10,
                                              true));
    CHECK_EQ(linea, std::string("022390756"));
    CHECK(validacion::esTelefono(linea));
  }
  {
    std::ostringstream eco;
    CHECK(consola::procesarEntradaInteractiva("1234\n", eco, linea, 4, true));
    CHECK_EQ(linea, std::string("1234"));
    CHECK(validacion::esSufijoCarnet(linea));
  }
  {
    std::ostringstream eco;
    CHECK(consola::procesarEntradaInteractiva("17896\n", eco, linea, 5, true));
    CHECK_EQ(linea, std::string("17896"));
    CHECK(validacion::esCodigoNRC(linea));
  }
  // 3. Cancelacion con "cancelar" y "CaNcElAr" en campos de digitos
  // (incluyendo sufijo carnet de max 4).
  {
    std::ostringstream eco;
    CHECK(consola::procesarEntradaInteractiva("cancelar\n", eco, linea, 10,
                                              true));
    CHECK_EQ(eco.str(), std::string("cancelar\n"));
    CHECK_EQ(linea, std::string("cancelar"));
  }
  {
    std::ostringstream eco;
    CHECK(
        consola::procesarEntradaInteractiva("CaNcElAr\n", eco, linea, 4, true));
    CHECK_EQ(eco.str(), std::string("CaNcElAr\n"));
    CHECK_EQ(linea, std::string("CaNcElAr"));
  }
}

TEST(
    ConsolaInteractiva_D02_ignora_letras_rechaza_exceso_y_recupera_con_backspace) {
  std::string linea;
  // Las letras no visibles ya no invalidan una cédula correcta.
  for (const char* teclas : {"XYZ1710034065\n","1710034065abc\n","1710abc034065\n"}) {
    std::ostringstream eco;
    CHECK(consola::procesarEntradaInteractiva(teclas, eco, linea, 10, true));
    CHECK_EQ(eco.str(), std::string("1710034065\n"));
    CHECK(sinAvisos(eco.str()));
    CHECK_EQ(linea, std::string("1710034065"));
    CHECK(validacion::esCedulaEcuatoriana(linea));
  }
  // 4. Exceso de longitud "171003406599": el digito 11 no aparece ni dispara aviso,
  //    pero la entrada tampoco se trunca en silencio: se pide corregirla.
  {
    std::ostringstream eco;
    CHECK(consola::procesarEntradaInteractiva("171003406599\n", eco, linea, 10,
                                              true));
    CHECK_EQ(eco.str(), std::string("1710034065\n"));
    CHECK(linea != "1710034065");
    CHECK(!validacion::esCedulaEcuatoriana(linea));
  }
  // 5. Backspace: borra un caracter visible. En cuanto se borra lo escrito despues
  //    del intento invalido, este se olvida y lo que se ve es lo que se acepta.
  {
    std::ostringstream eco;
    CHECK(consola::procesarEntradaInteractiva("1710034068\b5\n", eco, linea, 10,
                                              true));
    CHECK_EQ(linea, std::string("1710034065"));
    CHECK(validacion::esCedulaEcuatoriana(linea));
  }
  {
    std::ostringstream eco;
    CHECK(consola::procesarEntradaInteractiva("1710034065abc\b5\n", eco, linea,
                                              10, true));
    CHECK_EQ(linea, std::string("1710034065"));
    CHECK(validacion::esCedulaEcuatoriana(linea));
  }
  {
    std::ostringstream eco;
    CHECK(consola::procesarEntradaInteractiva("1710034065abc\b\b65\n", eco,
                                              linea, 10, true));
    CHECK_EQ(linea, std::string("1710034065"));
    CHECK(validacion::esCedulaEcuatoriana(linea));
  }
  {
    std::ostringstream eco;
    CHECK(consola::procesarEntradaInteractiva("XYZ\b1710034065\n", eco, linea,
                                              10, true));
    CHECK_EQ(linea, std::string("1710034065"));
    CHECK(validacion::esCedulaEcuatoriana(linea));
  }
  {
    std::ostringstream eco;
    CHECK(consola::procesarEntradaInteractiva("17\b\bcancelar\n", eco, linea,
                                              10, true));
    CHECK_EQ(linea, std::string("cancelar"));
  }
}

TEST(ConsolaInteractiva_limites_silenciosos_y_recuperacion_sin_perder_digitos) {
  std::string linea;
  // 1. Ni letras ni digitos de mas producen texto en pantalla.
  {
    std::ostringstream eco;
    CHECK(consola::procesarEntradaInteractiva("1710034065xyz\n", eco, linea, 10,
                                              true));
    CHECK_EQ(eco.str(), std::string("1710034065\n"));
    CHECK(validacion::esCedulaEcuatoriana(linea));
  }
  {
    std::ostringstream eco;
    CHECK(consola::procesarEntradaInteractiva("1710034065999\n", eco, linea, 10,
                                              true));
    CHECK_EQ(eco.str(), std::string("1710034065\n"));
    CHECK(!validacion::esCedulaEcuatoriana(linea));
  }
  // 2. Recuperacion: Backspace borra el ultimo digito visible y se reescribe.
  {
    std::ostringstream eco;
    CHECK(consola::procesarEntradaInteractiva("1710034065x\b5\n", eco, linea, 10,
                                              true));
    CHECK(sinAvisos(eco.str()));
    CHECK_EQ(linea, std::string("1710034065"));
    CHECK(validacion::esCedulaEcuatoriana(linea));
  }
  {
    std::ostringstream eco;
    CHECK(consola::procesarEntradaInteractiva("171003406599\b5\n", eco, linea,
                                              10, true));
    CHECK(sinAvisos(eco.str()));
    CHECK_EQ(linea, std::string("1710034065"));
    CHECK(validacion::esCedulaEcuatoriana(linea));
  }
  {
    std::ostringstream eco;
    CHECK(consola::procesarEntradaInteractiva("178961\n", eco, linea, 5, true));
    CHECK_EQ(eco.str(), std::string("17896\n"));
    CHECK(!validacion::esCodigoNRC(linea));
    std::ostringstream eco2;
    CHECK(consola::procesarEntradaInteractiva("178961\b6\n", eco2, linea, 5,
                                              true));
    CHECK_EQ(linea, std::string("17896"));
    CHECK(validacion::esCodigoNRC(linea));
  }
  {
    std::ostringstream eco;
    CHECK(consola::procesarEntradaInteractiva("0991234567x\b7\n", eco, linea, 10,
                                              true));
    CHECK_EQ(linea, std::string("0991234567"));
    CHECK(validacion::esTelefono(linea));
  }
  {
    std::ostringstream eco;
    CHECK(consola::procesarEntradaInteractiva("12345\n", eco, linea, 4, true));
    CHECK_EQ(eco.str(), std::string("1234\n"));
    CHECK(!validacion::esSufijoCarnet(linea));
    std::ostringstream eco2;
    CHECK(
        consola::procesarEntradaInteractiva("12345\b4\n", eco2, linea, 4, true));
    CHECK_EQ(linea, std::string("1234"));
    CHECK(validacion::esSufijoCarnet(linea));
  }
  // Retroceso corrige los dígitos visibles sin depender de las letras ignoradas.
  {
    std::ostringstream eco;
    CHECK(consola::procesarEntradaInteractiva("1710abc034065\b5\n", eco, linea,
                                              10, true));
    CHECK(validacion::esCedulaEcuatoriana(linea));
  }
  {
    std::ostringstream eco;
    CHECK(consola::procesarEntradaInteractiva(
        "1710abc034065\b\b\b\b\b\b034065\n", eco, linea, 10, true));
    CHECK_EQ(linea, std::string("1710034065"));
    CHECK(validacion::esCedulaEcuatoriana(linea));
  }
}

// U2: la prueba original leia el datos.txt REAL de la entrega (datos personales).
// Por regla del proyecto nunca se usa datos.txt real: se reemplaza por una copia
// FICTICIA con el formato de la primera unidad (version 1, sin [META]).
TEST(Persistencia_lee_copia_antigua_version_1_ficticia) {
  ArchivoTemporal a("v1_ficticio");
  a.escribir("# archivo de la primera unidad (ficticio)\n"
             "[DOCENTES]\n"
             "1712345675|Juan Carlos|Pérez Gómez|Quito centro|0991234567|L00400001|jcperez@espe.edu.ec|1\n"
             "1700000019|Ana Lucía|Mora Vega|Quito norte|022390756|L00400002|amora@espe.edu.ec|1\n"
             "[FRANJAS]\n"
             "1|07:00:00|09:00:00|10|1\n2|09:00:00|11:00:00|10|1\n"
             "3|11:00:00|13:00:00|10|1\n4|13:00:00|15:00:00|10|1\n"
             "[NRC]\n"
             "17896|Programación Orientada a Objetos|A-201|1,3,5|1712345675|2\n"
             "17897|Estructuras de Datos|B-202|1,3|1712345675|3\n"
             "17898|Matemática Discreta|C-301|2,4|1712345675|2\n"
             "17899|Física Aplicada|D-204|1,3|1700000019|2\n"
             "17901|Redes de Computadoras|H-205|2,4|1700000019|4\n"
             "[ASISTENCIAS]\n"
             "1712345675|17896|09/11/2026|08:55:00|10:55:00|1\n");
  InterfazConsola s(a.ruta, sinEntrada, sinSalida, true);
  s.setGuardadoAutomatico(false);
  CHECK(s.getAdvertenciasCarga().empty());
  CHECK_EQ(s.getListaDocentes().getTamano(), 2);
  CHECK_EQ(s.getListaNRC().getTamano(), 5);
  CHECK_EQ(s.getListaFranjas().getTamano(), 4);   // E12: el archivo trae 1-4 y no se agregan 5-7
  CHECK(!s.consultarNRC(17896)->estaDisponible());
  CHECK(!s.consultarNRC(17896)->getFechaAsignacion().has_value()); // desconocida: no se inventa
  const RegistroAsistencia *r = s.consultarRegistro("1712345675", 17896, LUNES);
  CHECK(r != nullptr);
  CHECK_EQ(r->franjaComoTexto(), std::string("09:00-11:00")); // copia tomada del NRC vigente del mismo docente
  CHECK_EQ(s.getSiguienteCodigoNRC(), 32500); // codigos antiguos < 32500: inicio seguro
  // Al guardar se escribe la version 3 y se vuelve a leer igual.
  CHECK(s.guardarDatos());
  CHECK(a.leer().find("version|3") != std::string::npos);
  InterfazConsola s2(a.ruta, sinEntrada, sinSalida);
  CHECK(s2.getAdvertenciasCarga().empty());
  CHECK_EQ(s2.getListaNRC().getTamano(), 5);
  CHECK_EQ(s2.consultarRegistro("1712345675", 17896, LUNES)->franjaComoTexto(), std::string("09:00-11:00"));
}


// U2: una llamada directa a la operacion UML asignarNRC no salta la regla de
// tres franjas por dia aunque se manipulen los datos del NRC.
TEST(U2_asignarNRC_directo_valida_regla_de_tres_franjas) {
  ArchivoTemporal a("directo");
  InterfazConsola s(a.ruta, sinEntrada, sinSalida);
  s.setReloj([](Fecha &f, Tiempo &t) { f = Fecha(2, 11, 2026); t = Tiempo(8, 0, 0); });
  AccesoPruebas::altaHeredada(s,C1, "Juan", "Pérez");
  // E10 (18/12/2026): "A1".."A4" ya no son materias validas (sin letras suficientes
  // como nombre); se usan materias con letras y numero final.
  CHECK(s.generarNRC({"Algebra 1", "Algebra 2", "Algebra 3", "Algebra 4"}).exito);
  CHECK(AccesoPruebas::asignarHeredado(s,C1, 32500, {1}, 1).exito);
  CHECK(AccesoPruebas::asignarHeredado(s,C1, 32501, {1}, 2).exito);
  CHECK(AccesoPruebas::asignarHeredado(s,C1, 32502, {1}, 3).exito);
  NRC *n = AccesoPruebas::buscarNRC(s, 32503);
  CHECK(n != nullptr);
  if (!n) return;
  n->setDiasClase({1});
  n->setFranjaHoraria(const_cast<FranjaHoraria *>(s.consultarFranja(4)));
  CHECK(!AccesoPruebas::asignar(s, C1, 32503));
  CHECK(n->getDocente() == nullptr);
  CHECK(AccesoPruebas::conflicto(s, C1, 32503));
}

TEST(Teclado_numerico_sin_letras_visibles_ni_errores_residuales) {
  for (const char* dato : {"1","5","1246","32500","1700000027","0991345667"}) {
    const std::string numero(dato);
    for (const std::string letra : {"a","C","s","ñ","X","ca","sal"," "}) {
      for (size_t pos : {size_t(0), numero.size()/2, numero.size()}) {
        std::string linea;
        std::ostringstream eco;
        CHECK(consola::procesarEntradaInteractiva(numero.substr(0,pos)+letra+numero.substr(pos)+"\n",
                                                  eco,linea,numero.size(),consola::CAMPO_DIGITOS));
        CHECK_EQ(eco.str(),numero+"\n");
        CHECK_EQ(linea,numero);
      }
    }
  }
  CHECK(validacion::esTelefono("0991345667"));
  CHECK(validacion::esCedulaEcuatoriana("1700000027"));
}

TEST(Teclado_retroceso_comandos_y_correccion_numerica) {
  for (const char* teclas : {"c\b1\n","s\b1\n","sa\b\b1\n","s\bca\b\b1\n","x1\b1s\n","c1\b1\n"}) {
    std::string linea;
    std::ostringstream eco;
    CHECK(consola::procesarEntradaInteractiva(teclas,eco,linea,1,consola::CAMPO_DIGITOS));
    CHECK_EQ(linea,std::string("1"));
    CHECK(eco.str().find_first_of("acsx") == std::string::npos);
  }
  for (const char* orden : {"CaNcElAr","SALIR"}) {
    std::string linea;
    std::ostringstream eco;
    CHECK(consola::procesarEntradaInteractiva(std::string("1\b")+orden+"\n",eco,linea,1,consola::CAMPO_DIGITOS));
    CHECK_EQ(linea,std::string(orden));
  }
}
