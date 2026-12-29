#ifndef __Control_Asistencia_Fecha_h
#define __Control_Asistencia_Fecha_h
#include <optional>
#include <ostream>
#include <string>
#include <vector>
class FranjaHoraria;
class Fecha
{
public:
   // Constructores
   Fecha();                                 
   Fecha(int dia, int mes, int anio);       
   int getDia(void) const;
   void setDia(int newDia);                 
   int getMes(void) const;
   void setMes(int newMes);                 
   int getAnio(void) const;
   void setAnio(int newAnio);               
   void establecer(int dia, int mes, int anio); 
   
   const std::vector<FranjaHoraria*>& getFranjaHorarias(void) const;
   void agregarFranjaHoraria(FranjaHoraria* franja); 
   
   // Condiciones
   static bool esBisiesto(int anio);
   static int diasDelMes(int mes, int anio);
   static bool esValida(int dia, int mes, int anio);
   int diaSemana(void) const;               
   std::string toString(void) const;        
   static std::optional<Fecha> desdeTexto(const std::string& texto);
   
   long diasDesdeEpoca(void) const;         
   Fecha siguiente(void) const;             
   bool esFinDeSemana(void) const;          
   static Fecha domingoPascua(int anio);    
   
   
   static void restablecerCalendarioIntegrado(void);
   static bool cargarCalendario(const std::string& ruta, std::string* error = nullptr);
   static bool cargarCalendarioDesdeTexto(const std::string& contenido, std::string* error = nullptr);
   static bool anioCubierto(int anio);
   static std::vector<int> aniosCubiertos(void);
   static std::string estadoCobertura(int anio);      
   static std::string fuenteCobertura(int anio);
   static std::vector<int> aniosSinCobertura(const Fecha& desde, const Fecha& hasta);
   bool esFeriado(std::string* nombre = nullptr, std::string* fechaOriginal = nullptr,
                  std::string* base = nullptr) const;
   bool esLaborable(void) const;
   std::string motivoNoLaborable(void) const;
   static std::vector<Fecha> feriadosEntre(const Fecha& desde, const Fecha& hasta,
                                           std::vector<std::string>* nombres = nullptr,
                                           std::vector<std::string>* originales = nullptr);
   std::optional<Fecha> siguienteDiaHabil(void) const;
   
   bool operator==(const Fecha& otra) const;
   bool operator!=(const Fecha& otra) const;
   bool operator<(const Fecha& otra) const;
   bool operator<=(const Fecha& otra) const;
private:
   // Atributos
   int dia;
   int mes;
   int anio;
   std::vector<FranjaHoraria*> franjaHorarias;
};
std::ostream& operator<<(std::ostream& os, const Fecha& f);
#endif
