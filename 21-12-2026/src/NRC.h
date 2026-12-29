#ifndef __Control_Asistencia_NRC_h
#define __Control_Asistencia_NRC_h
#include "Fecha.h"
#include "Tiempo.h"
#include <optional>
#include <ostream>
#include <string>
#include <vector>
class Docente;
class FranjaHoraria;
class NRC
{
public:
   // Constructores
   NRC();
   NRC(int nrc, const std::string& nombreMateria, const std::string& aula,
       const std::vector<int>& diasClase, Docente* docente = nullptr, FranjaHoraria* franja = nullptr);
   int getNrc(void) const;
   void setNrc(int newNrc);                         
   std::string getNombreMateria(void) const;
   void setNombreMateria(const std::string& newNombreMateria);
   std::string getAula(void) const;
   void setAula(const std::string& newAula);
   std::vector<int> getDiasClase(void) const;
   void setDiasClase(const std::vector<int>& newDiasClase); 
   
   Docente* getDocente(void) const;
   void setDocente(Docente* newDocente);
   FranjaHoraria* getFranjaHoraria(void) const;
   void setFranjaHoraria(FranjaHoraria* newFranja);
   
   bool estaDisponible(void) const;                 
   void liberar(void);                              
   std::optional<Fecha> getFechaAsignacion(void) const;
   void setFechaAsignacion(const std::optional<Fecha>& f);
   
   bool vigenteEn(const Fecha& fecha) const;
   
   static constexpr int ASIGNACION_VIGENTE = -1;
   static constexpr int SIN_ASIGNACION = -2;
   void terminarAsignacion(const Fecha& hasta, const std::string& cedula, const Tiempo& inicio, const Tiempo& fin, int idFranja);
   void agregarAsignacionHistorica(const std::string& cedula, const std::string& materia, const std::string& aula,
                                   const std::vector<int>& dias, int idFranja, const Tiempo& inicio, const Tiempo& fin,
                                   const std::optional<Fecha>& desde, const Fecha& hasta);
   void quitarUltimaAsignacionHistorica(void);      
   int getNumeroAsignacionesHistoricas(void) const;
   std::optional<Fecha> getFinUltimaAsignacion(void) const;   
   int asignacionEn(const Fecha& fecha) const;      
   std::string getCedulaHistorica(int k) const;
   std::string getMateriaHistorica(int k) const;
   std::string getAulaHistorica(int k) const;
   std::vector<int> getDiasHistoricos(int k) const;
   int getIdFranjaHistorica(int k) const;
   Tiempo getInicioHistorico(int k) const;
   Tiempo getFinHistorico(int k) const;
   std::optional<Fecha> getDesdeHistorico(int k) const;
   Fecha getHastaHistorico(int k) const;
   
   static constexpr int NRC_MINIMO = 10000;
   static constexpr int NRC_MAXIMO = 99999;
   static constexpr int NRC_INICIAL = 32500;           
   // Condiciones
   static bool validarCodigo(int codigo);
   static std::string motivoDiasInvalidos(const std::vector<int>& dias);
   static bool validarDias(const std::vector<int>& dias);
   bool validarNombreMateria(void) const;
   bool validarAula(void) const;
   bool tieneDia(int diaSemana) const;
   bool compartenDia(const NRC& otro) const;
   static std::string nombreDia(int dia);           
   std::string diasComoTexto(void) const;           
   bool operator==(const NRC& otro) const;          
private:
   // Atributos
   int nrc;
   std::string nombreMateria;
   std::string aula;
   std::vector<int> diasClase;
   Docente* docente;
   FranjaHoraria* franjaHoraria;
   std::optional<Fecha> fechaAsignacion;            
   std::vector<std::string> histCedula;
   std::vector<std::string> histMateria;
   std::vector<std::string> histAula;
   std::vector<std::vector<int>> histDias;
   std::vector<int> histIdFranja;
   std::vector<Tiempo> histHoraInicio;
   std::vector<Tiempo> histHoraFin;
   std::vector<std::optional<Fecha>> histDesde;
   std::vector<Fecha> histHasta;
};
std::ostream& operator<<(std::ostream& os, const NRC& n);
#endif
