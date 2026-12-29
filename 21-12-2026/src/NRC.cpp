#include "NRC.h"
#include "Ordenamiento.h"
#include "Docente.h"
#include "FranjaHoraria.h"
#include "Validaciones.h"
#include <algorithm>
#include <stdexcept>
NRC::NRC() : nrc(0), nombreMateria(), aula(), diasClase(), docente(nullptr), franjaHoraria(nullptr), fechaAsignacion() {}
NRC::NRC(int codigo, const std::string& materia, const std::string& a,
         const std::vector<int>& dias, Docente* d, FranjaHoraria* f)
   : nrc(0), nombreMateria(), aula(), diasClase(), docente(d), franjaHoraria(f), fechaAsignacion()
{
   setNrc(codigo);
   setNombreMateria(materia);
   setAula(a);
   if (!dias.empty()) setDiasClase(dias);
}
bool NRC::estaDisponible(void) const { return docente == nullptr; }
void NRC::liberar(void)
{
   docente = nullptr;
   franjaHoraria = nullptr;
   diasClase.clear();
   aula.clear();
   fechaAsignacion.reset();
}
std::optional<Fecha> NRC::getFechaAsignacion(void) const { return fechaAsignacion; }
void NRC::setFechaAsignacion(const std::optional<Fecha>& f) { fechaAsignacion = f; }
bool NRC::vigenteEn(const Fecha& fecha) const
{
   if (!docente) return false;
   return !fechaAsignacion || !(fecha < *fechaAsignacion);
}
void NRC::terminarAsignacion(const Fecha& hasta, const std::string& cedula, const Tiempo& inicio, const Tiempo& fin, int idFranja)
{
   agregarAsignacionHistorica(cedula, nombreMateria, aula, diasClase, idFranja, inicio, fin, fechaAsignacion, hasta);
   liberar();
}
void NRC::agregarAsignacionHistorica(const std::string& cedula, const std::string& materia, const std::string& aulaH,
                                     const std::vector<int>& dias, int idFranja, const Tiempo& inicio, const Tiempo& fin,
                                     const std::optional<Fecha>& desde, const Fecha& hasta)
{
   histCedula.push_back(cedula);
   histMateria.push_back(materia);
   histAula.push_back(aulaH);
   histDias.push_back(dias);
   histIdFranja.push_back(idFranja);
   histHoraInicio.push_back(inicio);
   histHoraFin.push_back(fin);
   histDesde.push_back(desde);
   histHasta.push_back(hasta);
}
void NRC::quitarUltimaAsignacionHistorica(void)
{
   if (histCedula.empty()) return;
   histCedula.pop_back(); histMateria.pop_back(); histAula.pop_back(); histDias.pop_back(); histIdFranja.pop_back();
   histHoraInicio.pop_back(); histHoraFin.pop_back(); histDesde.pop_back(); histHasta.pop_back();
}
int NRC::getNumeroAsignacionesHistoricas(void) const { return static_cast<int>(histCedula.size()); }
std::optional<Fecha> NRC::getFinUltimaAsignacion(void) const
{
   std::optional<Fecha> r;
   for (const Fecha& h : histHasta)
      if (!r || *r < h) r = h;
   return r;
}
int NRC::asignacionEn(const Fecha& fecha) const
{
   for (size_t k = 0; k < histCedula.size(); ++k)
   {
      const bool despuesDelInicio = !histDesde[k] || !(fecha < *histDesde[k]);
      if (despuesDelInicio && !(histHasta[k] < fecha)) return static_cast<int>(k);
   }
   return vigenteEn(fecha) ? ASIGNACION_VIGENTE : SIN_ASIGNACION;
}
std::string NRC::getCedulaHistorica(int k) const { return histCedula.at(static_cast<size_t>(k)); }
std::string NRC::getMateriaHistorica(int k) const { return histMateria.at(static_cast<size_t>(k)); }
std::string NRC::getAulaHistorica(int k) const { return histAula.at(static_cast<size_t>(k)); }
std::vector<int> NRC::getDiasHistoricos(int k) const { return histDias.at(static_cast<size_t>(k)); }
int NRC::getIdFranjaHistorica(int k) const { return histIdFranja.at(static_cast<size_t>(k)); }
Tiempo NRC::getInicioHistorico(int k) const { return histHoraInicio.at(static_cast<size_t>(k)); }
Tiempo NRC::getFinHistorico(int k) const { return histHoraFin.at(static_cast<size_t>(k)); }
std::optional<Fecha> NRC::getDesdeHistorico(int k) const { return histDesde.at(static_cast<size_t>(k)); }
Fecha NRC::getHastaHistorico(int k) const { return histHasta.at(static_cast<size_t>(k)); }
int NRC::getNrc(void) const { return nrc; }
bool NRC::validarCodigo(int codigo)
{
   return codigo >= NRC_MINIMO && codigo <= NRC_MAXIMO;
}
void NRC::setNrc(int newNrc)
{
   if (!validarCodigo(newNrc))
      throw std::invalid_argument("El NRC debe ser un entero de 5 dígitos entre " +
                                  std::to_string(NRC_MINIMO) + " y " + std::to_string(NRC_MAXIMO));
   nrc = newNrc;
}
std::string NRC::getNombreMateria(void) const { return nombreMateria; }
void NRC::setNombreMateria(const std::string& v) { nombreMateria = validacion::normalizarEspacios(v); }
std::string NRC::getAula(void) const { return aula; }
void NRC::setAula(const std::string& v) { aula = validacion::normalizarEspacios(v); }
std::vector<int> NRC::getDiasClase(void) const { return diasClase; }
void NRC::setDiasClase(const std::vector<int>& dias)
{
   const std::string motivo = motivoDiasInvalidos(dias);
   if (!motivo.empty()) throw std::invalid_argument(motivo);
   diasClase = dias;
   ordenamiento::mergeSort(diasClase, [](int x, int y) { return x < y; });
}
Docente* NRC::getDocente(void) const { return docente; }
void NRC::setDocente(Docente* d) { docente = d; }
FranjaHoraria* NRC::getFranjaHoraria(void) const { return franjaHoraria; }
void NRC::setFranjaHoraria(FranjaHoraria* f) { franjaHoraria = f; }
std::string NRC::motivoDiasInvalidos(const std::vector<int>& dias)
{
   if (dias.empty()) return "Elija al menos un día de clase";
   std::vector<int> vistos;
   for (int d : dias)
   {
      if (d < 1 || d > 5) return "Día " + std::to_string(d) + " incorrecto. Elija del 1 (lunes) al 5 (viernes)";
      if (std::find(vistos.begin(), vistos.end(), d) != vistos.end())
         return "Día repetido: " + std::to_string(d);
      vistos.push_back(d);
   }
   return std::string();
}
bool NRC::validarDias(const std::vector<int>& dias) { return motivoDiasInvalidos(dias).empty(); }
bool NRC::validarNombreMateria(void) const { return validacion::esNombreMateria(nombreMateria); }
bool NRC::validarAula(void) const { return validacion::esAula(aula); }
bool NRC::tieneDia(int d) const
{
   return std::find(diasClase.begin(), diasClase.end(), d) != diasClase.end();
}
bool NRC::compartenDia(const NRC& o) const
{
   for (int d : diasClase)
      if (o.tieneDia(d)) return true;
   return false;
}
std::string NRC::nombreDia(int d)
{
   static const char* nombres[] = { "Lunes", "Martes", "Miércoles", "Jueves", "Viernes", "Sábado", "Domingo" };
   return (d >= 1 && d <= 7) ? nombres[d - 1] : "?";
}
std::string NRC::diasComoTexto(void) const
{
   std::string r;
   for (size_t i = 0; i < diasClase.size(); ++i)
   {
      if (i) r += ", ";
      r += nombreDia(diasClase[i]).substr(0, (diasClase[i] == 3 || diasClase[i] == 6) ? 4 : 3);
   }
   return r;
}
bool NRC::operator==(const NRC& o) const { return nrc == o.nrc; }
std::ostream& operator<<(std::ostream& os, const NRC& n)
{
   os << "NRC " << n.getNrc() << " | " << n.getNombreMateria() << " | "
      << (n.estaDisponible() ? "DISPONIBLE" : "OCUPADO");
   if (n.estaDisponible()) return os;
   os << " | aula " << (n.getAula().empty() ? std::string("(sin aula)") : n.getAula())
      << " | " << n.diasComoTexto() << " | ";
   if (n.getFranjaHoraria()) os << n.getFranjaHoraria()->toString();
   else os << "(sin franja)";
   os << " | docente ";
   if (n.getDocente()) os << n.getDocente()->getCedula() << " " << n.getDocente()->getNombre() << " " << n.getDocente()->getApellidos();
   else os << "(sin docente)";
   return os;
}
