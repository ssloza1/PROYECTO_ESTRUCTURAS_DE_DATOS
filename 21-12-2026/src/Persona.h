#ifndef __Control_Asistencia_Persona_h
#define __Control_Asistencia_Persona_h
#include <string>
class Persona
{
public:
   virtual ~Persona() = default;
   std::string getCedula(void) const;
   void setCedula(const std::string& newCedula);
   std::string getNombre(void) const;
   void setNombre(const std::string& newNombre);
   std::string getApellidos(void) const;
   void setApellidos(const std::string& newApellidos);
   std::string getDireccion(void) const;
   void setDireccion(const std::string& newDireccion);
   std::string getTelefono(void) const;
   void setTelefono(const std::string& newTelefono);
   // Condiciones
   virtual bool validarCedula(void) const = 0;  
   bool validarNombre(void) const;
   bool validarApellidos(void) const;
   
   bool validarDireccion(void) const;
   bool validarTelefono(void) const;
protected:
   // Constructores
   Persona() = default;
   Persona(const std::string& cedula, const std::string& nombre, const std::string& apellidos,
           const std::string& direccion, const std::string& telefono);
   Persona(const Persona&) = default;
   Persona& operator=(const Persona&) = default;
   Persona(Persona&&) = default;
   Persona& operator=(Persona&&) = default;
   // Atributos
   std::string cedula;
   std::string nombre;
   std::string apellidos;
   std::string direccion;
   std::string telefono;
};
#endif
