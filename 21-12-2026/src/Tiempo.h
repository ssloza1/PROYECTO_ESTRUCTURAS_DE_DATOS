#ifndef __Control_Asistencia_Tiempo_h
#define __Control_Asistencia_Tiempo_h
#include <optional>
#include <ostream>
#include <string>
class Tiempo
{
public:
   // Constructores
   Tiempo();                                      
   Tiempo(int hora, int minuto, int segundo);     
   int getHora(void) const;
   void setHora(int newHora);
   int getMinuto(void) const;
   void setMinuto(int newMinuto);
   int getSegundo(void) const;
   void setSegundo(int newSegundo);
   
   // Condiciones
   static bool esValido(int hora, int minuto, int segundo);
   int aSegundos(void) const;                     
   static Tiempo desdeSegundos(int segundosDelDia); 
   std::string toString(void) const;              
   static std::optional<Tiempo> desdeTexto(const std::string& texto); 
   bool operator==(const Tiempo& otro) const;
   bool operator!=(const Tiempo& otro) const;
   bool operator<(const Tiempo& otro) const;
   bool operator<=(const Tiempo& otro) const;
   bool operator>(const Tiempo& otro) const;
   bool operator>=(const Tiempo& otro) const;
private:
   // Atributos
   int hora;
   int minuto;
   int segundo;
};
std::ostream& operator<<(std::ostream& os, const Tiempo& t);
#endif
