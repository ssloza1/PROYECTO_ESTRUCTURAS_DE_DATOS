#ifndef __Control_Asistencia_Docente_h
#define __Control_Asistencia_Docente_h
#include "Persona.h"
#include <ostream>
#include <string>
#include <vector>
class InterfazConsola;
class Docente : public Persona
{
public:
   // Constructores
   Docente();
   Docente(const std::string& cedula, const std::string& nombre, const std::string& apellidos,
           const std::string& direccion, const std::string& telefono, const std::string& idCarnet);
   std::string getIdCarnet(void) const;
   void setIdCarnet(const std::string& newIdCarnet);
   std::string getEmail(void) const;
   bool getActivo(void) const;
   void setActivo(bool newActivo);
   // Condiciones
   bool validarEmail(void) const;
   std::string generarCorreoInstitucional(void) const;
   bool validarCedula(void) const override;
   
   static const std::string DOMINIO;                 
   static std::string prefijoCorreo(const std::string& nombres, const std::string& apellidos);
   
   static std::vector<std::string> prefijosCorreo(const std::string& nombres, const std::string& apellidos);
   void asignarCorreoInstitucional(int sufijo = 0);
   void asignarCorreoInstitucional(const std::string& prefijo, int sufijo);
   bool validarIdCarnet(void) const;
   bool esHomonimoDe(const Docente& otro) const;
   bool operator==(const Docente& otro) const;       
private:
   friend class InterfazConsola;
   void setEmail(const std::string& newEmail);       
   // Atributos
   std::string idCarnet;
   std::string email;
   bool activo;
};
std::ostream& operator<<(std::ostream& os, const Docente& d);
#endif
