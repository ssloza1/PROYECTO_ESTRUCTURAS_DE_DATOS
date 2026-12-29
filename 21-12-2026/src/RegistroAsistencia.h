#ifndef __Control_Asistencia_RegistroAsistencia_h
#define __Control_Asistencia_RegistroAsistencia_h
#include "Fecha.h"
#include "Tiempo.h"
#include <optional>
#include <ostream>
#include <string>
class Docente;
class NRC;
class RegistroAsistencia
{
public:
   // Constructores
   RegistroAsistencia();
   RegistroAsistencia(Docente* docente, NRC* nrc, const Fecha& fecha);
   Fecha getFecha(void) const;
   void setFecha(const Fecha& newFecha);
   std::optional<Tiempo> getHoraLogueo(void) const;
   // Condiciones
   void setHoraLogueo(std::optional<Tiempo> newHoraLogueo);   
   std::optional<Tiempo> getHoraSalida(void) const;
   void setHoraSalida(std::optional<Tiempo> newHoraSalida);   
   bool getEstado(void) const;
   void setEstado(bool newEstado);                            
   bool marcarEntrada(void);
   bool marcarSalida(void);
   bool marcarEntrada(const Tiempo& hora);
   bool marcarSalida(const Tiempo& hora);
   
   Docente* getDocente(void) const;
   void setDocente(Docente* newDocente);
   NRC* getNrc(void) const;
   void setNrc(NRC* newNrc);
   
   std::string getCedulaDocente(void) const;
   int getCodigoNRC(void) const;
   std::string getMateria(void) const;
   std::string getAula(void) const;
   std::optional<Tiempo> getHoraInicioClase(void) const;
   std::optional<Tiempo> getHoraFinClase(void) const;
   void setDatosClase(const std::string& materia, const std::string& aula,
                      std::optional<Tiempo> inicio, std::optional<Tiempo> fin);
   bool tieneDatosDeHorario(void) const;
   std::string franjaComoTexto(void) const;                    
   
   static std::string textoHora(const std::optional<Tiempo>& h); 
   bool mismaClave(const std::string& cedula, int codigoNRC, const Fecha& fecha) const;
   bool operator==(const RegistroAsistencia& otro) const;        
private:
   void recalcularEstado(void);
   // Atributos
   Fecha fecha;
   std::optional<Tiempo> horaLogueo;
   std::optional<Tiempo> horaSalida;
   bool estado;
   Docente* docente;
   NRC* nrc;
   std::string cedulaDocente;
   int codigoNRC;
   std::string materia;
   std::string aula;
   std::optional<Tiempo> horaInicioClase;
   std::optional<Tiempo> horaFinClase;
};
std::ostream& operator<<(std::ostream& os, const RegistroAsistencia& r);
#endif
