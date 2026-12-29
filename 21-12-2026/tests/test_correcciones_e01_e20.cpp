/***********************************************************************
 * Module:  test_correcciones_e01_e20.cpp
 * Purpose: Pruebas de regresion de las correcciones E01 a E20 (aprobadas
 *          el 18/12/2026) y de los escenarios de aceptacion 1 a 5 del
 *          prompt de correccion. Todos los datos son FICTICIOS y se
 *          escriben en archivos temporales (nunca en datos.txt real).
 *          El reloj se fija con setReloj: nunca se cambia la hora del equipo.
 ***********************************************************************/

#include "mini_test.h"
#include "acceso_pruebas.h"

#include "../src/Consola.h"
#include "../src/Docente.h"
#include "../src/Fecha.h"
#include "../src/FranjaHoraria.h"
#include "../src/InterfazConsola.h"
#include "../src/MapaRutas.h"
#include "../src/Validaciones.h"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <streambuf>

namespace fs = std::filesystem;

namespace
{
   using T = InterfazConsola::TipoMarcacion;
   // Cedulas ficticias con digito verificador valido.
   const std::string C_SOLIS = "1700000027";
   const std::string C_ANA = "1700000035";
   const std::string C_E1 = "1700000050", C_E2 = "1700000068", C_E3 = "1700000076",
                     C_E4 = "1700000084", C_E5 = "1700000092", C_E6 = "1700000100";

   std::istringstream vacio;
   std::ostringstream nulo;

   class Copia
   {
   public:
      std::string ruta;
      explicit Copia(const std::string& nombre)
      {
         const fs::path dir = fs::temp_directory_path() / ("asistencia_u2_e01_e20_" + mini_test::sufijoEjecucion());
         std::error_code ec;
         fs::create_directories(dir, ec);
         ruta = (dir / (nombre + ".txt")).string();
         fs::remove(ruta, ec);
         fs::remove(ruta + ".tmp", ec);
      }
      ~Copia() { std::error_code ec; fs::remove(ruta, ec); fs::remove(ruta + ".tmp", ec); }
      void escribir(const std::string& c) const { std::ofstream(ruta, std::ios::binary) << c; }
      std::string leer() const
      {
         std::ifstream f(ruta, std::ios::binary);
         std::stringstream ss;
         ss << f.rdbuf();
         return ss.str();
      }
   };

   void reloj(InterfazConsola& s, const Fecha& f, const Tiempo& t)
   {
      s.setReloj([f, t](Fecha& ff, Tiempo& tt) { ff = f; tt = t; });
   }

   bool contiene(const std::string& texto, const std::string& parte) { return texto.find(parte) != std::string::npos; }

   // Copia FICTICIA de prueba_bplus.txt (kit de correccion): 2 docentes, 4 NRC y
   // 11 asistencias. Se guarda igual en ejemplos/prueba_bplus.txt.
   const char* PRUEBA_BPLUS =
      "# Sistema de Control de Asistencia Docente - datos persistentes (UTF-8)\n"
      "# No editar mientras el programa esta abierto. Campos separados por '|'.\n"
      "[META]\nversion|3\nsiguienteNRC|32504\n"
      "[DOCENTES]\n"
      "1700000027|Fernando|Solis||||fsolis@espe.edu.ec|1\n"
      "1700000035|Ana|Bravo||||abravo@espe.edu.ec|1\n"
      "[FRANJAS]\n"
      "1|07:00:00|09:00:00|10|1\n2|09:00:00|11:00:00|10|1\n3|11:00:00|13:00:00|10|1\n"
      "4|13:00:00|15:00:00|10|1\n5|15:00:00|17:00:00|10|1\n6|17:00:00|19:00:00|10|1\n"
      "7|19:00:00|21:00:00|10|1\n"
      "[NRC]\n"
      "32500|Estructura de Datos|A-101|1,3,5|1700000027|2|17/12/2026\n"
      "32501|Estructura de Datos|A-102|1,3,5|1700000027|1|17/12/2026\n"
      "32502|Poo|A-103|1,2,3,4|1700000027|3|17/12/2026\n"
      "32503|Fundamentos de Programacion|A-104|5|1700000027|3|17/12/2026\n"
      "[HISTORIAL_NRC]\n"
      "[ASISTENCIAS]\n"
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

   // Ancho visible maximo (en caracteres, no bytes) de las lineas de un texto.
   // Se omite el mensaje final con la ruta temporal: con entrada redirigida no hay
   // eco del Enter y queda pegado a la indicacion (en la terminal real va en otra linea).
   size_t anchoMaximo(const std::string& texto)
   {
      size_t maximo = 0;
      std::istringstream ss(texto);
      for (std::string l; std::getline(ss, l);)
      {
         if (l.find("Datos guardados en") != std::string::npos) continue;
         const size_t n = validacion::contarCaracteres(l);
         if (n > maximo) maximo = n;
      }
      return maximo;
   }

   // Entrada que copia en la salida el Enter de cada respuesta (como una terminal):
   // asi cada indicacion termina su linea y no se pega al mensaje siguiente al medir
   // anchos. El texto escrito por el usuario no se copia: es suyo, no del programa.
   class EntradaConEco : public std::streambuf
   {
   public:
      EntradaConEco(const std::string& d, std::ostream& e) : datos(d), pos(0), eco(e) {}
   protected:
      int_type underflow() override { return pos < datos.size() ? traits_type::to_int_type(datos[pos]) : traits_type::eof(); }
      int_type uflow() override
      {
         if (pos >= datos.size()) return traits_type::eof();
         const char c = datos[pos++];
         if (c == '\n') eco << c;   // solo el Enter: lo escrito por el usuario no cuenta como salida
         return traits_type::to_int_type(c);
      }
   private:
      std::string datos;
      size_t pos;
      std::ostream& eco;
   };

   // Alta completa (E15) para las pruebas.
   bool alta(InterfazConsola& s, const std::string& cedula, const std::string& nombre, const std::string& apellidos,
             const std::string& carneSufijo)
   {
      return s.registrarDocente(cedula, nombre, apellidos, "Quito centro", "0991234567", "L0040" + carneSufijo).exito;
   }
} // namespace

// ============================ E01 / E02 ============================

TEST(E01_E02_opciones_de_menu_de_un_solo_digito)
{
   CHECK(validacion::esOpcionMenu("0", 4));
   CHECK(validacion::esOpcionMenu("4", 4));
   const char* malas[] = { "01", "0001", "00", "5", "9", "99", "-1", "1.5", "a", "@", " 1", "1 ", "", "١" };
   for (const char* m : malas) CHECK(!validacion::esOpcionMenu(m, 4));
   CHECK(!validacion::esOpcionMenu(std::string(5000, '1'), 4));

   Copia a("e01_menu");
   std::istringstream entrada("01\n0001\n8\n99\n-1\n1.5\nx\n#\n \n\n" + std::string(3000, '7') + "\n3\n01\n0\n0\n");
   std::ostringstream salida;
   InterfazConsola s(a.ruta, entrada, salida);
   s.ejecutar();
   const std::string t = salida.str();
   size_t avisos = 0;
   for (size_t p = t.find("Opción incorrecta"); p != std::string::npos; p = t.find("Opción incorrecta", p + 1)) ++avisos;
   CHECK_EQ(avisos, static_cast<size_t>(12));            // 11 en el menu principal y 01 en Listados
   CHECK(contiene(t, "Datos guardados"));                // el 0 aislado si sale
   CHECK(!contiene(t, "Registrar docente"));             // ninguna opcion invalida abrio el submenu 1
   CHECK(contiene(t, "Todos los docentes"));             // el 3 valido si abrio Listados
}

// ============================ E03 ============================

TEST(E03_historial_programada_vigente_cerrado_y_anulado)
{
   Copia a("e03_hist");
   InterfazConsola s(a.ruta, vacio, nulo);
   reloj(s, Fecha(14, 12, 2026), Tiempo(8, 0, 0));
   CHECK(alta(s, C_SOLIS, "Fernando", "Solís", "1245"));
   CHECK(alta(s, C_E1, "Steven", "Solís", "0001"));
   CHECK(s.generarNRC({ "Estructura de Datos" }).exito);
   CHECK(s.asignarDocenteNRC(C_SOLIS, 32500, { 5 }, 3, "G407").exito);
   CHECK(contiene(s.historialAsignaciones(32500), "Vigente desde 14/12/2026"));
   reloj(s, Fecha(18, 12, 2026), Tiempo(13, 10, 0));
   CHECK(s.reasignarNRC(32500, C_E1).exito);
   const std::string h = s.historialAsignaciones(32500);
   CHECK(contiene(h, "14/12/2026 al 18/12/2026 (cerrado, incluye el último día)"));
   CHECK(contiene(h, "Programada desde 19/12/2026 (reservada: aún no se puede marcar)"));
   CHECK(!contiene(h, "a hoy"));
   CHECK(contiene(h, "G407"));
   // Se libera el mismo dia, antes de que empiece: el periodo queda anulado.
   CHECK(s.liberarNRC(C_E1, 32500).exito);
   CHECK(contiene(s.historialAsignaciones(32500), "Anulada"));
   CHECK(contiene(s.historialAsignaciones(32500), "no cubre ningún día"));
}

// ============================ E04 ============================

TEST(E04_limites_silenciosos_sin_convertir_negativos_ni_decimales)
{
   std::string linea;
   {
      std::ostringstream eco;
      CHECK(consola::procesarEntradaInteractiva("-5\n", eco, linea, 2, consola::CAMPO_DIGITOS));
      CHECK(linea != "5");
      CHECK(!validacion::esCantidadNRC(linea, 50));
      CHECK(!contiene(eco.str(), "-"));
   }
   {
      std::ostringstream eco;
      CHECK(consola::procesarEntradaInteractiva("1.5\n", eco, linea, 2, consola::CAMPO_DIGITOS));
      CHECK(linea != "15");
      CHECK(!validacion::esCantidadNRC(linea, 50));
   }
   {
      std::ostringstream eco;   // exceso: el sexto digito no se ve y no hay aviso
      CHECK(consola::procesarEntradaInteractiva("123456\n", eco, linea, 5, consola::CAMPO_DIGITOS));
      CHECK_EQ(eco.str(), std::string("12345\n"));
      CHECK(!contiene(eco.str(), "Tope"));
      CHECK(!contiene(eco.str(), "[!]"));
      CHECK(!validacion::esCodigoNRC(linea));            // pide corregir, no recorta en silencio
   }
   {
      std::ostringstream eco;   // Backspace despues del exceso recupera el dato
      CHECK(consola::procesarEntradaInteractiva("123456\b5\n", eco, linea, 5, consola::CAMPO_DIGITOS));
      CHECK_EQ(linea, std::string("12345"));
   }
}

// ============================ E05 / E06 ============================

TEST(E05_filtro_de_nombres_al_escribir)
{
   std::string linea;
   {
      std::ostringstream eco;
      CHECK(consola::procesarEntradaInteractiva("Steven123\n", eco, linea, 50, consola::CAMPO_NOMBRE));
      CHECK_EQ(linea, std::string("Steven"));
      CHECK(!contiene(eco.str(), "1"));
   }
   {
      std::ostringstream eco;
      CHECK(consola::procesarEntradaInteractiva(" Juan  Carlos#\n", eco, linea, 50, consola::CAMPO_NOMBRE));
      CHECK_EQ(linea, std::string("Juan Carlos"));
   }
   {
      std::ostringstream eco;
      CHECK(consola::procesarEntradaInteractiva("Ñúñez\b\n", eco, linea, 50, consola::CAMPO_NOMBRE));
      CHECK_EQ(linea, std::string("Ñúñe"));
      CHECK(validacion::esUtf8Valido(linea));
   }
   {
      std::ostringstream eco;
      CHECK(consola::procesarEntradaInteractiva("María José de la Cruz\n", eco, linea, 50, consola::CAMPO_NOMBRE));
      CHECK_EQ(linea, std::string("María José de la Cruz"));
   }
   CHECK(validacion::esNombrePropio("Ana María"));
   CHECK(!validacion::esNombrePropio("A María"));          // dos letras por palabra
   CHECK(!validacion::esNombrePropio("Ana  María"));       // sin espacios dobles
}

TEST(E06_nombres_con_mayuscula_inicial_al_crear_y_actualizar)
{
   CHECK_EQ(validacion::normalizarNombrePropio("StEvEN sOLÍs"), std::string("Steven Solís"));
   CHECK_EQ(validacion::normalizarNombrePropio("jOsÉ mArÍA"), std::string("José María"));
   CHECK_EQ(validacion::normalizarNombrePropio("ÑUÑEZ de LA cruz"), std::string("Ñuñez de la Cruz"));
   Copia a("e06");
   InterfazConsola s(a.ruta, vacio, nulo);
   CHECK(s.registrarDocente(C_E1, "StEvEN", "sOLÍs", "Quito", "0991234567", "L00400001").exito);
   CHECK_EQ(s.consultarDocente(C_E1)->getNombre(), std::string("Steven"));
   CHECK_EQ(s.consultarDocente(C_E1)->getApellidos(), std::string("Solís"));
   CHECK_EQ(s.consultarDocente(C_E1)->getEmail(), std::string("ssolis@espe.edu.ec"));   // correo en minusculas
   CHECK_EQ(s.consultarDocente(C_E1)->getIdCarnet(), std::string("L00400001"));        // codigos intactos
   CHECK(s.actualizarDocente(C_E1, "jOsÉ mArÍA", "sOLÍs", "Quito", "0991234567", "L00400001").exito);
   CHECK_EQ(s.consultarDocente(C_E1)->getNombre(), std::string("José María"));
   CHECK_EQ(s.consultarDocente(C_E1)->getEmail(), std::string("ssolis@espe.edu.ec"));   // correo conservado
}

// ============================ E07 ============================

TEST(E07_carne_vacio_se_muestra_sin_asignar_y_no_se_guarda_el_texto)
{
   Copia a("e07");
   a.escribir(PRUEBA_BPLUS);
   std::istringstream entrada("4\n1\n1700000027\n0\n0\n");
   std::ostringstream salida;
   {
      InterfazConsola s(a.ruta, entrada, salida);
      s.ejecutar();
      CHECK(s.consultarDocente(C_SOLIS)->getIdCarnet().empty());
   }
   CHECK(contiene(salida.str(), "Carné    : Sin asignar"));
   CHECK(!contiene(a.leer(), "Sin asignar"));
   std::ostringstream texto;
   texto << *InterfazConsola(a.ruta, vacio, nulo).consultarDocente(C_SOLIS);
   CHECK(contiene(texto.str(), "Sin asignar"));
}

// ============================ E08 ============================

TEST(E08_tabla_de_correos_aprobada_y_cedula_duplicada)
{
   Copia a("e08");
   {
      InterfazConsola s(a.ruta, vacio, nulo);
      CHECK(alta(s, C_E1, "Steven", "Solís", "0001"));
      CHECK(alta(s, C_E2, "Santiago", "Solís", "0002"));
      CHECK(alta(s, C_E3, "Sebastián", "Solís", "0003"));
      CHECK(alta(s, C_E4, "Fernando", "Solís", "0004"));
      // Cedula repetida: se rechaza ANTES de generar el correo (no consume fsolis1).
      CHECK(!alta(s, C_E4, "Fernando", "Solís", "0009"));
      CHECK_EQ(s.correoPropuesto("Fernando", "Solís"), std::string("fsolis1@espe.edu.ec"));
      CHECK(alta(s, C_E5, "Fernando", "Solís", "0005"));
      CHECK(alta(s, C_E6, "Fernando", "Solís", "0006"));
   }
   InterfazConsola r(a.ruta, vacio, nulo);   // tras reiniciar se conservan
   CHECK_EQ(r.consultarDocente(C_E1)->getEmail(), std::string("ssolis@espe.edu.ec"));
   CHECK_EQ(r.consultarDocente(C_E2)->getEmail(), std::string("sasolis@espe.edu.ec"));
   CHECK_EQ(r.consultarDocente(C_E3)->getEmail(), std::string("sesolis@espe.edu.ec"));
   CHECK_EQ(r.consultarDocente(C_E4)->getEmail(), std::string("fsolis@espe.edu.ec"));
   CHECK_EQ(r.consultarDocente(C_E5)->getEmail(), std::string("fsolis1@espe.edu.ec"));
   CHECK_EQ(r.consultarDocente(C_E6)->getEmail(), std::string("fsolis2@espe.edu.ec"));
   // Nombres y apellidos compuestos.
   CHECK_EQ(r.correoPropuesto("María José", "De la Cruz Andrade"), std::string("mdelacruz@espe.edu.ec"));
   CHECK_EQ(r.correoPropuesto("Sara", "Solís Vega"), std::string("sarsolis@espe.edu.ec"));
}

// ============================ E09 ============================

TEST(E09_cantidad_de_nrc_y_codigos_no_consumidos)
{
   CHECK(validacion::esCantidadNRC("1", 50));
   CHECK(validacion::esCantidadNRC("50", 50));
   const char* malas[] = { "", "0", "05", "-1", "1.5", "51", "99", "abc", "100", " 5" };
   for (const char* m : malas) CHECK(!validacion::esCantidadNRC(m, 50));
   Copia a("e09");
   std::istringstream entrada(
      "1\n"
      "4\n0\n"                         // 0 vuelve: no genera
      "4\n05\n51\n-1\n\n2\nPOO\n0\n"   // rechazos y luego 0 en una materia cancela
      "4\n2\nPOO\nRedes\nn\n"          // no confirma
      "0\n0\n");
   std::ostringstream salida;
   InterfazConsola s(a.ruta, entrada, salida);
   s.ejecutar();
   CHECK(s.getListaNRC().estaVacia());
   CHECK_EQ(s.getSiguienteCodigoNRC(), 32500);
   CHECK(contiene(salida.str(), "sin ceros a la izquierda"));
   CHECK(contiene(salida.str(), "Operación cancelada"));
}

// ============================ E10 / E11 ============================

TEST(E10_E11_nombres_de_materia)
{
   const char* malas[] = { "123456", "@@@", "---", "ESTRUCTURAS123", "123Estructuras", "A", "Programación  2",
                           "Programación 2a", "Cálculo 1 2" };
   for (const char* m : malas) CHECK(!validacion::esNombreMateria(m));
   CHECK(validacion::esNombreMateria("Programación 2"));
   CHECK(validacion::esNombreMateria("Cálculo 1"));
   CHECK(validacion::esNombreMateria("POO"));
   CHECK_EQ(validacion::normalizarMateria("eStrUCtUra De DaTos"), std::string("Estructura de Datos"));
   CHECK_EQ(validacion::normalizarMateria("POO"), std::string("POO"));
   CHECK_EQ(validacion::normalizarMateria("programación 2"), std::string("Programación 2"));
   // E11: se cuentan caracteres, no bytes (80 letras con tilde = 160 bytes).
   std::string ochenta;
   for (int i = 0; i < 80; ++i) ochenta += "á";
   CHECK(validacion::esNombreMateria(ochenta));
   CHECK(!validacion::esNombreMateria(ochenta + "á"));
   CHECK(validacion::esNombreMateria("Áb"));
   CHECK(!validacion::esNombreMateria(std::string("Ab\xC3")));      // UTF-8 invalido
   Copia a("e10");
   InterfazConsola s(a.ruta, vacio, nulo);
   CHECK(!s.generarNRC({ "Redes", "123456" }).exito);                 // todo o nada
   CHECK(s.getListaNRC().estaVacia());
   CHECK(s.generarNRC({ "eStrUCtUra De DaTos" }).exito);
   CHECK_EQ(s.consultarNRC(32500)->getNombreMateria(), std::string("Estructura de Datos"));
}

// ============================ E12 ============================

TEST(E12_solo_cuatro_franjas_nuevas_y_carga_de_franjas_antiguas)
{
   CHECK_EQ(FranjaHoraria::NUM_FRANJAS_ASIGNABLES, 4);
   Copia a("e12");
   {
      InterfazConsola s(a.ruta, vacio, nulo);
      for (int id = 1; id <= 4; ++id) CHECK(s.consultarFranja(id) != nullptr);
      CHECK(s.consultarFranja(5) == nullptr);
      CHECK(!s.registrarFranjaAutorizada(5).exito);
      CHECK(alta(s, C_SOLIS, "Fernando", "Solís", "1245"));
      CHECK(s.generarNRC({ "POO" }).exito);
      CHECK(!s.asignarDocenteNRC(C_SOLIS, 32500, { 1 }, 5, "G404").exito);
      CHECK(s.consultarNRC(32500)->estaDisponible());
   }
   Copia b("e12_antiguo");
   b.escribir(PRUEBA_BPLUS);
   InterfazConsola s(b.ruta, vacio, nulo);
   CHECK(s.consultarFranja(7) != nullptr);                     // se siguen leyendo
   CHECK(!s.cambiarEstadoFranja(7, true).exito);
   CHECK(s.consultarNRC(32500)->getAula() == "A-101");           // aula historica intacta
}

// ============================ E13 / E14 / E16 ============================

TEST(E13_E14_E16_menu_de_aulas_ficha_resumida_y_aviso_temprano)
{
   Copia a("e13");
   std::ostringstream salida;
   std::istringstream entrada(
      "1\n"
      "5\n1700000027\n32500\n1,3,5\n2\n\n7\n1\ns\n"        // Enter no es "sin aula"; 7 no existe; 1 = G404
      "5\n1700000084\n32501\n1\n2\n1\n2\ns\n"             // G404 ocupada el lunes 09-11 -> elige G405
      "5\n1700000027\n32503\n1\n3,5\n1\n2\ns\n"           // lunes lleno (3/3): aviso antes de franja
      "0\n0\n");
   InterfazConsola s(a.ruta, entrada, salida);
   reloj(s, Fecha(14, 12, 2026), Tiempo(8, 0, 0));
   CHECK(s.registrarDocente(C_SOLIS, "Fernando", "Solís", "puembo", "0987654321", "L00401245").exito);
   CHECK(alta(s, C_E4, "Ana", "Bravo", "0002"));
   CHECK(s.generarNRC({ "Estructura de Datos", "Estructura de Datos", "POO", "Redes" }).exito);
   CHECK(s.asignarDocenteNRC(C_SOLIS, 32502, { 1 }, 1, "G406").exito);
   CHECK(AccesoPruebas::registrarNRC(s,32600, "Fundamentos", "A-101", { 1 }, 3, C_SOLIS).exito);   // aula antigua permitida en la logica
   s.ejecutar();
   const std::string t = salida.str();
   CHECK(contiene(t, "========== AULAS DISPONIBLES ==========\n\n1. G404\n2. G405\n3. G406\n4. G407\n5. Laboratorio 1"));
   CHECK(contiene(t, "0. Volver\n9. Guardar y salir del sistema\nSeleccione un aula: "));
   CHECK(contiene(t, "1. G404  (ocupada el Lunes por el NRC 32500)"));
   CHECK(contiene(t, "ya tiene tres franjas el Lunes"));
   // E14: la ficha de asignacion no muestra telefono, direccion ni carne.
   CHECK(!contiene(t, "0987654321"));
   CHECK(!contiene(t, "puembo"));
   CHECK(!contiene(t, "L00401245"));
   CHECK(contiene(t, "fsolis@espe.edu.ec"));
   CHECK(contiene(t, "El docente aún no tiene NRC asignados"));
   CHECK_EQ(s.consultarNRC(32500)->getAula(), std::string("G404"));
   CHECK_EQ(s.consultarNRC(32501)->getAula(), std::string("G405"));
   CHECK_EQ(s.consultarNRC(32503)->getAula(), std::string("G405"));
   CHECK_EQ(s.consultarNRC(32600)->getAula(), std::string("A-101"));
   CHECK_EQ(s.franjasDelDocenteEnDia(C_SOLIS, 1), 3);
}

// ============================ E15 ============================

TEST(E15_registro_completo_con_correo_real_antes_de_confirmar)
{
   Copia a("e15");
   std::istringstream entrada(
      "1\n"
      "1\n1700000050\nStEvEN\nsOLÍs\nab\nQuito centro\n0891234567\n0991234567\n0001\nn\n"   // no confirma
      "1\n1700000050\nStEvEN\nsOLÍs\nQuito centro\n022345678\n0001\ns\n"                    // confirma
      "1\n1700000068\nSantiago\nSolís\nQuito\n0991234568\n0001\n0002\ns\n"                   // carne repetido
      "0\n0\n");
   std::ostringstream salida;
   InterfazConsola s(a.ruta, entrada, salida);
   s.ejecutar();
   const std::string t = salida.str();
   CHECK(contiene(t, "========== REGISTRAR DOCENTE =========="));
   CHECK(contiene(t, "DATOS PERSONALES\nCédula: "));
   CHECK(contiene(t, "DATOS INSTITUCIONALES\nCarné: L0040"));
   CHECK(contiene(t, "Correo: ssolis@espe.edu.ec (generado automáticamente)\nEstado: ACTIVO"));
   CHECK(contiene(t, "¿Confirmar registro? (s/n, 0 para volver): "));
   CHECK(contiene(t, "Registro cancelado: no se guardó ningún dato."));
   CHECK(contiene(t, "Teléfono incorrecto"));
   CHECK(contiene(t, "ya pertenece al docente"));
   const Docente* d = s.consultarDocente("1700000050");
   CHECK(d != nullptr);
   if (!d) return;
   CHECK_EQ(d->getNombre() + " " + d->getApellidos(), std::string("Steven Solís"));
   CHECK_EQ(d->getTelefono(), std::string("022345678"));
   CHECK_EQ(d->getIdCarnet(), std::string("L00400001"));
   CHECK(d->getActivo());
   CHECK_EQ(s.consultarDocente("1700000068")->getEmail(), std::string("sasolis@espe.edu.ec"));
   // Logica: los seis datos son obligatorios.
   CHECK(!s.registrarDocente(C_E3, "Ana", "Mora", "", "0991234567", "L00400003").exito);
   CHECK(!s.registrarDocente(C_E3, "Ana", "Mora", "Quito", "", "L00400003").exito);
   CHECK(!s.registrarDocente(C_E3, "Ana", "Mora", "Quito", "0991234567", "").exito);
   CHECK(!s.registrarDocente(C_E3, "Ana", "Mora", "Qu", "0991234567", "L00400003").exito);
   CHECK(!s.registrarDocente(C_E3, "Ana", "Mora", "Quito", "1991234567", "L00400003").exito);
   CHECK(s.consultarDocente(C_E3) == nullptr);
}

// ============================ E17 ============================

TEST(E17_ventanas_de_entrada_y_salida)
{
   Copia a("e17");
   InterfazConsola s(a.ruta, vacio, nulo);
   reloj(s, Fecha(14, 12, 2026), Tiempo(6, 0, 0));
   CHECK(alta(s, C_SOLIS, "Fernando", "Solís", "1245"));
   CHECK(s.generarNRC({ "Estructura de Datos", "Estructura de Datos" }).exito);
   CHECK(s.asignarDocenteNRC(C_SOLIS, 32500, { 1, 2, 3 }, 1, "G404").exito);   // 07-09
   CHECK(s.asignarDocenteNRC(C_SOLIS, 32501, { 1, 2, 3 }, 2, "G405").exito);   // 09-11
   const Fecha lun(14, 12, 2026), mar(15, 12, 2026), mie(16, 12, 2026);
   CHECK(!s.registrarMarcacion(C_SOLIS, 32500, T::ENTRADA, lun, Tiempo(7, 11, 0)).exito);   // fuera de ventana
   CHECK(!s.registrarMarcacion(C_SOLIS, 32500, T::ENTRADA, lun, Tiempo(6, 49, 59)).exito);
   CHECK(s.registrarMarcacion(C_SOLIS, 32500, T::ENTRADA, lun, Tiempo(7, 10, 0)).exito);     // inclusivo
   CHECK(!s.registrarMarcacion(C_SOLIS, 32500, T::SALIDA, lun, Tiempo(8, 49, 59)).exito);
   CHECK(!s.registrarMarcacion(C_SOLIS, 32500, T::SALIDA, lun, Tiempo(9, 10, 1)).exito);
   CHECK(s.registrarMarcacion(C_SOLIS, 32500, T::SALIDA, lun, Tiempo(8, 59, 59)).exito);
   CHECK(s.consultarRegistro(C_SOLIS, 32500, lun)->getEstado());                             // COMPLETO
   // 08:55 del martes: conviven la salida de 07-09 y la entrada de 09-11.
   CHECK(s.registrarMarcacion(C_SOLIS, 32500, T::ENTRADA, mar, Tiempo(6, 50, 0)).exito);
   CHECK(s.registrarMarcacion(C_SOLIS, 32500, T::SALIDA, mar, Tiempo(8, 55, 0)).exito);
   CHECK(s.registrarMarcacion(C_SOLIS, 32501, T::ENTRADA, mar, Tiempo(8, 55, 0)).exito);
   CHECK(s.registrarMarcacion(C_SOLIS, 32501, T::SALIDA, mar, Tiempo(10, 55, 0)).exito);
   CHECK(s.consultarRegistro(C_SOLIS, 32501, mar)->getEstado());
   // Salida sin entrada: queda INCOMPLETO.
   CHECK(s.registrarMarcacion(C_SOLIS, 32501, T::SALIDA, mie, Tiempo(10, 55, 0)).exito);
   CHECK(!s.consultarRegistro(C_SOLIS, 32501, mie)->getEstado());
}

TEST(E17_consola_filtra_y_confirma_la_clase_habilitada)
{
   Copia a("e17_consola");
   {
      InterfazConsola s(a.ruta, vacio, nulo);
      reloj(s, Fecha(14, 12, 2026), Tiempo(6, 0, 0));
      CHECK(alta(s, C_SOLIS, "Fernando", "Solís", "1245"));
      CHECK(s.generarNRC({ "Estructura de Datos", "Estructura de Datos" }).exito);
      CHECK(s.asignarDocenteNRC(C_SOLIS, 32500, { 2 }, 1, "G404").exito);
      CHECK(s.asignarDocenteNRC(C_SOLIS, 32501, { 2 }, 2, "G405").exito);
      CHECK(s.registrarMarcacion(C_SOLIS, 32500, T::ENTRADA, Fecha(15, 12, 2026), Tiempo(7, 0, 0)).exito);
   }
   {  // 08:55: salida -> solo 32500; entrada -> solo 32501
      std::istringstream entrada("2\n2\n1700000027\ns\n1\n1700000027\ns\n0\n0\n");
      std::ostringstream salida;
      InterfazConsola s(a.ruta, entrada, salida);
      reloj(s, Fecha(15, 12, 2026), Tiempo(8, 55, 0));
      s.ejecutar();
      const std::string t = salida.str();
      CHECK(contiene(t, "Clase habilitada: NRC 32500"));
      CHECK(contiene(t, "Clase habilitada: NRC 32501"));
      CHECK(contiene(t, "Salida registrada"));
      CHECK(contiene(t, "Entrada registrada"));
      CHECK(s.consultarRegistro(C_SOLIS, 32500, Fecha(15, 12, 2026))->getEstado());
   }
   {  // 07:11: ninguna clase habilitada y se explica la ventana
      std::istringstream entrada("2\n1\n1700000027\n0\n0\n");
      std::ostringstream salida;
      InterfazConsola s(a.ruta, entrada, salida);
      reloj(s, Fecha(22, 12, 2026), Tiempo(7, 11, 0));
      s.setAnchoConsola(120);   // el motivo cabe en una linea y se puede buscar entero
      s.ejecutar();
      CHECK(contiene(salida.str(), "no tiene ninguna clase habilitada"));
      CHECK(contiene(salida.str(), "se registra de 06:50:00 a 07:10:00"));
      CHECK(s.consultarRegistro(C_SOLIS, 32500, Fecha(22, 12, 2026)) == nullptr);
   }
   {  // Dia sin clases (lunes) y feriado (25/12)
      std::istringstream entrada("2\n1\n1700000027\n1\n0\n0\n");
      std::ostringstream salida;
      InterfazConsola s(a.ruta, entrada, salida);
      reloj(s, Fecha(21, 12, 2026), Tiempo(7, 0, 0));
      s.ejecutar();
      CHECK(contiene(salida.str(), "Hoy no tiene clases asignadas"));
      std::istringstream entrada2("2\n1\n0\n0\n");
      std::ostringstream salida2;
      InterfazConsola s2(a.ruta, entrada2, salida2);
      reloj(s2, Fecha(25, 12, 2026), Tiempo(7, 0, 0));
      s2.ejecutar();
      CHECK(contiene(salida2.str(), "Puede seguir haciendo consultas"));
   }
}

// ============================ E18 ============================

TEST(E18_cancelacion_universal_sin_cambios_parciales)
{
   Copia a("e18");
   std::istringstream entrada(
      "1\n"
      "1\n0\n"                                          // cero en la cedula: cancela
      "1\n0100000009\nAna\nMora\nQuito\n0\n"           // cero en el telefono: cancela todo el alta
      "1\n0100000009\nAna\nMora\nQuito\n022345678\n0003\n0\n"   // cero en la confirmacion
      "1\n0100000009\nAna\nMora\nQuito\n022345678\n0003\ns\n"   // cedula con 0 inicial NO cancela
      "0\n0\n");
   std::ostringstream salida;
   InterfazConsola s(a.ruta, entrada, salida);
   s.ejecutar();
   const std::string t = salida.str();
   size_t cancelaciones = 0;
   for (size_t p = t.find("Operación cancelada"); p != std::string::npos; p = t.find("Operación cancelada", p + 1)) ++cancelaciones;
   CHECK_EQ(cancelaciones, static_cast<size_t>(3));
   CHECK(contiene(t, "Datos guardados"));                // el 0 del menu principal sigue siendo guardar y salir
   CHECK_EQ(s.getListaDocentes().getTamano(), 1);
   CHECK(s.consultarDocente("0100000009") != nullptr);
}

// ============================ E19 ============================

TEST(E19_tablas_ajustadas_a_80_100_y_120_columnas)
{
   Copia a("e19");
   std::string larga = "Fundamentos de Programación Orientada a Objetos y Estructuras de Datos Avanzadas";
   while (validacion::contarCaracteres(larga) > 80) larga.pop_back();
   {
      InterfazConsola s(a.ruta, vacio, nulo);
      reloj(s, Fecha(14, 12, 2026), Tiempo(8, 0, 0));
      CHECK(s.registrarDocente(C_SOLIS, "María José Fernanda", "De la Cruz Andrade Villavicencio", "Quito",
                               "0991234567", "L00401245").exito);
      CHECK(s.generarNRC({ larga, "POO" }).exito);
      CHECK(s.asignarDocenteNRC(C_SOLIS, 32500, { 1, 2, 3, 4 }, 1, "Laboratorio 1").exito);
   }
   for (int ancho : { 80, 100, 120 })
   {
      std::istringstream entrada("3\n4\n1\n0\n4\n1\n1700000027\n0\n0\n");
      std::ostringstream salida;
      InterfazConsola s(a.ruta, entrada, salida);
      reloj(s, Fecha(14, 12, 2026), Tiempo(8, 0, 0));
      s.setAnchoConsola(ancho);
      s.ejecutar();
      CHECK(anchoMaximo(salida.str()) <= static_cast<size_t>(ancho));
      if (anchoMaximo(salida.str()) > static_cast<size_t>(ancho))
      {
         std::istringstream ss(salida.str());
         for (std::string l; std::getline(ss, l);)
            if (validacion::contarCaracteres(l) > static_cast<size_t>(ancho)) std::cout << "      [" << ancho << "] " << l << "\n";
      }
      CHECK(contiene(salida.str(), "Programación"));    // el valor no se pierde: sigue en otra linea
      if (ancho == 80) CHECK(contiene(salida.str(), "Avanzadas"));
   }
}

TEST(E19_todas_las_pantallas_caben_en_80_100_y_120_columnas)
{
   // Barrido con eco: listados, consultas, arbol B+, rutas, registro, actualizacion,
   // generacion, asignacion, marcacion, liberacion y franjas. Ninguna linea puede
   // pasar del ancho indicado y ningun dato se corta (sigue en otra linea).
   const std::string guion =
      "3\n1\n2\n3\n4\n0\n"                                                       // listados
      "4\n1\n1700000027\n2\n21/12/2026\n3\n01/12/2026\n31/01/2027\n"             // docente, fecha, feriados
      "4\n21/12/2026\n09:00\n5\n21/12/2026\n23/12/2026\nEstructura de Datos\n"   // binaria y B+
      "6\n7\nEntrada\nG404\n8\n32503\n1\n18/12/2026\n0\n0\n"                         // arbol, rutas, proxima
      "1\n1\n1700000050\nMaría José Fernanda\nDe la Cruz Andrade Villavicencio\n"
      "Avenida General Rumiñahui y calle Ambato, conjunto residencial Los Pinos, casa 12\n0991234567\n0050\ns\n"
      "2\n1700000027\n\n\nPuembo, barrio central\n0987654321\n1245\n"
      "4\n1\nFundamentos de Programación Orientada a Objetos con Estructuras de Datos\ns\n"
      "5\n1700000050\n32504\n1,2,3,4,5\n4\n5\ns\n"
      "6\n1700000050\n32504\ns\n"
      "7\n2\n4\n0\n"                                                                 // franjas: desactivar 4
      "0\n2\n1\n1700000027\n0\n0\n";                                                 // marcacion sin clase
   Copia a("e19_barrido");
   for (int ancho : { 80, 100, 120 })
   {
      a.escribir(PRUEBA_BPLUS);
      std::ostringstream salida;
      EntradaConEco buf(guion, salida);
      std::istream entrada(&buf);
      InterfazConsola s(a.ruta, entrada, salida);
      reloj(s, Fecha(18, 12, 2026), Tiempo(10, 0, 0));
      s.setAnchoConsola(ancho);
      s.ejecutar();
      const std::string t = salida.str();
      CHECK(anchoMaximo(t) <= static_cast<size_t>(ancho));
      if (anchoMaximo(t) > static_cast<size_t>(ancho))
      {
         std::istringstream ss(t);
         for (std::string l; std::getline(ss, l);)
            if (validacion::contarCaracteres(l) > static_cast<size_t>(ancho) && !contiene(l, "Datos guardados en"))
               std::cout << "      [" << ancho << "] " << l << "\n";
      }
      CHECK(contiene(t, "Traza de la búsqueda"));
      CHECK(contiene(t, "K04 K07 K10"));
      CHECK(contiene(t, "80 m"));
      CHECK(contiene(t, "Villavicencio"));
      CHECK(!contiene(t, "Opción incorrecta"));   // el guion recorrio los menus sin perderse
      CHECK(s.consultarDocente("1700000050") != nullptr);
      CHECK(s.consultarNRC(32504) != nullptr && s.consultarNRC(32504)->estaDisponible());   // asignado y liberado
   }
}

TEST(E19_dibujo_del_arbol_BPlus_vacio_una_hoja_y_varios_niveles)
{
   Copia v("e19_vacio");
   InterfazConsola s0(v.ruta, vacio, nulo);
   CHECK(contiene(s0.describirArbolBPlus(), "El árbol B+ está vacío"));

   Copia u("e19_una");
   std::string una(PRUEBA_BPLUS);
   const size_t corte = una.find("1700000027|32501|21/12/2026");
   u.escribir(una.substr(0, corte));                      // solo 3 asistencias
   InterfazConsola s1(u.ruta, vacio, nulo);
   CHECK(contiene(s1.describirArbolBPlus(), "K01 K02 K03"));

   Copia b("e19_varios");
   b.escribir(PRUEBA_BPLUS);
   InterfazConsola s(b.ruta, vacio, nulo);
   const std::string d = s.describirArbolBPlus();
   CHECK(contiene(d, "Raíz"));
   CHECK(contiene(d, "Hoja 1"));
   CHECK(contiene(d, "Hoja 4"));
   CHECK(contiene(d, "Enlaces entre hojas"));
   CHECK(contiene(d, "Detalle de claves"));
   CHECK(!contiene(d, "Traza"));                           // no es la traza de la opcion 5
}

// ============================ E20 ============================

TEST(E20_grafo_con_pesos_y_rutas_marcadas)
{
   const auto m = mapa::matrizEjemplo();
   auto w = [&](const char* a, const char* b) { return m[mapa::indiceUbicacion(a)][mapa::indiceUbicacion(b)]; };
   CHECK_EQ(w("G404", "G405"), 25);
   CHECK_EQ(w("G404", "Lab1"), 40);
   CHECK_EQ(w("G405", "G406"), 60);
   CHECK_EQ(w("G405", "Pasillo"), 20);
   CHECK_EQ(w("G406", "G407"), 30);
   CHECK_EQ(w("G407", "Pasillo"), 25);
   CHECK_EQ(w("G407", "Entrada"), 50);
   CHECK_EQ(w("Lab1", "Pasillo"), 30);
   CHECK_EQ(w("Lab1", "Entrada"), 80);
   CHECK_EQ(w("Pasillo", "Entrada"), 35);
   CHECK_EQ(mapa::indiceUbicacion("laboratorio 1"), mapa::indiceUbicacion("LAB1"));
   CHECK_EQ(mapa::indiceUbicacion("g4"), mapa::indiceUbicacion("G404"));

   Copia a("e20");
   std::istringstream entrada("4\n7\nENTRADA\ng404\n0\n0\n");
   std::ostringstream salida;
   InterfazConsola s(a.ruta, entrada, salida);
   s.ejecutar();
   const std::string t = salida.str();
   CHECK(contiene(t, "Ruta mínima (Dijkstra): Entrada -> Pasillo -> G405 -> G404"));
   CHECK(contiene(t, "Total: 35 + 20 + 25 = 80 m"));
   CHECK(contiene(t, "Ruta alternativa: Entrada -> Pasillo -> Laboratorio 1 -> G404"));
   CHECK(contiene(t, "Total: 35 + 30 + 40 = 105 m"));
   CHECK(contiene(t, "Leyenda: [*]"));
   CHECK(contiene(t, "[@] Pasillo"));            // tramo comun a las dos rutas
   CHECK(contiene(t, "G404"));
}

// ===================== Escenarios de aceptacion =====================

TEST(Aceptacion_1_base_limpia_cancelar_lote_y_generar_cinco)
{
   Copia a("acept1");
   {
      std::istringstream entrada("1\n4\n3\nPOO\nRedes\ncancelar\n4\n2\nPOO\nRedes\nn\n0\n0\n");
      std::ostringstream salida;
      InterfazConsola s(a.ruta, entrada, salida);
      s.ejecutar();
      CHECK(s.getListaNRC().estaVacia());
      CHECK_EQ(s.getSiguienteCodigoNRC(), 32500);
   }
   {
      std::istringstream entrada("1\n4\n5\nEstructura de Datos\nEstructura de Datos\nPOO\nRedes\nCálculo 1\ns\n0\n0\n");
      std::ostringstream salida;
      InterfazConsola s(a.ruta, entrada, salida);
      s.ejecutar();
      CHECK(s.consultarNRC(32500) != nullptr && s.consultarNRC(32504) != nullptr);
   }
   InterfazConsola r(a.ruta, vacio, nulo);
   CHECK_EQ(r.getSiguienteCodigoNRC(), 32505);
   CHECK(r.consultarNRC(32505) == nullptr);
}

namespace
{
   // Escenario 2: mismo docente, 32500 y 32501 de Estructura de Datos.
   void prepararEscenario2(InterfazConsola& s)
   {
      reloj(s, Fecha(14, 12, 2026), Tiempo(6, 0, 0));
      CHECK(s.registrarDocente(C_SOLIS, "Fernando", "Solis", "puembo", "0987654321", "L00401245").exito);
      CHECK(alta(s, C_ANA, "Ana", "Bravo", "0002"));
      CHECK(s.generarNRC({ "Estructura de Datos", "Estructura de Datos", "POO", "Fundamentos de Programación" }).exito);
      CHECK(s.asignarDocenteNRC(C_SOLIS, 32500, { 1, 3, 5 }, 2, "G404").exito);
      CHECK(s.asignarDocenteNRC(C_SOLIS, 32501, { 1, 3, 5 }, 1, "G405").exito);
      CHECK(s.asignarDocenteNRC(C_SOLIS, 32502, { 1, 2, 3, 4 }, 3, "G406").exito);
   }
} // namespace

TEST(Aceptacion_2_carga_3_1_3_1_3_y_rechazos_sin_cambios)
{
   Copia a("acept2");
   InterfazConsola s(a.ruta, vacio, nulo);
   prepararEscenario2(s);
   const auto r = s.asignarDocenteNRC(C_SOLIS, 32503, { 1 }, 4, "G407");       // cuarta franja del lunes
   CHECK(!r.exito);
   CHECK(s.consultarNRC(32503)->estaDisponible());
   CHECK(s.consultarNRC(32503)->getDiasClase().empty());
   CHECK(!s.asignarDocenteNRC(C_ANA, 32500, { 2 }, 4, "G404").exito);           // NRC ocupado
   CHECK(!s.asignarDocenteNRC(C_ANA, 32503, { 1 }, 2, "G404").exito);           // aula ocupada lunes 09-11
   CHECK(s.consultarNRC(32503)->estaDisponible());
   CHECK(s.asignarDocenteNRC(C_SOLIS, 32503, { 5 }, 3, "G407").exito);          // viernes 11-13
   const int esperado[] = { 3, 1, 3, 1, 3 };
   for (int dia = 1; dia <= 5; ++dia) CHECK_EQ(s.franjasDelDocenteEnDia(C_SOLIS, dia), esperado[dia - 1]);
   // Cruce del mismo docente: otro NRC el viernes 11-13.
   CHECK(s.generarNRC({ "Redes" }).exito);
   CHECK(!s.asignarDocenteNRC(C_SOLIS, 32504, { 2 }, 3, "Laboratorio 1").exito);
   CHECK(s.consultarNRC(32504)->estaDisponible());
}

TEST(Aceptacion_3_liberar_y_reasignar_el_18_12_2026)
{
   Copia a("acept3");
   {
      InterfazConsola s(a.ruta, vacio, nulo);
      prepararEscenario2(s);
      CHECK(s.asignarDocenteNRC(C_SOLIS, 32503, { 5 }, 3, "G407").exito);
      CHECK(s.registrarMarcacion(C_SOLIS, 32503, T::ENTRADA, Fecha(18, 12, 2026), Tiempo(11, 0, 0)).exito);
      CHECK(s.registrarMarcacion(C_SOLIS, 32503, T::SALIDA, Fecha(18, 12, 2026), Tiempo(12, 55, 0)).exito);
      reloj(s, Fecha(18, 12, 2026), Tiempo(13, 10, 0));
      CHECK(s.liberarNRC(C_SOLIS, 32503).exito);
      CHECK(s.asignarDocenteNRC(C_ANA, 32503, { 5 }, 3, "G407").exito);
   }
   InterfazConsola s(a.ruta, vacio, nulo);
   reloj(s, Fecha(18, 12, 2026), Tiempo(14, 0, 0));
   const std::string h = s.historialAsignaciones(32503);
   CHECK(contiene(h, "14/12/2026 al 18/12/2026 (cerrado, incluye el último día)"));
   CHECK(contiene(h, "Programada desde 19/12/2026"));
   CHECK(contiene(h, "Ana Bravo"));
   const auto prox = s.proximaClaseHabitual(32503, Fecha(18, 12, 2026));
   CHECK(prox.has_value());
   if (prox) CHECK(*prox == Fecha(8, 1, 2027));                 // 25/12 y 01/01 son feriados
   const auto clases = s.clasesProgramadasEn(Fecha(8, 1, 2027));
   bool hallado = false;
   for (const NRC* n : clases)
      if (n->getNrc() == 32503) { hallado = true; CHECK(n->getDocente() == s.consultarDocente(C_ANA)); }
   CHECK(hallado);
   CHECK(s.clasesProgramadasEn(Fecha(25, 12, 2026)).empty());
   CHECK(s.clasesProgramadasEn(Fecha(1, 1, 2027)).empty());
   // Las marcaciones anteriores no se transfieren.
   CHECK_EQ(s.contarAsistenciasDocente(C_ANA), 0);
   CHECK(s.consultarRegistro(C_SOLIS, 32503, Fecha(18, 12, 2026)) != nullptr);
   // Consola: la consulta del 08/01/2027 recupera docente, aula y horario del periodo.
   std::istringstream entrada("4\n2\n08/01/2027\n0\n0\n");
   std::ostringstream salida;
   InterfazConsola c(a.ruta, entrada, salida);
   reloj(c, Fecha(18, 12, 2026), Tiempo(14, 0, 0));
   c.ejecutar();
   CHECK(contiene(salida.str(), "Ana Bravo"));
   CHECK(contiene(salida.str(), "G407"));
}

TEST(Aceptacion_4_prueba_bplus_altura_hojas_y_consultas)
{
   Copia a("acept4");
   a.escribir(PRUEBA_BPLUS);
   InterfazConsola s(a.ruta, vacio, nulo);
   CHECK_EQ(s.getListaAsistencia().getTamano(), 11);
   CHECK(s.verificarArbolBPlus());
   CHECK_EQ(s.getAlturaBPlus(), 2);
   CHECK_EQ(s.getNumeroHojasBPlus(), 4);
   const std::string d = s.describirArbolBPlus();
   CHECK(contiene(d, "K04 K07 K10"));   // 3 separadores en la raiz
   CHECK_EQ(s.consultarAsistenciasBPlus(Fecha(21, 12, 2026), Fecha(23, 12, 2026), "Estructura de Datos").size(),
            static_cast<size_t>(4));
   CHECK(s.consultarAsistenciasBPlus(Fecha(21, 12, 2026), Fecha(23, 12, 2026), "Física").empty());
   CHECK(s.consultarAsistenciasBPlus(Fecha(1, 1, 2027), Fecha(31, 1, 2027)).empty());
   CHECK(s.consultarAsistenciasBPlus(Fecha(23, 12, 2026), Fecha(21, 12, 2026)).empty());   // rango invertido
   const auto porApellido = s.docentesOrdenados(true);
   const auto porCedula = s.docentesOrdenados(false);
   CHECK_EQ(porApellido.front()->getApellidos(), std::string("Bravo"));
   CHECK_EQ(porCedula.front()->getCedula(), C_SOLIS);
}

TEST(Aceptacion_5_actualizar_eliminar_desactivar_y_recargar)
{
   Copia a("acept5");
   a.escribir(PRUEBA_BPLUS);
   {
      InterfazConsola s(a.ruta, vacio, nulo);
      CHECK(s.actualizarDocente(C_SOLIS, "Fernando", "Solis", "puembo", "0987654321", "L00401245").exito);
      CHECK(s.eliminarDocente(C_ANA).exito);                  // sin historial: se elimina
      CHECK(s.consultarDocente(C_ANA) == nullptr);
      CHECK(s.eliminarDocente(C_SOLIS).exito);                // con historial: se desactiva
      CHECK(s.consultarDocente(C_SOLIS) != nullptr);
      CHECK(!s.consultarDocente(C_SOLIS)->getActivo());
      CHECK_EQ(s.contarAsistenciasDocente(C_SOLIS), 11);
      CHECK(s.guardarDatos());
   }
   InterfazConsola r(a.ruta, vacio, nulo);
   const Docente* f = r.consultarDocente(C_SOLIS);
   CHECK(f != nullptr);
   if (!f) return;
   CHECK_EQ(f->getDireccion(), std::string("puembo"));
   CHECK_EQ(f->getTelefono(), std::string("0987654321"));
   CHECK_EQ(f->getIdCarnet(), std::string("L00401245"));
   CHECK_EQ(f->getEmail(), std::string("fsolis@espe.edu.ec"));
   CHECK(!f->getActivo());
   CHECK_EQ(r.contarAsistenciasDocente(C_SOLIS), 11);
   CHECK(r.consultarDocente(C_ANA) == nullptr);
   CHECK_EQ(r.consultarNRC(32500)->getAula(), std::string("A-101"));     // aula antigua conservada
   CHECK(r.consultarFranja(7) != nullptr);                                // franja antigua conservada
   CHECK_EQ(r.getListaNRC().getTamano(), 4);
}

TEST(Aceptacion_5_archivo_con_errores_no_se_sobrescribe_al_abrir)
{
   Copia a("acept5_errores");
   const std::string danado = std::string(PRUEBA_BPLUS) + "1700000027|99999|xx/12/2026|basura\n";
   a.escribir(danado);
   {
      InterfazConsola s(a.ruta, vacio, nulo);
      CHECK(!s.getAdvertenciasCarga().empty());
      CHECK_EQ(s.getListaAsistencia().getTamano(), 11);
   }
   CHECK_EQ(a.leer(), danado);   // abrir y cerrar sin operar no modifica el original
}

// Regresiones de la versión de entrega. Cada recorrido usa un archivo independiente.
namespace {
   std::string recorrer(Copia& a, const std::string& datos, const Tiempo& hora = Tiempo(8,55,0))
   {
      std::istringstream entrada(datos);
      std::ostringstream salida;
      InterfazConsola s(a.ruta, entrada, salida);
      reloj(s, Fecha(21,12,2026), hora);
      s.setAnchoConsola(80);
      s.ejecutar();
      return salida.str();
   }
}
TEST(UX_01_aviso_indica_archivo_real)
{
   Copia a("ux01");
   const std::string original = std::string(PRUEBA_BPLUS) + "fila|invalida\n";
   a.escribir(original);
   const auto t = recorrer(a, "0\n");
   CHECK(contiene(t,"ux01.txt"));
   CHECK(contiene(t,"línea"));
   CHECK(!contiene(t,"datos.txt linea"));
   CHECK_EQ(a.leer(),original);
}
TEST(UX_02_cuatro_franjas_y_conservacion_del_historial)
{
   Copia a("ux02");
   a.escribir(PRUEBA_BPLUS);
   auto t = recorrer(a,"1\n7\n0\n9\n");
   CHECK(contiene(t,"13:00-15:00"));
   CHECK(!contiene(t,"15:00-17:00"));
   CHECK(contiene(a.leer(),"7|19:00:00|21:00:00"));
}
TEST(UX_03_salida_desde_submenus)
{
   for (auto menu : {"1\n","2\n","3\n","4\n","1\n7\n"})
   {
      Copia a("ux03");
      auto t = recorrer(a,std::string(menu)+"9\n");
      CHECK(contiene(t,"Datos guardados"));
      CHECK(!contiene(t,"Opción incorrecta"));
      CHECK(!contiene(t,"Fin de la entrada"));
   }
}
TEST(UX_04_salir_descarta_alta_parcial_y_guarda_la_confirmada)
{
   for (auto campo : {"","1700000035\n","1700000035\nAna\nBravo\nQuito\n0991234567\n"})
   {
      Copia a("ux04");
      auto t = recorrer(a,std::string("1\n1\n1700000027\nFernando\nSolis\nPuembo\n0987654321\n1245\ns\n1\n")+campo+"SaLiR\n");
      CHECK(contiene(t,"Datos guardados"));
      CHECK(contiene(a.leer(),"Fernando"));
      CHECK(!contiene(a.leer(),"1700000035"));
   }
}
TEST(UX_05_salida_sin_entrada)
{
   Copia a("ux05");
   a.escribir(std::string(PRUEBA_BPLUS).substr(0,std::string(PRUEBA_BPLUS).find("[ASISTENCIAS]"))+"[ASISTENCIAS]\n");
   auto t = recorrer(a,"2\n2\n1700000027\ns\n9\n");
   CHECK(contiene(t,"Asistencia incompleta"));
   CHECK(contiene(a.leer(),"|-|08:55:00|0|"));
}
TEST(UX_06_dias_acentuados)
{
   CHECK_EQ(NRC::nombreDia(3),std::string("Miércoles"));
   CHECK_EQ(NRC::nombreDia(6),std::string("Sábado"));
   Copia a("ux06");
   a.escribir(PRUEBA_BPLUS);
   CHECK(contiene(recorrer(a,"4\n1\n1700000027\n9\n"),"Mié"));
}
TEST(UX_07_arbol_con_niveles)
{
   Copia a("ux07");
   a.escribir(PRUEBA_BPLUS);
   auto t = recorrer(a,"4\n6\n9\n");
   CHECK(contiene(t,"Raíz"));
   CHECK(contiene(t,"──▶"));
   CHECK(contiene(t,"Enlaces entre hojas"));
}
TEST(UX_08_mapa_y_rutas)
{
   Copia a("ux08");
   auto t = recorrer(a,"4\n7\nEntrada\nG404\n9\n");
   CHECK(contiene(t,"Origen y destino"));
   CHECK(contiene(t,"80 m"));
   CHECK(contiene(t,"105 m"));
}
TEST(UX_09_consecutivas_y_tabla_a_80_columnas)
{
   for (auto hora : {Tiempo(8,55,0),Tiempo(9,0,0),Tiempo(9,10,0),Tiempo(9,10,1)})
   {
      Copia a("ux09");
      a.escribir(std::string(PRUEBA_BPLUS).substr(0,std::string(PRUEBA_BPLUS).find("[ASISTENCIAS]"))+"[ASISTENCIAS]\n");
      const bool habilitada = hora <= Tiempo(9,10,0);
      recorrer(a, habilitada ? "2\n2\n1700000027\ns\n1\n1700000027\ns\n9\n" : "2\n2\n1700000027\n1\n1700000027\n9\n",hora);
      CHECK_EQ(contiene(a.leer(),"32501|21/12/2026|-|"+hora.toString()),habilitada);
      CHECK_EQ(contiene(a.leer(),"32500|21/12/2026|"+hora.toString()+"|-"),habilitada);
      auto t = recorrer(a,"4\n2\n21/12/2026\n9\n");
      CHECK(contiene(t,"Franja"));
      CHECK(contiene(t,"Situación"));
      CHECK(contiene(t,"Estructura de Datos"));
      CHECK(contiene(t,"Aula: "));
      CHECK(!contiene(t,"    Franja    :"));
      CHECK(!contiene(t,"No registrada"));
   }
}
TEST(Franja_cuatro_horarios_limites_inclusivos)
{
   for(int i=1;i<=4;++i)
   {
      auto f=FranjaHoraria::crearAutorizada(i);
      for(int delta : {-601,-600,0,600,601})
      {
         const bool valido=delta>=-600 && delta<=600;
         CHECK_EQ(f.validarVentanaEntrada(Tiempo::desdeSegundos(f.getHoraInicio().aSegundos()+delta)),valido);
         CHECK_EQ(f.validarVentanaSalida(Tiempo::desdeSegundos(f.getHoraFin().aSegundos()+delta)),valido);
      }
   }
}

TEST(UX_10_proxima_clase_actual_y_fecha_opcional)
{
   Copia a("ux10");
   a.escribir(PRUEBA_BPLUS);
   const auto t = recorrer(a, "4\n8\n32500\n1\n23/12/2026\n0\n9\n");
   CHECK(contiene(t, "Lunes 21/12/2026 · 09:00-11:00 · A-101"));
   CHECK(contiene(t, "Lunes 28/12/2026"));
   CHECK(!contiene(t, "Opción incorrecta"));
   CHECK(contiene(recorrer(a,"4\n8\n32500\n9\n", Tiempo(9,0,1)), "Miércoles 23/12/2026"));
}

TEST(UX_11_horario_tabla_hash_y_listado)
{
   Copia a("ux11");
   a.escribir(PRUEBA_BPLUS);
   const auto t = recorrer(a,"3\n4\n5\n0\n4\n1\n1700000027\n9\n");
   CHECK(contiene(t,"Tabla hash por cédula"));
   CHECK(contiene(t,"Horario semanal por NRC"));
   CHECK(contiene(t,"Vigente desde 17/12/2026 · Fernando Solis"));
   CHECK(contiene(t,"NRC 32503 · Fundamentos de Programacion"));
   CHECK(contiene(t,"13:00-15:00"));
}

TEST(UX_12_traza_coherente_con_claves_del_arbol)
{
   Copia a("ux12");
   a.escribir(PRUEBA_BPLUS);
   auto t = recorrer(a,"4\n5\n21/12/2026\n23/12/2026\nestructura de datos\n9\n");
   CHECK(contiene(t,"Coincidencias: K04, K05, K08, K09"));
   CHECK(contiene(t,"Total de registros: 4"));
   CHECK(contiene(t,"Fernando Solis · Estructura de Datos"));
}
