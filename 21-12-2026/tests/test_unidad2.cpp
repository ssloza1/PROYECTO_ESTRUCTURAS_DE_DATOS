/***********************************************************************
 * Module:  test_unidad2.cpp
 * Purpose: Pruebas de la segunda unidad: flujo generar/asignar/liberar,
 *          regla de tres franjas por dia, prueba de aceptacion de
 *          Fernando Solis, historial, calendario de Ecuador, hash, Merge
 *          Sort, busqueda binaria, arbol B+ y Dijkstra.
 *          Todos los datos son FICTICIOS y se escriben en archivos
 *          temporales que se borran al terminar (nunca datos.txt real).
 ***********************************************************************/

#include "mini_test.h"
#include "acceso_pruebas.h"

#include "../src/Fecha.h"
#include "../src/InterfazConsola.h"
#include "../src/MapaRutas.h"
#include "../src/Ordenamiento.h"
#include "../src/Validaciones.h"

#include <filesystem>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;

namespace
{
   using T = InterfazConsola::TipoMarcacion;
   // Cedulas ficticias con digito verificador valido.
   const std::string SOLIS = "1700000027";
   const std::string OTRO = "1700000035";
   const std::string TERCERO = "1700000043";
   const Fecha LUN(9, 11, 2026), MAR(10, 11, 2026), MIE(11, 11, 2026), JUE(12, 11, 2026), VIE(13, 11, 2026);

   std::istringstream sinEntrada;
   std::ostringstream sinSalida;

   std::string rutaTemporal(const std::string& nombre)
   {
      const fs::path dir = fs::temp_directory_path() / ("asistencia_u2_pruebas_" + mini_test::sufijoEjecucion());
      std::error_code ec;
      fs::create_directories(dir, ec);
      const std::string r = (dir / (nombre + ".txt")).string();
      fs::remove(r, ec);
      fs::remove(r + ".tmp", ec);
      return r;
   }

   class Temporal
   {
   public:
      std::string ruta;
      explicit Temporal(const std::string& n) : ruta(rutaTemporal(n)) {}
      ~Temporal() { std::error_code ec; fs::remove(ruta, ec); fs::remove(ruta + ".tmp", ec); }
      void escribir(const std::string& c) const { std::ofstream(ruta, std::ios::binary) << c; }
      std::string leer() const { std::ifstream f(ruta, std::ios::binary); std::stringstream ss; ss << f.rdbuf(); return ss.str(); }
   };

   void relojFijo(InterfazConsola& s, const Fecha& f, const Tiempo& t)
   {
      s.setReloj([f, t](Fecha& ff, Tiempo& tt) { ff = f; tt = t; });
   }

   // Estado de aceptacion: Solis con 32501..32504 asignados y 32500 disponible.
   void prepararSolis(InterfazConsola& s)
   {
      relojFijo(s, Fecha(2, 11, 2026), Tiempo(8, 0, 0));
      CHECK(AccesoPruebas::altaHeredada(s,SOLIS, "Fernando", "Solís").exito);
      std::vector<int> codigos;
      CHECK(s.generarNRC({ "Matemáticas", "Estructura de Datos", "Estructura de Datos", "POO",
                           "Fundamentos de Programación" }, &codigos).exito);
      CHECK_EQ(codigos.size(), static_cast<size_t>(5));
      CHECK_EQ(codigos[0], 32500);
      CHECK_EQ(codigos[4], 32504);
      CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32501, { 1, 3, 5 }, 2, "A-101").exito);   // 09:00-11:00
      CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32502, { 1, 3, 5 }, 1, "A-102").exito);   // 07:00-09:00
      CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32503, { 1, 2, 3, 4 }, 3, "A-103").exito);// 11:00-13:00
      CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32504, { 5 }, 3, "A-104").exito);         // 11:00-13:00
   }

   void verificarTotalesSolis(const InterfazConsola& s)
   {
      CHECK_EQ(s.franjasDelDocenteEnDia(SOLIS, 1), 3);
      CHECK_EQ(s.franjasDelDocenteEnDia(SOLIS, 2), 1);
      CHECK_EQ(s.franjasDelDocenteEnDia(SOLIS, 3), 3);
      CHECK_EQ(s.franjasDelDocenteEnDia(SOLIS, 4), 1);
      CHECK_EQ(s.franjasDelDocenteEnDia(SOLIS, 5), 3);
      CHECK_EQ(s.nrcDeDocente(SOLIS).size(), static_cast<size_t>(4));
      CHECK(s.consultarNRC(32500)->estaDisponible());
   }

   std::string crearBaseSolis(void)
   {
      const std::string base = rutaTemporal("base_solis");
      InterfazConsola s(base, sinEntrada, sinSalida);
      prepararSolis(s);
      CHECK(AccesoPruebas::altaHeredada(s,OTRO, "Diana", "Cárdenas").exito);
      return base;
   }
}

// =================== Prueba obligatoria de aceptacion ===================

TEST(U2_Aceptacion_Solis_cuatro_NRC_totales_y_reinicio)
{
   Temporal a("aceptacion");
   {
      InterfazConsola s(a.ruta, sinEntrada, sinSalida);
      prepararSolis(s);
      verificarTotalesSolis(s);
   }
   InterfazConsola r(a.ruta, sinEntrada, sinSalida);   // reinicio
   CHECK(r.getAdvertenciasCarga().empty());
   verificarTotalesSolis(r);
   CHECK_EQ(r.getSiguienteCodigoNRC(), 32505);
   std::vector<int> cod;
   CHECK(r.generarNRC({ "Redes" }, &cod).exito);
   CHECK_EQ(cod[0], 32505);
}

TEST(U2_Aceptacion_casos_independientes_desde_copia)
{
   const std::string base = crearBaseSolis();
   {  // 1. Lunes 13-15 -> cuarta franja
      Temporal t("caso1"); fs::copy_file(base, t.ruta, fs::copy_options::overwrite_existing);
      InterfazConsola s(t.ruta, sinEntrada, sinSalida);
      auto r = AccesoPruebas::asignarHeredado(s,SOLIS, 32500, { 1 }, 4);
      CHECK(!r.exito);
      CHECK(r.mensaje.find("Fernando Solís ya tiene tres franjas el Lunes") != std::string::npos);
      CHECK(s.consultarNRC(32500)->estaDisponible());
   }
   {  // 2. Martes 07-09 -> aceptado aunque sea el quinto NRC semanal
      Temporal t("caso2"); fs::copy_file(base, t.ruta, fs::copy_options::overwrite_existing);
      InterfazConsola s(t.ruta, sinEntrada, sinSalida);
      CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32500, { 2 }, 1).exito);
      CHECK_EQ(s.nrcDeDocente(SOLIS).size(), static_cast<size_t>(5));
      CHECK_EQ(s.franjasDelDocenteEnDia(SOLIS, 2), 2);
   }
   {  // 3. Martes 11-13 -> cruce con POO
      Temporal t("caso3"); fs::copy_file(base, t.ruta, fs::copy_options::overwrite_existing);
      InterfazConsola s(t.ruta, sinEntrada, sinSalida);
      auto r = AccesoPruebas::asignarHeredado(s,SOLIS, 32500, { 2 }, 3);
      CHECK(!r.exito);
      CHECK(r.mensaje.find("32503") != std::string::npos);
      CHECK(r.mensaje.find("POO") != std::string::npos);
   }
   {  // 4. Martes y lunes 13-15 -> rechazo completo, el martes no se guarda
      Temporal t("caso4"); fs::copy_file(base, t.ruta, fs::copy_options::overwrite_existing);
      InterfazConsola s(t.ruta, sinEntrada, sinSalida);
      CHECK(!AccesoPruebas::asignarHeredado(s,SOLIS, 32500, { 2, 1 }, 4).exito);
      CHECK_EQ(s.franjasDelDocenteEnDia(SOLIS, 2), 1);
      CHECK(s.consultarNRC(32500)->estaDisponible());
      CHECK(s.consultarNRC(32500)->getDiasClase().empty());
      InterfazConsola r(t.ruta, sinEntrada, sinSalida);
      CHECK(r.consultarNRC(32500)->estaDisponible());
   }
   {  // 5. 32501 a otro docente mientras esta ocupado -> rechazo
      Temporal t("caso5"); fs::copy_file(base, t.ruta, fs::copy_options::overwrite_existing);
      InterfazConsola s(t.ruta, sinEntrada, sinSalida);
      auto r = AccesoPruebas::asignarHeredado(s,OTRO, 32501, { 2 }, 1);
      CHECK(!r.exito);
      CHECK(r.mensaje.find("ocupado") != std::string::npos);
      CHECK(s.consultarNRC(32501)->getDocente() == s.consultarDocente(SOLIS));
   }
   {  // 6. Otro docente en la misma franja con 32500 y aula libre -> aceptado
      Temporal t("caso6"); fs::copy_file(base, t.ruta, fs::copy_options::overwrite_existing);
      InterfazConsola s(t.ruta, sinEntrada, sinSalida);
      CHECK(!AccesoPruebas::asignarHeredado(s,OTRO, 32500, { 1 }, 2, "A-101").exito);   // aula ocupada por 32501
      CHECK(AccesoPruebas::asignarHeredado(s,OTRO, 32500, { 1 }, 2, "B-201").exito);    // aula libre
   }
   {  // 7. Marcar con Solis, liberar 32501, asignarlo a otro y reiniciar
      Temporal t("caso7"); fs::copy_file(base, t.ruta, fs::copy_options::overwrite_existing);
      {
         InterfazConsola s(t.ruta, sinEntrada, sinSalida);
         relojFijo(s, Fecha(2, 11, 2026), Tiempo(8, 0, 0));   // la nueva asignacion empieza antes del martes 10/11
         CHECK(s.registrarMarcacion(SOLIS, 32501, T::ENTRADA, LUN, Tiempo(8, 55, 0)).exito);
         CHECK(s.registrarMarcacion(SOLIS, 32501, T::SALIDA, LUN, Tiempo(10, 55, 0)).exito);
         CHECK(s.liberarNRC(SOLIS, 32501).exito);
         CHECK(!s.registrarMarcacion(SOLIS, 32501, T::ENTRADA, MIE, Tiempo(9, 0, 0)).exito); // ya no es suyo
         CHECK(AccesoPruebas::asignarHeredado(s,OTRO, 32501, { 2, 4 }, 4, "C-1").exito);               // otro horario
         // E12 (18/12/2026): antes se usaba la franja 5 (15-17); solo se asignan 1-4, se usa 13-15.
      }
      InterfazConsola r(t.ruta, sinEntrada, sinSalida);
      CHECK(r.getAdvertenciasCarga().empty());
      const RegistroAsistencia* reg = r.consultarRegistro(SOLIS, 32501, LUN);
      CHECK(reg != nullptr);
      CHECK(reg->getDocente() == r.consultarDocente(SOLIS));
      CHECK_EQ(reg->franjaComoTexto(), std::string("09:00-11:00"));   // horario original
      CHECK_EQ(reg->getAula(), std::string("A-101"));
      CHECK_EQ(r.contarAsistenciasDocente(SOLIS), 1);
      CHECK_EQ(r.contarAsistenciasDocente(OTRO), 0);
      CHECK(r.consultarRegistro(OTRO, 32501, LUN) == nullptr);
      CHECK(r.consultarNRC(32501)->getDocente() == r.consultarDocente(OTRO));
      // El nuevo docente marca su propia clase sin mezclarse con la de Solis.
      CHECK(r.registrarMarcacion(OTRO, 32501, T::ENTRADA, MAR, Tiempo(13, 0, 0)).exito);
      const RegistroAsistencia* nuevo = r.consultarRegistro(OTRO, 32501, MAR);
      CHECK(nuevo != nullptr);
      if (nuevo) CHECK_EQ(nuevo->franjaComoTexto(), std::string("13:00-15:00"));
   }
   std::error_code ec; fs::remove(base, ec);
}

TEST(U2_reasignarNRC_no_salta_controles)
{
   Temporal a("reasignar");
   InterfazConsola s(a.ruta, sinEntrada, sinSalida);
   prepararSolis(s);
   CHECK(AccesoPruebas::altaHeredada(s,OTRO, "Diana", "Cárdenas").exito);
   CHECK(AccesoPruebas::asignarHeredado(s,OTRO, 32500, { 1 }, 4).exito);    // lunes 13-15 para OTRO
   auto r = s.reasignarNRC(32500, SOLIS);                      // seria la cuarta franja del lunes
   CHECK(!r.exito);
   CHECK(r.mensaje.find("tres franjas") != std::string::npos);
   CHECK(s.consultarNRC(32500)->getDocente() == s.consultarDocente(OTRO));   // se restauro
   CHECK_EQ(s.consultarNRC(32500)->diasComoTexto(), std::string("Lun"));
   CHECK(!s.reasignarNRC(32499, SOLIS).exito);
}

// =================== Registro de docente ===================

TEST(U2_registro_minimo_docente_sin_carga_y_duplicados)
{
   Temporal a("registro");
   InterfazConsola s(a.ruta, sinEntrada, sinSalida);
   auto r = AccesoPruebas::altaHeredada(s,"0102030400", "María José", "Ñúñez Andrade");
   CHECK(r.exito);
   const Docente* d = s.consultarDocente("0102030400");
   CHECK(d != nullptr);
   CHECK_EQ(d->getCedula(), std::string("0102030400"));      // ceros iniciales conservados
   // E08 (18/12/2026): inicial del primer nombre + primer apellido (antes mjnunez).
   CHECK_EQ(d->getEmail(), std::string("mnunez@espe.edu.ec"));
   CHECK(d->getDireccion().empty() && d->getTelefono().empty() && d->getIdCarnet().empty());
   CHECK(s.nrcDeDocente("0102030400").empty());
   CHECK_EQ(s.docentesOrdenados(true).size(), static_cast<size_t>(1));      // listado incluye sin carga
   CHECK(!AccesoPruebas::altaHeredada(s,"0102030400", "Otro", "Nombre").exito);        // cedula duplicada
   CHECK(!AccesoPruebas::altaHeredada(s,"0102030401", "Otro", "Nombre").exito);        // cedula invalida
   CHECK(!AccesoPruebas::altaHeredada(s,SOLIS, "Fer3", "Solís").exito);                // nombre invalido
   // Completar datos luego, validandolos.
   CHECK(!s.actualizarDocente("0102030400", "María José", "Ñúñez Andrade", "Q", "", "").exito);
   CHECK(s.actualizarDocente("0102030400", "María José", "Ñúñez Andrade", "Quito centro", "0991234567", "L00400009").exito);
   InterfazConsola r2(a.ruta, sinEntrada, sinSalida);
   CHECK(r2.getAdvertenciasCarga().empty());
   CHECK_EQ(r2.consultarDocente("0102030400")->getIdCarnet(), std::string("L00400009"));
}

TEST(U2_homonimos_se_distinguen_por_cedula)
{
   Temporal a("homonimos");
   InterfazConsola s(a.ruta, sinEntrada, sinSalida);
   relojFijo(s, Fecha(2, 11, 2026), Tiempo(8, 0, 0));
   CHECK(AccesoPruebas::altaHeredada(s,OTRO, "Fernando", "Solís").exito);
   CHECK(AccesoPruebas::altaHeredada(s,SOLIS, "Fernando", "Solís").exito);
   CHECK_EQ(s.consultarDocente(OTRO)->getEmail(), std::string("fsolis@espe.edu.ec"));
   CHECK_EQ(s.consultarDocente(SOLIS)->getEmail(), std::string("fsolis1@espe.edu.ec"));
   const auto orden = s.docentesOrdenados(true);
   CHECK_EQ(orden[0]->getCedula(), SOLIS);     // desempate por cedula (1700000027 < 1700000035)
   CHECK_EQ(orden[1]->getCedula(), OTRO);
   CHECK(s.generarNRC({ "POO", "POO" }).exito);
   CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32500, { 1 }, 1).exito);
   CHECK(s.consultarDocente(OTRO)->getCedula() != s.consultarNRC(32500)->getDocente()->getCedula());
   CHECK(s.nrcDeDocente(OTRO).empty());
}

// =================== Generacion de NRC ===================

TEST(U2_generar_NRC_validaciones_y_todo_o_nada)
{
   Temporal a("generar");
   InterfazConsola s(a.ruta, sinEntrada, sinSalida);
   CHECK_EQ(s.getSiguienteCodigoNRC(), 32500);
   CHECK(!s.generarNRC({}).exito);                               // cantidad 0
   CHECK(!s.generarNRC({ "Redes", "R;" }).exito);                // una invalida -> ninguno
   CHECK(s.getListaNRC().estaVacia());
   CHECK_EQ(s.getSiguienteCodigoNRC(), 32500);
   std::vector<int> c;
   CHECK(s.generarNRC({ "Redes", "Redes" }, &c).exito);         // materias repetidas admitidas
   CHECK_EQ(c[0], 32500); CHECK_EQ(c[1], 32501);
   CHECK(s.consultarNRC(32500)->estaDisponible());
   CHECK(s.consultarNRC(32500)->getAula().empty());
   CHECK(s.consultarNRC(32500)->getDiasClase().empty());
   CHECK(s.consultarNRC(32500)->getFranjaHoraria() == nullptr);
   CHECK(a.leer().find("siguienteNRC|32502") != std::string::npos);   // contador persistente
}

TEST(U2_agotamiento_de_codigos_y_inicio_seguro_al_importar)
{
   Temporal a("agotamiento");
   a.escribir("[META]\nversion|2\nsiguienteNRC|99998\n");
   {
      InterfazConsola s(a.ruta, sinEntrada, sinSalida);
      CHECK_EQ(s.codigosNRCDisponibles(), 2);
      // E10 (18/12/2026): "A1" ya no es una materia valida; se usan nombres con letras.
      auto r = s.generarNRC({ "Algebra 1", "Algebra 2", "Algebra 3" });
      CHECK(!r.exito);
      CHECK(r.mensaje.find("Solo quedan 2") != std::string::npos);
      CHECK(s.getListaNRC().estaVacia());
      CHECK(s.generarNRC({ "Algebra 1", "Algebra 2" }).exito);
      CHECK(s.consultarNRC(99999) != nullptr);
      auto r2 = s.generarNRC({ "Algebra 3" });
      CHECK(!r2.exito);
      CHECK(r2.mensaje.find("seis cifras") != std::string::npos);
      CHECK_EQ(s.codigosNRCDisponibles(), 0);
   }
   // Importacion: respeta el mayor codigo existente y el contador guardado.
   Temporal b("importar");
   b.escribir("[META]\nsiguienteNRC|32510\n[NRC]\n40000|Historia|-||-|-|-\n17000|Antigua||||-\n");
   InterfazConsola s2(b.ruta, sinEntrada, sinSalida);
   CHECK_EQ(s2.getSiguienteCodigoNRC(), 40001);
   Temporal c("importar2");
   c.escribir("[META]\nsiguienteNRC|32510\n[NRC]\n32505|Historia|||-|-|-\n");
   InterfazConsola s3(c.ruta, sinEntrada, sinSalida);
   CHECK_EQ(s3.getSiguienteCodigoNRC(), 32510);
}

TEST(U2_liberar_NRC_conserva_codigo_materia_y_contador)
{
   Temporal a("liberar");
   InterfazConsola s(a.ruta, sinEntrada, sinSalida);
   prepararSolis(s);
   CHECK(!s.liberarNRC(SOLIS, 32500).exito);              // no esta asignado a Solis
   CHECK(!s.liberarNRC(OTRO, 32501).exito);               // docente inexistente
   CHECK(s.liberarNRC(SOLIS, 32503).exito);
   CHECK(s.consultarNRC(32503)->estaDisponible());
   CHECK_EQ(s.consultarNRC(32503)->getNombreMateria(), std::string("POO"));
   CHECK_EQ(s.franjasDelDocenteEnDia(SOLIS, 2), 0);       // se libero el martes
   CHECK_EQ(s.getSiguienteCodigoNRC(), 32505);            // no altera el contador
   CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32503, { 2 }, 3).exito);   // mismo codigo, misma materia
}

TEST(U2_asignacion_rechazos_basicos)
{
   Temporal a("rechazos");
   InterfazConsola s(a.ruta, sinEntrada, sinSalida);
   CHECK(AccesoPruebas::altaHeredada(s,SOLIS, "Fernando", "Solís").exito);
   auto r0 = AccesoPruebas::asignarHeredado(s,SOLIS, 32500, { 1 }, 1);           // no hay ningun NRC
   CHECK(!r0.exito);
   CHECK(r0.mensaje.find("No existe el NRC") != std::string::npos);
   CHECK(s.generarNRC({ "POO" }).exito);
   CHECK(!AccesoPruebas::asignarHeredado(s,SOLIS, 32599, { 1 }, 1).exito);       // codigo inventado
   CHECK(!AccesoPruebas::asignarHeredado(s,SOLIS, 32500, { 1, 1 }, 1).exito);    // dias repetidos
   CHECK(!AccesoPruebas::asignarHeredado(s,SOLIS, 32500, {}, 1).exito);          // sin dias
   CHECK(!AccesoPruebas::asignarHeredado(s,SOLIS, 32500, { 6 }, 1).exito);       // sabado
   CHECK(!AccesoPruebas::asignarHeredado(s,SOLIS, 32500, { 1 }, 8).exito);       // franja inexistente
   CHECK(!AccesoPruebas::asignarHeredado(s,SOLIS, 32500, { 1 }, 1, "A;1").exito);// aula invalida
   CHECK(!AccesoPruebas::asignarHeredado(s,OTRO, 32500, { 1 }, 1).exito);        // docente inexistente
   // E12 (18/12/2026): la franja 7 ya no se administra; se desactiva la 4 y se comprueba
   // ademas que la 7 se rechaza por no ser asignable.
   CHECK(!s.cambiarEstadoFranja(7, false).exito);
   CHECK(!AccesoPruebas::asignarHeredado(s,SOLIS, 32500, { 1 }, 7).exito);       // franja no asignable
   CHECK(s.cambiarEstadoFranja(4, false).exito);
   CHECK(!AccesoPruebas::asignarHeredado(s,SOLIS, 32500, { 1 }, 4).exito);       // franja inactiva
   CHECK(s.cambiarEstadoFranja(4, true).exito);
   CHECK(s.cambiarEstadoDocente(SOLIS, false).exito);
   auto r = AccesoPruebas::asignarHeredado(s,SOLIS, 32500, { 1 }, 1);
   CHECK(!r.exito);
   CHECK(r.mensaje.find("inactivo") != std::string::npos);
   CHECK(s.consultarNRC(32500)->estaDisponible());
   CHECK(s.consultarNRC(32500)->getDiasClase().empty());
   // Intervalos consecutivos son validos y la misma materia en dos NRC tambien.
   CHECK(s.cambiarEstadoDocente(SOLIS, true).exito);
   CHECK(s.generarNRC({ "POO" }).exito);
   CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32500, { 1 }, 1).exito);
   CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32501, { 1 }, 2).exito);
}

TEST(U2_consola_asignacion_y_generacion_con_cancelacion)
{
   // Adaptada a E09, E12, E13, E16 y E18 (18/12/2026): la franja se elige entre 1 y 4
   // mostrando su estado (si esta ocupada se vuelve a pedir en lugar de fallar al
   // final), el aula sale del menu del catalogo y 0 cancela sin cambios.
   Temporal a("consola_asig");
   std::istringstream entrada(
      "1\n"
      "5\n1700000027\n"                                  // sin NRC: explica como generarlos
      "4\n2\nPOO\nRedes\nn\n"                            // generar: se cancela en el resumen
      "4\n2\nPOO\nRedes\ns\n"                            // generar 32500 y 32501
      "5\n1700000027\n12345\n32500\n1,1\n1,3\n8\n2\n1\nn\n" // codigo inexistente, dias repetidos, franja 8, no confirma
      "5\n1700000027\n32500\n1,3\n2\n1\ns\n"          // asigna en G404
      "5\n1700000027\n32500\n32501\n1\n2\n0\n"        // ocupado; lunes 09-11 ocupado -> vuelve
      "0\n0\n");
   std::ostringstream salida;
   InterfazConsola s(a.ruta, entrada, salida);
   relojFijo(s, Fecha(2, 11, 2026), Tiempo(8, 0, 0));
   CHECK(AccesoPruebas::altaHeredada(s,SOLIS, "Fernando", "Solís").exito);
   s.ejecutar();
   const std::string t = salida.str();
   CHECK(t.find("Aún no hay NRC. Puede crearlos") != std::string::npos);
   CHECK(t.find("No se generó ningún NRC") != std::string::npos);
   CHECK(t.find("El NRC 12345 no existe") != std::string::npos);
   CHECK(t.find("Día repetido") != std::string::npos);
   CHECK(t.find("Opción incorrecta. Escriba un solo número del 0 al 4") != std::string::npos);
   CHECK(t.find("el NRC sigue disponible") != std::string::npos);
   CHECK(t.find("está ocupado por Fernando Solís. Elija uno disponible") != std::string::npos);
   CHECK(t.find("Ocupada el Lunes por el NRC 32500") != std::string::npos);
   CHECK(t.find("Operación cancelada. No se guardaron cambios") != std::string::npos);
   CHECK(s.consultarNRC(32500)->getDocente() == s.consultarDocente(SOLIS));
   CHECK_EQ(s.consultarNRC(32500)->getAula(), std::string("G404"));
   CHECK(s.consultarNRC(32501)->estaDisponible());
   CHECK_EQ(s.getSiguienteCodigoNRC(), 32502);   // el lote cancelado no consumio codigos
}

// =================== Calendario ===================

TEST(U2_calendario_feriados_1_enero_a_3_marzo_2026)
{
   Fecha::restablecerCalendarioIntegrado();
   std::vector<std::string> nombres, originales;
   const auto f = Fecha::feriadosEntre(Fecha(1, 1, 2026), Fecha(3, 3, 2026), &nombres, &originales);
   CHECK_EQ(f.size(), static_cast<size_t>(4));
   CHECK(f[0] == Fecha(1, 1, 2026));
   CHECK(f[1] == Fecha(2, 1, 2026));
   CHECK(f[2] == Fecha(16, 2, 2026));
   CHECK(f[3] == Fecha(17, 2, 2026));
   CHECK(nombres[2].find("Carnaval") != std::string::npos);
   for (const Fecha& x : f) CHECK(!x.esFinDeSemana());          // no lista fines de semana comunes
   CHECK(Fecha::aniosSinCobertura(Fecha(1, 1, 2026), Fecha(3, 3, 2026)).empty());
}

TEST(U2_calendario_traslados_cambio_de_anio_y_cobertura)
{
   Fecha::restablecerCalendarioIntegrado();
   std::string nombre, original;
   CHECK(Fecha(25, 5, 2026).esFeriado(&nombre, &original));
   CHECK_EQ(original, std::string("24/05/2026"));                 // domingo trasladado a lunes
   CHECK(!Fecha(24, 5, 2026).esFeriado());
   CHECK(Fecha(9, 8, 2027).esFeriado(&nombre, &original));
   CHECK_EQ(original, std::string("10/08/2027"));
   const auto cruce = Fecha::feriadosEntre(Fecha(20, 12, 2026), Fecha(10, 1, 2027));
   CHECK_EQ(cruce.size(), static_cast<size_t>(2));
   CHECK(cruce[0] == Fecha(25, 12, 2026));
   CHECK(cruce[1] == Fecha(1, 1, 2027));
   CHECK(Fecha::feriadosEntre(Fecha(10, 1, 2027), Fecha(20, 12, 2026)).empty());
   // Fechas moviles coherentes con el domingo de Pascua.
   CHECK(Fecha::domingoPascua(2026) == Fecha(5, 4, 2026));
   CHECK(Fecha::domingoPascua(2027) == Fecha(28, 3, 2027));
   // Auditoria: 2028-2030 (programados) tambien coinciden con el computo de Pascua.
   for (int anio = 2028; anio <= 2030; ++anio)
   {
      const int pascua = Fecha::domingoPascua(anio).diasDesdeEpoca();
      int viernesSanto = 0, carnaval = 0;
      for (const Fecha& f : Fecha::feriadosEntre(Fecha(1, 1, anio), Fecha(31, 12, anio)))
      {
         if (f.diasDesdeEpoca() == pascua - 2) ++viernesSanto;
         if (f.diasDesdeEpoca() == pascua - 48 || f.diasDesdeEpoca() == pascua - 47) ++carnaval;
      }
      CHECK_EQ(viernesSanto, 1);
      CHECK_EQ(carnaval, 2);
      CHECK_EQ(Fecha::estadoCobertura(anio), std::string("programado"));
   }
   CHECK(Fecha(29, 2, 2028).esFeriado());                          // Carnaval en anio bisiesto
   CHECK_EQ(Fecha::estadoCobertura(2026), std::string("verificado"));
   CHECK(Fecha(3, 4, 2026).esFeriado() && Fecha(26, 3, 2027).esFeriado());
   CHECK(Fecha(8, 2, 2027).esFeriado() && Fecha(9, 2, 2027).esFeriado());
   // Sin cobertura: no se certifica como laborable.
   CHECK(!Fecha::anioCubierto(2031));
   CHECK(!Fecha(6, 3, 2031).esLaborable());
   CHECK(Fecha(6, 3, 2031).motivoNoLaborable().find("No hay calendario") != std::string::npos);
   CHECK_EQ(Fecha::aniosSinCobertura(Fecha(1, 12, 2030), Fecha(1, 2, 2032)).size(), static_cast<size_t>(2));
   CHECK(Fecha::aniosSinCobertura(Fecha(1, 12, 2027), Fecha(1, 2, 2029)).empty());
   // Dia habil posterior y fechas invalidas.
   CHECK(*Fecha(29, 4, 2026).siguienteDiaHabil() == Fecha(4, 5, 2026));
   CHECK(!Fecha(30, 12, 2027).siguienteDiaHabil().has_value() || *Fecha(30, 12, 2027).siguienteDiaHabil() == Fecha(31, 12, 2027));
   CHECK(!Fecha::desdeTexto("29/02/2026").has_value());
   CHECK(!Fecha::desdeTexto("31/04/2026").has_value());
   CHECK(Fecha::desdeTexto("29/02/2028").has_value());
   CHECK(Fecha(14, 11, 2026).esFinDeSemana() && !Fecha(14, 11, 2026).esLaborable());
   CHECK(Fecha(10, 11, 2026).esLaborable());
}

TEST(U2_calendario_actualizable_sin_conexion)
{
   Fecha::restablecerCalendarioIntegrado();
   std::string err;
   CHECK(!Fecha::cargarCalendarioDesdeTexto("[FERIADOS]\n01/01/2031|-|Año Nuevo|Ley\n", &err));  // sin cobertura declarada
   CHECK(!Fecha::anioCubierto(2031));
   CHECK(Fecha::cargarCalendarioDesdeTexto("[COBERTURA]\n2031|programado|prueba ficticia\n[FERIADOS]\n03/01/2031|01/01/2031|Año Nuevo|prueba\n", &err));
   CHECK(Fecha::anioCubierto(2031));
   CHECK(Fecha(3, 1, 2031).esFeriado());
   CHECK(Fecha(6, 1, 2031).esLaborable());       // lunes
   CHECK(Fecha(1, 1, 2026).esFeriado());       // los demas anios se conservan
   // El archivo distribuido coincide con los datos integrados.
   std::ifstream f("calendario/feriados_ecuador.txt");
   if (f)
   {
      std::stringstream ss; ss << f.rdbuf();
      Fecha::restablecerCalendarioIntegrado();
      const size_t antes = Fecha::feriadosEntre(Fecha(1, 1, 2026), Fecha(31, 12, 2030)).size();
      CHECK(Fecha::cargarCalendarioDesdeTexto(ss.str(), &err));
      CHECK_EQ(Fecha::feriadosEntre(Fecha(1, 1, 2026), Fecha(31, 12, 2030)).size(), antes);
   }
   Fecha::restablecerCalendarioIntegrado();
   CHECK(!Fecha::anioCubierto(2031));
}

TEST(U2_marcacion_bloqueada_en_feriado_y_fin_de_semana)
{
   Fecha::restablecerCalendarioIntegrado();
   Temporal a("feriado");
   InterfazConsola s(a.ruta, sinEntrada, sinSalida);
   prepararSolis(s);
   auto r = s.registrarMarcacion(SOLIS, 32502, T::ENTRADA, Fecha(2, 11, 2026), Tiempo(7, 0, 0));
   CHECK(!r.exito);
   CHECK(r.mensaje.find("Difuntos") != std::string::npos);
   CHECK(!s.registrarMarcacion(SOLIS, 32502, T::SALIDA, Fecha(14, 11, 2026), Tiempo(8, 55, 0)).exito);
   CHECK(!s.registrarMarcacion(SOLIS, 32502, T::ENTRADA, Fecha(5, 1, 2030), Tiempo(7, 0, 0)).exito);  // sin calendario
   CHECK(s.getListaAsistencia().estaVacia());
   CHECK(s.clasesProgramadasEn(Fecha(2, 11, 2026)).empty());          // no muestra clases ni faltas
   CHECK_EQ(s.clasesProgramadasEn(LUN).size(), static_cast<size_t>(3));
   // Flujo de consola: se bloquea antes de pedir la cedula.
   std::istringstream entrada("2\n1\n0\n0\n");
   std::ostringstream salida;
   InterfazConsola c(a.ruta, entrada, salida);
   relojFijo(c, Fecha(2, 11, 2026), Tiempo(7, 0, 0));
   c.ejecutar();
   CHECK(salida.str().find("feriado nacional") != std::string::npos);
   CHECK(salida.str().find("Ingrese su cédula") == std::string::npos);
   // Consultar el sistema sigue permitido.
   std::ostringstream out2;
   InterfazConsola c2(a.ruta, sinEntrada, out2);
   c2.consultarAsistenciaPorFecha(Fecha(2, 11, 2026));
   CHECK(out2.str().find("feriado nacional") != std::string::npos);
}

TEST(U2_lunes_feriado_martes_libre_proxima_clase_miercoles)
{
   Fecha::restablecerCalendarioIntegrado();
   Temporal a("proxima");
   InterfazConsola s(a.ruta, sinEntrada, sinSalida);
   prepararSolis(s);
   // 32501 Estructura de Datos: lunes, miercoles y viernes. Lunes 02/11/2026 feriado.
   const auto p = s.proximaClaseHabitual(32501, Fecha(30, 10, 2026));
   CHECK(p.has_value());
   CHECK(*p == Fecha(4, 11, 2026));
   CHECK_EQ(s.consultarNRC(32501)->diasComoTexto(), std::string("Lun, Mié, Vie"));   // horario semanal intacto
   CHECK_EQ(s.franjasDelDocenteEnDia(SOLIS, 1), 3);                                   // carga semanal intacta
}

TEST(U2_registro_historico_en_feriado_se_conserva_para_revision)
{
   Temporal a("historico");
   a.escribir("[DOCENTES]\n1700000027|Fernando|Solís||||fsolis@espe.edu.ec|1\n"
              "[NRC]\n32500|POO||1|1700000027|1|-\n"
              "[ASISTENCIAS]\n1700000027|32500|02/11/2026|07:00:00|08:55:00|1|POO||07:00:00|09:00:00\n");
   std::ostringstream out;
   InterfazConsola s(a.ruta, sinEntrada, out);
   CHECK_EQ(s.getListaAsistencia().getTamano(), 1);
   bool aviso = false;
   for (const auto& w : s.getAdvertenciasCarga()) aviso = aviso || w.find("no laborable") != std::string::npos;
   CHECK(aviso);
   s.consultarAsistenciaPorFecha(Fecha(2, 11, 2026));
   CHECK(out.str().find("[REVISAR]") != std::string::npos);
}

// =================== Hash ===================

TEST(U2_hash_colisiones_y_cedula_completa)
{
   Temporal a("hash");
   InterfazConsola s(a.ruta, sinEntrada, sinSalida);
   CHECK(AccesoPruebas::altaHeredada(s,"1700000019", "Ana", "Mora").exito);
   CHECK(AccesoPruebas::altaHeredada(s,"1700000118", "Luis", "Paz").exito);
   CHECK(AccesoPruebas::altaHeredada(s,"1700000217", "Rosa", "Vega").exito);
   const int cap = s.getCapacidadHash();
   CHECK_EQ(cap, 11);
   const int p = InterfazConsola::posicionHash("1700000019", cap);
   CHECK_EQ(InterfazConsola::posicionHash("1700000118", cap), p);     // colision
   CHECK_EQ(InterfazConsola::posicionHash("1700000217", cap), p);
   int comp = 0;
   CHECK_EQ(s.buscarDocenteHash("1700000019", &comp)->getNombre(), std::string("Ana"));
   CHECK_EQ(comp, 3);                                                  // recorre la cadena
   CHECK_EQ(s.buscarDocenteHash("1700000217", &comp)->getNombre(), std::string("Rosa"));
   CHECK_EQ(comp, 1);
   CHECK(s.buscarDocenteHash("1700000316", &comp) == nullptr);        // misma posicion, otra cedula
   CHECK_EQ(comp, 3);
   CHECK(s.describirHash().find("1700000217 -> 1700000118 -> 1700000019") != std::string::npos);
   // Modulo acumulado: no desborda con cadenas largas.
   CHECK(InterfazConsola::posicionHash(std::string(5000, '9'), 1000003) >= 0);
   // Tras eliminar, el indice se reconstruye (sin punteros colgantes).
   CHECK(s.eliminarDocente("1700000118").exito);
   CHECK(s.buscarDocenteHash("1700000118") == nullptr);
   CHECK(s.buscarDocenteHash("1700000019") != nullptr);
}

// =================== Merge Sort y busqueda binaria ===================

TEST(U2_merge_sort_estable_y_correcto)
{
   std::vector<std::pair<int, int>> v;
   unsigned semilla = 12345;
   for (int i = 0; i < 500; ++i) { semilla = semilla * 1103515245u + 12345u; v.push_back({ static_cast<int>((semilla >> 16) % 20), i }); }
   ordenamiento::mergeSort(v, [](const std::pair<int, int>& a, const std::pair<int, int>& b) { return a.first < b.first; });
   for (size_t i = 1; i < v.size(); ++i)
   {
      CHECK(v[i - 1].first <= v[i].first);
      if (v[i - 1].first == v[i].first) CHECK(v[i - 1].second < v[i].second);   // estable
   }
   std::vector<int> vacio;
   ordenamiento::mergeSort(vacio, [](int a, int b) { return a < b; });
   CHECK(vacio.empty());
   std::vector<int> w = { 1, 3, 3, 3, 5, 8 };
   CHECK_EQ(ordenamiento::limiteInferior(w, [](int x) { return x < 3; }), static_cast<size_t>(1));
   CHECK_EQ(ordenamiento::limiteSuperior(w, [](int x) { return 3 < x; }), static_cast<size_t>(4));
   CHECK_EQ(ordenamiento::limiteInferior(w, [](int x) { return x < 4; }), ordenamiento::limiteSuperior(w, [](int x) { return 4 < x; }));
}

TEST(U2_busqueda_binaria_por_fecha_y_hora)
{
   Temporal a("binaria");
   InterfazConsola s(a.ruta, sinEntrada, sinSalida);
   prepararSolis(s);
   CHECK(AccesoPruebas::altaHeredada(s,OTRO, "Diana", "Cárdenas").exito);
   CHECK(AccesoPruebas::altaHeredada(s,TERCERO, "Bruno", "Arias").exito);
   CHECK(s.generarNRC({ "Fisica", "Quimica" }).exito);
   CHECK(AccesoPruebas::asignarHeredado(s,OTRO, 32505, { 1 }, 1, "B-1").exito);
   CHECK(AccesoPruebas::asignarHeredado(s,TERCERO, 32506, { 1, 2 }, 1, "B-2").exito);
   std::vector<const NRC*> prog;
   std::vector<const RegistroAsistencia*> reales;
   int pasos = 0;
   s.buscarClasesPorHorario(LUN, Tiempo(7, 0, 0), prog, reales, &pasos);
   CHECK_EQ(prog.size(), static_cast<size_t>(3));                  // varios docentes a la misma hora
   CHECK_EQ(prog[0]->getDocente()->getApellidos(), std::string("Arias"));
   CHECK(pasos > 0);
   CHECK(reales.empty());                                          // programacion no es presencia
   s.buscarClasesPorHorario(MAR, Tiempo(7, 0, 0), prog, reales);
   CHECK_EQ(prog.size(), static_cast<size_t>(1));
   s.buscarClasesPorHorario(LUN, Tiempo(8, 0, 0), prog, reales);
   CHECK(prog.empty());
   s.buscarClasesPorHorario(Fecha(14, 11, 2026), Tiempo(7, 0, 0), prog, reales);
   CHECK(prog.empty());                                            // fin de semana
   CHECK(s.registrarMarcacion(OTRO, 32505, T::ENTRADA, LUN, Tiempo(7, 2, 0)).exito);
   s.buscarClasesPorHorario(LUN, Tiempo(7, 0, 0), prog, reales);
   CHECK_EQ(reales.size(), static_cast<size_t>(1));
   CHECK_EQ(reales[0]->getCedulaDocente(), OTRO);
}

// =================== Arbol B+ ===================

namespace
{
   // Archivo v2 ficticio con 'n' asistencias en dias habiles consecutivos.
   std::string datosConAsistencias(int n, int porDia)
   {
      std::ostringstream os;
      os << "[DOCENTES]\n1700000027|Fernando|Solís||||fsolis@espe.edu.ec|1\n1700000035|Diana|Cárdenas||||dcardenas@espe.edu.ec|1\n"
         << "1700000043|Bruno|Arias||||barias@espe.edu.ec|1\n"
         << "[NRC]\n32500|Estructura de Datos||1,2,3,4,5|1700000027|1|-\n32501|POO||1,2,3,4,5|1700000035|1|-\n"
         << "32502|Estructura de Datos||1,2,3,4,5|1700000043|2|-\n[ASISTENCIAS]\n";
      const char* ced[] = { "1700000027", "1700000035", "1700000043" };
      const int nrc[] = { 32500, 32501, 32502 };
      const char* mat[] = { "Estructura de Datos", "POO", "Estructura de Datos" };
      const char* ini[] = { "07:00:00", "07:00:00", "09:00:00" };
      const char* fin[] = { "09:00:00", "09:00:00", "11:00:00" };
      Fecha f(5, 1, 2026);
      int escritos = 0;
      while (escritos < n)
      {
         if (f.esLaborable())
            for (int k = 0; k < porDia && escritos < n; ++k, ++escritos)
               os << ced[k] << "|" << nrc[k] << "|" << f << "|" << ini[k] << "|" << fin[k] << "|1|" << mat[k] << "||" << ini[k] << "|" << fin[k] << "\n";
         f = f.siguiente();
      }
      return os.str();
   }

   std::vector<const RegistroAsistencia*> referenciaLineal(const InterfazConsola& s, const Fecha& d, const Fecha& h, const std::string& m)
   {
      std::vector<const RegistroAsistencia*> r;
      for (const RegistroAsistencia* a : s.asistenciasOrdenadas())
         if (d <= a->getFecha() && a->getFecha() <= h &&
             (m.empty() || validacion::normalizarClave(a->getMateria()) == validacion::normalizarClave(m)))
            r.push_back(a);
      return r;
   }
}

TEST(U2_arbol_BPlus_vacio_una_hoja_y_limites)
{
   Temporal a("bplus_vacio");
   InterfazConsola s(a.ruta, sinEntrada, sinSalida);
   CHECK(s.consultarAsistenciasBPlus(Fecha(1, 1, 2026), Fecha(31, 12, 2026)).empty());
   CHECK(s.verificarArbolBPlus());
   CHECK_EQ(s.getAlturaBPlus(), 0);
   Temporal b("bplus_hoja");
   b.escribir(datosConAsistencias(3, 3));
   InterfazConsola u(b.ruta, sinEntrada, sinSalida);
   CHECK_EQ(u.getAlturaBPlus(), 1);
   CHECK_EQ(u.getNumeroHojasBPlus(), 1);
   CHECK(u.verificarArbolBPlus());
   CHECK_EQ(u.consultarAsistenciasBPlus(Fecha(5, 1, 2026), Fecha(5, 1, 2026)).size(), static_cast<size_t>(3));
   CHECK_EQ(u.consultarAsistenciasBPlus(Fecha(5, 1, 2026), Fecha(5, 1, 2026), "Estructura de Datos").size(), static_cast<size_t>(2));
   CHECK(u.consultarAsistenciasBPlus(Fecha(6, 1, 2026), Fecha(31, 1, 2026)).empty());   // sin resultados
   CHECK(u.consultarAsistenciasBPlus(Fecha(4, 1, 2026), Fecha(1, 1, 2026)).empty());    // rango invertido
}

TEST(U2_arbol_BPlus_varios_niveles_fechas_repetidas_y_referencia)
{
   Temporal a("bplus_grande");
   a.escribir(datosConAsistencias(120, 3));
   InterfazConsola s(a.ruta, sinEntrada, sinSalida);
   CHECK_EQ(s.getListaAsistencia().getTamano(), 120);
   std::string motivo;
   CHECK(s.verificarArbolBPlus(&motivo));
   CHECK_EQ(motivo, std::string());
   CHECK(s.getAlturaBPlus() >= 3);
   CHECK_EQ(s.getNumeroHojasBPlus(), 40);
   // Fecha repetida en varias hojas (3 registros por dia, hojas de 3 claves -> limites de hoja).
   const auto todos = s.asistenciasOrdenadas();
   const Fecha dia = todos[61]->getFecha();
   CHECK_EQ(s.consultarAsistenciasBPlus(dia, dia).size(), static_cast<size_t>(3));
   // Comparacion con recorrido lineal de referencia en muchos rangos.
   const std::string materias[] = { "", "Estructura de Datos", "POO", "Matematicas" };
   for (size_t i = 0; i < todos.size(); i += 7)
      for (size_t j = i; j < todos.size(); j += 11)
         for (const std::string& m : materias)
         {
            const auto r = s.consultarAsistenciasBPlus(todos[i]->getFecha(), todos[j]->getFecha(), m);
            CHECK(r == referenciaLineal(s, todos[i]->getFecha(), todos[j]->getFecha(), m));
         }
   // Limites inclusivos y rango que cubre todo.
   CHECK_EQ(s.consultarAsistenciasBPlus(Fecha(1, 1, 2026), Fecha(31, 12, 2026)).size(), static_cast<size_t>(120));
   CHECK_EQ(s.consultarAsistenciasBPlus(todos.front()->getFecha(), todos.front()->getFecha()).size(), static_cast<size_t>(3));
   CHECK_EQ(s.consultarAsistenciasBPlus(todos.back()->getFecha(), todos.back()->getFecha()).size(), static_cast<size_t>(3));
   const std::string est = s.describirArbolBPlus();
   // E19 (18/12/2026): el dibujo jerarquico usa "Raíz" y "Enlaces entre hojas".
   CHECK(est.find("Raíz") != std::string::npos);
   CHECK(est.find("Enlaces entre hojas") != std::string::npos);
   // Tras una marcacion nueva el indice se reconstruye.
   std::string rec;
   s.consultarAsistenciasBPlus(Fecha(1, 2, 2026), Fecha(28, 2, 2026), "Estructura de Datos", &rec);
   CHECK(rec.find("nodo interno") != std::string::npos);
}

TEST(U2_arbol_BPlus_ocupacion_para_todos_los_tamanos)
{
   for (int n = 1; n <= 70; ++n)
   {
      Temporal a("bplus_n");
      a.escribir(datosConAsistencias(n, 1));
      InterfazConsola s(a.ruta, sinEntrada, sinSalida);
      std::string motivo;
      const bool ok = s.verificarArbolBPlus(&motivo);
      if (!ok) std::cerr << "      n=" << n << ": " << motivo << "\n";
      CHECK(ok);
      CHECK_EQ(s.consultarAsistenciasBPlus(Fecha(1, 1, 2026), Fecha(31, 12, 2027)).size(), static_cast<size_t>(n));
   }
}

// =================== Grafo ===================

TEST(U2_grafo_dijkstra_ruta_alternativa_y_casos_borde)
{
   const auto m = mapa::matrizEjemplo();
   const int g4 = mapa::indiceUbicacion("g4"), entrada = mapa::indiceUbicacion("Entrada");
   CHECK(g4 >= 0 && entrada >= 0);
   std::vector<int> ruta, alt;
   CHECK_EQ(mapa::dijkstra(m, g4, entrada, ruta), 80);
   CHECK_EQ(mapa::rutaComoTexto(ruta), std::string("G404 -> G405 -> Pasillo -> Entrada"));
   CHECK_EQ(mapa::rutaAlternativa(m, g4, entrada, ruta, alt), 105);
   CHECK_EQ(mapa::rutaComoTexto(alt), std::string("G404 -> Laboratorio 1 -> Pasillo -> Entrada"));
   CHECK(alt != ruta);
   CHECK_EQ(mapa::dijkstra(m, g4, g4, ruta), 0);                       // origen = destino
   CHECK_EQ(ruta.size(), static_cast<size_t>(1));
   CHECK_EQ(mapa::indiceUbicacion("Biblioteca"), -1);                  // ubicacion invalida
   CHECK_EQ(mapa::dijkstra(m, -1, entrada, ruta), mapa::INALCANZABLE);
   auto aislado = m;                                                   // destino inaccesible
   const int g6 = mapa::indiceUbicacion("G6");
   for (size_t k = 0; k < aislado.size(); ++k) { aislado[static_cast<size_t>(g6)][k] = 0; aislado[k][static_cast<size_t>(g6)] = 0; }
   CHECK_EQ(mapa::dijkstra(aislado, g4, g6, ruta), mapa::INALCANZABLE);
   CHECK(ruta.empty());
   // Camino unico: sin alternativa distinta.
   std::vector<std::vector<int>> lineal = { { 0, 5, 0 }, { 5, 0, 7 }, { 0, 7, 0 } };
   CHECK_EQ(mapa::dijkstra(lineal, 0, 2, ruta), 12);
   CHECK_EQ(mapa::rutaAlternativa(lineal, 0, 2, ruta, alt), mapa::INALCANZABLE);
}

// =================== Persistencia segura ===================

TEST(U2_guardado_fallido_no_confirma_ni_pierde_datos)
{
   const std::string ruta = (fs::temp_directory_path() / "asistencia_u2_no_existe" / "sub" / "datos.txt").string();
   InterfazConsola s(ruta, sinEntrada, sinSalida, false);
   auto r = AccesoPruebas::altaHeredada(s,SOLIS, "Fernando", "Solís");
   CHECK(r.exito);                                                     // queda en memoria...
   CHECK(r.mensaje.find("No se pudo guardar") != std::string::npos);    // ...y se avisa sin confirmar
   std::string err;
   CHECK(!s.guardarDatos(&err));
   CHECK(!err.empty());
   CHECK(s.consultarDocente(SOLIS) != nullptr);
   s.setGuardadoAutomatico(false);
   CHECK(AccesoPruebas::altaHeredada(s,OTRO, "Diana", "Cárdenas").mensaje.find("No se pudo") == std::string::npos);
}

// =================== Auditoria final: regresiones ===================

// Error reportado: con asignacion del 16/11/2026 se aceptaba una entrada del 09/11/2026.
TEST(Auditoria_no_se_marca_antes_de_la_fecha_de_asignacion)
{
   Temporal a("antes_asignacion");
   {
      InterfazConsola s(a.ruta, sinEntrada, sinSalida);
      relojFijo(s, Fecha(16, 11, 2026), Tiempo(8, 0, 0));
      CHECK(AccesoPruebas::altaHeredada(s,SOLIS, "Fernando", "Solís").exito);
      CHECK(s.generarNRC({ "POO" }).exito);
      CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32500, { 1 }, 2).exito);          // lunes 09:00-11:00
      CHECK(*s.consultarNRC(32500)->getFechaAsignacion() == Fecha(16, 11, 2026));

      auto e = s.registrarMarcacion(SOLIS, 32500, T::ENTRADA, LUN, Tiempo(8, 55, 0));   // 09/11
      CHECK(!e.exito);
      CHECK(e.mensaje.find("fue asignado a Fernando Solís el 16/11/2026") != std::string::npos);
      CHECK(!s.registrarMarcacion(SOLIS, 32500, T::SALIDA, LUN, Tiempo(10, 55, 0)).exito);
      CHECK(s.consultarRegistro(SOLIS, 32500, LUN) == nullptr);           // no queda registro a medias
      CHECK_EQ(s.getListaAsistencia().getTamano(), 0);

      // Consultas coherentes con la marcacion: el 09/11 no habia clase programada.
      CHECK(s.clasesProgramadasEn(LUN).empty());
      CHECK_EQ(s.clasesProgramadasEn(Fecha(16, 11, 2026)).size(), static_cast<size_t>(1));
      CHECK(*s.proximaClaseHabitual(32500, Fecha(1, 11, 2026)) == Fecha(16, 11, 2026));

      // El mismo dia de la asignacion y despues si se puede marcar.
      CHECK(s.registrarMarcacion(SOLIS, 32500, T::ENTRADA, Fecha(16, 11, 2026), Tiempo(8, 55, 0)).exito);
      CHECK(s.registrarMarcacion(SOLIS, 32500, T::ENTRADA, Fecha(23, 11, 2026), Tiempo(8, 55, 0)).exito);
   }
   // La fecha de asignacion se conserva al reiniciar y la regla sigue aplicando.
   InterfazConsola r(a.ruta, sinEntrada, sinSalida);
   CHECK(r.getAdvertenciasCarga().empty());
   CHECK(*r.consultarNRC(32500)->getFechaAsignacion() == Fecha(16, 11, 2026));
   CHECK(!r.registrarMarcacion(SOLIS, 32500, T::ENTRADA, LUN, Tiempo(8, 55, 0)).exito);
   CHECK_EQ(r.getListaAsistencia().getTamano(), 2);
}

TEST(Auditoria_consola_bloquea_marcacion_antes_de_la_asignacion)
{
   Temporal a("consola_antes");
   {
      InterfazConsola s(a.ruta, sinEntrada, sinSalida);
      relojFijo(s, Fecha(16, 11, 2026), Tiempo(8, 0, 0));
      CHECK(AccesoPruebas::altaHeredada(s,SOLIS, "Fernando", "Solís").exito);
      CHECK(s.generarNRC({ "POO" }).exito);
      CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32500, { 1 }, 2).exito);
   }
   // E14/E17 (18/12/2026): la marcacion ya no pide el codigo NRC; la ficha resumida
   // muestra "Programada desde" y el motivo explica la fecha de inicio.
   std::istringstream entrada("2\n1\n1700000027\n0\n0\n");
   std::ostringstream salida;
   InterfazConsola s(a.ruta, entrada, salida);
   relojFijo(s, LUN, Tiempo(8, 55, 0));                                  // reloj de prueba: 09/11/2026
   s.ejecutar();
   const std::string t = salida.str();
   CHECK(t.find("Programada desde 16/11/2026") != std::string::npos);    // la tabla muestra el inicio
   CHECK(t.find("16/11/2026") != std::string::npos);
   CHECK(t.find("le fue asignado el 16/11/2026") != std::string::npos);
   CHECK(s.getListaAsistencia().getTamano() == 0);
}

TEST(Auditoria_datos_antiguos_sin_fecha_de_asignacion_siguen_marcando)
{
   // Compatibilidad documentada: sin fecha conocida no se inventa un inicio.
   Temporal a("v1_sin_fecha");
   a.escribir("[DOCENTES]\n1700000027|Fernando|Solís||||fsolis@espe.edu.ec|1\n"
              "[FRANJAS]\n2|09:00:00|11:00:00|10|1\n"
              "[NRC]\n17896|POO|A-201|1|1700000027|2\n[ASISTENCIAS]\n");
   InterfazConsola s(a.ruta, sinEntrada, sinSalida);
   s.setGuardadoAutomatico(false);
   CHECK(!s.consultarNRC(17896)->getFechaAsignacion().has_value());
   CHECK(s.consultarNRC(17896)->vigenteEn(LUN));
   CHECK(s.registrarMarcacion(SOLIS, 17896, T::ENTRADA, LUN, Tiempo(8, 55, 0)).exito);
   CHECK_EQ(s.clasesProgramadasEn(LUN).size(), static_cast<size_t>(1));
}

TEST(Auditoria_reasignacion_no_atribuye_clases_anteriores_al_nuevo_docente)
{
   Temporal a("historia_reasignacion");
   InterfazConsola s(a.ruta, sinEntrada, sinSalida);
   relojFijo(s, Fecha(2, 11, 2026), Tiempo(8, 0, 0));
   CHECK(AccesoPruebas::altaHeredada(s,SOLIS, "Fernando", "Solís").exito);
   CHECK(AccesoPruebas::altaHeredada(s,OTRO, "Diana", "Cárdenas").exito);
   CHECK(s.generarNRC({ "POO" }).exito);
   CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32500, { 1 }, 2, "A-1").exito);
   CHECK(s.registrarMarcacion(SOLIS, 32500, T::ENTRADA, LUN, Tiempo(8, 55, 0)).exito);
   CHECK(s.liberarNRC(SOLIS, 32500).exito);
   relojFijo(s, Fecha(16, 11, 2026), Tiempo(8, 0, 0));
   CHECK(AccesoPruebas::asignarHeredado(s,OTRO, 32500, { 1 }, 2, "A-1").exito);
   // El nuevo docente no puede marcar fechas anteriores a su asignacion.
   CHECK(!s.registrarMarcacion(OTRO, 32500, T::ENTRADA, LUN, Tiempo(8, 55, 0)).exito);
   // El 09/11 la clase sigue siendo de Solis y no aparece como programada para el nuevo docente.
   const auto prog = s.clasesProgramadasEn(LUN);
   CHECK(prog.empty());
   const RegistroAsistencia* r = s.consultarRegistro(SOLIS, 32500, LUN);
   CHECK(r != nullptr);
   if (r) CHECK_EQ(r->getCedulaDocente(), SOLIS);
   CHECK_EQ(s.contarAsistenciasDocente(OTRO), 0);
   CHECK_EQ(s.clasesProgramadasEn(Fecha(16, 11, 2026)).size(), static_cast<size_t>(1));
   CHECK(s.clasesProgramadasEn(Fecha(16, 11, 2026))[0]->getDocente() == s.consultarDocente(OTRO));
}

TEST(Auditoria_correo_unico_para_prefijo_repetido_y_cedula_con_cero)
{
   Temporal a("correo_unico");
   {
      InterfazConsola s(a.ruta, sinEntrada, sinSalida);
      CHECK(AccesoPruebas::altaHeredada(s,SOLIS, "Fernando", "Solís").exito);
      CHECK(AccesoPruebas::altaHeredada(s,OTRO, "Felipe", "Solís").exito);            // otro nombre, mismo prefijo
      CHECK(AccesoPruebas::altaHeredada(s,TERCERO, "Fernando", "Solís").exito);       // homonimo completo
      CHECK(AccesoPruebas::altaHeredada(s,"0100000009", "Ana", "Mora").exito);        // cedula con cero inicial
   }
   InterfazConsola r(a.ruta, sinEntrada, sinSalida);
   CHECK_EQ(r.consultarDocente(SOLIS)->getEmail(), std::string("fsolis@espe.edu.ec"));
   // E08 (18/12/2026) sustituye la decision anterior (sufijo para cualquier prefijo
   // repetido): Felipe no es homonimo, recibe mas letras del nombre (fesolis); el
   // homonimo completo Fernando Solis recibe numero (fsolis1).
   CHECK_EQ(r.consultarDocente(OTRO)->getEmail(), std::string("fesolis@espe.edu.ec"));
   CHECK_EQ(r.consultarDocente(TERCERO)->getEmail(), std::string("fsolis1@espe.edu.ec"));
   CHECK(r.consultarDocente("0100000009") != nullptr);                    // ceros conservados
   CHECK(r.consultarDocente("100000009") == nullptr);
   CHECK(!AccesoPruebas::altaHeredada(r,"0100000009", "Otra", "Persona").exito);    // duplicada
}

TEST(Auditoria_mensaje_de_rechazo_no_dice_disponible_si_esta_ocupado)
{
   Temporal a("mensaje_ocupado");
   InterfazConsola s(a.ruta, sinEntrada, sinSalida);
   relojFijo(s, Fecha(2, 11, 2026), Tiempo(8, 0, 0));
   CHECK(AccesoPruebas::altaHeredada(s,SOLIS, "Fernando", "Solís").exito);
   CHECK(AccesoPruebas::altaHeredada(s,OTRO, "Diana", "Cárdenas").exito);
   CHECK(s.generarNRC({ "POO" }).exito);
   CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32500, { 1 }, 2).exito);
   auto r = AccesoPruebas::asignarHeredado(s,OTRO, 32500, { 2 }, 1);
   CHECK(!r.exito);
   CHECK(r.mensaje.find("sigue disponible") == std::string::npos);
   auto r2 = AccesoPruebas::asignarHeredado(s,OTRO, 39999, { 2 }, 1);
   CHECK(!r2.exito);
   CHECK(r2.mensaje.find("sigue disponible") == std::string::npos);
}

// =================== Historial de asignaciones ===================

namespace
{
   // Reloj de prueba modificable: permite simular dias distintos en la misma sesion.
   void relojEn(InterfazConsola& s, const Fecha& f) { relojFijo(s, f, Tiempo(8, 0, 0)); }
}

TEST(Historial_liberar_conserva_todos_los_datos_de_la_asignacion)
{
   Temporal a("hist_liberar");
   {
      InterfazConsola s(a.ruta, sinEntrada, sinSalida);
      relojEn(s, Fecha(2, 11, 2026));
      CHECK(AccesoPruebas::altaHeredada(s,SOLIS, "Fernando", "Solís").exito);
      CHECK(s.generarNRC({ "POO" }).exito);
      CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32500, { 1, 3 }, 2, "A-101").exito);
      relojEn(s, Fecha(20, 11, 2026));
      auto r = s.liberarNRC(SOLIS, 32500);
      CHECK(r.exito);
      CHECK(r.mensaje.find("del 02/11/2026 al 20/11/2026") != std::string::npos);
      const NRC* n = s.consultarNRC(32500);
      CHECK(n->estaDisponible());
      CHECK_EQ(n->getNumeroAsignacionesHistoricas(), 1);
   }
   InterfazConsola r(a.ruta, sinEntrada, sinSalida);       // se conserva al reiniciar
   CHECK(r.getAdvertenciasCarga().empty());
   const NRC* n = r.consultarNRC(32500);
   CHECK_EQ(n->getNumeroAsignacionesHistoricas(), 1);
   CHECK_EQ(n->getCedulaHistorica(0), SOLIS);
   CHECK_EQ(n->getMateriaHistorica(0), std::string("POO"));
   CHECK_EQ(n->getAulaHistorica(0), std::string("A-101"));
   CHECK(n->getDiasHistoricos(0) == std::vector<int>({ 1, 3 }));
   CHECK_EQ(n->getIdFranjaHistorica(0), 2);
   CHECK(n->getInicioHistorico(0) == Tiempo(9, 0, 0));
   CHECK(n->getFinHistorico(0) == Tiempo(11, 0, 0));
   CHECK(*n->getDesdeHistorico(0) == Fecha(2, 11, 2026));
   CHECK(n->getHastaHistorico(0) == Fecha(20, 11, 2026));
   CHECK(r.historialAsignaciones(32500).find("02/11/2026 al 20/11/2026") != std::string::npos);
}

TEST(Historial_reasignar_no_sobrescribe_y_consulta_muestra_docente_de_cada_fecha)
{
   Temporal a("hist_reasignar");
   {
      InterfazConsola s(a.ruta, sinEntrada, sinSalida);
      relojEn(s, Fecha(2, 11, 2026));
      CHECK(AccesoPruebas::altaHeredada(s,SOLIS, "Fernando", "Solís").exito);
      CHECK(AccesoPruebas::altaHeredada(s,OTRO, "Diana", "Cárdenas").exito);
      CHECK(s.generarNRC({ "POO" }).exito);
      CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32500, { 1 }, 2, "A-101").exito);     // lunes 09-11
      relojEn(s, LUN);
      CHECK(s.registrarMarcacion(SOLIS, 32500, T::ENTRADA, LUN, Tiempo(8, 55, 0)).exito);   // 09/11
      relojEn(s, Fecha(13, 11, 2026));                                         // viernes
      auto r = s.reasignarNRC(32500, OTRO);
      CHECK(r.exito);
      // La anterior termina el 13/11 (ese dia aun era de Solis) y la nueva empieza el 14/11.
      CHECK(r.mensaje.find("Diana Cárdenas desde el 14/11/2026") != std::string::npos);
      CHECK(r.mensaje.find("terminó el 13/11/2026") != std::string::npos);
      const NRC* n = s.consultarNRC(32500);
      CHECK_EQ(n->getNumeroAsignacionesHistoricas(), 1);                     // no se sobrescribe
      CHECK_EQ(n->getCedulaHistorica(0), SOLIS);
      CHECK(*n->getFechaAsignacion() == Fecha(14, 11, 2026));
      relojEn(s, Fecha(16, 11, 2026));
      CHECK(s.registrarMarcacion(OTRO, 32500, T::ENTRADA, Fecha(16, 11, 2026), Tiempo(8, 55, 0)).exito);
   }
   InterfazConsola s(a.ruta, sinEntrada, sinSalida);
   CHECK(s.getAdvertenciasCarga().empty());
   // 09/11: la clase programada es de Solis (historial) y tiene su marcacion real.
   std::vector<int> asig;
   auto prog = s.clasesProgramadasEn(LUN, &asig);
   CHECK_EQ(prog.size(), static_cast<size_t>(1));
   if (prog.size() == 1)
   {
      CHECK_EQ(asig[0], 0);
      CHECK_EQ(s.cedulaProgramada(*prog[0], asig[0]), SOLIS);
      CHECK_EQ(s.docenteProgramado(*prog[0], asig[0]), std::string("Fernando Solís"));
      CHECK_EQ(s.franjaProgramada(*prog[0], asig[0]), std::string("09:00-11:00"));
   }
   // 16/11: la clase programada es de Diana (vigente).
   prog = s.clasesProgramadasEn(Fecha(16, 11, 2026), &asig);
   CHECK_EQ(prog.size(), static_cast<size_t>(1));
   if (prog.size() == 1)
   {
      CHECK_EQ(asig[0], NRC::ASIGNACION_VIGENTE);
      CHECK_EQ(s.cedulaProgramada(*prog[0], asig[0]), OTRO);
   }
   // Programado frente a real: el 09/11 Diana no tiene clase ni marcacion; Solis si.
   CHECK(s.consultarRegistro(SOLIS, 32500, LUN) != nullptr);
   CHECK(s.consultarRegistro(OTRO, 32500, LUN) == nullptr);
   // La consulta por fecha en consola muestra al docente correcto y la situacion real.
   std::istringstream e;
   std::ostringstream o;
   InterfazConsola c(a.ruta, e, o);
   c.consultarAsistenciaPorFecha(LUN);
   const std::string t = o.str();
   CHECK(t.find("Fernando Solís") != std::string::npos);
   CHECK(t.find("Diana") == std::string::npos);
   CHECK(t.find("Solo entrada") != std::string::npos);
   c.consultarAsistenciaPorFecha(Fecha(23, 11, 2026));
   CHECK(o.str().find("Sin registro") != std::string::npos);              // programada sin marcacion
}

TEST(Historial_reasignacion_el_mismo_dia_y_liberacion_antes_de_empezar)
{
   Temporal a("hist_mismo_dia");
   InterfazConsola s(a.ruta, sinEntrada, sinSalida);
   relojEn(s, LUN);
   CHECK(AccesoPruebas::altaHeredada(s,SOLIS, "Fernando", "Solís").exito);
   CHECK(AccesoPruebas::altaHeredada(s,OTRO, "Diana", "Cárdenas").exito);
   CHECK(AccesoPruebas::altaHeredada(s,TERCERO, "Pablo", "Ortega").exito);
   CHECK(s.generarNRC({ "POO" }).exito);
   CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32500, { 1, 3 }, 2).exito);
   CHECK(s.liberarNRC(SOLIS, 32500).exito);                               // mismo dia: periodo 09/11-09/11
   auto r = AccesoPruebas::asignarHeredado(s,OTRO, 32500, { 2 }, 1);                    // mismo dia otra vez
   CHECK(r.exito);
   CHECK(r.mensaje.find("Empieza el 10/11/2026") != std::string::npos);
   CHECK(*s.consultarNRC(32500)->getFechaAsignacion() == Fecha(10, 11, 2026));
   CHECK(!s.registrarMarcacion(OTRO, 32500, T::ENTRADA, LUN, Tiempo(6, 55, 0)).exito);  // 09/11 no es suyo
   // Se libera antes de que empiece: queda como anulada y no cubre ningun dia.
   auto l = s.liberarNRC(OTRO, 32500);
   CHECK(l.exito);
   CHECK(l.mensaje.find("anulada antes de comenzar") != std::string::npos);
   CHECK_EQ(s.consultarNRC(32500)->getNumeroAsignacionesHistoricas(), 2);
   CHECK(s.consultarNRC(32500)->asignacionEn(MAR) == NRC::SIN_ASIGNACION);
   CHECK(s.consultarNRC(32500)->asignacionEn(LUN) == 0);
   CHECK(s.historialAsignaciones(32500).find("anulada antes de empezar") != std::string::npos);
   // Tercera asignacion: empieza despues del ultimo periodo y nunca se superpone.
   CHECK(AccesoPruebas::asignarHeredado(s,TERCERO, 32500, { 4 }, 3).exito);
   CHECK(*s.consultarNRC(32500)->getFechaAsignacion() == Fecha(10, 11, 2026));
   for (const Fecha& f : { LUN, MAR, MIE, JUE, VIE })
   {
      int cubren = 0;
      const NRC* n = s.consultarNRC(32500);
      for (int k = 0; k < n->getNumeroAsignacionesHistoricas(); ++k)
      {
         const auto d = n->getDesdeHistorico(k);
         if ((!d || !(f < *d)) && !(n->getHastaHistorico(k) < f)) ++cubren;
      }
      if (n->vigenteEn(f)) ++cubren;
      CHECK(cubren <= 1);                                                    // nunca dos docentes el mismo dia
   }
}

TEST(Historial_respeta_feriados_y_reglas_de_horario)
{
   Temporal a("hist_feriado");
   InterfazConsola s(a.ruta, sinEntrada, sinSalida);
   relojEn(s, Fecha(26, 10, 2026));
   CHECK(AccesoPruebas::altaHeredada(s,SOLIS, "Fernando", "Solís").exito);
   CHECK(AccesoPruebas::altaHeredada(s,OTRO, "Diana", "Cárdenas").exito);
   CHECK(s.generarNRC({ "POO", "Redes" }).exito);
   CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32500, { 1 }, 2).exito);
   relojEn(s, Fecha(6, 11, 2026));
   CHECK(s.liberarNRC(SOLIS, 32500).exito);
   // El lunes 02/11/2026 era de Solis pero es feriado: no hay clase programada ni falta.
   CHECK(s.clasesProgramadasEn(Fecha(2, 11, 2026)).empty());
   CHECK_EQ(s.clasesProgramadasEn(Fecha(26, 10, 2026)).size(), static_cast<size_t>(1));
   // El historial no cuenta para las reglas vigentes: Solis puede tomar otro NRC el lunes 09-11.
   CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32501, { 1 }, 2).exito);
   // Y la nueva asignacion de 32500 sigue sujeta a cruces de horario vigentes.
   CHECK(!AccesoPruebas::asignarHeredado(s,SOLIS, 32500, { 1 }, 2).exito);
}

TEST(Historial_eliminar_docente_con_asignaciones_anteriores_lo_desactiva)
{
   Temporal a("hist_eliminar");
   InterfazConsola s(a.ruta, sinEntrada, sinSalida);
   relojEn(s, Fecha(2, 11, 2026));
   CHECK(AccesoPruebas::altaHeredada(s,SOLIS, "Fernando", "Solís").exito);
   CHECK(s.generarNRC({ "POO" }).exito);
   CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32500, { 1 }, 2).exito);
   CHECK(s.liberarNRC(SOLIS, 32500).exito);
   auto r = s.eliminarDocente(SOLIS);
   CHECK(r.exito);
   CHECK(r.mensaje.find("Asignaciones anteriores") != std::string::npos);
   CHECK(s.consultarDocente(SOLIS) != nullptr);
   CHECK(!s.consultarDocente(SOLIS)->getActivo());
}

TEST(Historial_archivos_anteriores_y_lineas_invalidas)
{
   // Version 2: sin [HISTORIAL_NRC]; no se inventa ninguna asignacion anterior.
   Temporal v2("hist_v2");
   v2.escribir("[META]\nversion|2\nsiguienteNRC|32501\n[DOCENTES]\n1700000027|Fernando|Solís||||fsolis@espe.edu.ec|1\n"
               "[NRC]\n32500|POO|A-1|1|1700000027|2|02/11/2026\n[ASISTENCIAS]\n");
   {
      InterfazConsola s(v2.ruta, sinEntrada, sinSalida);
      CHECK(s.getAdvertenciasCarga().empty());
      CHECK_EQ(s.consultarNRC(32500)->getNumeroAsignacionesHistoricas(), 0);
   }
   // Version 3 con lineas superpuestas o invalidas: se omiten con aviso.
   Temporal v3("hist_v3");
   v3.escribir("[META]\nversion|3\nsiguienteNRC|32501\n"
               "[DOCENTES]\n1700000027|Fernando|Solís||||fsolis@espe.edu.ec|1\n1700000035|Diana|Cárdenas||||dcardenas@espe.edu.ec|1\n"
               "[NRC]\n32500|POO|A-1|1|1700000035|2|16/11/2026\n"
               "[HISTORIAL_NRC]\n"
               "32500|1700000027|POO|A-1|1|2|09:00:00|11:00:00|-|06/11/2026\n"            // inicio desconocido: valido
               "32500|1700000027|POO|A-1|1|2|09:00:00|11:00:00|01/11/2026|10/11/2026\n"   // se superpone: omitida
               "32500|1700000027|POO|A-1|1|2|09:00:00|11:00:00|10/11/2026|20/11/2026\n"   // choca con la vigente
               "32500|1700000027|POO|A-1|9|2|09:00:00|11:00:00|10/11/2026|12/11/2026\n"   // dia invalido
               "39999|1700000027|POO|A-1|1|2|09:00:00|11:00:00|10/11/2026|12/11/2026\n"   // NRC inexistente
               "[ASISTENCIAS]\n");
   InterfazConsola s(v3.ruta, sinEntrada, sinSalida);
   CHECK_EQ(s.getAdvertenciasCarga().size(), static_cast<size_t>(4));
   const NRC* n = s.consultarNRC(32500);
   CHECK_EQ(n->getNumeroAsignacionesHistoricas(), 1);
   CHECK(!n->getDesdeHistorico(0).has_value());                             // desconocida: no se inventa
   CHECK(s.historialAsignaciones(32500).find("desconocida al 06/11/2026") != std::string::npos);
   CHECK_EQ(n->asignacionEn(Fecha(2, 3, 2026)), 0);
   CHECK_EQ(n->asignacionEn(LUN), NRC::SIN_ASIGNACION);
   CHECK_EQ(n->asignacionEn(Fecha(16, 11, 2026)), NRC::ASIGNACION_VIGENTE);
}

TEST(Historial_reasignacion_fallida_deja_el_historial_como_estaba)
{
   Temporal a("hist_fallida");
   InterfazConsola s(a.ruta, sinEntrada, sinSalida);
   relojEn(s, Fecha(2, 11, 2026));
   CHECK(AccesoPruebas::altaHeredada(s,SOLIS, "Fernando", "Solís").exito);
   CHECK(AccesoPruebas::altaHeredada(s,OTRO, "Diana", "Cárdenas").exito);
   CHECK(s.generarNRC({ "POO", "Redes" }).exito);
   CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32500, { 1 }, 2).exito);
   CHECK(AccesoPruebas::asignarHeredado(s,OTRO, 32501, { 1 }, 2).exito);               // Diana ya ocupa lunes 09-11
   CHECK(!s.reasignarNRC(32500, OTRO).exito);                              // cruce: se rechaza
   const NRC* n = s.consultarNRC(32500);
   CHECK_EQ(n->getNumeroAsignacionesHistoricas(), 0);
   CHECK(n->getDocente() == s.consultarDocente(SOLIS));
   CHECK(*n->getFechaAsignacion() == Fecha(2, 11, 2026));
}

// =================== Correccion: vigencia temporal del historial ===================

namespace
{
   const std::string FELIPE = "1700000035";                  // misma cedula ficticia que OTRO
   const Fecha L16(16, 11, 2026), M17(17, 11, 2026), L23(23, 11, 2026);

   int franjasProgramadasDe(const InterfazConsola& s, const std::string& cedula, const Fecha& f)
   {
      std::vector<int> asig;
      const auto clases = s.clasesProgramadasEn(f, &asig);
      int c = 0;
      for (size_t i = 0; i < clases.size(); ++i)
         if (s.cedulaProgramada(*clases[i], asig[i]) == cedula) ++c;
      return c;
   }
}

TEST(Vigencia_error1_no_cuarta_franja_el_dia_que_termina_una_asignacion)
{
   Temporal a("vig_error1");
   {
      InterfazConsola s(a.ruta, sinEntrada, sinSalida);
      relojEn(s, Fecha(2, 11, 2026));
      CHECK(AccesoPruebas::altaHeredada(s,SOLIS, "Fernando", "Solís").exito);
      CHECK(s.generarNRC({ "POO", "Redes", "Bases", "Calculo" }).exito);
      CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32500, { 1 }, 1).exito);           // 07-09
      CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32501, { 1 }, 2).exito);           // 09-11
      CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32502, { 1 }, 3).exito);           // 11-13
      relojEn(s, L16);
      CHECK(s.liberarNRC(SOLIS, 32501).exito);                            // su periodo termina el 16/11 inclusive
      auto r = AccesoPruebas::asignarHeredado(s,SOLIS, 32503, { 1 }, 4);                // 13-15 el mismo lunes
      CHECK(!r.exito);
      CHECK(r.mensaje.find("16/11/2026") != std::string::npos);
      CHECK(r.mensaje.find("tres franjas") != std::string::npos);
      CHECK(s.consultarNRC(32503)->estaDisponible());
      CHECK_EQ(franjasProgramadasDe(s, SOLIS, L16), 3);
      // Al dia siguiente el periodo anterior ya termino: se acepta.
      relojEn(s, M17);
      CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32503, { 1 }, 4).exito);
      CHECK_EQ(franjasProgramadasDe(s, SOLIS, L16), 3);
      CHECK_EQ(franjasProgramadasDe(s, SOLIS, L23), 3);
   }
   InterfazConsola r(a.ruta, sinEntrada, sinSalida);                       // tras guardar y reiniciar
   CHECK(r.getAdvertenciasCarga().empty());
   CHECK_EQ(franjasProgramadasDe(r, SOLIS, L16), 3);
   CHECK_EQ(franjasProgramadasDe(r, SOLIS, L23), 3);
   CHECK(*r.consultarNRC(32503)->getFechaAsignacion() == M17);
}

TEST(Vigencia_error2_no_cruce_del_mismo_docente_el_dia_que_termina)
{
   Temporal a("vig_error2");
   {
      InterfazConsola s(a.ruta, sinEntrada, sinSalida);
      relojEn(s, Fecha(2, 11, 2026));
      CHECK(AccesoPruebas::altaHeredada(s,SOLIS, "Fernando", "Solís").exito);
      CHECK(s.generarNRC({ "POO", "Redes", "Bases", "Calculo" }).exito);
      CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32500, { 1, 3 }, 2).exito);        // L y Mi 09-11
      relojEn(s, L16);
      CHECK(s.liberarNRC(SOLIS, 32500).exito);
      auto r = AccesoPruebas::asignarHeredado(s,SOLIS, 32503, { 1 }, 2);                // mismo lunes y horario
      CHECK(!r.exito);
      CHECK(r.mensaje.find("Cruce de horario") != std::string::npos);
      CHECK(r.mensaje.find("32500") != std::string::npos);
      CHECK(r.mensaje.find("16/11/2026") != std::string::npos);
      // Otro dia de la semana que ya no coincide con el periodo anterior: el miercoles 18/11 no lo cubre.
      CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32502, { 3 }, 2).exito);
      relojEn(s, M17);
      CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32503, { 1 }, 2).exito);            // al dia siguiente: legitimo
   }
   InterfazConsola r(a.ruta, sinEntrada, sinSalida);
   CHECK(r.getAdvertenciasCarga().empty());
   CHECK_EQ(franjasProgramadasDe(r, SOLIS, L16), 1);                       // solo 32500 (historial)
   CHECK_EQ(franjasProgramadasDe(r, SOLIS, L23), 1);                       // solo 32503
}

TEST(Vigencia_error3_no_cruce_de_aula_con_asignacion_que_termina_ese_dia)
{
   Temporal a("vig_error3");
   {
      InterfazConsola s(a.ruta, sinEntrada, sinSalida);
      relojEn(s, Fecha(2, 11, 2026));
      CHECK(AccesoPruebas::altaHeredada(s,SOLIS, "Fernando", "Solís").exito);
      CHECK(AccesoPruebas::altaHeredada(s,FELIPE, "Felipe", "Solís").exito);
      CHECK(s.generarNRC({ "POO", "Redes", "Bases", "Calculo" }).exito);
      CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32500, { 1 }, 2, "A-101").exito);
      relojEn(s, L16);
      CHECK(s.liberarNRC(SOLIS, 32500).exito);
      auto r = AccesoPruebas::asignarHeredado(s,FELIPE, 32503, { 1 }, 2, "A-101");
      CHECK(!r.exito);
      CHECK(r.mensaje.find("aula A-101") != std::string::npos);
      CHECK(r.mensaje.find("16/11/2026") != std::string::npos);
      CHECK(AccesoPruebas::asignarHeredado(s,FELIPE, 32502, { 1 }, 2, "B-202").exito);   // otra aula: legitimo
      relojEn(s, M17);
      CHECK(AccesoPruebas::asignarHeredado(s,FELIPE, 32503, { 2 }, 2, "A-101").exito);   // martes, otro dia: legitimo
   }
   InterfazConsola r(a.ruta, sinEntrada, sinSalida);
   CHECK(r.getAdvertenciasCarga().empty());
   CHECK_EQ(r.consultarNRC(32503)->getAula(), std::string("A-101"));
   CHECK_EQ(franjasProgramadasDe(r, SOLIS, L16), 1);
   CHECK_EQ(franjasProgramadasDe(r, FELIPE, L16), 1);                      // 32502 en B-202
}

TEST(Vigencia_error4_docente_anterior_completa_su_salida_el_ultimo_dia)
{
   Temporal a("vig_error4");
   {
      InterfazConsola s(a.ruta, sinEntrada, sinSalida);
      relojEn(s, Fecha(2, 11, 2026));
      CHECK(AccesoPruebas::altaHeredada(s,SOLIS, "Fernando", "Solís").exito);
      CHECK(AccesoPruebas::altaHeredada(s,FELIPE, "Felipe", "Solís").exito);
      CHECK(s.generarNRC({ "POO" }).exito);
      CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32500, { 1 }, 2, "A-101").exito);   // lunes 09-11
      relojFijo(s, L16, Tiempo(8, 55, 0));
      CHECK(s.registrarMarcacion(SOLIS, 32500, T::ENTRADA, L16, Tiempo(8, 55, 0)).exito);
      relojFijo(s, L16, Tiempo(9, 10, 0));
      CHECK(s.reasignarNRC(32500, FELIPE).exito);                          // Felipe desde el 17/11
      relojFijo(s, L16, Tiempo(10, 55, 0));
      auto sal = s.registrarMarcacion(SOLIS, 32500, T::SALIDA, L16, Tiempo(10, 55, 0));
      CHECK(sal.exito);
      const RegistroAsistencia* reg = s.consultarRegistro(SOLIS, 32500, L16);
      CHECK(reg != nullptr);
      if (reg)
      {
         CHECK(reg->getEstado());
         CHECK_EQ(reg->franjaComoTexto(), std::string("09:00-11:00"));
         CHECK_EQ(reg->getAula(), std::string("A-101"));
      }
      // Ventanas y duplicados siguen aplicando al docente anterior.
      CHECK(!s.registrarMarcacion(SOLIS, 32500, T::SALIDA, L16, Tiempo(10, 58, 0)).exito);
      // Felipe no puede marcar antes de su inicio efectivo; Fernando no puede despues del suyo.
      CHECK(!s.registrarMarcacion(FELIPE, 32500, T::ENTRADA, L16, Tiempo(8, 55, 0)).exito);
      CHECK(!s.registrarMarcacion(SOLIS, 32500, T::ENTRADA, L23, Tiempo(8, 55, 0)).exito);
      CHECK(s.registrarMarcacion(FELIPE, 32500, T::ENTRADA, L23, Tiempo(8, 55, 0)).exito);
   }
   InterfazConsola r(a.ruta, sinEntrada, sinSalida);
   CHECK(r.getAdvertenciasCarga().empty());
   const RegistroAsistencia* reg = r.consultarRegistro(SOLIS, 32500, L16);
   CHECK(reg != nullptr);
   if (reg) CHECK(reg->getEstado());
   CHECK(r.consultarRegistro(FELIPE, 32500, L23) != nullptr);
   std::vector<int> asig;
   auto prog = r.clasesProgramadasEn(L16, &asig);
   CHECK_EQ(prog.size(), static_cast<size_t>(1));
   if (prog.size() == 1) CHECK_EQ(r.cedulaProgramada(*prog[0], asig[0]), SOLIS);
}

TEST(Vigencia_error4_consola_permite_la_salida_del_docente_anterior)
{
   Temporal a("vig_error4_consola");
   {
      InterfazConsola s(a.ruta, sinEntrada, sinSalida);
      relojEn(s, Fecha(2, 11, 2026));
      CHECK(AccesoPruebas::altaHeredada(s,SOLIS, "Fernando", "Solís").exito);
      CHECK(AccesoPruebas::altaHeredada(s,FELIPE, "Felipe", "Solís").exito);
      CHECK(s.generarNRC({ "POO" }).exito);
      CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32500, { 1 }, 2).exito);
      CHECK(s.registrarMarcacion(SOLIS, 32500, T::ENTRADA, L16, Tiempo(8, 55, 0)).exito);
      relojFijo(s, L16, Tiempo(9, 10, 0));
      CHECK(s.reasignarNRC(32500, FELIPE).exito);
   }
   // E17 (18/12/2026): sin codigo NRC; la unica clase habilitada se confirma con s.
   std::istringstream entrada("2\n2\n1700000027\ns\n0\n0\n");          // Marcaciones > Salida
   std::ostringstream salida;
   InterfazConsola s(a.ruta, entrada, salida);
   relojFijo(s, L16, Tiempo(10, 55, 0));
   s.ejecutar();
   const std::string t = salida.str();
   CHECK(t.find("Salida registrada") != std::string::npos);
   CHECK(t.find("termina hoy") != std::string::npos);
   const RegistroAsistencia* reg = s.consultarRegistro(SOLIS, 32500, L16);
   CHECK(reg != nullptr);
   if (reg) CHECK(reg->getEstado());
}

TEST(Vigencia_consola_nuevo_docente_no_marca_antes_de_su_inicio)
{
   Temporal a("vig_consola_felipe");
   {
      InterfazConsola s(a.ruta, sinEntrada, sinSalida);
      relojEn(s, Fecha(2, 11, 2026));
      CHECK(AccesoPruebas::altaHeredada(s,SOLIS, "Fernando", "Solís").exito);
      CHECK(AccesoPruebas::altaHeredada(s,FELIPE, "Felipe", "Solís").exito);
      CHECK(s.generarNRC({ "POO" }).exito);
      CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32500, { 1 }, 2).exito);
      relojFijo(s, L16, Tiempo(9, 10, 0));
      CHECK(s.reasignarNRC(32500, FELIPE).exito);
   }
   // E17 (18/12/2026): sin codigo NRC; el motivo indica la fecha de inicio.
   std::istringstream entrada("2\n1\n1700000035\n0\n0\n");          // Felipe intenta entrar el 16/11
   std::ostringstream salida;
   InterfazConsola s(a.ruta, entrada, salida);
   relojFijo(s, L16, Tiempo(8, 55, 0));
   s.ejecutar();
   CHECK(salida.str().find("le fue asignado el 17/11/2026") != std::string::npos);
   CHECK(s.consultarRegistro(FELIPE, 32500, L16) == nullptr);
}

// =================== Correccion: saltos de reloj de mas de 400 dias ===================

TEST(Vigencia_salto_mayor_400_dias_no_permite_cruce_del_mismo_docente)
{
   Temporal a("vig_400_cruce");
   const Fecha L10E28(10, 1, 2028);                                         // lunes
   {
      InterfazConsola s(a.ruta, sinEntrada, sinSalida);
      CHECK(AccesoPruebas::altaHeredada(s,SOLIS, "Fernando", "Solís").exito);
      CHECK(s.generarNRC({ "POO", "Redes" }).exito);
      relojEn(s, L10E28);
      CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32500, { 1 }, 2).exito);           // lunes 09-11
      CHECK(s.liberarNRC(SOLIS, 32500).exito);                            // periodo 10/01/2028-10/01/2028
      relojEn(s, L16);                                                     // reloj 420 dias atras
      auto r = AccesoPruebas::asignarHeredado(s,SOLIS, 32501, { 1 }, 2);
      CHECK(!r.exito);
      CHECK(r.mensaje.find("Cruce de horario") != std::string::npos);
      CHECK(r.mensaje.find("10/01/2028") != std::string::npos);
      CHECK(s.consultarNRC(32501)->estaDisponible());
      CHECK_EQ(franjasProgramadasDe(s, SOLIS, L10E28), 1);
      // Otro horario el mismo lunes no choca: se acepta.
      CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32501, { 1 }, 3).exito);
      CHECK_EQ(franjasProgramadasDe(s, SOLIS, L10E28), 2);
   }
   InterfazConsola r(a.ruta, sinEntrada, sinSalida);
   CHECK(r.getAdvertenciasCarga().empty());
   CHECK_EQ(franjasProgramadasDe(r, SOLIS, L10E28), 2);
}

TEST(Vigencia_salto_mayor_400_dias_respeta_aula_y_tres_franjas)
{
   Temporal a("vig_400_aula_franjas");
   const Fecha L10E28(10, 1, 2028), L17E28(17, 1, 2028);
   {
      InterfazConsola s(a.ruta, sinEntrada, sinSalida);
      CHECK(AccesoPruebas::altaHeredada(s,SOLIS, "Fernando", "Solís").exito);
      CHECK(AccesoPruebas::altaHeredada(s,FELIPE, "Felipe", "Solís").exito);
      CHECK(s.generarNRC({ "POO", "Redes", "Bases", "Calculo", "Fisica", "Quimica" }).exito);
      CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32500, { 1 }, 1).exito);           // vigentes: lunes 07-09 y 09-11
      CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32501, { 1 }, 2).exito);
      relojEn(s, L10E28);
      CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32502, { 1 }, 3, "A-101").exito);  // lunes 11-13 en A-101
      CHECK(s.liberarNRC(SOLIS, 32502).exito);                            // periodo solo el 10/01/2028
      relojEn(s, L16);
      // Cuarta franja el 10/01/2028: 07-09, 09-11, 11-13 (historial) y la nueva 13-15.
      auto r = AccesoPruebas::asignarHeredado(s,SOLIS, 32503, { 1 }, 4);
      CHECK(!r.exito);
      CHECK(r.mensaje.find("tres franjas") != std::string::npos);
      CHECK(r.mensaje.find("10/01/2028") != std::string::npos);
      // Aula A-101 el 10/01/2028 de 11-13: ocupada por la asignacion terminada.
      auto r2 = AccesoPruebas::asignarHeredado(s,FELIPE, 32504, { 1 }, 3, "A-101");
      CHECK(!r2.exito);
      CHECK(r2.mensaje.find("aula A-101") != std::string::npos);
      CHECK(r2.mensaje.find("10/01/2028") != std::string::npos);
      // Casos legitimos: otra aula; y un dia de la semana sin coincidencia.
      CHECK(AccesoPruebas::asignarHeredado(s,FELIPE, 32504, { 1 }, 3, "B-202").exito);
      CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32505, { 2 }, 4).exito);
      CHECK_EQ(franjasProgramadasDe(s, SOLIS, L10E28), 3);
      CHECK_EQ(franjasProgramadasDe(s, SOLIS, L17E28), 2);
   }
   InterfazConsola r(a.ruta, sinEntrada, sinSalida);
   CHECK(r.getAdvertenciasCarga().empty());
   CHECK_EQ(franjasProgramadasDe(r, SOLIS, L10E28), 3);
   CHECK(r.consultarNRC(32503)->estaDisponible());
}

TEST(Vigencia_salto_de_varios_anios_termina_rapido_y_sin_mover_fechas)
{
   // Periodo terminado muy lejos (2030) y reloj vuelto a 2026: se valida por intervalos,
   // sin recorrer dia a dia y sin cambiar la fecha de inicio pedida.
   Temporal a("vig_anios");
   const Fecha L07E30(7, 1, 2030);                                          // lunes
   InterfazConsola s(a.ruta, sinEntrada, sinSalida);
   CHECK(AccesoPruebas::altaHeredada(s,SOLIS, "Fernando", "Solís").exito);
   CHECK(s.generarNRC({ "POO", "Redes" }).exito);
   relojEn(s, L07E30);
   CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32500, { 1 }, 2).exito);
   CHECK(s.liberarNRC(SOLIS, 32500).exito);
   relojEn(s, L16);
   auto r = AccesoPruebas::asignarHeredado(s,SOLIS, 32501, { 1 }, 2);
   CHECK(!r.exito);
   CHECK(r.mensaje.find("07/01/2030") != std::string::npos);
   CHECK(AccesoPruebas::asignarHeredado(s,SOLIS, 32501, { 2 }, 2).exito);               // martes: sin choque
   CHECK(*s.consultarNRC(32501)->getFechaAsignacion() == L16);              // inicio no se movio
}
