#include "InterfazConsola.h"
#include "Reloj.h"
#include "Validaciones.h"
#include "MapaRutas.h"
#include "Ordenamiento.h"
#include <algorithm>
#include <regex>
#include <stdexcept>
namespace
{
   InterfazConsola::Resultado ok(const std::string& m) { return { true, m }; }
   InterfazConsola::Resultado error(const std::string& m) { return { false, m }; }
   std::string motivoMateriaInvalida(void)
   {
      return "Use de 2 a 80 caracteres con letras; los números solo al final y separados por un espacio "
             "(por ejemplo, Programación 2).";
   }
   Docente sondaDocente(const std::string& cedula)
   {
      Docente d;
      d.setCedula(cedula);
      return d;
   }
   NRC sondaNRC(int codigo)
   {
      NRC n;
      if (NRC::validarCodigo(codigo)) n.setNrc(codigo);
      return n;
   }
}
InterfazConsola::InterfazConsola(const std::string& ruta, std::istream& entrada, std::ostream& salida, bool cargar)
   : listaDocentes(), listaNRC(), listaAsistencia(), listaFranjas(),
     rutaDatos(ruta), in(entrada), out(salida), guardadoAutomatico(true),
     relojFuente(reloj::ahora), motivo(), advertenciasCarga(), anchoConsola(0),
     archivoProtegido(false), rutaGuardado(ruta), lineasConProblema(0),
     siguienteCodigoNRC(NRC::NRC_INICIAL),
     hashValido(false), hashCabeza(), hashSiguiente(), hashRefs(),
     bpValido(false), bpRefs(), bpEsHoja(), bpClaves(), bpHijos(), bpSiguiente(), bpRaiz(-1), bpAltura(0)
{
   if (cargar) cargarDatos();
   else asegurarCatalogoFranjas();
}
void InterfazConsola::asegurarCatalogoFranjas(void)
{
   
   for (int id = 1; id <= FranjaHoraria::NUM_FRANJAS_ASIGNABLES; ++id)
      if (!buscarFranja(id)) listaFranjas.insertar(FranjaHoraria::crearAutorizada(id));
}
void InterfazConsola::invalidarIndices(void)
{
   hashValido = false;
   bpValido = false;
}
std::string InterfazConsola::nombreDocente(const Docente& d) const
{
   return d.getNombre() + " " + d.getApellidos();
}
Docente* InterfazConsola::buscarDocentePorCedula(const std::string& cedula)
{
   return const_cast<Docente*>(buscarDocenteHash(cedula));
}
NRC* InterfazConsola::buscarNRC(int codigo)
{
   if (!NRC::validarCodigo(codigo)) return nullptr;
   Nodo<NRC>* n = listaNRC.buscar(sondaNRC(codigo));
   return n ? &n->getDocente() : nullptr;
}
FranjaHoraria* InterfazConsola::buscarFranja(int idFranja)
{
   FranjaHoraria sonda;
   sonda.setIdFranja(idFranja);
   Nodo<FranjaHoraria>* n = listaFranjas.buscar(sonda);
   return n ? &n->getDocente() : nullptr;
}
RegistroAsistencia* InterfazConsola::buscarRegistroAsistencia(const std::string& cedula, int codigoNRC, const Fecha& fecha)
{
   Nodo<RegistroAsistencia>* n = listaAsistencia.buscarSi(
      [&](const RegistroAsistencia& r) { return r.mismaClave(cedula, codigoNRC, fecha); });
   return n ? &n->getDocente() : nullptr;
}
const Docente* InterfazConsola::consultarDocente(const std::string& cedula) const
{
   return buscarDocenteHash(cedula);
}
const NRC* InterfazConsola::consultarNRC(int codigo) const
{
   if (!NRC::validarCodigo(codigo)) return nullptr;
   Nodo<NRC>* n = listaNRC.buscar(sondaNRC(codigo));
   return n ? &n->getDocente() : nullptr;
}
const FranjaHoraria* InterfazConsola::consultarFranja(int idFranja) const
{
   Nodo<FranjaHoraria>* n = listaFranjas.buscarSi([&](const FranjaHoraria& f) { return f.getIdFranja() == idFranja; });
   return n ? &n->getDocente() : nullptr;
}
const RegistroAsistencia* InterfazConsola::consultarRegistro(const std::string& cedula, int codigoNRC, const Fecha& fecha) const
{
   Nodo<RegistroAsistencia>* n = listaAsistencia.buscarSi(
      [&](const RegistroAsistencia& r) { return r.mismaClave(cedula, codigoNRC, fecha); });
   return n ? &n->getDocente() : nullptr;
}
std::vector<const NRC*> InterfazConsola::nrcDeDocente(const std::string& cedula) const
{
   std::vector<const NRC*> r;
   for (Nodo<NRC>* n = listaNRC.getCabeza(); n; n = n->getSiguiente())
      if (n->getDocente().getDocente() && n->getDocente().getDocente()->getCedula() == cedula)
         r.push_back(&n->getDocente());
   return r;
}
std::vector<const RegistroAsistencia*> InterfazConsola::asistenciasPorFecha(const Fecha& fecha) const
{
   std::vector<const RegistroAsistencia*> r;
   for (Nodo<RegistroAsistencia>* n = listaAsistencia.getCabeza(); n; n = n->getSiguiente())
      if (n->getDocente().getFecha() == fecha) r.push_back(&n->getDocente());
   ordenamiento::mergeSort(r, [](const RegistroAsistencia* a, const RegistroAsistencia* b) {
      const int ia = a->getHoraInicioClase() ? a->getHoraInicioClase()->aSegundos() : -1;
      const int ib = b->getHoraInicioClase() ? b->getHoraInicioClase()->aSegundos() : -1;
      return ia < ib;
   });
   return r;
}
int InterfazConsola::contarAsistenciasDocente(const std::string& cedula) const
{
   int c = 0;
   for (Nodo<RegistroAsistencia>* n = listaAsistencia.getCabeza(); n; n = n->getSiguiente())
      if (n->getDocente().getCedulaDocente() == cedula) ++c;
   return c;
}
int InterfazConsola::contarAsistenciasNRC(int codigo) const
{
   int c = 0;
   for (Nodo<RegistroAsistencia>* n = listaAsistencia.getCabeza(); n; n = n->getSiguiente())
      if (n->getDocente().getCodigoNRC() == codigo) ++c;
   return c;
}
const ListaDoble<Docente>& InterfazConsola::getListaDocentes(void) const { return listaDocentes; }
const ListaDoble<NRC>& InterfazConsola::getListaNRC(void) const { return listaNRC; }
const ListaDoble<RegistroAsistencia>& InterfazConsola::getListaAsistencia(void) const { return listaAsistencia; }
const ListaDoble<FranjaHoraria>& InterfazConsola::getListaFranjas(void) const { return listaFranjas; }
const std::vector<std::string>& InterfazConsola::getAdvertenciasCarga(void) const { return advertenciasCarga; }
const std::string& InterfazConsola::getRutaDatos(void) const { return rutaDatos; }
bool InterfazConsola::archivoOriginalProtegido(void) const { return archivoProtegido; }
const std::string& InterfazConsola::getRutaGuardado(void) const { return rutaGuardado; }
void InterfazConsola::setGuardadoAutomatico(bool a) { guardadoAutomatico = a; }
void InterfazConsola::setAnchoConsola(int columnas) { anchoConsola = columnas < 0 ? 0 : columnas; }
void InterfazConsola::setReloj(FuenteReloj f) { relojFuente = f ? f : FuenteReloj(reloj::ahora); }
void InterfazConsola::capturarAhora(Fecha& f, Tiempo& t) const { relojFuente(f, t); }
InterfazConsola::Resultado InterfazConsola::validarDatosDocente(const Docente& d, const std::string* cedulaExcluida) const
{
   if (!d.validarCedula()) return error("Cédula incorrecta, intente de nuevo.");
   if (!d.validarNombre()) return error("Ingrese un nombre válido.");
   if (!d.validarApellidos()) return error("Ingrese un apellido válido.");
   if (!d.getDireccion().empty() && !d.validarDireccion()) return error("Ingrese una dirección de 3 a 120 caracteres.");
   if (!d.getTelefono().empty() && !d.validarTelefono()) return error("Teléfono incorrecto. Revise el número e intente de nuevo.");
   if (!d.getIdCarnet().empty() && !d.validarIdCarnet()) return error("Carné incorrecto. Use L0040 y cuatro dígitos.");
   for (Nodo<Docente>* n = listaDocentes.getCabeza(); n; n = n->getSiguiente())
   {
      const Docente& o = n->getDocente();
      if (cedulaExcluida && o.getCedula() == *cedulaExcluida) continue;
      if (o.getCedula() == d.getCedula()) return error("Ya se registró un docente con la cédula " + d.getCedula() + ".");
      if (!d.getIdCarnet().empty() && o.getIdCarnet() == d.getIdCarnet()) return error("El carné " + d.getIdCarnet() + " ya pertenece al docente " + o.getCedula() + ".");
   }
   return ok("");
}
InterfazConsola::Resultado InterfazConsola::decidirCorreo(const Docente& nuevo, std::string& prefijo, int& sufijo) const
{
   
   
   const std::vector<std::string> candidatos = Docente::prefijosCorreo(nuevo.getNombre(), nuevo.getApellidos());
   if (candidatos.empty()) return error("No se pudo generar el correo institucional con esos nombres.");
   auto duenio = [this](const std::string& correo) -> const Docente* {
      for (Nodo<Docente>* n = listaDocentes.getCabeza(); n; n = n->getSiguiente())
         if (n->getDocente().getEmail() == correo) return &n->getDocente();
      return nullptr;
   };
   auto primerNumeroLibre = [&](const std::string& p) {
      int s = 1;
      while (duenio(p + std::to_string(s) + Docente::DOMINIO)) ++s;
      return s;
   };
   for (const std::string& c : candidatos)
   {
      const Docente* ocupante = duenio(c + Docente::DOMINIO);
      if (!ocupante) { prefijo = c; sufijo = 0; return ok(""); }
      if (ocupante->esHomonimoDe(nuevo)) { prefijo = c; sufijo = primerNumeroLibre(c); return ok(""); }
   }
   
   
   
   const std::string base = candidatos.back();
   for (int k = 0; k < 26 + 26 * 26; ++k)
   {
      const std::string letras = k < 26 ? std::string(1, static_cast<char>('a' + k))
                                        : std::string(1, static_cast<char>('a' + (k - 26) / 26)) +
                                          std::string(1, static_cast<char>('a' + (k - 26) % 26));
      const std::string c = base + letras;
      const Docente* ocupante = duenio(c + Docente::DOMINIO);
      if (!ocupante) { prefijo = c; sufijo = 0; return ok(""); }
      if (ocupante->esHomonimoDe(nuevo)) { prefijo = c; sufijo = primerNumeroLibre(c); return ok(""); }
   }
   return error("No quedan correos disponibles para esos nombres. Revise los datos del docente.");
}
InterfazConsola::Resultado InterfazConsola::registrarDocenteHeredado(const std::string& cedula, const std::string& nombre,
                                                                     const std::string& apellidos)
{
   
   return altaDocente(Docente(cedula, validacion::normalizarNombrePropio(nombre),
                              validacion::normalizarNombrePropio(apellidos), "", "", ""));
}
InterfazConsola::Resultado InterfazConsola::registrarDocente(const std::string& cedula, const std::string& nombre,
                                                             const std::string& apellidos, const std::string& direccion,
                                                             const std::string& telefono, const std::string& idCarnet)
{
   if (validacion::normalizarEspacios(direccion).empty()) return error("Escriba la dirección del docente.");
   if (validacion::normalizarEspacios(telefono).empty()) return error("Escriba el teléfono del docente.");
   if (validacion::normalizarEspacios(idCarnet).empty()) return error("Escriba el carné del docente.");
   return altaDocente(Docente(cedula, validacion::normalizarNombrePropio(nombre),
                              validacion::normalizarNombrePropio(apellidos), direccion, telefono, idCarnet));
}
std::string InterfazConsola::correoPropuesto(const std::string& nombre, const std::string& apellidos) const
{
   Docente d;
   d.setNombre(validacion::normalizarNombrePropio(nombre));
   d.setApellidos(validacion::normalizarNombrePropio(apellidos));
   std::string prefijo;
   int sufijo = 0;
   if (!decidirCorreo(d, prefijo, sufijo).exito) return "";
   d.asignarCorreoInstitucional(prefijo, sufijo);
   return d.getEmail();
}
InterfazConsola::Resultado InterfazConsola::altaDocente(Docente d)
{
   Resultado v = validarDatosDocente(d, nullptr);
   if (!v.exito) return v;
   std::string prefijo;
   int sufijo = 0;
   Resultado c = decidirCorreo(d, prefijo, sufijo);
   if (!c.exito) return c;
   d.asignarCorreoInstitucional(prefijo, sufijo);
   if (!d.validarEmail()) return error("El correo generado no cumple el formato institucional.");
   d.setActivo(true);
   const std::string correo = d.getEmail();
   listaDocentes.insertar(std::move(d));
   invalidarIndices();
   return ok("Docente registrado correctamente. Correo institucional: " + correo +
             ". Aún no tiene NRC asignados." + persistir());
}
InterfazConsola::Resultado InterfazConsola::actualizarDocente(const std::string& cedula, const std::string& nombre,
                                                              const std::string& apellidos, const std::string& direccion,
                                                              const std::string& telefono, const std::string& idCarnet)
{
   Docente* actual = buscarDocentePorCedula(cedula);
   if (!actual) return error("No se encontró ningún docente con la cédula " + cedula + ".");
   Docente candidato(cedula, validacion::normalizarNombrePropio(nombre), validacion::normalizarNombrePropio(apellidos),
                     direccion, telefono, idCarnet);
   Resultado v = validarDatosDocente(candidato, &cedula);
   if (!v.exito) return v;
   const bool cambioNombre = !candidato.esHomonimoDe(*actual);
   actual->setNombre(candidato.getNombre());
   actual->setApellidos(candidato.getApellidos());
   actual->setDireccion(candidato.getDireccion());
   actual->setTelefono(candidato.getTelefono());
   actual->setIdCarnet(candidato.getIdCarnet());
   std::string aviso;
   if (cambioNombre)
      aviso = " Se conserva el correo institucional (" + actual->getEmail() + ").";
   return ok("Docente actualizado." + aviso + persistir());
}
InterfazConsola::Resultado InterfazConsola::cambiarEstadoDocente(const std::string& cedula, bool activo)
{
   Docente* d = buscarDocentePorCedula(cedula);
   if (!d) return error("No se encontró ningún docente con la cédula " + cedula + ".");
   if (d->getActivo() == activo) return error(std::string("El docente ya está ") + (activo ? "activo." : "inactivo."));
   d->setActivo(activo);
   return ok(std::string("Docente ") + (activo ? "reactivado." : "desactivado.") + persistir());
}
InterfazConsola::Resultado InterfazConsola::eliminarDocente(const std::string& cedula)
{
   Docente* d = buscarDocentePorCedula(cedula);
   if (!d) return error("No se encontró ningún docente con la cédula " + cedula + ".");
   const int numNrc = static_cast<int>(nrcDeDocente(cedula).size());
   const int numAsis = contarAsistenciasDocente(cedula);
   int numHist = 0;   
   for (Nodo<NRC>* n = listaNRC.getCabeza(); n; n = n->getSiguiente())
      for (int k = 0; k < n->getDocente().getNumeroAsignacionesHistoricas(); ++k)
         if (n->getDocente().getCedulaHistorica(k) == cedula) ++numHist;
   if (numNrc > 0 || numAsis > 0 || numHist > 0)
   {
      if (!d->getActivo()) return error("El docente ya está inactivo. Su historial se conserva.");
      d->setActivo(false);
      std::string motivo = "NRC vigentes: " + std::to_string(numNrc) + ". Asistencias: " + std::to_string(numAsis);
      if (numHist > 0) motivo += ". Asignaciones anteriores: " + std::to_string(numHist);
      return ok(nombreDocente(*d) + " quedó inactivo para conservar su historial. " + motivo + "." + persistir());
   }
   listaDocentes.eliminar(sondaDocente(cedula));
   invalidarIndices();   
   return ok("Docente eliminado correctamente." + persistir());
}
InterfazConsola::Resultado InterfazConsola::registrarFranjaAutorizada(int idFranja)
{
   if (!FranjaHoraria::esFranjaAsignable(idFranja))
      return error("Elija una franja del 1 al 4 (de 07:00 a 15:00).");
   if (buscarFranja(idFranja)) return error("La franja " + std::to_string(idFranja) + " ya está registrada.");
   listaFranjas.insertar(FranjaHoraria::crearAutorizada(idFranja));
   return ok("Franja " + FranjaHoraria::crearAutorizada(idFranja).toString() + " registrada y activa." + persistir());
}
InterfazConsola::Resultado InterfazConsola::cambiarEstadoFranja(int idFranja, bool activo)
{
   if (!FranjaHoraria::esFranjaAsignable(idFranja))
      return error("La franja " + std::to_string(idFranja) + " es del horario anterior: solo se conserva para el historial. "
                   "Administre las franjas 1 a 4.");
   FranjaHoraria* f = buscarFranja(idFranja);
   if (!f) return error("La franja " + std::to_string(idFranja) + " no está registrada.");
   if (f->getActivo() == activo) return error(std::string("La franja ya está ") + (activo ? "activa." : "inactiva."));
   f->setActivo(activo);
   return ok("Franja " + f->toString() + (activo ? " activada." : " desactivada. No se puede marcar asistencia.") + persistir());
}
int InterfazConsola::getSiguienteCodigoNRC(void) const { return siguienteCodigoNRC; }
int InterfazConsola::codigosNRCDisponibles(void) const
{
   return siguienteCodigoNRC > NRC::NRC_MAXIMO ? 0 : NRC::NRC_MAXIMO - siguienteCodigoNRC + 1;
}
InterfazConsola::Resultado InterfazConsola::generarNRC(const std::vector<std::string>& materias, std::vector<int>* codigos)
{
   if (codigos) codigos->clear();
   if (materias.empty()) return error("Ingrese al menos una materia.");
   std::vector<std::string> normalizadas;
   for (size_t i = 0; i < materias.size(); ++i)
   {
      const std::string m = validacion::normalizarEspacios(materias[i]);
      if (!validacion::esNombreMateria(m))
         return error("Materia " + std::to_string(i + 1) + " inválida ('" + materias[i] + "'). " + motivoMateriaInvalida() +
                      " No se generó ningún NRC.");
      normalizadas.push_back(validacion::normalizarMateria(m));
   }
   const int disponibles = codigosNRCDisponibles();
   if (disponibles == 0)
      return error("Se agotaron los códigos NRC de cinco cifras (el último es " + std::to_string(NRC::NRC_MAXIMO) +
                   "). No se generan códigos de seis cifras.");
   if (static_cast<int>(materias.size()) > disponibles)
      return error("Solo quedan " + std::to_string(disponibles) + " NRC disponibles. Solicitó " +
                   std::to_string(materias.size()) + ". No se generó ningún NRC.");
   std::string lista;
   for (const std::string& m : normalizadas)
   {
      while (buscarNRC(siguienteCodigoNRC)) ++siguienteCodigoNRC;
      const int codigo = siguienteCodigoNRC++;
      listaNRC.insertar(NRC(codigo, m, "", {}, nullptr, nullptr));
      if (codigos) codigos->push_back(codigo);
      lista += "\n   " + std::to_string(codigo) + "  " + m + "  (Disponible)";
   }
   return ok("NRC generados: " + std::to_string(materias.size()) + lista +
             "\n   Siguiente código: " + std::to_string(siguienteCodigoNRC) + persistir());
}
int InterfazConsola::franjasDelDocenteEnDia(const std::string& cedula, int dia) const
{
   int c = 0;
   for (Nodo<NRC>* n = listaNRC.getCabeza(); n; n = n->getSiguiente())
   {
      const NRC& r = n->getDocente();
      if (r.getDocente() && r.getDocente()->getCedula() == cedula && r.tieneDia(dia)) ++c;
   }
   return c;
}
bool InterfazConsola::validarConflictoHorario(const std::string& cedula, int codigoNRC)
{
   motivo.clear();
   NRC* candidato = buscarNRC(codigoNRC);
   if (!candidato || !candidato->getFranjaHoraria()) return false;
   const Docente* d = consultarDocente(cedula);
   const std::string quien = d ? nombreDocente(*d) : cedula;
   const FranjaHoraria& fc = *candidato->getFranjaHoraria();
   for (int dia : candidato->getDiasClase())
   {
      int ocupadas = 0;
      for (Nodo<NRC>* n = listaNRC.getCabeza(); n; n = n->getSiguiente())
      {
         const NRC& otro = n->getDocente();
         if (otro.getNrc() == codigoNRC || !otro.getDocente() || otro.getDocente()->getCedula() != cedula) continue;
         if (!otro.tieneDia(dia) || !otro.getFranjaHoraria()) continue;
         ++ocupadas;
         if (fc.seSuperponeCon(*otro.getFranjaHoraria()))
         {
            motivo = "Cruce de horario el " + NRC::nombreDia(dia) + ": el NRC " + std::to_string(otro.getNrc()) + " (" +
                     otro.getNombreMateria() + ", " + otro.getFranjaHoraria()->toString() + ") ya ocupa ese horario de " +
                     quien + ".";
            return true;
         }
      }
      if (ocupadas >= 3)
      {
         motivo = quien + " ya tiene tres franjas el " + NRC::nombreDia(dia) + ".";
         return true;
      }
   }
   if (!candidato->getAula().empty())
   {
      const std::string aula = validacion::normalizarClave(candidato->getAula());
      for (Nodo<NRC>* n = listaNRC.getCabeza(); n; n = n->getSiguiente())
      {
         const NRC& otro = n->getDocente();
         if (otro.getNrc() == codigoNRC || !otro.getDocente() || !otro.getFranjaHoraria() || otro.getAula().empty()) continue;
         if (validacion::normalizarClave(otro.getAula()) != aula) continue;
         if (!candidato->compartenDia(otro) || !fc.seSuperponeCon(*otro.getFranjaHoraria())) continue;
         std::string comunes;
         for (int dia : candidato->getDiasClase())
            if (otro.tieneDia(dia)) comunes += (comunes.empty() ? "" : ", ") + NRC::nombreDia(dia);
         motivo = "El aula " + candidato->getAula() + " ya está ocupada por el NRC " + std::to_string(otro.getNrc()) +
                  " (" + otro.getFranjaHoraria()->toString() + ") en: " + comunes + ".";
         return true;
      }
   }
   
   if (candidato->getFechaAsignacion())
   {
      motivo = conflictoEnFechasConcretas(cedula, *candidato, *candidato->getFechaAsignacion());
      if (!motivo.empty()) return true;
   }
   return false;
}
Fecha InterfazConsola::inicioDeNuevaAsignacion(const NRC& n) const
{
   Fecha hoy; Tiempo ahora;
   capturarAhora(hoy, ahora);
   
   const std::optional<Fecha> finAnterior = n.getFinUltimaAsignacion();
   if (finAnterior && !(*finAnterior < hoy)) return finAnterior->siguiente();
   return hoy;
}
std::string InterfazConsola::conflictoEnFechasConcretas(const std::string& cedula, const NRC& candidato, const Fecha& inicio) const
{
   const FranjaHoraria* fc = candidato.getFranjaHoraria();
   if (!fc) return "";
   const int ini = fc->getHoraInicio().aSegundos(), fin = fc->getHoraFin().aSegundos();
   const std::string aula = validacion::normalizarClave(candidato.getAula());
   
   std::optional<Fecha> limite;
   for (Nodo<NRC>* n = listaNRC.getCabeza(); n; n = n->getSiguiente())
   {
      const NRC& o = n->getDocente();
      if (o.getNrc() == candidato.getNrc()) continue;
      for (int k = 0; k < o.getNumeroAsignacionesHistoricas(); ++k)
      {
         const Fecha hasta = o.getHastaHistorico(k);
         const std::optional<Fecha> desde = o.getDesdeHistorico(k);
         if (desde && hasta < *desde) continue;                         
         if (hasta < inicio) continue;                                  
         const bool relevante = o.getCedulaHistorica(k) == cedula ||
                                (!aula.empty() && validacion::normalizarClave(o.getAulaHistorica(k)) == aula);
         if (relevante && (!limite || *limite < hasta)) limite = hasta;
      }
   }
   if (!limite) return "";
   const Docente* d = consultarDocente(cedula);
   const std::string quien = d ? nombreDocente(*d) : cedula;
   auto revisarFecha = [&](const Fecha& f) -> std::string {
      const int dia = f.diaSemana();
      const std::string cuando = "el " + NRC::nombreDia(dia) + " " + f.toString();
      int ocupadas = 0;
      for (Nodo<NRC>* n = listaNRC.getCabeza(); n; n = n->getSiguiente())
      {
         const NRC& o = n->getDocente();
         if (o.getNrc() == candidato.getNrc()) continue;
         const int k = o.asignacionEn(f);                               
         if (k == NRC::SIN_ASIGNACION) continue;
         std::vector<int> dias = k >= 0 ? o.getDiasHistoricos(k) : o.getDiasClase();
         bool tiene = false;
         for (int x : dias) tiene = tiene || x == dia;
         if (!tiene) continue;
         const std::string ced = cedulaProgramada(o, k);
         const int oi = inicioProgramado(o, k);
         const int of = k >= 0 ? o.getFinHistorico(k).aSegundos() : (o.getFranjaHoraria() ? o.getFranjaHoraria()->getHoraFin().aSegundos() : oi);
         const bool seCruzan = ini < of && oi < fin;
         const std::string materia = k >= 0 ? o.getMateriaHistorica(k) : o.getNombreMateria();
         const std::string aulaO = k >= 0 ? o.getAulaHistorica(k) : o.getAula();
         const std::string nota = k >= 0 ? ", asignación que termina el " + o.getHastaHistorico(k).toString() : "";
         if (ced == cedula)
         {
            ++ocupadas;
            if (seCruzan)
               return "Cruce de horario " + cuando + ": el NRC " + std::to_string(o.getNrc()) + " (" + materia + ", " +
                      franjaProgramada(o, k) + nota + ") todavía ocupa ese horario de " + quien +
                      ". Elija otro horario o espere a que termine esa asignación.";
         }
         if (!aula.empty() && validacion::normalizarClave(aulaO) == aula && seCruzan)
            return "El aula " + candidato.getAula() + " está ocupada " + cuando + " por el NRC " + std::to_string(o.getNrc()) +
                   " (" + franjaProgramada(o, k) + ", " + docenteProgramado(o, k) + nota + ").";
      }
      if (ocupadas >= 3)
         return "El " + NRC::nombreDia(dia) + " " + f.toString() + " " + quien + " todavía tiene tres franjas asignadas "
                "porque una de ellas termina ese día. Elija otro horario o espere a que termine esa asignación.";
      return "";
   };
   
   auto primeraFechaLaborable = [](Fecha f, int dia, const Fecha& hastaExclusivo) -> std::optional<Fecha> {
      for (int i = 0; i < 6 && f.diaSemana() != dia; ++i) f = f.siguiente();
      while (f < hastaExclusivo)
      {
         if (f.esLaborable()) return f;
         if (!Fecha::anioCubierto(f.getAnio()))
         {
            if (f.getAnio() >= 9999) return std::nullopt;
            f = Fecha(1, 1, f.getAnio() + 1);
            for (int i = 0; i < 6 && f.diaSemana() != dia; ++i) f = f.siguiente();
            continue;
         }
         for (int i = 0; i < 7; ++i) f = f.siguiente();
      }
      return std::nullopt;
   };
   
   
   const Fecha finExclusivo = limite->siguiente();
   std::vector<Fecha> cortes{ inicio };
   auto agregarCorte = [&](const Fecha& c) { if (inicio < c && c < finExclusivo) cortes.push_back(c); };
   for (Nodo<NRC>* n = listaNRC.getCabeza(); n; n = n->getSiguiente())
   {
      const NRC& o = n->getDocente();
      if (o.getNrc() == candidato.getNrc()) continue;
      for (int k = 0; k < o.getNumeroAsignacionesHistoricas(); ++k)
      {
         if (o.getDesdeHistorico(k)) agregarCorte(*o.getDesdeHistorico(k));
         agregarCorte(o.getHastaHistorico(k).siguiente());
      }
      if (o.getDocente() && o.getFechaAsignacion()) agregarCorte(*o.getFechaAsignacion());
   }
   ordenamiento::mergeSort(cortes, [](const Fecha& x, const Fecha& y) { return x < y; });
   for (size_t i = 0; i < cortes.size(); ++i)
   {
      if (i > 0 && cortes[i] == cortes[i - 1]) continue;                 
      size_t sig = i + 1;
      while (sig < cortes.size() && cortes[sig] == cortes[i]) ++sig;
      const Fecha tramoFin = sig < cortes.size() ? cortes[sig] : finExclusivo;
      for (int dia : candidato.getDiasClase())
      {
         const std::optional<Fecha> f = primeraFechaLaborable(cortes[i], dia, tramoFin);
         if (!f) continue;
         const std::string m = revisarFecha(*f);
         if (!m.empty()) return m;
      }
   }
   return "";
}
bool InterfazConsola::asignarNRC(const std::string& cedula, int codigoNRC)
{
   motivo.clear();
   Docente* d = buscarDocentePorCedula(cedula);
   if (!d) { motivo = "No se encontró ningún docente con la cédula " + cedula + "."; return false; }
   if (!d->getActivo()) { motivo = "El docente " + nombreDocente(*d) + " está inactivo; no se le pueden asignar NRC."; return false; }
   NRC* n = buscarNRC(codigoNRC);
   if (!n) { motivo = "No existe el NRC " + std::to_string(codigoNRC) + "."; return false; }
   if (n->getDocente() == d) { motivo = "El NRC ya está asignado a ese docente."; return false; }
   if (n->getDocente())
   {
      motivo = "El NRC " + std::to_string(codigoNRC) + " está ocupado por " + nombreDocente(*n->getDocente()) +
               ". Un NRC admite un solo docente a la vez: liberelo primero.";
      return false;
   }
   if (!n->getFranjaHoraria()) { motivo = "El NRC no tiene franja horaria."; return false; }
   const std::string md = NRC::motivoDiasInvalidos(n->getDiasClase());
   if (!md.empty()) { motivo = md + "."; return false; }
   if (validarConflictoHorario(cedula, codigoNRC)) return false;   
   n->setDocente(d);
   return true;
}
std::string InterfazConsola::validarAsignacion(const std::string& cedula, int codigo, const std::vector<int>& dias,
                                               int idFranja, const std::string& aula)
{
   return validarAsignacionInterna(cedula, codigo, dias, idFranja, aula, false);
}
std::string InterfazConsola::validarAsignacionInterna(const std::string& cedula, int codigo, const std::vector<int>& dias,
                                                      int idFranja, const std::string& aula, bool aulaHeredada)
{
   Docente* d = buscarDocentePorCedula(cedula);
   if (!d) return "No se encontró ningún docente con la cédula " + cedula + ".";
   if (!d->getActivo()) return "El docente " + nombreDocente(*d) + " está inactivo; reactívelo antes de asignarle NRC.";
   NRC* n = buscarNRC(codigo);
   if (!n) return "No existe el NRC " + std::to_string(codigo) + ". Solo se pueden elegir NRC generados por el sistema.";
   if (!n->estaDisponible())
      return "El NRC " + std::to_string(codigo) + " está ocupado por " + nombreDocente(*n->getDocente()) + ".";
   const std::string md = NRC::motivoDiasInvalidos(dias);
   if (!md.empty()) return md + ".";
   if (!FranjaHoraria::esFranjaAsignable(idFranja))
      return "La franja " + std::to_string(idFranja) + " no se puede asignar. Elija una del 1 al 4 (de 07:00 a 15:00).";
   FranjaHoraria* f = buscarFranja(idFranja);
   if (!f) return "La franja " + std::to_string(idFranja) + " no está registrada. Actívela en Administrar franjas horarias.";
   if (!f->getActivo()) return "La franja " + f->toString() + " está inactiva.";
   std::string aulaN = validacion::normalizarEspacios(aula);
   if (!aulaHeredada)
   {
      aulaN = mapa::aulaDelCatalogo(aulaN);
      if (aulaN.empty()) return "Elija un aula del catálogo: G404, G405, G406, G407 o Laboratorio 1.";
   }
   else if (!aulaN.empty() && !validacion::esAula(aulaN)) return "Aula inválida: letras/dígitos con espacios o guiones (1-30 caracteres).";
   n->setDiasClase(dias);
   n->setFranjaHoraria(f);
   n->setAula(aulaN);
   n->setFechaAsignacion(inicioDeNuevaAsignacion(*n));   
   const bool valido = asignarNRC(cedula, codigo);
   const std::string m = motivo;
   n->liberar();
   return valido ? "" : m;
}
InterfazConsola::Resultado InterfazConsola::asignarDocenteNRC(const std::string& cedula, int codigo, const std::vector<int>& dias,
                                                              int idFranja, const std::string& aula)
{
   return asignarInterno(cedula, codigo, dias, idFranja, aula, false);
}
InterfazConsola::Resultado InterfazConsola::asignarInterno(const std::string& cedula, int codigo, const std::vector<int>& dias,
                                                           int idFranja, const std::string& aula, bool aulaHeredada)
{
   const std::string m = validarAsignacionInterna(cedula, codigo, dias, idFranja, aula, aulaHeredada);
   if (!m.empty())
   {
      const NRC* existente = buscarNRC(codigo);
      return error("No se pudo asignar el NRC. " + m + (existente && existente->estaDisponible() ? " El NRC sigue disponible." : ""));
   }
   NRC* n = buscarNRC(codigo);
   FranjaHoraria* f = buscarFranja(idFranja);
   n->setDiasClase(dias);
   n->setFranjaHoraria(f);
   n->setAula(aulaHeredada ? validacion::normalizarEspacios(aula) : mapa::aulaDelCatalogo(aula));
   
   const Fecha inicio = inicioDeNuevaAsignacion(*n);
   n->setFechaAsignacion(inicio);
   if (!asignarNRC(cedula, codigo))            
   {
      const std::string m2 = motivo;
      n->liberar();
      return error("No se pudo asignar el NRC. " + m2 + " El NRC sigue disponible.");
   }
   std::string avisoInicio;
   const std::optional<Fecha> finAnterior = n->getFinUltimaAsignacion();
   Fecha hoy; Tiempo ahora;
   capturarAhora(hoy, ahora);
   if (finAnterior && !(inicio == hoy))
      avisoInicio = " Empieza el " + inicio.toString() + ", porque el NRC tuvo otro periodo de asignación hasta el " +
                    finAnterior->toString() + ".";
   invalidarIndices();
   const Docente* d = consultarDocente(cedula);
   std::string resumen = "NRC " + std::to_string(codigo) + " (" + n->getNombreMateria() + ") asignado a " + nombreDocente(*d) +
                         ": " + n->diasComoTexto() + " " + f->toString() + (n->getAula().empty() ? "" : (n->getAula() == "Laboratorio 1" ? ", " : ", aula ") + n->getAula()) +
                         "." + avisoInicio;
   return ok(resumen + persistir());
}
InterfazConsola::Resultado InterfazConsola::liberarNRC(const std::string& cedula, int codigo)
{
   Docente* d = buscarDocentePorCedula(cedula);
   if (!d) return error("No se encontró ningún docente con la cédula " + cedula + ".");
   NRC* n = buscarNRC(codigo);
   if (!n) return error("No existe el NRC " + std::to_string(codigo) + ".");
   if (n->getDocente() != d) return error("El NRC " + std::to_string(codigo) + " no está asignado a " + nombreDocente(*d) + ".");
   FranjaHoraria* f = n->getFranjaHoraria();
   const std::string horario = n->diasComoTexto() + " " + (f ? f->toString() : "");
   const std::optional<Fecha> desde = n->getFechaAsignacion();
   Fecha hoy; Tiempo ahora;
   capturarAhora(hoy, ahora);
   n->terminarAsignacion(hoy, d->getCedula(), f ? f->getHoraInicio() : Tiempo(), f ? f->getHoraFin() : Tiempo(),
                         f ? f->getIdFranja() : 0);
   invalidarIndices();
   std::string periodo;
   if (desde && hoy < *desde)
      periodo = " La asignación iba a empezar el " + desde->toString() + ": queda en el historial como anulada antes de comenzar.";
   else
      periodo = " Su asignación (" + (desde ? "del " + desde->toString() : "de inicio desconocido") + " al " + hoy.toString() +
                ") queda en el historial.";
   const int marcaciones = contarAsistenciasNRC(codigo);
   const std::string historial = marcaciones == 0 ? " No tenía marcaciones registradas."
      : " Marcaciones conservadas: " + std::to_string(marcaciones) + ".";
   return ok("NRC " + std::to_string(codigo) + " (" + n->getNombreMateria() + ") liberado. Horario liberado: " + horario +
             " de " + nombreDocente(*d) + "." + periodo + historial + persistir());
}
InterfazConsola::Resultado InterfazConsola::registrarNRC(int codigo, const std::string& materia, const std::string& aula,
                                                         const std::vector<int>& dias, int idFranja, const std::string& cedula)
{
   if (!NRC::validarCodigo(codigo))
      return error("El NRC debe tener exactamente 5 dígitos (entre " + std::to_string(NRC::NRC_MINIMO) + " y " + std::to_string(NRC::NRC_MAXIMO) + ").");
   if (buscarNRC(codigo)) return error("Ya existe el NRC " + std::to_string(codigo) + ".");
   const std::string motivoDias = NRC::motivoDiasInvalidos(dias);
   if (!motivoDias.empty()) return error(motivoDias + ".");
   if (!buscarFranja(idFranja)) return error("La franja " + std::to_string(idFranja) + " no está registrada.");
   NRC nuevo(codigo, materia, aula, {}, nullptr, nullptr);
   if (!nuevo.validarNombreMateria()) return error("Nombre de materia inválido. " + motivoMateriaInvalida());
   nuevo.setNombreMateria(validacion::normalizarMateria(nuevo.getNombreMateria()));
   if (!nuevo.getAula().empty() && !nuevo.validarAula()) return error("Aula inválida: letras/dígitos con espacios o guiones (1-30 caracteres).");
   if (!buscarDocentePorCedula(cedula)) return error("No se encontró ningún docente con la cédula " + cedula + ".");
   nuevo.setAula("");
   listaNRC.insertar(std::move(nuevo));
   Resultado r = asignarInterno(cedula, codigo, dias, idFranja, aula, true);
   if (!r.exito)
   {
      listaNRC.eliminarNodo(listaNRC.getCola());   
      return error("NRC no registrado. " + r.mensaje);
   }
   if (codigo >= siguienteCodigoNRC) siguienteCodigoNRC = codigo + 1;
   return ok("NRC " + std::to_string(codigo) + " registrado y asignado." + persistir());
}
InterfazConsola::Resultado InterfazConsola::reasignarNRC(int codigo, const std::string& nuevaCedula)
{
   NRC* n = buscarNRC(codigo);
   if (!n) return error("No existe el NRC " + std::to_string(codigo) + ".");
   if (n->estaDisponible())
      return error("El NRC " + std::to_string(codigo) + " está disponible: use 'Asignar un NRC a un docente' para elegir días y franja.");
   Docente* anterior = n->getDocente();
   if (anterior->getCedula() == nuevaCedula) return error("No se reasignó. El NRC ya está asignado a ese docente.");
   const std::vector<int> dias = n->getDiasClase();
   FranjaHoraria* f = n->getFranjaHoraria();
   const std::string aula = n->getAula();
   const std::optional<Fecha> fecha = n->getFechaAsignacion();
   const bool guardado = guardadoAutomatico;
   guardadoAutomatico = false;                 
   Fecha hoy; Tiempo ahora;
   capturarAhora(hoy, ahora);
   n->terminarAsignacion(hoy, anterior->getCedula(), f ? f->getHoraInicio() : Tiempo(), f ? f->getHoraFin() : Tiempo(),
                         f ? f->getIdFranja() : 0);
   Resultado r = asignarInterno(nuevaCedula, codigo, dias, f ? f->getIdFranja() : 0, aula, true);
   guardadoAutomatico = guardado;
   if (!r.exito)
   {
      n->quitarUltimaAsignacionHistorica();    
      n->setDiasClase(dias); n->setFranjaHoraria(f); n->setAula(aula); n->setDocente(anterior); n->setFechaAsignacion(fecha);
      invalidarIndices();
      return error("No se pudo reasignar el NRC. Se conserva la asignación anterior. " + r.mensaje);
   }
   const Docente* nuevo = consultarDocente(nuevaCedula);
   return ok("NRC " + std::to_string(codigo) + " reasignado a " + nombreDocente(*nuevo) + " desde el " +
             n->getFechaAsignacion()->toString() + ". La asignación de " + nombreDocente(*anterior) + " terminó el " +
             hoy.toString() + " y queda en el historial con sus marcaciones." + persistir());
}
InterfazConsola::Resultado InterfazConsola::registrarMarcacion(const std::string& cedula, int codigoNRC, TipoMarcacion tipo,
                                                               const Fecha& fecha, const Tiempo& hora)
{
   const bool entrada = (tipo == TipoMarcacion::ENTRADA);
   const std::string nombreTipo = entrada ? "Entrada" : "Salida";
   
   const std::string noLaborable = fecha.motivoNoLaborable();
   if (!noLaborable.empty()) return error(noLaborable + " No se registran marcaciones.");
   Docente* d = buscarDocentePorCedula(cedula);
   if (!d) return error("No se encontró ningún docente con la cédula " + cedula + ".");
   if (!d->getActivo()) return error("El docente está inactivo. No puede marcar asistencia.");
   NRC* n = buscarNRC(codigoNRC);
   if (!n) return error("No existe el NRC " + std::to_string(codigoNRC) + ".");
   
   const int k = n->asignacionEn(fecha);
   if (k == NRC::SIN_ASIGNACION || cedulaProgramada(*n, k) != d->getCedula())
   {
      if (n->getDocente() == d && n->getFechaAsignacion() && fecha < *n->getFechaAsignacion())
         return error("El NRC " + std::to_string(codigoNRC) + " fue asignado a " + nombreDocente(*d) + " el " +
                      n->getFechaAsignacion()->toString() + ". No se registran marcaciones del " + fecha.toString() +
                      ", anterior a la asignación.");
      return error("El NRC " + std::to_string(codigoNRC) + " no pertenece a " + nombreDocente(*d) + " el " + fecha.toString() + ".");
   }
   const bool historica = (k >= 0);
   FranjaHoraria* f = historica ? buscarFranja(n->getIdFranjaHistorica(k)) : n->getFranjaHoraria();
   if (!f) return error("El NRC no tiene franja horaria.");
   if (!f->getActivo()) return error("La franja " + f->toString() + " está inactiva; no habilita marcaciones.");
   const int dia = fecha.diaSemana();
   const std::vector<int> diasClase = historica ? n->getDiasHistoricos(k) : n->getDiasClase();
   bool hayClase = false;
   for (int x : diasClase) hayClase = hayClase || x == dia;
   if (!hayClase)
   {
      std::string diasTxt;
      for (int x : diasClase) diasTxt += (diasTxt.empty() ? "" : ", ") + NRC::nombreDia(x).substr(0, (x == 3 || x == 6) ? 4 : 3);
      return error("Hoy es " + NRC::nombreDia(dia) + " " + fecha.toString() + " y el NRC " + std::to_string(codigoNRC) +
                   " solo tiene clase: " + diasTxt + ".");
   }
   const bool enVentana = entrada ? f->validarVentanaEntrada(hora) : f->validarVentanaSalida(hora);
   if (!enVentana)
   {
      const std::string ventana = entrada ? f->inicioVentanaEntrada().toString() + " - " + f->finVentanaEntrada().toString()
                                          : f->inicioVentanaSalida().toString() + " - " + f->finVentanaSalida().toString();
      return error("Horario permitido para la " + nombreTipo + " (" + ventana + "). Hora actual: " + hora.toString() + ".");
   }
   RegistroAsistencia* r = buscarRegistroAsistencia(cedula, codigoNRC, fecha);
   bool nuevo = false;
   if (!r)
   {
      listaAsistencia.insertar(RegistroAsistencia(d, n, fecha));
      r = &listaAsistencia.getCola()->getDocente();
      if (historica)   
         r->setDatosClase(n->getMateriaHistorica(k), n->getAulaHistorica(k), n->getInicioHistorico(k), n->getFinHistorico(k));
      nuevo = true;
   }
   const bool hecho = entrada ? r->marcarEntrada(hora) : r->marcarSalida(hora);
   if (!hecho)
   {
      if (nuevo) listaAsistencia.eliminarNodo(listaAsistencia.getCola()); 
      const std::optional<Tiempo> previa = entrada ? r->getHoraLogueo() : r->getHoraSalida();
      if (previa) return error("Ya registró su " + nombreTipo + " para este NRC a las " + previa->toString() + ".");
      return error("La " + nombreTipo + " no coincide con la hora de la otra marcación.");
   }
   bpValido = false;   
   f->agregarFecha(fecha);
   Fecha fr = r->getFecha();
   fr.agregarFranjaHoraria(f);
   r->setFecha(fr);
   std::string m = nombreTipo + " registrada: " + fecha.toString() + " " + hora.toString() + " | NRC " +
                   std::to_string(codigoNRC) + " " + (historica ? n->getMateriaHistorica(k) : n->getNombreMateria()) +
                   " (" + f->toString() + ").";
   if (historica) m += " Su asignación de este NRC termina el " + n->getHastaHistorico(k).toString() + ".";
   if (r->getEstado()) m += " Asistencia completa. Entrada: " + r->getHoraLogueo()->toString() +
      ". Salida: " + r->getHoraSalida()->toString() + ".";
   else if (entrada) m += " Recuerde registrar su salida al finalizar la clase.";
   else m += " Asistencia incompleta. Entrada: No registrada.";
   return ok(m + persistir());
}
