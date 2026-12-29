/***********************************************************************
 * Module:  test_auditoria_independiente.cpp
 * Purpose: Regresiones de la auditoria independiente del 18/12/2026 (recibida
 *          el 20/12/2026). Las pruebas R1, R2 y R3 usan solo la interfaz que
 *          ya existia, para poder ejecutarlas tambien contra la version
 *          auditada: con ella FALLAN y con la corregida pasan (ver
 *          docs/Informe_Auditoria_Independiente.md). Datos ficticios.
 ***********************************************************************/

#include "mini_test.h"

#include "../src/InterfazConsola.h"

#include <filesystem>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;

namespace
{
   std::istringstream sinEntrada;
   std::ostringstream sinSalida;

   std::string carpeta()
   {
      const fs::path d = fs::temp_directory_path() / ("asistencia_u2_auditoria_" + mini_test::sufijoEjecucion());
      std::error_code ec;
      fs::create_directories(d, ec);
      return d.string();
   }

   std::string leer(const std::string& ruta)
   {
      std::ifstream f(ruta, std::ios::binary);
      std::stringstream ss;
      ss << f.rdbuf();
      return ss.str();
   }

   void escribir(const std::string& ruta, const std::string& c) { std::ofstream(ruta, std::ios::binary) << c; }

   void borrar(const std::string& ruta)
   {
      std::error_code ec;
      fs::remove(ruta, ec);
      fs::remove(ruta + ".tmp", ec);
   }

   void relojFijo(InterfazConsola& s)
   {
      s.setReloj([](Fecha& f, Tiempo& t) { f = Fecha(18, 12, 2026); t = Tiempo(10, 0, 0); });
   }

   // Copia de ejemplos/prueba_bplus.txt (ficticio): 2 docentes, 4 NRC y 11 asistencias.
   std::string pruebaBPlus()
   {
      return
         "[META]\nversion|3\nsiguienteNRC|32504\n"
         "[DOCENTES]\n1700000027|Fernando|Solis||||fsolis@espe.edu.ec|1\n1700000035|Ana|Bravo||||abravo@espe.edu.ec|1\n"
         "[FRANJAS]\n1|07:00:00|09:00:00|10|1\n2|09:00:00|11:00:00|10|1\n3|11:00:00|13:00:00|10|1\n"
         "4|13:00:00|15:00:00|10|1\n5|15:00:00|17:00:00|10|1\n6|17:00:00|19:00:00|10|1\n7|19:00:00|21:00:00|10|1\n"
         "[NRC]\n32500|Estructura de Datos|A-101|1,3,5|1700000027|2|17/12/2026\n"
         "32501|Estructura de Datos|A-102|1,3,5|1700000027|1|17/12/2026\n"
         "32502|Poo|A-103|1,2,3,4|1700000027|3|17/12/2026\n"
         "32503|Fundamentos de Programacion|A-104|5|1700000027|3|17/12/2026\n"
         "[HISTORIAL_NRC]\n[ASISTENCIAS]\n"
         "1700000027|32501|18/12/2026|07:00:00|08:55:00|1|Estructura de Datos|A-102|07:00:00|09:00:00\n"
         "1700000027|32500|18/12/2026|09:00:00|10:55:00|1|Estructura de Datos|A-101|09:00:00|11:00:00\n"
         "1700000027|32503|18/12/2026|11:00:00|12:55:00|1|Fundamentos de Programacion|A-104|11:00:00|13:00:00\n"
         "1700000027|32501|21/12/2026|07:00:00|08:55:00|1|Estructura de Datos|A-102|07:00:00|09:00:00\n"
         "1700000027|32500|21/12/2026|09:00:00|10:55:00|1|Estructura de Datos|A-101|09:00:00|11:00:00\n"
         "1700000027|32502|21/12/2026|11:00:00|12:55:00|1|Poo|A-103|11:00:00|13:00:00\n"
         "1700000027|32502|22/12/2026|11:00:00|12:55:00|1|Poo|A-103|11:00:00|13:00:00\n"
         "1700000027|32501|23/12/2026|07:00:00|08:55:00|1|Estructura de Datos|A-102|07:00:00|09:00:00\n"
         "1700000027|32500|23/12/2026|09:00:00|10:55:00|1|Estructura de Datos|A-101|09:00:00|11:00:00\n"
         "1700000027|32502|23/12/2026|11:00:00|12:55:00|1|Poo|A-103|11:00:00|13:00:00\n"
         "1700000027|32502|24/12/2026|11:00:00|12:55:00|1|Poo|A-103|11:00:00|13:00:00\n";
   }

   // Ruta de recuperacion esperada: misma carpeta, nombre + "_recuperado".
   std::string recuperacion(const std::string& ruta)
   {
      const fs::path p(ruta);
      return ((p.parent_path() / p.stem()).string() + "_recuperado" + p.extension().string());
   }

   // Recorre el menu con un guion y devuelve la salida.
   std::string recorrer(const std::string& ruta, const std::string& guion)
   {
      std::istringstream entrada(guion);
      std::ostringstream salida;
      InterfazConsola s(ruta, entrada, salida);
      relojFijo(s);
      s.ejecutar();
      return salida.str();
   }
} // namespace

// R1. Una carga parcial no puede borrar lineas del archivo original en ninguna salida.
TEST(R1_carga_parcial_protege_el_original_en_todas_las_salidas)
{
   const std::string danado = pruebaBPlus() + "1700000027|99999|xx/12/2026|basura\n";
   const std::string nuevoDocente =
      "1\n1\n1700000050\nSteven\nSolis\nQuito\n0991234567\n0050\ns\n0\n";   // provoca guardado automatico
   const std::string recorridos[] = {
      "0\n",                       // Guardar y salir sin hacer nada
      nuevoDocente + "0\n",        // un cambio (guardado automatico) y luego salir
      nuevoDocente,                // un cambio y fin de entrada (EOF) sin elegir 0
      "",                          // fin de entrada inmediato
   };
   int k = 0;
   for (const std::string& guion : recorridos)
   {
      const std::string ruta = carpeta() + "/r1_" + std::to_string(k++) + ".txt";
      borrar(ruta);
      borrar(recuperacion(ruta));
      escribir(ruta, danado);
      const std::string t = recorrer(ruta, guion);
      CHECK_EQ(leer(ruta), danado);                         // los bytes originales siguen iguales
      CHECK(t.find("omitida") != std::string::npos);        // se aviso de la linea omitida
      if (!guion.empty() && guion != "0\n")
      {
         // Lo trabajado en la sesion no se pierde: queda en el archivo de recuperacion.
         InterfazConsola r(recuperacion(ruta), sinEntrada, sinSalida);
         CHECK(r.consultarDocente("1700000050") != nullptr);
         CHECK_EQ(r.getListaAsistencia().getTamano(), 11);
      }
      borrar(ruta);
      borrar(recuperacion(ruta));
   }
}

TEST(R1_archivo_valido_se_sigue_guardando_en_su_ruta)
{
   const std::string ruta = carpeta() + "/r1_valido.txt";
   borrar(ruta);
   borrar(recuperacion(ruta));
   escribir(ruta, pruebaBPlus());
   recorrer(ruta, "1\n1\n1700000050\nSteven\nSolis\nQuito\n0991234567\n0050\ns\n0\n0\n");
   CHECK(!fs::exists(recuperacion(ruta)));
   InterfazConsola r(ruta, sinEntrada, sinSalida);
   CHECK(r.consultarDocente("1700000050") != nullptr);
   CHECK(r.getAdvertenciasCarga().empty());
   borrar(ruta);
}

// R2. E18: cancelar la pregunta de reactivacion no deja ningun cambio grabado.
TEST(R2_actualizar_docente_inactivo_cancelar_no_graba_nada)
{
   std::string base = pruebaBPlus();
   const std::string activo = "1700000027|Fernando|Solis||||fsolis@espe.edu.ec|1";
   base.replace(base.find(activo), activo.size(), "1700000027|Fernando|Solis||||fsolis@espe.edu.ec|0");
   const std::string respuestas[] = { "0", "cancelar", "n", "s" };
   for (const std::string& resp : respuestas)
   {
      const std::string ruta = carpeta() + "/r2_" + resp + ".txt";
      borrar(ruta);
      escribir(ruta, base);
      const std::string t = recorrer(ruta, "1\n2\n1700000027\n\n\nPuembo\n\n\n" + resp + "\n0\n0\n");
      InterfazConsola r(ruta, sinEntrada, sinSalida);
      const Docente* d = r.consultarDocente("1700000027");
      CHECK(d != nullptr);
      if (!d) continue;
      if (resp == "0" || resp == "cancelar")
      {
         CHECK(t.find("Operación cancelada") != std::string::npos);
         CHECK_EQ(d->getDireccion(), std::string(""));      // nada grabado
         CHECK(!d->getActivo());
      }
      else
      {
         CHECK_EQ(d->getDireccion(), std::string("Puembo"));
         CHECK_EQ(d->getActivo(), resp == "s");             // n: se guarda la edicion y sigue inactivo
      }
      borrar(ruta);
   }
}

// R3. E08: el numero queda reservado para homonimos completos.
TEST(R3_correo_sin_numero_para_nombres_distintos_que_agotan_letras)
{
   const std::string ruta = carpeta() + "/r3.txt";
   borrar(ruta);
   {
      InterfazConsola s(ruta, sinEntrada, sinSalida);
      CHECK(s.registrarDocente("1700000050", "Andrea", "Solis", "Quito", "0991234567", "L00400010").exito);
      CHECK(s.registrarDocente("1700000068", "Antonio", "Solis", "Quito", "0991234567", "L00400011").exito);
      CHECK(s.registrarDocente("1700000076", "Anabel", "Solis", "Quito", "0991234567", "L00400012").exito);
      CHECK(s.registrarDocente("1700000084", "Ana", "Solis", "Quito", "0991234567", "L00400013").exito);
      // Segundo registro de Ana Solis con otra cedula: homonimo completo -> numero.
      CHECK(s.registrarDocente("1700000092", "Ana", "Solis", "Quito", "0991234567", "L00400014").exito);
   }
   InterfazConsola r(ruta, sinEntrada, sinSalida);   // los correos emitidos se conservan al recargar
   CHECK_EQ(r.consultarDocente("1700000050")->getEmail(), std::string("asolis@espe.edu.ec"));
   CHECK_EQ(r.consultarDocente("1700000068")->getEmail(), std::string("ansolis@espe.edu.ec"));
   CHECK_EQ(r.consultarDocente("1700000076")->getEmail(), std::string("anasolis@espe.edu.ec"));
   CHECK_EQ(r.consultarDocente("1700000084")->getEmail(), std::string("anasolisa@espe.edu.ec"));
   CHECK_EQ(r.consultarDocente("1700000092")->getEmail(), std::string("anasolisa1@espe.edu.ec"));
   // Ningun correo de una persona con nombre distinto lleva numero.
   for (const char* c : { "1700000050", "1700000068", "1700000076", "1700000084" })
   {
      const std::string e = r.consultarDocente(c)->getEmail();
      CHECK(e.find_first_of("0123456789") == std::string::npos);
   }
   borrar(ruta);
}

// R4. E13/E15: la interfaz publica solo permite altas nuevas completas.
TEST(R4_interfaz_publica_exige_aula_del_catalogo_y_conserva_la_historica_al_reasignar)
{
   const std::string ruta = carpeta() + "/r4.txt";
   borrar(ruta);
   escribir(ruta, pruebaBPlus());
   InterfazConsola s(ruta, sinEntrada, sinSalida);
   relojFijo(s);
   CHECK(s.generarNRC({ "Redes" }).exito);                                     // 32504
   CHECK(!s.asignarDocenteNRC("1700000035", 32504, { 2 }, 4, "").exito);       // sin aula
   CHECK(!s.asignarDocenteNRC("1700000035", 32504, { 2 }, 4, "A-101").exito);  // fuera del catalogo
   CHECK(!s.validarAsignacion("1700000035", 32504, { 2 }, 4, "Aula 9").empty());
   CHECK(s.consultarNRC(32504)->estaDisponible());
   CHECK(s.asignarDocenteNRC("1700000035", 32504, { 2 }, 4, "laboratorio 1").exito);
   CHECK_EQ(s.consultarNRC(32504)->getAula(), std::string("Laboratorio 1"));    // nombre del catalogo
   // La reasignacion conserva el aula historica A-101 (no se renombra).
   CHECK(s.reasignarNRC(32500, "1700000035").exito);
   CHECK_EQ(s.consultarNRC(32500)->getAula(), std::string("A-101"));
   // Alta nueva: los seis datos son obligatorios (no existe alta publica con tres).
   CHECK(!s.registrarDocente("1700000050", "Ana", "Mora", "", "", "").exito);
   CHECK(s.consultarDocente("1700000050") == nullptr);
   borrar(ruta);
   borrar(recuperacion(ruta));
}

// R5. E20: ademas de la lista de conexiones, el menu dibuja el grafo en consola
// con los siete vertices, los pesos en las aristas y la ruta marcada.
TEST(R5_mapa_dibuja_vertices_aristas_y_ruta_marcada)
{
   const std::string ruta = carpeta() + "/r5.txt";
   borrar(ruta);
   escribir(ruta, pruebaBPlus());
   std::istringstream entrada("4\n7\nENTRADA\ng404\n0\n0\n");
   std::ostringstream salida;
   InterfazConsola s(ruta, entrada, salida);
   relojFijo(s);
   s.ejecutar();
   const std::string t = salida.str();
   // Mapa sin ruta (antes de elegir origen y destino).
   CHECK(t.find("[G404]------- 25 -------[G405]------- 60 -------[G406]") != std::string::npos);
   CHECK(t.find("[Laboratorio 1]") != std::string::npos);
   CHECK(t.find("[Pasillo]") != std::string::npos);
   CHECK(t.find("[G407]") != std::string::npos);
   CHECK(t.find("+------- 80 --------[Entrada]-------- 50 -------+") != std::string::npos);
   // Mapa con la ruta minima (*) y la alternativa (o); el tramo comun con @.
   CHECK(t.find("[G404]******* 25 *******[G405]") != std::string::npos);
   CHECK(t.find("[Laboratorio 1]oooo 30 oooo[Pasillo]") != std::string::npos);
   CHECK(t.find("@ 35 m") != std::string::npos);
   CHECK(t.find("[*] ruta mínima") != std::string::npos);
   // Se conservan la lista y los calculos anteriores.
   CHECK(t.find("Total: 35 + 20 + 25 = 80 m") != std::string::npos);
   CHECK(t.find("Total: 35 + 30 + 40 = 105 m") != std::string::npos);
   CHECK(t.find("[@] Pasillo") != std::string::npos);
   // Ninguna linea del dibujo supera 80 columnas.
   std::istringstream lineas(t);
   std::string l;
   bool cabe = true;
   while (std::getline(lineas, l))
      if (l.find("[G404]") != std::string::npos && l.size() > 80) cabe = false;
   CHECK(cabe);
   borrar(ruta);
}
