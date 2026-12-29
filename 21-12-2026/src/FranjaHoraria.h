#ifndef __Control_Asistencia_FranjaHoraria_h
#define __Control_Asistencia_FranjaHoraria_h
#include "Fecha.h"
#include "Tiempo.h"
#include <ostream>
#include <string>
#include <vector>
class FranjaHoraria
{
public:
   // Constructores
   FranjaHoraria();
   FranjaHoraria(int idFranja, const Tiempo& horaInicio, const Tiempo& horaFin,
                 int toleranciaMinutos = TOLERANCIA_POR_DEFECTO, bool activo = true);
   int getIdFranja(void) const;
   void setIdFranja(int newIdFranja);
   Tiempo getHoraInicio(void) const;
   void setHoraInicio(const Tiempo& newHoraInicio);  
   Tiempo getHoraFin(void) const;
   void setHoraFin(const Tiempo& newHoraFin);        
   int getToleranciaMinutos(void) const;
   void setToleranciaMinutos(int newToleranciaMinutos); 
   bool contieneHora(const Tiempo& horaActual) const;
   bool validarVentanaEntrada(const Tiempo& hora) const;
   bool validarVentanaSalida(const Tiempo& hora) const;
   bool getActivo(void) const;
   void setActivo(bool newActivo);
   
   const std::vector<Fecha>& getFechas(void) const;
   void agregarFecha(const Fecha& fecha);        
   bool tieneFecha(const Fecha& fecha) const;
   void limpiarFechas(void);
   
   static const int TOLERANCIA_POR_DEFECTO = 10;
   static const int NUM_FRANJAS_AUTORIZADAS = 7;
   
   static const int NUM_FRANJAS_ASIGNABLES = 4;
   // Condiciones
   static bool esFranjaAsignable(int idFranja);
   static FranjaHoraria crearAutorizada(int idFranja);
   bool esAutorizada(void) const;
   bool seSuperponeCon(const FranjaHoraria& otra) const; 
   Tiempo inicioVentanaEntrada(void) const;
   Tiempo finVentanaEntrada(void) const;
   Tiempo inicioVentanaSalida(void) const;
   Tiempo finVentanaSalida(void) const;          
   std::string toString(void) const;             
   bool operator==(const FranjaHoraria& otra) const; 
private:
   // Atributos
   int idFranja;
   Tiempo horaInicio;
   Tiempo horaFin;
   int toleranciaMinutos;
   bool activo;
   std::vector<Fecha> fechas;
};
std::ostream& operator<<(std::ostream& os, const FranjaHoraria& f);
#endif
