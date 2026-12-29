#include "RegistroAsistencia.h"
#include "Docente.h"
#include "FranjaHoraria.h"
#include "NRC.h"
#include "Reloj.h"
#include <stdexcept>
RegistroAsistencia::RegistroAsistencia()
   : fecha(), horaLogueo(), horaSalida(), estado(false), docente(nullptr), nrc(nullptr),
     cedulaDocente(), codigoNRC(0), materia(), aula(), horaInicioClase(), horaFinClase() {}
RegistroAsistencia::RegistroAsistencia(Docente* d, NRC* n, const Fecha& f)
   : fecha(f), horaLogueo(), horaSalida(), estado(false), docente(d), nrc(n),
     cedulaDocente(d ? d->getCedula() : std::string()), codigoNRC(n ? n->getNrc() : 0),
     materia(), aula(), horaInicioClase(), horaFinClase()
{
   if (n)
   {
      materia = n->getNombreMateria();
      aula = n->getAula();
      if (n->getFranjaHoraria())
      {
         horaInicioClase = n->getFranjaHoraria()->getHoraInicio();
         horaFinClase = n->getFranjaHoraria()->getHoraFin();
      }
   }
}
std::string RegistroAsistencia::getCedulaDocente(void) const { return cedulaDocente; }
int RegistroAsistencia::getCodigoNRC(void) const { return codigoNRC; }
std::string RegistroAsistencia::getMateria(void) const { return materia; }
std::string RegistroAsistencia::getAula(void) const { return aula; }
std::optional<Tiempo> RegistroAsistencia::getHoraInicioClase(void) const { return horaInicioClase; }
std::optional<Tiempo> RegistroAsistencia::getHoraFinClase(void) const { return horaFinClase; }
void RegistroAsistencia::setDatosClase(const std::string& m, const std::string& a,
                                       std::optional<Tiempo> ini, std::optional<Tiempo> fin)
{
   if (ini && fin && !(*ini < *fin))
      throw std::invalid_argument("La hora de inicio de la clase debe ser anterior a la de fin");
   materia = m;
   aula = a;
   horaInicioClase = ini;
   horaFinClase = fin;
}
bool RegistroAsistencia::tieneDatosDeHorario(void) const { return horaInicioClase.has_value() && horaFinClase.has_value(); }
std::string RegistroAsistencia::franjaComoTexto(void) const
{
   if (!tieneDatosDeHorario()) return "sin datos de horario";
   return horaInicioClase->toString().substr(0, 5) + "-" + horaFinClase->toString().substr(0, 5);
}
Fecha RegistroAsistencia::getFecha(void) const { return fecha; }
void RegistroAsistencia::setFecha(const Fecha& f) { fecha = f; }
std::optional<Tiempo> RegistroAsistencia::getHoraLogueo(void) const { return horaLogueo; }
void RegistroAsistencia::setHoraLogueo(std::optional<Tiempo> h)
{
   if (h && horaSalida && !(*h < *horaSalida))
      throw std::invalid_argument("La hora de entrada debe ser anterior a la hora de salida");
   horaLogueo = h;
   recalcularEstado();
}
std::optional<Tiempo> RegistroAsistencia::getHoraSalida(void) const { return horaSalida; }
void RegistroAsistencia::setHoraSalida(std::optional<Tiempo> h)
{
   if (h && horaLogueo && !(*horaLogueo < *h))
      throw std::invalid_argument("La hora de salida debe ser posterior a la hora de entrada");
   horaSalida = h;
   recalcularEstado();
}
bool RegistroAsistencia::getEstado(void) const { return estado; }
void RegistroAsistencia::setEstado(bool v)
{
   const bool coherente = horaLogueo.has_value() && horaSalida.has_value();
   if (v != coherente)
      throw std::invalid_argument("estado debe ser true solo cuando constan entrada y salida");
   estado = v;
}
bool RegistroAsistencia::marcarEntrada(void) { return marcarEntrada(reloj::horaActual()); }
bool RegistroAsistencia::marcarSalida(void) { return marcarSalida(reloj::horaActual()); }
bool RegistroAsistencia::marcarEntrada(const Tiempo& h)
{
   if (horaLogueo) return false;                       
   if (horaSalida && !(h < *horaSalida)) return false; 
   horaLogueo = h;
   recalcularEstado();
   return true;
}
bool RegistroAsistencia::marcarSalida(const Tiempo& h)
{
   if (horaSalida) return false;                       
   if (horaLogueo && !(*horaLogueo < h)) return false;
   horaSalida = h;
   recalcularEstado();
   return true;
}
Docente* RegistroAsistencia::getDocente(void) const { return docente; }
void RegistroAsistencia::setDocente(Docente* d)
{
   docente = d;
   if (d) cedulaDocente = d->getCedula();
}
NRC* RegistroAsistencia::getNrc(void) const { return nrc; }
void RegistroAsistencia::setNrc(NRC* n)
{
   nrc = n;
   if (n) codigoNRC = n->getNrc();
}
std::string RegistroAsistencia::textoHora(const std::optional<Tiempo>& h)
{
   return h ? h->toString() : std::string("No registrada");
}
bool RegistroAsistencia::mismaClave(const std::string& cedula, int codigo, const Fecha& f) const
{
   return !cedulaDocente.empty() && codigoNRC != 0 && cedulaDocente == cedula &&
          codigoNRC == codigo && fecha == f;
}
bool RegistroAsistencia::operator==(const RegistroAsistencia& o) const
{
   if (cedulaDocente.empty() || codigoNRC == 0 || o.cedulaDocente.empty() || o.codigoNRC == 0)
      return docente == o.docente && nrc == o.nrc && fecha == o.fecha;
   return mismaClave(o.cedulaDocente, o.codigoNRC, o.fecha);
}
void RegistroAsistencia::recalcularEstado(void)
{
   estado = horaLogueo.has_value() && horaSalida.has_value();
}
std::ostream& operator<<(std::ostream& os, const RegistroAsistencia& r)
{
   os << r.getFecha() << " | ";
   if (r.getDocente()) os << r.getDocente()->getCedula() << " " << r.getDocente()->getNombre() << " " << r.getDocente()->getApellidos();
   else os << "(sin docente)";
   os << " | NRC ";
   if (r.getCodigoNRC() != 0) os << r.getCodigoNRC() << " " << r.getMateria() << " (" << r.franjaComoTexto() << ")";
   else os << "(sin NRC)";
   return os << " | entrada " << (r.getHoraLogueo() ? r.getHoraLogueo()->toString() : "-")
             << " | salida " << (r.getHoraSalida() ? r.getHoraSalida()->toString() : "-")
             << " | estado " << (r.getEstado() ? "COMPLETO" : "INCOMPLETO");
}
