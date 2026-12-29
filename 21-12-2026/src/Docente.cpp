#include "Docente.h"
#include "Validaciones.h"
#include <regex>
#include <stdexcept>
const std::string Docente::DOMINIO = "@espe.edu.ec";
Docente::Docente() : idCarnet(), email(), activo(true) {}
Docente::Docente(const std::string& c, const std::string& n, const std::string& a,
                 const std::string& d, const std::string& t, const std::string& carnet)
   : Persona(c, n, a, d, t), idCarnet(), email(), activo(true)
{
   setIdCarnet(carnet);
}
std::string Docente::getIdCarnet(void) const { return idCarnet; }
void Docente::setIdCarnet(const std::string& v)
{
   idCarnet = validacion::normalizarEspacios(v);
   for (char& c : idCarnet)
      if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
}
std::string Docente::getEmail(void) const { return email; }
bool Docente::getActivo(void) const { return activo; }
void Docente::setActivo(bool newActivo) { activo = newActivo; }
bool Docente::validarEmail(void) const
{
   return std::regex_match(email, std::regex("[a-z]{2,}([1-9][0-9]*)?@espe\\.edu\\.ec"));
}
namespace
{
   bool esParticulaApellido(const std::string& p)
   {
      static const char* const PARTICULAS[] = { "de", "del", "la", "las", "los", "da", "di", "van", "von", "san", "santa" };
      for (const char* x : PARTICULAS) if (p == x) return true;
      return false;
   }
   std::string soloLetras(const std::string& p)
   {
      std::string r;
      for (char c : p) if (c >= 'a' && c <= 'z') r.push_back(c);
      return r;
   }
   
   void separarApellidos(const std::string& apellidos, std::string& primero, std::string& resto)
   {
      primero.clear(); resto.clear();
      const auto palabras = validacion::dividirPalabras(validacion::normalizarClave(apellidos));
      size_t i = 0;
      while (i < palabras.size())
      {
         primero += soloLetras(palabras[i]);
         const bool particula = esParticulaApellido(palabras[i]);
         ++i;
         if (!particula) break;
      }
      for (; i < palabras.size(); ++i) resto += soloLetras(palabras[i]);
   }
}
std::string Docente::prefijoCorreo(const std::string& nombres, const std::string& apellidos)
{
   const auto candidatos = prefijosCorreo(nombres, apellidos);
   return candidatos.empty() ? std::string() : candidatos.front();
}
std::vector<std::string> Docente::prefijosCorreo(const std::string& nombres, const std::string& apellidos)
{
   std::vector<std::string> r;
   std::string letrasNombre;
   for (const auto& p : validacion::dividirPalabras(validacion::normalizarClave(nombres))) letrasNombre += soloLetras(p);
   std::string primerApellido, otrosApellidos;
   separarApellidos(apellidos, primerApellido, otrosApellidos);
   if (letrasNombre.empty() || primerApellido.empty()) return r;
   auto agregar = [&r](const std::string& c) {
      for (const auto& x : r) if (x == c) return;
      r.push_back(c);
   };
   for (size_t k = 1; k <= letrasNombre.size(); ++k) agregar(letrasNombre.substr(0, k) + primerApellido);
   for (size_t k = 1; k <= otrosApellidos.size(); ++k) agregar(letrasNombre + primerApellido + otrosApellidos.substr(0, k));
   return r;
}
std::string Docente::generarCorreoInstitucional(void) const
{
   const std::string p = prefijoCorreo(nombre, apellidos);
   return p.empty() ? std::string() : p + DOMINIO;
}
void Docente::asignarCorreoInstitucional(int sufijo)
{
   asignarCorreoInstitucional(prefijoCorreo(nombre, apellidos), sufijo);
}
void Docente::asignarCorreoInstitucional(const std::string& prefijo, int sufijo)
{
   if (sufijo < 0) throw std::invalid_argument("Sufijo de correo negativo");
   if (prefijo.empty()) throw std::logic_error("No se puede generar el correo: nombres/apellidos invalidos");
   email = prefijo + (sufijo > 0 ? std::to_string(sufijo) : std::string()) + DOMINIO;
}
bool Docente::validarCedula(void) const
{
   return Persona::validarCedula();   
}
bool Docente::validarIdCarnet(void) const { return validacion::esIdCarnet(idCarnet); }
bool Docente::esHomonimoDe(const Docente& o) const
{
   return validacion::normalizarClave(nombre) == validacion::normalizarClave(o.nombre) &&
          validacion::normalizarClave(apellidos) == validacion::normalizarClave(o.apellidos);
}
bool Docente::operator==(const Docente& o) const { return cedula == o.cedula; }
void Docente::setEmail(const std::string& v) { email = v; }
std::ostream& operator<<(std::ostream& os, const Docente& d)
{
   return os << d.getCedula() << " | " << d.getNombre() << " " << d.getApellidos()
             << " | " << d.getEmail() << " | carné "
             << (d.getIdCarnet().empty() ? std::string("Sin asignar") : d.getIdCarnet())   
             << " | " << (d.getActivo() ? "ACTIVO" : "INACTIVO");
}
