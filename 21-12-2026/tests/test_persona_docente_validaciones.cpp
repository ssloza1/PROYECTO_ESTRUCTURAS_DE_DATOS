// Pruebas unitarias de Persona (abstracta), Docente y funciones de validacion.
#include "mini_test.h"
#include "../src/Docente.h"
#include "../src/Validaciones.h"

#include <type_traits>

static_assert(std::is_abstract<Persona>::value, "Persona debe seguir siendo abstracta");
static_assert(!std::is_abstract<Docente>::value, "Docente debe poder instanciarse");
static_assert(std::is_base_of<Persona, Docente>::value, "Docente hereda de Persona");

static Docente docenteBase()
{
   return Docente("1712345675", "Juan Carlos", "Pérez Gómez", "Av. Amazonas N24 y Colón", "0991234567", "l00401234");
}

TEST(Persona_es_abstracta_y_Docente_instanciable)
{
   Docente d = docenteBase();
   Persona& p = d;                    // polimorfismo por referencia
   CHECK(p.validarCedula());          // llama al override de Docente
}

TEST(Persona_getters_setters_normalizan_espacios)
{
   Docente d;
   d.setCedula(" 1712345675 "); CHECK_EQ(d.getCedula(), std::string("1712345675"));
   d.setNombre("  María   José "); CHECK_EQ(d.getNombre(), std::string("María José"));
   d.setApellidos("Ñúñez  Andrade"); CHECK_EQ(d.getApellidos(), std::string("Ñúñez Andrade"));
   d.setDireccion("Calle 1"); CHECK_EQ(d.getDireccion(), std::string("Calle 1"));
   d.setTelefono("022345678"); CHECK_EQ(d.getTelefono(), std::string("022345678"));
}

TEST(Persona_validarCedula_algoritmo_modulo10)
{
   Docente d;
   const char* validas[] = { "1712345675", "1700000019", "0102030400", "0923456784", "2400001232", "3000000046" };
   for (const char* c : validas) { d.setCedula(c); CHECK(d.validarCedula()); }
   const char* invalidas[] = {
      "1712345676",   // digito verificador incorrecto
      "171234567",    // 9 digitos
      "17123456750",  // 11 digitos
      "17123A5675",   // letra
      "2512345678",   // provincia 25
      "0012345678",   // provincia 00
      "1762345675",   // tercer digito 6
      "" };
   for (const char* c : invalidas) { d.setCedula(c); CHECK(!d.validarCedula()); }
}

TEST(Persona_validarNombre_y_Apellidos_con_tildes_y_enie)
{
   Docente d = docenteBase();
   d.setNombre("José Ñandú"); CHECK(d.validarNombre());
   d.setNombre("ÚRSULA"); CHECK(d.validarNombre());
   d.setNombre("Juan2"); CHECK(!d.validarNombre());
   d.setNombre("J"); CHECK(!d.validarNombre());
   d.setNombre(""); CHECK(!d.validarNombre());
   d.setNombre("Ana-María"); CHECK(!d.validarNombre());
   d.setApellidos("Muñoz Güemes"); CHECK(d.validarApellidos());
   d.setApellidos("Pérez 3"); CHECK(!d.validarApellidos());
}

TEST(Persona_validar_telefono_y_direccion)
{
   Docente d = docenteBase();
   CHECK(d.validarTelefono());
   d.setTelefono("022345678"); CHECK(d.validarTelefono());
   d.setTelefono("0223456789"); CHECK(!d.validarTelefono());   // 10 digitos sin iniciar en 09
   d.setTelefono("12345678"); CHECK(!d.validarTelefono());
   d.setTelefono("09912345a7"); CHECK(!d.validarTelefono());
   CHECK(d.validarDireccion());
   d.setDireccion("ab"); CHECK(!d.validarDireccion());
}

TEST(Docente_getters_setters)
{
   Docente d = docenteBase();
   CHECK_EQ(d.getIdCarnet(), std::string("L00401234"));   // normalizado a mayusculas
   d.setIdCarnet("l00409876"); CHECK_EQ(d.getIdCarnet(), std::string("L00409876"));
   CHECK(d.validarIdCarnet());
   d.setIdCarnet("x99"); CHECK_EQ(d.getIdCarnet(), std::string("X99"));
   CHECK(!d.validarIdCarnet());
   d.setIdCarnet("con espacio"); CHECK(!d.validarIdCarnet());
   CHECK(d.getActivo());
   d.setActivo(false); CHECK(!d.getActivo());
   CHECK_EQ(d.getEmail(), std::string(""));            // aun no asignado
}

// Adaptada por E08 (aprobada el 18/12/2026): el prefijo base es la inicial del PRIMER
// nombre + el primer apellido. Antes se usaban las iniciales de todos los nombres
// (jcperez); ahora las demas letras solo se agregan para desempatar.
TEST(Docente_generarCorreoInstitucional_iniciales_y_primer_apellido)
{
   Docente d = docenteBase();
   CHECK_EQ(d.generarCorreoInstitucional(), std::string("jperez@espe.edu.ec"));
   d.setNombre("María José Ángela"); d.setApellidos("Ñúñez de la Torre");
   CHECK_EQ(d.generarCorreoInstitucional(), std::string("mnunez@espe.edu.ec"));
   d.setNombre("ana"); d.setApellidos("MORA");
   CHECK_EQ(d.generarCorreoInstitucional(), std::string("amora@espe.edu.ec"));
   CHECK_EQ(Docente::prefijoCorreo("", "Mora"), std::string(""));
   CHECK_EQ(Docente::prefijoCorreo("Juan", ""), std::string(""));
   // Un solo nombre y un solo apellido; varios nombres; apellido compuesto (solo cuenta el primero).
   d.setNombre("Juan"); d.setApellidos("Pérez");
   CHECK_EQ(d.generarCorreoInstitucional(), std::string("jperez@espe.edu.ec"));
   d.setNombre("María José"); d.setApellidos("López");
   CHECK_EQ(d.generarCorreoInstitucional(), std::string("mlopez@espe.edu.ec"));
   d.setNombre("Carlos"); d.setApellidos("García Sánchez");
   CHECK_EQ(d.generarCorreoInstitucional(), std::string("cgarcia@espe.edu.ec"));
   d.setNombre("José Antonio"); d.setApellidos("Peña Muñoz");
   CHECK_EQ(d.generarCorreoInstitucional(), std::string("jpena@espe.edu.ec"));
   // Tildes, dieresis, enie y mayusculas.
   d.setNombre("Ángela"); d.setApellidos("Núñez");
   CHECK_EQ(d.generarCorreoInstitucional(), std::string("anunez@espe.edu.ec"));
   d.setNombre("Úrsula"); d.setApellidos("Müller");
   CHECK_EQ(d.generarCorreoInstitucional(), std::string("umuller@espe.edu.ec"));
   d.setNombre("ROSA"); d.setApellidos("VEGA");
   CHECK_EQ(d.generarCorreoInstitucional(), std::string("rvega@espe.edu.ec"));
   // Espacios adicionales (se normalizan).
   d.setNombre("  Luis   Fernando "); d.setApellidos("  Mora   Vega  ");
   CHECK_EQ(d.generarCorreoInstitucional(), std::string("lmora@espe.edu.ec"));
   // E08: las particulas forman parte del primer apellido ("De la Cruz" -> delacruz);
   // antes quedaba "ade", que no identificaba el apellido.
   d.setNombre("Ana"); d.setApellidos("De la Cruz");
   CHECK_EQ(d.generarCorreoInstitucional(), std::string("adelacruz@espe.edu.ec"));
   d.setNombre("Luis"); d.setApellidos("Del Pozo Mera");
   CHECK_EQ(d.generarCorreoInstitucional(), std::string("ldelpozo@espe.edu.ec"));
}

TEST(Docente_asignar_correo_con_sufijo_y_validarEmail)
{
   Docente d = docenteBase();
   CHECK(!d.validarEmail());
   d.asignarCorreoInstitucional();
   CHECK_EQ(d.getEmail(), std::string("jperez@espe.edu.ec"));     // E08: inicial del primer nombre
   CHECK(d.validarEmail());
   d.asignarCorreoInstitucional(2);
   CHECK_EQ(d.getEmail(), std::string("jperez2@espe.edu.ec"));
   CHECK(d.validarEmail());
   d.asignarCorreoInstitucional("juperez", 0);                     // prefijo ampliado de desempate
   CHECK_EQ(d.getEmail(), std::string("juperez@espe.edu.ec"));
   CHECK(d.validarEmail());
   CHECK_THROWS(d.asignarCorreoInstitucional(-1));
   Docente vacio;
   CHECK_THROWS(vacio.asignarCorreoInstitucional());
}

TEST(Docente_homonimos_y_identidad)
{
   Docente a = docenteBase();
   Docente b("1700000019", "JUAN CARLOS", "Perez Gomez", "Otra 123", "0987654321", "L00400002");
   Docente c("1700000019", "Juan Camilo", "Pérez Gómez", "Otra 123", "0987654321", "L00400003");
   CHECK(a.esHomonimoDe(b));       // insensible a tildes y mayusculas
   CHECK(!a.esHomonimoDe(c));
   CHECK(!(a == b));
   CHECK(b == c);                  // misma cedula = misma identidad
}

// ---------------- Validaciones auxiliares ----------------
TEST(Validacion_escape_de_campos_ida_y_vuelta)
{
   const std::string original = "Av. 6 de Diciembre | Edif. \\Torre\\\nPiso 3";
   const std::string esc = texto::escapar(original);
   CHECK(esc.find('|') == std::string::npos);
   CHECK(esc.find('\n') == std::string::npos);
   CHECK_EQ(*texto::desescapar(esc), original);
   CHECK(!texto::desescapar("termina en \\").has_value());
   CHECK(!texto::desescapar("\\x").has_value());
   CHECK_EQ(texto::dividirCampos("a|b||c").size(), static_cast<size_t>(4));
}

TEST(Validacion_utf8_y_normalizacion)
{
   CHECK(validacion::esUtf8Valido("Ñandú"));
   CHECK(!validacion::esUtf8Valido(std::string("\xF1" "and\xFA")));   // Latin-1
   CHECK_EQ(validacion::repararEntrada(std::string("\xD1" "and\xFA")), std::string("Ñandú"));
   CHECK_EQ(validacion::normalizarClave("  José   ÑÚÑEZ "), std::string("jose nunez"));
   CHECK_EQ(validacion::wideAUtf8(validacion::utf8AWide("Güemes")), std::string("Güemes"));
   CHECK(validacion::esNombrePropio(validacion::repararEntrada(std::string("Jos\xE9"))));
}

TEST(Validacion_numeros_y_campos)
{
   CHECK(validacion::esSoloDigitos("0123"));
   CHECK(!validacion::esSoloDigitos("12a"));
   CHECK(!validacion::esSoloDigitos(""));
   CHECK(validacion::aEntero("42").value() == 42);
   CHECK(validacion::aEntero("-7").value() == -7);
   CHECK(!validacion::aEntero("4 2").has_value());
   CHECK(!validacion::aEntero("abc").has_value());
   CHECK(!validacion::aEntero("").has_value());
   CHECK(validacion::esNombreMateria("Cálculo Vectorial 2"));
   CHECK(!validacion::esNombreMateria("Cálculo;DROP"));
   CHECK(validacion::esAula("LAB-3"));
   CHECK(!validacion::esAula("Lab  3"));
   CHECK_EQ(validacion::normalizarEspacios("  a   b  "), std::string("a b"));
}

TEST(Validacion_telefono_convencional_y_celular_etapa3)
{
   CHECK(validacion::esTelefono("022390756"));     // 9 digitos inicia en 0
   CHECK(validacion::esTelefono("072345678"));     // 9 digitos inicia en 0
   CHECK(validacion::esTelefono("0987654321"));    // 10 digitos inicia en 09
   CHECK(validacion::esTelefono("0991234567"));    // 10 digitos inicia en 09
   CHECK(!validacion::esTelefono("0223456789"));   // 10 digitos pero inicia en 02
   CHECK(!validacion::esTelefono("0112345678"));   // 10 digitos pero inicia en 01
   CHECK(!validacion::esTelefono("0812345678"));   // 10 digitos pero inicia en 08
   CHECK(!validacion::esTelefono("09876543"));     // 8 digitos
   CHECK(!validacion::esTelefono("09876543210"));  // 11 digitos
   CHECK(!validacion::esTelefono("987654321"));    // 9 digitos pero no inicia en 0
}

TEST(Validacion_carnet_prefijo_L0040_etapa3)
{
   CHECK_EQ(validacion::PREFIJO_CARNET, std::string("L0040"));
   CHECK(validacion::esSufijoCarnet("1234"));
   CHECK(validacion::esSufijoCarnet("0001"));
   CHECK(!validacion::esSufijoCarnet("123"));
   CHECK(!validacion::esSufijoCarnet("12345"));
   CHECK(!validacion::esSufijoCarnet("12a4"));
   CHECK(validacion::esIdCarnet("L00401234"));
   CHECK(validacion::esIdCarnet("L00400001"));
   CHECK(!validacion::esIdCarnet("L00123"));
   CHECK(!validacion::esIdCarnet("L0040123"));
   CHECK(!validacion::esIdCarnet("L004012345"));
   CHECK(!validacion::esIdCarnet("L00411234"));
   CHECK(!validacion::esIdCarnet("1234"));
}

TEST(Validacion_codigo_NRC_cinco_digitos_etapa3)
{
   CHECK(validacion::esCodigoNRC("10000"));
   CHECK(validacion::esCodigoNRC("17896"));
   CHECK(validacion::esCodigoNRC("99999"));
   CHECK(!validacion::esCodigoNRC("9999"));
   CHECK(!validacion::esCodigoNRC("01234"));
   CHECK(!validacion::esCodigoNRC("100000"));
   CHECK(!validacion::esCodigoNRC("12a45"));
   CHECK(!validacion::esCodigoNRC(""));
}
