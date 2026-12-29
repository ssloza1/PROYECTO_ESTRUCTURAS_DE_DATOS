#include "Persona.h"
#include "Validaciones.h"
Persona::Persona(const std::string& c, const std::string& n, const std::string& a,
                 const std::string& d, const std::string& t)
{
   setCedula(c);
   setNombre(n);
   setApellidos(a);
   setDireccion(d);
   setTelefono(t);
}
std::string Persona::getCedula(void) const { return cedula; }
void Persona::setCedula(const std::string& v) { cedula = validacion::normalizarEspacios(v); }
std::string Persona::getNombre(void) const { return nombre; }
void Persona::setNombre(const std::string& v) { nombre = validacion::normalizarEspacios(v); }
std::string Persona::getApellidos(void) const { return apellidos; }
void Persona::setApellidos(const std::string& v) { apellidos = validacion::normalizarEspacios(v); }
std::string Persona::getDireccion(void) const { return direccion; }
void Persona::setDireccion(const std::string& v) { direccion = validacion::normalizarEspacios(v); }
std::string Persona::getTelefono(void) const { return telefono; }
void Persona::setTelefono(const std::string& v) { telefono = validacion::normalizarEspacios(v); }
bool Persona::validarCedula(void) const
{
   return validacion::esCedulaEcuatoriana(cedula);
}
bool Persona::validarNombre(void) const { return validacion::esNombrePropio(nombre); }
bool Persona::validarApellidos(void) const { return validacion::esNombrePropio(apellidos); }
bool Persona::validarDireccion(void) const { return validacion::esDireccion(direccion); }
bool Persona::validarTelefono(void) const { return validacion::esTelefono(telefono); }
