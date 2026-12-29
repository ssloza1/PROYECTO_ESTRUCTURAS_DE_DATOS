#include "InterfazConsola.h"
#include "Ordenamiento.h"
#include "Validaciones.h"
#include <algorithm>
#include <sstream>
namespace
{
   bool menorAsistencia(const RegistroAsistencia* a, const RegistroAsistencia* b)
   {
      if (a->getFecha() != b->getFecha()) return a->getFecha() < b->getFecha();
      if (a->getCedulaDocente() != b->getCedulaDocente()) return a->getCedulaDocente() < b->getCedulaDocente();
      return a->getCodigoNRC() < b->getCodigoNRC();
   }
   std::string claveTexto(int indice, size_t total)
   {
      const auto numero = std::to_string(indice + 1);
      const size_t ancho = std::max<size_t>(2, std::to_string(total).size());
      return "K" + std::string(ancho - numero.size(), '0') + numero;
   }
   
   int primoDesde(int n)
   {
      if (n < 2) n = 2;
      for (;; ++n)
      {
         bool primo = true;
         for (int d = 2; d * d <= n && primo; ++d) primo = (n % d != 0);
         if (primo) return n;
      }
   }
}
std::vector<const Docente*> InterfazConsola::docentesOrdenados(bool porApellidos) const
{
   std::vector<const Docente*> r;
   for (Nodo<Docente>* n = listaDocentes.getCabeza(); n; n = n->getSiguiente()) r.push_back(&n->getDocente());
   if (porApellidos)
      ordenamiento::mergeSort(r, [](const Docente* a, const Docente* b) {
         const std::string aa = validacion::normalizarClave(a->getApellidos()), ab = validacion::normalizarClave(b->getApellidos());
         if (aa != ab) return aa < ab;
         const std::string na = validacion::normalizarClave(a->getNombre()), nb = validacion::normalizarClave(b->getNombre());
         if (na != nb) return na < nb;
         return a->getCedula() < b->getCedula();      
      });
   else
      ordenamiento::mergeSort(r, [](const Docente* a, const Docente* b) { return a->getCedula() < b->getCedula(); });
   return r;
}
std::vector<const RegistroAsistencia*> InterfazConsola::asistenciasOrdenadas(void) const
{
   std::vector<const RegistroAsistencia*> r;
   for (Nodo<RegistroAsistencia>* n = listaAsistencia.getCabeza(); n; n = n->getSiguiente()) r.push_back(&n->getDocente());
   ordenamiento::mergeSort(r, menorAsistencia);
   return r;
}
std::vector<const NRC*> InterfazConsola::clasesProgramadasEn(const Fecha& fecha, std::vector<int>* asignaciones) const
{
   
   std::vector<std::pair<const NRC*, int>> clases;
   if (fecha.esLaborable())                        
   {
      const int dia = fecha.diaSemana();
      for (Nodo<NRC>* n = listaNRC.getCabeza(); n; n = n->getSiguiente())
      {
         const NRC& c = n->getDocente();
         const int k = c.asignacionEn(fecha);
         if (k == NRC::SIN_ASIGNACION) continue;
         if (k == NRC::ASIGNACION_VIGENTE && (!c.getFranjaHoraria() || !c.tieneDia(dia))) continue;
         if (k >= 0)
         {
            const std::vector<int> dias = c.getDiasHistoricos(k);
            bool tiene = false;
            for (int d : dias) tiene = tiene || d == dia;
            if (!tiene) continue;
         }
         clases.push_back({ &c, k });
      }
   }
   ordenamiento::mergeSort(clases, [this](const std::pair<const NRC*, int>& a, const std::pair<const NRC*, int>& b) {
      const int ha = inicioProgramado(*a.first, a.second), hb = inicioProgramado(*b.first, b.second);
      if (ha != hb) return ha < hb;
      const Docente* da = consultarDocente(cedulaProgramada(*a.first, a.second));
      const Docente* db = consultarDocente(cedulaProgramada(*b.first, b.second));
      const std::string aa = da ? validacion::normalizarClave(da->getApellidos()) : "";
      const std::string ab = db ? validacion::normalizarClave(db->getApellidos()) : "";
      if (aa != ab) return aa < ab;
      const std::string ca = cedulaProgramada(*a.first, a.second), cb = cedulaProgramada(*b.first, b.second);
      if (ca != cb) return ca < cb;
      return a.first->getNrc() < b.first->getNrc();
   });
   std::vector<const NRC*> r;
   if (asignaciones) asignaciones->clear();
   for (const auto& c : clases)
   {
      r.push_back(c.first);
      if (asignaciones) asignaciones->push_back(c.second);
   }
   return r;
}
std::string InterfazConsola::cedulaProgramada(const NRC& n, int asignacion) const
{
   if (asignacion >= 0) return n.getCedulaHistorica(asignacion);
   return n.getDocente() ? n.getDocente()->getCedula() : "";
}
std::string InterfazConsola::docenteProgramado(const NRC& n, int asignacion) const
{
   const std::string cedula = cedulaProgramada(n, asignacion);
   const Docente* d = consultarDocente(cedula);
   return d ? nombreDocente(*d) : "docente no registrado (cédula " + cedula + ")";
}
std::string InterfazConsola::franjaProgramada(const NRC& n, int asignacion) const
{
   if (asignacion >= 0)
      return n.getInicioHistorico(asignacion).toString().substr(0, 5) + "-" + n.getFinHistorico(asignacion).toString().substr(0, 5);
   return n.getFranjaHoraria() ? n.getFranjaHoraria()->toString() : "";
}
int InterfazConsola::inicioProgramado(const NRC& n, int asignacion) const
{
   if (asignacion >= 0) return n.getInicioHistorico(asignacion).aSegundos();
   return n.getFranjaHoraria() ? n.getFranjaHoraria()->getHoraInicio().aSegundos() : 0;
}
std::string InterfazConsola::historialAsignaciones(int codigoNRC) const
{
   
   const NRC* n = consultarNRC(codigoNRC);
   if (!n) return "";
   Fecha hoy; Tiempo ahora;
   capturarAhora(hoy, ahora);
   auto dias = [](const std::vector<int>& v) {
      std::string t;
      for (int d : v) t += (t.empty() ? "" : ", ") + NRC::nombreDia(d).substr(0, (d == 3 || d == 6) ? 4 : 3);
      return t;
   };
   auto detalle = [&](const std::string& docente, const std::string& cedula, const std::string& materia,
                      const std::string& diasTxt, const std::string& franja, const std::string& aula) {
      return "         Docente: " + docente + " (" + cedula + ") · Aula: " + (aula.empty() ? std::string("sin aula") : aula) +
             "\n         Clase:   " + materia + " · " + diasTxt + " " + franja + "\n";
   };
   std::string t;
   int numero = 1;
   for (int k = 0; k < n->getNumeroAsignacionesHistoricas(); ++k, ++numero)
   {
      const std::optional<Fecha> desde = n->getDesdeHistorico(k);
      const Fecha hasta = n->getHastaHistorico(k);
      std::string periodo;
      if (desde && hasta < *desde)
         periodo = "Anulada: iba a empezar el " + desde->toString() + " y se liberó el " + hasta.toString() +
                   " (anulada antes de empezar, no cubre ningún día)";
      else if (desde)
         periodo = desde->toString() + " al " + hasta.toString() + " (cerrado, incluye el último día)";
      else
         periodo = "fecha de inicio desconocida al " + hasta.toString() + " (cerrado, incluye el último día)";
      t += "      Periodo " + std::to_string(numero) + " · " + periodo + "\n" +
           detalle(docenteProgramado(*n, k), n->getCedulaHistorica(k), n->getMateriaHistorica(k),
                   dias(n->getDiasHistoricos(k)), franjaProgramada(*n, k), n->getAulaHistorica(k));
   }
   if (!n->estaDisponible())
   {
      std::string periodo;
      if (!n->getFechaAsignacion()) periodo = "Vigente (fecha de inicio desconocida)";
      else if (hoy < *n->getFechaAsignacion())
         periodo = "Programada desde " + n->getFechaAsignacion()->toString() + " (reservada: aún no se puede marcar)";
      else periodo = "Vigente desde " + n->getFechaAsignacion()->toString();
      t += "      Periodo " + std::to_string(numero) + " · " + periodo + "\n" +
           detalle(docenteProgramado(*n, NRC::ASIGNACION_VIGENTE), n->getDocente()->getCedula(), n->getNombreMateria(),
                   n->diasComoTexto(), franjaProgramada(*n, NRC::ASIGNACION_VIGENTE), n->getAula());
   }
   return t;
}
std::optional<Fecha> InterfazConsola::proximaClaseHabitual(int codigoNRC, const Fecha& desde) const
{
   const NRC* n = consultarNRC(codigoNRC);
   if (!n || !n->getDocente() || n->getDiasClase().empty()) return std::nullopt;
   Fecha f = desde;
   for (int i = 0; i < 400; ++i)
   {
      f = f.siguiente();
      if (!Fecha::anioCubierto(f.getAnio())) return std::nullopt;   
      if (!n->vigenteEn(f)) continue;                              
      if (f.esLaborable() && n->tieneDia(f.diaSemana())) return f;  
   }
   return std::nullopt;
}
void InterfazConsola::buscarClasesPorHorario(const Fecha& fecha, const Tiempo& hora,
                                             std::vector<const NRC*>& programadas,
                                             std::vector<const RegistroAsistencia*>& reales, int* pasos,
                                             std::vector<int>* asignaciones) const
{
   programadas.clear();
   reales.clear();
   if (asignaciones) asignaciones->clear();
   const int clave = hora.aSegundos();
   std::vector<int> asig;
   const std::vector<const NRC*> todas = clasesProgramadasEn(fecha, &asig);
   std::vector<int> inicios;                       
   for (size_t i = 0; i < todas.size(); ++i) inicios.push_back(inicioProgramado(*todas[i], asig[i]));
   const size_t ini = ordenamiento::limiteInferior(inicios, [clave](int h) { return h < clave; }, pasos);
   const size_t fin = ordenamiento::limiteSuperior(inicios, [clave](int h) { return clave < h; }, pasos);
   for (size_t i = ini; i < fin; ++i)
   {
      programadas.push_back(todas[i]);
      if (asignaciones) asignaciones->push_back(asig[i]);
   }
   
   std::vector<const RegistroAsistencia*> delDia;
   for (Nodo<RegistroAsistencia>* n = listaAsistencia.getCabeza(); n; n = n->getSiguiente())
      if (n->getDocente().getFecha() == fecha && n->getDocente().tieneDatosDeHorario()) delDia.push_back(&n->getDocente());
   ordenamiento::mergeSort(delDia, [](const RegistroAsistencia* a, const RegistroAsistencia* b) {
      const int ha = a->getHoraInicioClase()->aSegundos(), hb = b->getHoraInicioClase()->aSegundos();
      if (ha != hb) return ha < hb;
      return a->getCedulaDocente() < b->getCedulaDocente();
   });
   const size_t i2 = ordenamiento::limiteInferior(delDia,
      [clave](const RegistroAsistencia* r) { return r->getHoraInicioClase()->aSegundos() < clave; }, pasos);
   const size_t f2 = ordenamiento::limiteSuperior(delDia,
      [clave](const RegistroAsistencia* r) { return clave < r->getHoraInicioClase()->aSegundos(); }, pasos);
   for (size_t i = i2; i < f2; ++i) reales.push_back(delDia[i]);
}
int InterfazConsola::posicionHash(const std::string& cedula, int capacidad)
{
   
   if (capacidad <= 0) return 0;
   int h = 0;
   for (char c : cedula)
   {
      const int digito = (c >= '0' && c <= '9') ? c - '0' : static_cast<unsigned char>(c) % 10;
      h = (h * 10 + digito) % capacidad;
   }
   return h;
}
void InterfazConsola::construirHash(void) const
{
   const int n = listaDocentes.getTamano();
   const int capacidad = primoDesde(2 * n + 1 < 11 ? 11 : 2 * n + 1);   
   hashCabeza.assign(static_cast<size_t>(capacidad), -1);
   hashSiguiente.clear();
   hashRefs.clear();
   for (Nodo<Docente>* nodo = listaDocentes.getCabeza(); nodo; nodo = nodo->getSiguiente())
   {
      const int pos = posicionHash(nodo->getDocente().getCedula(), capacidad);
      const int i = static_cast<int>(hashRefs.size());
      hashRefs.push_back(&nodo->getDocente());
      hashSiguiente.push_back(hashCabeza[static_cast<size_t>(pos)]);   
      hashCabeza[static_cast<size_t>(pos)] = i;
   }
   hashValido = true;
}
int InterfazConsola::getCapacidadHash(void) const
{
   if (!hashValido) construirHash();
   return static_cast<int>(hashCabeza.size());
}
const Docente* InterfazConsola::buscarDocenteHash(const std::string& cedula, int* comparaciones) const
{
   if (!hashValido) construirHash();
   if (comparaciones) *comparaciones = 0;
   const int pos = posicionHash(cedula, static_cast<int>(hashCabeza.size()));
   for (int i = hashCabeza[static_cast<size_t>(pos)]; i != -1; i = hashSiguiente[static_cast<size_t>(i)])
   {
      if (comparaciones) ++*comparaciones;
      if (hashRefs[static_cast<size_t>(i)]->getCedula() == cedula) return hashRefs[static_cast<size_t>(i)];   
   }
   return nullptr;
}
std::string InterfazConsola::describirHash(void) const
{
   if (!hashValido) construirHash();
   std::ostringstream os;
   os << "Tabla hash por cédula: capacidad " << hashCabeza.size() << ". Docentes: " << hashRefs.size() << ".\n";
   for (size_t p = 0; p < hashCabeza.size(); ++p)
   {
      if (hashCabeza[p] == -1) continue;
      os << "  [" << p << "]";
      for (int i = hashCabeza[p]; i != -1; i = hashSiguiente[static_cast<size_t>(i)])
         os << " -> " << hashRefs[static_cast<size_t>(i)]->getCedula();
      os << "\n";
   }
   return os.str();
}
void InterfazConsola::construirIndiceBPlus(void) const
{
   bpRefs = asistenciasOrdenadas();
   bpEsHoja.clear(); bpClaves.clear(); bpHijos.clear(); bpSiguiente.clear();
   bpRaiz = -1; bpAltura = 0;
   const int n = static_cast<int>(bpRefs.size());
   if (n == 0) { bpValido = true; return; }
   
   const int hojas = (n <= 3) ? 1 : (n + 2) / 3;
   std::vector<int> nivel;
   int pos = 0;
   for (int h = 0; h < hojas; ++h)
   {
      const int cuantas = n / hojas + (h < n % hojas ? 1 : 0);
      std::vector<int> claves;
      for (int k = 0; k < cuantas; ++k) claves.push_back(pos++);
      bpEsHoja.push_back(1);
      bpClaves.push_back(claves);
      bpHijos.push_back({});
      bpSiguiente.push_back(-1);
      if (h > 0) bpSiguiente[static_cast<size_t>(h - 1)] = h;      
      nivel.push_back(h);
   }
   bpAltura = 1;
   
   while (nivel.size() > 1)
   {
      const int m = static_cast<int>(nivel.size());
      const int grupos = (m + 3) / 4;
      std::vector<int> superior;
      int p = 0;
      for (int g = 0; g < grupos; ++g)
      {
         const int cuantos = m / grupos + (g < m % grupos ? 1 : 0);
         std::vector<int> hijos, separadores;
         for (int k = 0; k < cuantos; ++k)
         {
            const int hijo = nivel[static_cast<size_t>(p++)];
            if (k > 0)
            {
               int x = hijo;                                         
               while (!bpEsHoja[static_cast<size_t>(x)]) x = bpHijos[static_cast<size_t>(x)][0];
               separadores.push_back(bpClaves[static_cast<size_t>(x)][0]);
            }
            hijos.push_back(hijo);
         }
         bpEsHoja.push_back(0);
         bpClaves.push_back(separadores);
         bpHijos.push_back(hijos);
         bpSiguiente.push_back(-1);
         superior.push_back(static_cast<int>(bpEsHoja.size()) - 1);
      }
      nivel = superior;
      ++bpAltura;
   }
   bpRaiz = nivel[0];
   bpValido = true;
}
std::vector<const RegistroAsistencia*> InterfazConsola::consultarAsistenciasBPlus(const Fecha& desde, const Fecha& hasta,
                                                                                  const std::string& materia,
                                                                                  std::string* recorrido) const
{
   if (!bpValido) construirIndiceBPlus();
   std::vector<const RegistroAsistencia*> r;
   std::ostringstream rec;
   if (bpRaiz < 0 || hasta < desde)
   {
      if (recorrido) *recorrido = bpRaiz < 0 ? "Árbol vacío: no hay asistencias registradas.\n" : "Rango inválido.\n";
      return r;
   }
   const std::string filtro = validacion::normalizarClave(materia);
   int nodo = bpRaiz, nivel = 0;
   while (!bpEsHoja[static_cast<size_t>(nodo)])
   {
      const std::vector<int>& sep = bpClaves[static_cast<size_t>(nodo)];
      size_t i = 0;
      while (i < sep.size() && bpRefs[static_cast<size_t>(sep[i])]->getFecha() < desde) ++i;
      rec << "Nivel " << nivel << ": " << (nodo == bpRaiz ? "raíz" : "nodo interno") << " -> baja por el hijo " << (i + 1)
          << " de " << bpHijos[static_cast<size_t>(nodo)].size() << "\n";
      nodo = bpHijos[static_cast<size_t>(nodo)][i];
      ++nivel;
   }
   std::string coincidencias;
   for (int h = nodo; h != -1; h = bpSiguiente[static_cast<size_t>(h)])
   {
      rec << "Hoja " << (h + 1) << ":";
      bool terminar = false;
      for (int k : bpClaves[static_cast<size_t>(h)])
      {
         const RegistroAsistencia* a = bpRefs[static_cast<size_t>(k)];
         const auto clave = claveTexto(k, bpRefs.size());
         rec << " " << clave;
         if (a->getFecha() < desde) continue;
         if (hasta < a->getFecha()) { terminar = true; break; }
         if (filtro.empty() || validacion::normalizarClave(a->getMateria()) == filtro)
         {
            r.push_back(a);
            coincidencias += (coincidencias.empty() ? "" : ", ") + clave;
         }
      }
      rec << "\n";
      if (terminar) break;
   }
   rec << "Coincidencias: " << (coincidencias.empty() ? "ninguna" : coincidencias) << "\n";
   if (recorrido) *recorrido = rec.str();
   return r;
}
std::string InterfazConsola::describirArbolBPlus(void) const
{
   
   if (!bpValido) construirIndiceBPlus();
   if (bpRaiz < 0) return "  El árbol B+ está vacío: aún no hay asistencias registradas.\n";
   const size_t total = bpRefs.size();
   const size_t cifras = std::to_string(total).size() < 2 ? 2 : std::to_string(total).size();
   auto clave = [&](int pos) { return claveTexto(pos, total); };
   auto listaClaves = [&](int nodo, const char* separador) {
      std::string r;
      const auto& c = bpClaves[static_cast<size_t>(nodo)];
      for (size_t i = 0; i < c.size(); ++i) r += (i ? separador : "") + clave(c[i]);
      return r;
   };
   int internos = 0;
   for (char e : bpEsHoja) internos += e ? 0 : 1;
   std::ostringstream os;
   os << "  Árbol B+ de orden 4 (estructura real del índice de asistencias)\n"
      << "  Registros: " << total << " · Altura: " << bpAltura << " · Hojas: " << getNumeroHojasBPlus()
      << " · Nodos internos: " << internos << "\n"
      << "  Cada separador es la primera clave del hijo derecho.\n\n";
   const int hojas = getNumeroHojasBPlus();
   const int ancho = anchoActual();
   const int caja = static_cast<int>(3 * (cifras + 1)) + 6;
   const int paso = caja + 3;
   const bool compacto = hojas > (ancho + 2) / paso;
   const int anchoCaja = compacto ? std::max(7, static_cast<int>(cifras) + 3) : caja;
   const int distancia = anchoCaja + 3;
   const int capacidad = (ancho + 2) / distancia;
   auto centrar = [](const std::string& valor, int espacio) {
      const int libre = espacio - static_cast<int>(validacion::contarCaracteres(valor));
      if (libre <= 0) return valor;
      return std::string(libre / 2, ' ') + valor + std::string(libre - libre / 2, ' ');
   };
   auto nombre = [&](int n) {
      if (n == bpRaiz) return std::string("Raíz");
      return (bpEsHoja[n] ? (compacto ? "H" : "Hoja ") : (compacto ? "I" : "Interno ")) +
             std::to_string(n < hojas ? n + 1 : n - hojas + 1);
   };
   auto dibujar = [&](int raiz, bool porGrupo) {
      std::vector<std::vector<int>> filas = {{raiz}};
      while (!bpEsHoja[filas.back().front()])
      {
         std::vector<int> hijos;
         for (int n : filas.back())
            hijos.insert(hijos.end(), bpHijos[n].begin(), bpHijos[n].end());
         filas.push_back(hijos);
         if (porGrupo) break;
      }
      std::vector<std::vector<int>> centros(filas.size());
      const int anchoDibujo = static_cast<int>(filas.back().size()) * distancia - 3;
      const int margen = (ancho - anchoDibujo) / 2;
      for (size_t j = 0; j < filas.back().size(); ++j)
         centros.back().push_back(margen + anchoCaja / 2 + static_cast<int>(j) * distancia);
      for (size_t i = filas.size() - 1; i > 0; --i)
      {
         size_t k = 0;
         for (int n : filas[i-1])
         {
            const size_t primero = k;
            k += bpHijos[n].size();
            centros[i-1].push_back((centros[i][primero] + centros[i][k-1]) / 2);
         }
      }
      std::string borde;
      for (int j=0; j<anchoCaja-2; ++j) borde += "─";
      for (size_t i = 0; i < filas.size(); ++i)
      {
         const auto& nodos = filas[i];
         int renglones = 1;
         if (compacto)
            for (int n : nodos) renglones = std::max(renglones, static_cast<int>(bpClaves[n].size()));
         for (int linea = 0; linea <= renglones + 2; ++linea)
         {
            int cursor = 0;
            for (size_t j = 0; j < nodos.size(); ++j)
            {
               const int n = nodos[j];
               const int izquierda = centros[i][j] - anchoCaja / 2;
               const bool enlace = j && linea == 2 && bpEsHoja[n] && bpSiguiente[nodos[j-1]] == n;
               os << (enlace ? "──▶" : std::string(izquierda - cursor, ' '));
               if (linea == 0) os << "╭" << borde << "╮";
               else if (linea == renglones + 2) os << "╰" << borde << "╯";
               else
               {
                  std::string valor;
                  if (linea == 1) valor = nombre(n);
                  else if (!compacto) valor = listaClaves(n, " ");
                  else if (static_cast<size_t>(linea-2) < bpClaves[n].size())
                     valor = clave(bpClaves[n][linea-2]);
                  os << "│" << centrar(valor, anchoCaja - 2) << "│";
               }
               cursor = izquierda + anchoCaja;
            }
            os << "\n";
         }
         if (i + 1 == filas.size()) break;
         std::vector<std::string> ramas(ancho, " ");
         size_t k = 0;
         for (size_t j = 0; j < nodos.size(); ++j)
         {
            const auto& hijos = bpHijos[nodos[j]];
            const int inicio = centros[i+1][k], fin = centros[i+1][k+hijos.size()-1];
            for (int x = inicio; x <= fin; ++x) ramas[x] = "─";
            for (size_t h = 0; h < hijos.size(); ++h) ramas[centros[i+1][k++]] = "┬";
            ramas[inicio] = "╭";
            ramas[fin] = "╮";
            auto& unionPadre = ramas[centros[i][j]];
            unionPadre = unionPadre == "┬" ? "┼" : "┴";
         }
         for (int x = 0; x <= centros[i+1].back(); ++x) os << ramas[x];
         os << "\n";
      }
   };
   if (compacto) os << "  H = hoja, I = nodo interno.\n";
   if (hojas <= capacidad)
      dibujar(bpRaiz, false);
   else
   {
      os << "  Vista por ramas. Cada bloque muestra un padre y sus hijos.\n";
      std::vector<int> nivel = {bpRaiz};
      while (!nivel.empty())
      {
         std::vector<int> siguiente;
         for (int n : nivel)
         {
            dibujar(n, true);
            os << "\n";
            for (int h : bpHijos[n]) if (!bpEsHoja[h]) siguiente.push_back(h);
         }
         nivel.swap(siguiente);
      }
   }
   auto nombreHoja = [](int nodo) { return "Hoja " + std::to_string(nodo + 1); };
   os << "\n  Enlaces entre hojas: ";
   int h = bpRaiz;
   while (!bpEsHoja[static_cast<size_t>(h)]) h = bpHijos[static_cast<size_t>(h)][0];
   for (; h != -1; h = bpSiguiente[static_cast<size_t>(h)]) os << nombreHoja(h) << " -> ";
   os << "fin\n\n  Detalle de claves:\n";
   for (size_t i = 0; i < total; ++i)
   {
      const RegistroAsistencia* r = bpRefs[i];
      os << "   " << clave(static_cast<int>(i)) << "  " << r->getFecha() << "  " << r->getCedulaDocente()
         << "  NRC " << r->getCodigoNRC() << "  " << r->getMateria() << "\n";
   }
   return os.str();
}
bool InterfazConsola::verificarArbolBPlus(std::string* motivoFallo) const
{
   if (!bpValido) construirIndiceBPlus();
   auto falla = [&](const std::string& m) { if (motivoFallo) *motivoFallo = m; return false; };
   if (bpRaiz < 0) return bpRefs.empty() ? true : falla("raíz ausente con datos");
   int profundidadHojas = -1;
   std::vector<int> pila = { bpRaiz }, prof = { 0 };
   while (!pila.empty())
   {
      const int nodo = pila.back(); pila.pop_back();
      const int p = prof.back(); prof.pop_back();
      const auto& c = bpClaves[static_cast<size_t>(nodo)];
      if (bpEsHoja[static_cast<size_t>(nodo)])
      {
         if (c.size() > 3) return falla("hoja con mas de 3 claves");
         if (nodo != bpRaiz && c.size() < 2) return falla("hoja con menos de 2 claves");
         if (nodo == bpRaiz && c.empty()) return falla("raíz hoja vacía");
         if (profundidadHojas == -1) profundidadHojas = p;
         else if (profundidadHojas != p) return falla("hojas a distinta profundidad");
         continue;
      }
      const auto& h = bpHijos[static_cast<size_t>(nodo)];
      if (h.size() < 2 || h.size() > 4) return falla("nodo interno con " + std::to_string(h.size()) + " hijos");
      if (c.size() + 1 != h.size()) return falla("separadores inconsistentes");
      for (size_t i = 1; i < h.size(); ++i)
      {
         int x = h[i];
         while (!bpEsHoja[static_cast<size_t>(x)]) x = bpHijos[static_cast<size_t>(x)][0];
         if (bpClaves[static_cast<size_t>(x)][0] != c[i - 1]) return falla("separador distinto de la primera clave del hijo");
      }
      for (int x : h) { pila.push_back(x); prof.push_back(p + 1); }
   }
   int h = bpRaiz;
   while (!bpEsHoja[static_cast<size_t>(h)]) h = bpHijos[static_cast<size_t>(h)][0];
   int esperado = 0;
   for (; h != -1; h = bpSiguiente[static_cast<size_t>(h)])
      for (int k : bpClaves[static_cast<size_t>(h)])
         if (k != esperado++) return falla("hojas enlazadas fuera de orden");
   if (esperado != static_cast<int>(bpRefs.size())) return falla("faltan claves en las hojas");
   return true;
}
int InterfazConsola::getAlturaBPlus(void) const
{
   if (!bpValido) construirIndiceBPlus();
   return bpAltura;
}
int InterfazConsola::getNumeroHojasBPlus(void) const
{
   if (!bpValido) construirIndiceBPlus();
   int c = 0;
   for (char e : bpEsHoja) c += e ? 1 : 0;
   return c;
}
