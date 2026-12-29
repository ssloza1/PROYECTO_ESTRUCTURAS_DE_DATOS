#include "InterfazConsola.h"
#include "Validaciones.h"
#include <filesystem>
#include <regex>
#include <algorithm>
#include <fstream>
#include <map>
#include <sstream>
namespace
{
   const char* SECCIONES[] = { "[META]", "[DOCENTES]", "[FRANJAS]", "[NRC]", "[HISTORIAL_NRC]", "[ASISTENCIAS]" };
   const int VERSION_FORMATO = 3;   
   
   bool periodosSeSuperponen(const std::optional<Fecha>& d1, const Fecha& h1, const std::optional<Fecha>& d2, const Fecha& h2)
   {
      if ((d1 && h1 < *d1) || (d2 && h2 < *d2)) return false;
      const bool termina1Antes = d2 && h1 < *d2;
      const bool termina2Antes = d1 && h2 < *d1;
      return !termina1Antes && !termina2Antes;
   }
   std::string bandera(bool b) { return b ? "1" : "0"; }
   std::optional<bool> leerBandera(const std::string& s)
   {
      if (s == "1") return true;
      if (s == "0") return false;
      return std::nullopt;
   }
   std::optional<int> leerEnteroCampo(const std::string& s)
   {
      auto v = validacion::aEntero(s);
      if (!v || *v < -2147483647LL || *v > 2147483647LL) return std::nullopt;
      return static_cast<int>(*v);
   }
}
std::string InterfazConsola::persistir(void) const
{
   if (!guardadoAutomatico) return "";
   std::string err;
   if (guardarDatos(&err)) return "";
   return " Aviso: el cambio solo está en memoria. No se pudo guardar en " + rutaGuardado + ": " + err;
}
bool InterfazConsola::guardarDatos(std::string* error) const
{
   std::ostringstream os;
   os << "# Sistema de Control de Asistencia Docente - datos persistentes (UTF-8)\n";
   os << "# No editar mientras el programa esta abierto. Campos separados por '|'.\n";
   os << "[META]\n";
   os << "version|" << VERSION_FORMATO << "\n";
   os << "siguienteNRC|" << siguienteCodigoNRC << "\n";
   os << "[DOCENTES]\n";
   os << "# cedula|nombre|apellidos|direccion|telefono|idCarnet|email|activo\n";
   for (Nodo<Docente>* n = listaDocentes.getCabeza(); n; n = n->getSiguiente())
   {
      const Docente& d = n->getDocente();
      os << texto::escapar(d.getCedula()) << '|' << texto::escapar(d.getNombre()) << '|'
         << texto::escapar(d.getApellidos()) << '|' << texto::escapar(d.getDireccion()) << '|'
         << texto::escapar(d.getTelefono()) << '|' << texto::escapar(d.getIdCarnet()) << '|'
         << texto::escapar(d.getEmail()) << '|' << bandera(d.getActivo()) << '\n';
   }
   os << "[FRANJAS]\n";
   os << "# idFranja|horaInicio|horaFin|toleranciaMinutos|activo\n";
   for (Nodo<FranjaHoraria>* n = listaFranjas.getCabeza(); n; n = n->getSiguiente())
   {
      const FranjaHoraria& f = n->getDocente();
      os << f.getIdFranja() << '|' << f.getHoraInicio() << '|' << f.getHoraFin() << '|'
         << f.getToleranciaMinutos() << '|' << bandera(f.getActivo()) << '\n';
   }
   os << "[NRC]\n";
   os << "# nrc|nombreMateria|aula|dias(1=lun..5=vie)|cedulaDocente(- = disponible)|idFranja(-)|fechaAsignacion(- = desconocida)\n";
   for (Nodo<NRC>* n = listaNRC.getCabeza(); n; n = n->getSiguiente())
   {
      const NRC& r = n->getDocente();
      const bool asignado = r.getDocente() && r.getFranjaHoraria();
      std::string dias;
      if (asignado)
         for (int dia : r.getDiasClase()) dias += (dias.empty() ? "" : ",") + std::to_string(dia);
      os << r.getNrc() << '|' << texto::escapar(r.getNombreMateria()) << '|' << texto::escapar(asignado ? r.getAula() : "") << '|'
         << dias << '|' << (asignado ? texto::escapar(r.getDocente()->getCedula()) : "-") << '|'
         << (asignado ? std::to_string(r.getFranjaHoraria()->getIdFranja()) : "-") << '|'
         << (asignado && r.getFechaAsignacion() ? r.getFechaAsignacion()->toString() : "-") << '\n';
   }
   os << "[HISTORIAL_NRC]\n";
   os << "# nrc|cedulaDocente|materia|aula|dias|idFranja|horaInicio|horaFin|desde(- = desconocida)|hasta  (periodos inclusive)\n";
   for (Nodo<NRC>* n = listaNRC.getCabeza(); n; n = n->getSiguiente())
   {
      const NRC& r = n->getDocente();
      for (int k = 0; k < r.getNumeroAsignacionesHistoricas(); ++k)
      {
         std::string dias;
         for (int dia : r.getDiasHistoricos(k)) dias += (dias.empty() ? "" : ",") + std::to_string(dia);
         os << r.getNrc() << '|' << texto::escapar(r.getCedulaHistorica(k)) << '|' << texto::escapar(r.getMateriaHistorica(k)) << '|'
            << texto::escapar(r.getAulaHistorica(k)) << '|' << dias << '|' << r.getIdFranjaHistorica(k) << '|'
            << r.getInicioHistorico(k) << '|' << r.getFinHistorico(k) << '|'
            << (r.getDesdeHistorico(k) ? r.getDesdeHistorico(k)->toString() : "-") << '|' << r.getHastaHistorico(k) << '\n';
      }
   }
   os << "[ASISTENCIAS]\n";
   os << "# cedula|nrc|fecha|horaEntrada(-)|horaSalida(-)|estado|materia|aula|horaInicioClase(-)|horaFinClase(-)\n";
   for (Nodo<RegistroAsistencia>* n = listaAsistencia.getCabeza(); n; n = n->getSiguiente())
   {
      const RegistroAsistencia& a = n->getDocente();
      if (a.getCedulaDocente().empty() || a.getCodigoNRC() == 0) continue;
      os << texto::escapar(a.getCedulaDocente()) << '|' << a.getCodigoNRC() << '|' << a.getFecha() << '|'
         << (a.getHoraLogueo() ? a.getHoraLogueo()->toString() : "-") << '|'
         << (a.getHoraSalida() ? a.getHoraSalida()->toString() : "-") << '|' << bandera(a.getEstado()) << '|'
         << texto::escapar(a.getMateria()) << '|' << texto::escapar(a.getAula()) << '|'
         << (a.getHoraInicioClase() ? a.getHoraInicioClase()->toString() : "-") << '|'
         << (a.getHoraFinClase() ? a.getHoraFinClase()->toString() : "-") << '\n';
   }
   namespace fs = std::filesystem;
   
   const fs::path destino = fs::u8path(rutaGuardado);
   const fs::path temporal = fs::u8path(rutaGuardado + ".tmp");
   {
      std::ofstream f(temporal, std::ios::binary | std::ios::trunc);
      if (!f) { if (error) *error = "no se pudo crear el archivo temporal"; return false; }
      const std::string contenido = os.str();
      f.write(contenido.data(), static_cast<std::streamsize>(contenido.size()));
      f.flush();
      if (!f) { if (error) *error = "error al escribir el archivo temporal"; return false; }
      f.close();
      if (f.fail()) { if (error) *error = "error al cerrar el archivo temporal"; return false; }
   }
   std::error_code ec;
   fs::rename(temporal, destino, ec);   
   if (ec)
   {
      std::error_code ec2;
      fs::copy_file(temporal, destino, fs::copy_options::overwrite_existing, ec2);
      if (ec2) { if (error) *error = ec.message(); return false; }
      fs::remove(temporal, ec2);
   }
   return true;
}
void InterfazConsola::advertir(int linea, const std::string& t)
{
   ++lineasConProblema;
   advertenciasCarga.push_back(rutaDatos + " (línea " + std::to_string(linea) + "): " + t);
}
void InterfazConsola::limpiarTodo(void)
{
   listaAsistencia.vaciar();
   listaNRC.vaciar();
   listaDocentes.vaciar();
   listaFranjas.vaciar();
   siguienteCodigoNRC = NRC::NRC_INICIAL;
   invalidarIndices();
}
void InterfazConsola::cargarDatos(void)
{
   limpiarTodo();
   advertenciasCarga.clear();
   archivoProtegido = false;
   rutaGuardado = rutaDatos;
   lineasConProblema = 0;
   Fecha::restablecerCalendarioIntegrado();
   {
      namespace fs = std::filesystem;
      const fs::path carpeta = fs::u8path(rutaDatos).parent_path();
      const fs::path candidatos[] = { carpeta / "feriados_ecuador.txt", carpeta / "calendario" / "feriados_ecuador.txt" };
      for (const fs::path& c : candidatos)
      {
         std::error_code ec;
         if (!fs::exists(c, ec)) continue;
         std::string err;
         if (!Fecha::cargarCalendario(c.u8string(), &err))
            advertenciasCarga.push_back("calendario " + c.u8string() + " no se aplico (" + err + "); se usan los datos integrados.");
         break;
      }
   }
   std::ifstream f(std::filesystem::u8path(rutaDatos), std::ios::binary);
   if (!f)
   {
      
      std::error_code ec;
      if (std::filesystem::exists(std::filesystem::u8path(rutaDatos), ec))
      {
         advertenciasCarga.push_back("No se pudo leer " + rutaDatos + " (archivo existente).");
         protegerArchivoOriginal();
      }
      asegurarCatalogoFranjas();
      return;
   }
   
   
   std::map<std::string, std::vector<std::pair<int, std::string>>> porSeccion;
   std::string seccion, linea;
   int num = 0;
   while (std::getline(f, linea))
   {
      ++num;
      if (num == 1 && linea.size() >= 3 && linea.compare(0, 3, "\xEF\xBB\xBF") == 0) linea.erase(0, 3); 
      if (!linea.empty() && linea.back() == '\r') linea.pop_back();
      const std::string recortada = validacion::normalizarEspacios(linea);
      if (recortada.empty() || recortada[0] == '#') continue;
      if (recortada[0] == '[')
      {
         seccion.clear();
         for (const char* s : SECCIONES)
            if (recortada == s) seccion = s;
         if (seccion.empty()) advertir(num, "seccion desconocida " + recortada + "; se ignoran sus líneas.");
         else if (porSeccion.count(seccion)) advertir(num, "seccion " + seccion + " repetida; se acumulan sus líneas.");
         porSeccion[seccion.empty() ? "?" : seccion];
         continue;
      }
      if (seccion.empty())
      {
         if (porSeccion.count("?") == 0) advertir(num, "línea fuera de una seccion valida; se ignora.");
         continue;
      }
      porSeccion[seccion].push_back({ num, linea });
   }
   int contadorGuardado = NRC::NRC_INICIAL;
   for (auto& [n, l] : porSeccion["[META]"]) cargarMeta(texto::dividirCampos(l), n);
   contadorGuardado = siguienteCodigoNRC;
   for (auto& [n, l] : porSeccion["[DOCENTES]"]) cargarDocente(texto::dividirCampos(l), n);
   invalidarIndices();
   for (auto& [n, l] : porSeccion["[FRANJAS]"]) cargarFranja(texto::dividirCampos(l), n);
   asegurarCatalogoFranjas();
   for (auto& [n, l] : porSeccion["[NRC]"]) cargarNRC(texto::dividirCampos(l), n);
   for (auto& [n, l] : porSeccion["[HISTORIAL_NRC]"]) cargarHistorialNRC(texto::dividirCampos(l), n);
   for (auto& [n, l] : porSeccion["[ASISTENCIAS]"]) cargarAsistencia(texto::dividirCampos(l), n);
   int mayor = 0;
   for (Nodo<NRC>* n = listaNRC.getCabeza(); n; n = n->getSiguiente()) mayor = std::max(mayor, n->getDocente().getNrc());
   siguienteCodigoNRC = std::max(NRC::NRC_INICIAL, std::max(contadorGuardado, mayor + 1));
   invalidarIndices();
   if (f.bad()) advertenciasCarga.push_back("Error de lectura en " + rutaDatos + "; se cargó solo una parte.");
   
   if (lineasConProblema > 0 || f.bad()) protegerArchivoOriginal();
}
void InterfazConsola::protegerArchivoOriginal(void)
{
   namespace fs = std::filesystem;
   archivoProtegido = true;
   const fs::path original = fs::u8path(rutaDatos);
   const std::string base = (original.parent_path() / original.stem()).u8string() + "_recuperado";
   const std::string ext = original.extension().u8string().empty() ? ".txt" : original.extension().u8string();
   std::error_code ec;
   rutaGuardado = base + ext;
   for (int k = 2; fs::exists(fs::u8path(rutaGuardado), ec); ++k) rutaGuardado = base + "_" + std::to_string(k) + ext;
}
void InterfazConsola::cargarMeta(const std::vector<std::string>& c, int linea)
{
   if (c.size() != 2) { advertir(linea, "línea [META] con campos incorrectos; omitida."); return; }
   if (c[0] == "version")
   {
      auto v = leerEnteroCampo(c[1]);
      if (!v || *v < 1 || *v > VERSION_FORMATO) advertir(linea, "version de formato desconocida '" + c[1] + "'; se intenta leer igual.");
      return;
   }
   if (c[0] == "siguienteNRC")
   {
      auto v = leerEnteroCampo(c[1]);
      if (!v || *v < NRC::NRC_MINIMO || *v > NRC::NRC_MAXIMO + 1)
      { advertir(linea, "contador siguienteNRC inválido '" + c[1] + "'; se recalcula."); return; }
      siguienteCodigoNRC = *v;
      return;
   }
   advertir(linea, "clave [META] desconocida '" + c[0] + "'; omitida.");
}
void InterfazConsola::cargarDocente(const std::vector<std::string>& campos, int linea)
{
   if (campos.size() != 8) { advertir(linea, "docente con " + std::to_string(campos.size()) + " campos (se esperan 8); omitido."); return; }
   std::vector<std::string> c;
   for (const auto& x : campos)
   {
      auto v = texto::desescapar(x);
      if (!v) { advertir(linea, "secuencia de escape inválida; docente omitido."); return; }
      c.push_back(*v);
   }
   Docente d(c[0], c[1], c[2], c[3], c[4], c[5]);
   Resultado v = validarDatosDocente(d, nullptr);
   if (!v.exito) { advertir(linea, "docente " + c[0] + " omitido: " + v.mensaje); return; }
   d.setEmail(c[6]);
   if (!d.validarEmail()) { advertir(linea, "docente " + c[0] + " omitido: correo inválido '" + c[6] + "'."); return; }
   for (Nodo<Docente>* n = listaDocentes.getCabeza(); n; n = n->getSiguiente())
      if (n->getDocente().getEmail() == d.getEmail())
      { advertir(linea, "docente " + c[0] + " omitido: correo duplicado " + d.getEmail() + "."); return; }
   auto activo = leerBandera(c[7]);
   if (!activo) { advertir(linea, "docente " + c[0] + " omitido: campo activo debe ser 1 o 0."); return; }
   d.setActivo(*activo);
   listaDocentes.insertar(std::move(d));
   invalidarIndices();
}
void InterfazConsola::cargarFranja(const std::vector<std::string>& c, int linea)
{
   if (c.size() != 5) { advertir(linea, "franja con " + std::to_string(c.size()) + " campos (se esperan 5); omitida."); return; }
   auto id = leerEnteroCampo(c[0]);
   auto ini = Tiempo::desdeTexto(c[1]);
   auto fin = Tiempo::desdeTexto(c[2]);
   auto tol = leerEnteroCampo(c[3]);
   auto act = leerBandera(c[4]);
   if (!id || !ini || !fin || !tol || !act) { advertir(linea, "franja con datos malformados; omitida."); return; }
   if (*id < 1 || *id > FranjaHoraria::NUM_FRANJAS_AUTORIZADAS) { advertir(linea, "franja " + c[0] + " no autorizada; omitida."); return; }
   FranjaHoraria f = FranjaHoraria::crearAutorizada(*id);
   if (!(f.getHoraInicio() == *ini) || !(f.getHoraFin() == *fin))
   { advertir(linea, "franja " + c[0] + " con horas distintas a las autorizadas (" + f.toString() + "); omitida."); return; }
   if (*tol != FranjaHoraria::TOLERANCIA_POR_DEFECTO)
      advertir(linea, "franja " + c[0] + ": tolerancia " + c[3] + " distinta de la acordada; se usa 10 minutos.");
   if (buscarFranja(*id)) { advertir(linea, "franja " + c[0] + " duplicada; omitida."); return; }
   f.setActivo(*act);
   listaFranjas.insertar(std::move(f));
}
void InterfazConsola::cargarNRC(const std::vector<std::string>& campos, int linea)
{
   if (campos.size() != 6 && campos.size() != 7)
   { advertir(linea, "NRC con " + std::to_string(campos.size()) + " campos (se esperan 6 o 7); omitido."); return; }
   std::vector<std::string> c;
   for (const auto& x : campos)
   {
      auto v = texto::desescapar(x);
      if (!v) { advertir(linea, "secuencia de escape inválida; NRC omitido."); return; }
      c.push_back(*v);
   }
   auto codigo = leerEnteroCampo(c[0]);
   if (!validacion::esCodigoNRC(c[0]) || !codigo || !NRC::validarCodigo(*codigo))
   { advertir(linea, "código NRC inválido '" + c[0] + "'; omitido."); return; }
   if (buscarNRC(*codigo)) { advertir(linea, "NRC " + c[0] + " duplicado; omitido."); return; }
   NRC base(*codigo, c[1], "", {}, nullptr, nullptr);
   
   if (!validacion::esNombreMateriaHeredado(base.getNombreMateria())) { advertir(linea, "NRC " + c[0] + ": materia inválida; omitido."); return; }
   listaNRC.insertar(std::move(base));
   NRC* n = &listaNRC.getCola()->getDocente();
   if (c[4] == "-" || c[4].empty()) return;
   
   std::vector<int> dias;
   bool diasOk = !c[3].empty();
   for (const auto& p : texto::dividirCampos(std::regex_replace(c[3], std::regex(","), "|")))
   {
      auto dia = leerEnteroCampo(p);
      if (!dia) { diasOk = false; break; }
      dias.push_back(*dia);
   }
   if (!diasOk || !NRC::validarDias(dias))
   { advertir(linea, "NRC " + c[0] + ": días inválidos '" + c[3] + "'; se conserva como disponible."); return; }
   Docente* d = buscarDocentePorCedula(c[4]);
   if (!d) { advertir(linea, "NRC " + c[0] + ": docente " + c[4] + " inexistente; se conserva como disponible."); return; }
   auto idF = leerEnteroCampo(c[5]);
   FranjaHoraria* f = idF ? buscarFranja(*idF) : nullptr;
   if (!f) { advertir(linea, "NRC " + c[0] + ": franja " + c[5] + " inexistente; se conserva como disponible."); return; }
   const std::string aula = validacion::normalizarEspacios(c[2]);
   if (!aula.empty() && !validacion::esAula(aula))
   { advertir(linea, "NRC " + c[0] + ": aula inválida; se conserva como disponible."); return; }
   std::optional<Fecha> fechaAsig;
   if (c.size() == 7 && c[6] != "-")
   {
      fechaAsig = Fecha::desdeTexto(c[6]);
      if (!fechaAsig) advertir(linea, "NRC " + c[0] + ": fecha de asignación inválida; se deja como desconocida.");
   }
   n->setDiasClase(dias);
   n->setFranjaHoraria(f);
   n->setAula(aula);
   if (validarConflictoHorario(d->getCedula(), *codigo))
   {
      advertir(linea, "NRC " + c[0] + " queda disponible: " + motivo);
      n->liberar();
      return;
   }
   n->setDocente(d);
   n->setFechaAsignacion(fechaAsig);
}
void InterfazConsola::cargarHistorialNRC(const std::vector<std::string>& campos, int linea)
{
   if (campos.size() != 10)
   { advertir(linea, "asignación histórica con " + std::to_string(campos.size()) + " campos (se esperan 10); omitida."); return; }
   std::vector<std::string> c;
   for (const auto& x : campos)
   {
      auto v = texto::desescapar(x);
      if (!v) { advertir(linea, "secuencia de escape inválida; asignación histórica omitida."); return; }
      c.push_back(*v);
   }
   auto codigo = leerEnteroCampo(c[0]);
   NRC* n = codigo ? buscarNRC(*codigo) : nullptr;
   if (!n) { advertir(linea, "asignación histórica de un NRC inexistente '" + c[0] + "'; omitida."); return; }
   if (!validacion::esCedulaEcuatoriana(c[1])) { advertir(linea, "asignación histórica del NRC " + c[0] + " con cédula inválida; omitida."); return; }
   std::vector<int> dias;
   bool diasOk = !c[4].empty();
   for (const auto& p : texto::dividirCampos(std::regex_replace(c[4], std::regex(","), "|")))
   {
      auto dia = leerEnteroCampo(p);
      if (!dia) { diasOk = false; break; }
      dias.push_back(*dia);
   }
   auto idF = leerEnteroCampo(c[5]);
   auto ini = Tiempo::desdeTexto(c[6]);
   auto fin = Tiempo::desdeTexto(c[7]);
   std::optional<Fecha> desde;
   if (c[8] != "-") desde = Fecha::desdeTexto(c[8]);
   auto hasta = Fecha::desdeTexto(c[9]);
   if (!diasOk || !NRC::validarDias(dias) || !idF || !ini || !fin || !(*ini < *fin) || (c[8] != "-" && !desde) || !hasta)
   { advertir(linea, "asignación histórica del NRC " + c[0] + " con días, horario o fechas inválidos; omitida."); return; }
   for (int k = 0; k < n->getNumeroAsignacionesHistoricas(); ++k)
      if (periodosSeSuperponen(desde, *hasta, n->getDesdeHistorico(k), n->getHastaHistorico(k)))
      { advertir(linea, "asignación histórica del NRC " + c[0] + " superpuesta con otra del " + n->getHastaHistorico(k).toString() + "; omitida."); return; }
   if (!n->estaDisponible() && !(desde && *hasta < *desde) &&
       (!n->getFechaAsignacion() || !(*hasta < *n->getFechaAsignacion())))
   { advertir(linea, "asignación histórica del NRC " + c[0] + " superpuesta con la asignación vigente; omitida."); return; }
   if (!buscarDocentePorCedula(c[1]))
      advertir(linea, "asignación histórica del NRC " + c[0] + ": el docente " + c[1] + " ya no está registrado; se conserva con su cédula.");
   n->agregarAsignacionHistorica(c[1], c[2], c[3], dias, *idF, *ini, *fin, desde, *hasta);
}
void InterfazConsola::cargarAsistencia(const std::vector<std::string>& campos, int linea)
{
   if (campos.size() != 6 && campos.size() != 10)
   { advertir(linea, "asistencia con " + std::to_string(campos.size()) + " campos (se esperan 6 o 10); omitida."); return; }
   auto ced = texto::desescapar(campos[0]);
   auto codigo = leerEnteroCampo(campos[1]);
   auto fecha = Fecha::desdeTexto(campos[2]);
   if (!ced || !codigo || !validacion::esCodigoNRC(campos[1]) || !fecha)
   { advertir(linea, "asistencia con cédula, NRC o fecha malformados; omitida."); return; }
   std::optional<Tiempo> entrada, salida;
   if (campos[3] != "-") { entrada = Tiempo::desdeTexto(campos[3]); if (!entrada) { advertir(linea, "hora de entrada inválida; asistencia omitida."); return; } }
   if (campos[4] != "-") { salida = Tiempo::desdeTexto(campos[4]); if (!salida) { advertir(linea, "hora de salida inválida; asistencia omitida."); return; } }
   if (!entrada && !salida) { advertir(linea, "asistencia sin entrada ni salida; omitida."); return; }
   if (entrada && salida && !(*entrada < *salida)) { advertir(linea, "entrada posterior o igual a la salida; asistencia omitida."); return; }
   auto estado = leerBandera(campos[5]);
   if (!estado) { advertir(linea, "estado debe ser 1 o 0; asistencia omitida."); return; }
   Docente* d = buscarDocentePorCedula(*ced);
   NRC* n = buscarNRC(*codigo);
   if (!d || !n) { advertir(linea, "asistencia de docente o NRC inexistente; omitida."); return; }
   if (buscarRegistroAsistencia(*ced, *codigo, *fecha)) { advertir(linea, "asistencia duplicada (cédula, NRC, fecha); omitida."); return; }
   
   RegistroAsistencia r(d, n, *fecha);
   if (campos.size() == 10)
   {
      auto materia = texto::desescapar(campos[6]);
      auto aula = texto::desescapar(campos[7]);
      std::optional<Tiempo> ini, fin;
      if (campos[8] != "-") ini = Tiempo::desdeTexto(campos[8]);
      if (campos[9] != "-") fin = Tiempo::desdeTexto(campos[9]);
      if (!materia || !aula || (campos[8] != "-" && !ini) || (campos[9] != "-" && !fin) || (ini && fin && !(*ini < *fin)))
      { advertir(linea, "datos históricos de la clase malformados; asistencia omitida."); return; }
      r.setDatosClase(*materia, *aula, ini, fin);
   }
   else if (n->getDocente() != d)
   {
      r.setDatosClase(n->getNombreMateria(), "", std::nullopt, std::nullopt);
      advertir(linea, "asistencia antigua de " + *ced + " en el NRC " + campos[1] +
                      " sin datos suficientes del horario original; se conserva como 'sin datos de horario'.");
   }
   r.setHoraLogueo(entrada);
   r.setHoraSalida(salida);
   if (r.getEstado() != *estado) advertir(linea, "estado incoherente con las horas; se recalcula.");
   const std::string noLab = fecha->motivoNoLaborable();
   if (!noLab.empty() && Fecha::anioCubierto(fecha->getAnio()))
      advertir(linea, "registro histórico en día no laborable (" + fecha->toString() + "); se conserva para revisión.");
   else if (n->getDocente() == d && !n->tieneDia(fecha->diaSemana()))
      advertir(linea, "la fecha " + fecha->toString() + " no es día de clase del NRC " + campos[1] + "; se conserva como historial.");
   Fecha fr = r.getFecha();
   if (n->getFranjaHoraria() && n->getDocente() == d)
   {
      fr.agregarFranjaHoraria(n->getFranjaHoraria());
      n->getFranjaHoraria()->agregarFecha(*fecha);
   }
   r.setFecha(fr);
   listaAsistencia.insertar(std::move(r));
}
