#include "FranjaHoraria.h"
#include "Ordenamiento.h"
#include <algorithm>
#include <stdexcept>
FranjaHoraria::FranjaHoraria()
   : idFranja(0), horaInicio(), horaFin(0, 0, 1), toleranciaMinutos(TOLERANCIA_POR_DEFECTO), activo(true)
{
}
FranjaHoraria::FranjaHoraria(int id, const Tiempo& ini, const Tiempo& fin, int tol, bool act)
   : idFranja(id), horaInicio(ini), horaFin(fin), toleranciaMinutos(TOLERANCIA_POR_DEFECTO), activo(act)
{
   if (!(ini < fin)) throw std::invalid_argument("La hora de inicio debe ser anterior a la hora de fin");
   setToleranciaMinutos(tol);
}
int FranjaHoraria::getIdFranja(void) const { return idFranja; }
void FranjaHoraria::setIdFranja(int newIdFranja) { idFranja = newIdFranja; }
Tiempo FranjaHoraria::getHoraInicio(void) const { return horaInicio; }
void FranjaHoraria::setHoraInicio(const Tiempo& t)
{
   if (!(t < horaFin)) throw std::invalid_argument("La hora de inicio debe ser anterior a la hora de fin");
   horaInicio = t;
}
Tiempo FranjaHoraria::getHoraFin(void) const { return horaFin; }
void FranjaHoraria::setHoraFin(const Tiempo& t)
{
   if (!(horaInicio < t)) throw std::invalid_argument("La hora de fin debe ser posterior a la hora de inicio");
   horaFin = t;
}
int FranjaHoraria::getToleranciaMinutos(void) const { return toleranciaMinutos; }
void FranjaHoraria::setToleranciaMinutos(int t)
{
   if (t < 0 || t > 59) throw std::invalid_argument("La tolerancia debe estar entre 0 y 59 minutos");
   toleranciaMinutos = t;
}
bool FranjaHoraria::contieneHora(const Tiempo& h) const
{
   return horaInicio <= h && h < horaFin;
}
Tiempo FranjaHoraria::inicioVentanaEntrada(void) const
{
   return Tiempo::desdeSegundos(std::max(0, horaInicio.aSegundos() - toleranciaMinutos * 60));
}
Tiempo FranjaHoraria::finVentanaEntrada(void) const
{
   return Tiempo::desdeSegundos(std::min(86399, horaInicio.aSegundos() + toleranciaMinutos * 60));
}
Tiempo FranjaHoraria::inicioVentanaSalida(void) const
{
   return Tiempo::desdeSegundos(std::max(0, horaFin.aSegundos() - toleranciaMinutos * 60));
}
Tiempo FranjaHoraria::finVentanaSalida(void) const
{
   return Tiempo::desdeSegundos(std::min(86399, horaFin.aSegundos() + toleranciaMinutos * 60));
}
bool FranjaHoraria::validarVentanaEntrada(const Tiempo& h) const
{
   if (!activo) return false;
   return inicioVentanaEntrada() <= h && h <= finVentanaEntrada();
}
bool FranjaHoraria::validarVentanaSalida(const Tiempo& h) const
{
   if (!activo || toleranciaMinutos == 0) return false;
   return inicioVentanaSalida() <= h && h <= finVentanaSalida();
}
bool FranjaHoraria::getActivo(void) const { return activo; }
void FranjaHoraria::setActivo(bool newActivo) { activo = newActivo; }
const std::vector<Fecha>& FranjaHoraria::getFechas(void) const { return fechas; }
void FranjaHoraria::agregarFecha(const Fecha& f)
{
   if (!tieneFecha(f))
   {
      fechas.push_back(f);
      ordenamiento::mergeSort(fechas, [](const Fecha& x, const Fecha& y) { return x < y; });
   }
}
bool FranjaHoraria::tieneFecha(const Fecha& f) const
{
   return std::find(fechas.begin(), fechas.end(), f) != fechas.end();
}
void FranjaHoraria::limpiarFechas(void) { fechas.clear(); }
FranjaHoraria FranjaHoraria::crearAutorizada(int id)
{
   static const int inicios[NUM_FRANJAS_AUTORIZADAS] = { 7, 9, 11, 13, 15, 17, 19 };
   if (id < 1 || id > NUM_FRANJAS_AUTORIZADAS) throw std::out_of_range("Franja no autorizada");
   const int h = inicios[id - 1];
   return FranjaHoraria(id, Tiempo(h, 0, 0), Tiempo(h + 2, 0, 0), TOLERANCIA_POR_DEFECTO, true);
}
bool FranjaHoraria::esFranjaAsignable(int id)
{
   return id >= 1 && id <= NUM_FRANJAS_ASIGNABLES;
}
bool FranjaHoraria::esAutorizada(void) const
{
   if (idFranja < 1 || idFranja > NUM_FRANJAS_AUTORIZADAS) return false;
   const FranjaHoraria ref = crearAutorizada(idFranja);
   return ref.horaInicio == horaInicio && ref.horaFin == horaFin;
}
bool FranjaHoraria::seSuperponeCon(const FranjaHoraria& o) const
{
   return horaInicio < o.horaFin && o.horaInicio < horaFin;
}
std::string FranjaHoraria::toString(void) const
{
   return horaInicio.toString().substr(0, 5) + "-" + horaFin.toString().substr(0, 5);
}
bool FranjaHoraria::operator==(const FranjaHoraria& o) const { return idFranja == o.idFranja; }
std::ostream& operator<<(std::ostream& os, const FranjaHoraria& f)
{
   return os << "Franja " << f.getIdFranja() << ": " << f.toString()
             << " | tolerancia " << f.getToleranciaMinutos() << " min"
             << " | " << (f.getActivo() ? "ACTIVA" : "INACTIVA")
             << " | entrada " << f.inicioVentanaEntrada() << "-" << f.finVentanaEntrada()
             << " | salida " << f.inicioVentanaSalida() << "-" << f.finVentanaSalida();
}
