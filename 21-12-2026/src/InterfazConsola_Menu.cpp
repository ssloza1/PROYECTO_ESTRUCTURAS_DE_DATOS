#include "InterfazConsola.h"
#include "Consola.h"
#include "MapaRutas.h"
#include "Validaciones.h"
#include <algorithm>
#include <iomanip>
#include <sstream>
namespace
{
   enum ComandoNavegacion { GuardarYSalir };
   const char* LINEA = "------------------------------------------------------------------";
   const char* AVISO_VOLVER = "0 o cancelar: volver. Salir: guardar y cerrar.";
   std::string minusculas(std::string s)
   {
      for (char& c : s)
         if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
      return s;
   }
   size_t visibles(const std::string& s) { return validacion::contarCaracteres(s); }
   std::string rellenar(const std::string& s, size_t ancho)
   {
      const size_t v = visibles(s);
      return s + std::string(ancho > v ? ancho - v : 0, ' ');
   }
   
   
   std::string prefijoVisible(const std::string& s, size_t n)
   {
      size_t i = 0, cuenta = 0;
      while (i < s.size() && cuenta < n)
      {
         ++i;
         while (i < s.size() && (static_cast<unsigned char>(s[i]) & 0xC0) == 0x80) ++i;
         ++cuenta;
      }
      return s.substr(0, i);
   }
   std::vector<std::string> partirEnRenglones(const std::string& texto, size_t ancho)
   {
      if (ancho < 1) ancho = 1;
      std::vector<std::string> r;
      std::string actual;
      for (std::string p : validacion::dividirPalabras(texto))
      {
         while (visibles(p) > ancho)
         {
            if (!actual.empty()) { r.push_back(actual); actual.clear(); }
            const std::string trozo = prefijoVisible(p, ancho);
            r.push_back(trozo);
            p = p.substr(trozo.size());
         }
         if (p.empty()) continue;
         if (!actual.empty() && visibles(actual) + 1 + visibles(p) > ancho)
         {
            r.push_back(actual);
            actual.clear();
         }
         actual += (actual.empty() ? "" : " ") + p;
      }
      if (!actual.empty() || r.empty()) r.push_back(actual);
      return r;
   }
   
   void imprimirAjustado(std::ostream& out, const std::string& linea, int anchoTerminal)
   {
      const size_t salto = linea.find('\n');
      if (salto != std::string::npos)
      {
         imprimirAjustado(out, linea.substr(0, salto), anchoTerminal);
         if (salto + 1 < linea.size()) imprimirAjustado(out, linea.substr(salto + 1), anchoTerminal);
         return;
      }
      const size_t ancho = static_cast<size_t>(anchoTerminal > 20 ? anchoTerminal : 20);
      if (visibles(linea) <= ancho) { out << linea << "\n"; return; }
      size_t sangria = 0;
      while (sangria < linea.size() && linea[sangria] == ' ') ++sangria;
      const std::string inicio(sangria, ' '), siguiente(sangria + 4, ' ');
      const auto primero = partirEnRenglones(linea.substr(sangria), ancho - sangria);
      out << inicio << primero[0] << "\n";
      std::string resto;
      for (size_t i = 1; i < primero.size(); ++i) resto += (resto.empty() ? "" : " ") + primero[i];
      if (resto.empty()) return;
      for (const auto& r : partirEnRenglones(resto, ancho - siguiente.size())) out << siguiente << r << "\n";
   }
   void imprimirAsignacion(std::ostream& out, int ancho, const NRC& curso,
                           const std::string& estado, bool incluirDocente)
   {
      imprimirAjustado(out, "  NRC " + std::to_string(curso.getNrc()) + " · " + curso.getNombreMateria(), ancho);
      std::string detalle = estado;
      if (incluirDocente && curso.getDocente())
         detalle += " · " + curso.getDocente()->getNombre() + " " + curso.getDocente()->getApellidos();
      imprimirAjustado(out, "    " + detalle, ancho);
      if (curso.estaDisponible()) return;
      const auto* f = curso.getFranjaHoraria();
      const std::string horario = f ? f->toString() + (f->getActivo() ? "" : " (inactiva)") : "-";
      imprimirAjustado(out, "    " + curso.diasComoTexto() + " · " + horario + " · " +
                       (curso.getAula().empty() ? "Sin aula" : curso.getAula()), ancho);
   }
   
   void imprimirTabla(std::ostream& out, int anchoTerminal, const std::vector<std::string>& titulos,
                      const std::vector<std::vector<std::string>>& filas, const std::string& sangria = "  ")
   {
      if (titulos.size() == 8 && titulos[0] == "Fecha" && anchoTerminal >= 68 && anchoTerminal < 120)
      {
         out << "  Fecha       Cédula      NRC    Entrada   Salida    Estado\n";
         for (const auto& f : filas)
         {
            out << "  " << rellenar(f[0],12) << rellenar(f[1],12) << rellenar(f[3],7)
                << rellenar(f[5],10) << rellenar(f[6],10) << f[7] << "\n";
            imprimirAjustado(out, "    " + f[2] + " · " + f[4], anchoTerminal);
         }
         return;
      }
      if (anchoTerminal >= 80 && anchoTerminal < 110 && titulos.size() == 9 && titulos.front() == "Franja")
      {
         out << "  " << rellenar("Franja",13) << rellenar("Cédula",12) << rellenar("NRC",7)
             << rellenar("Entrada",10) << rellenar("Salida",10) << "Situación\n";
         for (const auto& f : filas)
         {
            out << "  " << std::string(66, '-') << "\n"
                << "  " << rellenar(f[0],13) << rellenar(f[1],12) << rellenar(f[3],7)
                << rellenar(f[6],10) << rellenar(f[7],10) << f[8] << "\n";
            imprimirAjustado(out, "    " + f[2] + " · " + f[4] + " · Aula: " + f[5], anchoTerminal);
         }
         return;
      }
      std::vector<size_t> anchos(titulos.size(), 0);
      for (size_t c = 0; c < titulos.size(); ++c) anchos[c] = visibles(titulos[c]);
      for (const auto& f : filas)
         for (size_t c = 0; c < titulos.size() && c < f.size(); ++c) anchos[c] = std::max(anchos[c], visibles(f[c]));
      size_t total = visibles(sangria);
      for (size_t c = 0; c < anchos.size(); ++c) total += anchos[c] + (c ? 2 : 0);
      const size_t limite = static_cast<size_t>(anchoTerminal);
      const size_t espacio = total > limite ? 1 : 2;
      if (espacio == 1) total -= anchos.size() - 1;
      while (total > limite)
      {
         size_t mayor = anchos.size();
         for (size_t c = 0; c < anchos.size(); ++c)
         {
            const auto& t = titulos[c];
            if (t != "Docente" && t != "Materia" && t != "Nombres" && t != "Apellidos"
                && t != "Correo" && t != "Días" && t != "Estado" && t != "Aula" && t != "Situación") continue;
            if (anchos[c] > visibles(t) && (mayor == anchos.size() || anchos[c] > anchos[mayor])) mayor = c;
         }
         if (mayor == anchos.size()) break;
         --anchos[mayor];
         --total;
      }
      if (total <= limite)
      {
         auto imprimirFila = [&](const std::vector<std::string>& fila) {
            std::vector<std::vector<std::string>> celdas;
            size_t alto = 1;
            for (size_t c = 0; c < anchos.size(); ++c)
            {
               celdas.push_back(partirEnRenglones(c < fila.size() ? fila[c] : "", anchos[c]));
               alto = std::max(alto, celdas.back().size());
            }
            for (size_t i = 0; i < alto; ++i)
            {
               out << sangria;
               for (size_t c = 0; c < anchos.size(); ++c)
               {
                  const std::string v = i < celdas[c].size() ? celdas[c][i] : "";
                  out << (c + 1 == anchos.size() ? v : rellenar(v, anchos[c] + espacio));
               }
               out << "\n";
            }
         };
         imprimirFila(titulos);
         out << sangria << std::string(total - visibles(sangria), '-') << "\n";
         for (const auto& fila : filas) imprimirFila(fila);
         return;
      }
      size_t anchoEtiqueta = 0;
      for (const auto& t : titulos) anchoEtiqueta = std::max(anchoEtiqueta, visibles(t));
      anchoEtiqueta = std::max(anchoEtiqueta, visibles(std::string("(sigue)")));
      const size_t prefijo = visibles(sangria) + 2 + anchoEtiqueta + 3;
      const size_t anchoValor = anchoTerminal > static_cast<int>(prefijo) + 10 ? anchoTerminal - prefijo : 10;
      for (size_t i = 0; i < filas.size(); ++i)
      {
         out << sangria << "[" << (i + 1) << "]\n";
         for (size_t c = 0; c < titulos.size(); ++c)
         {
            const std::string v = c < filas[i].size() ? filas[i][c] : "";
            const auto renglones = partirEnRenglones(v, anchoValor);
            for (size_t k = 0; k < renglones.size(); ++k)
               out << sangria << "  " << rellenar(k == 0 ? titulos[c] : "(sigue)", anchoEtiqueta) << " : "
                   << renglones[k] << "\n";
         }
      }
   }
}
int InterfazConsola::anchoActual(void) const
{
   
   if (anchoConsola > 0) return anchoConsola;
   return (&out == &std::cout) ? consola::anchoTerminal() : 120;
}
std::string InterfazConsola::leerLinea(const std::string& indicacion, size_t maxCaracteres, int tipoCampo, bool ceroEsDato)
{
   out << indicacion << std::flush;
   std::string linea;
   if (!consola::leerLinea(in, out, linea, maxCaracteres, tipoCampo)) throw EntradaFinalizada{};
   linea = validacion::normalizarEspacios(linea);
   if (minusculas(linea) == "salir") throw GuardarYSalir;
   if (minusculas(linea) == "cancelar") throw OperacionCancelada{};
   
   if (!ceroEsDato && linea == "0") throw OperacionCancelada{};
   return linea;
}
std::string InterfazConsola::leerTextoValido(const std::string& indicacion,
                                             const std::function<bool(const std::string&)>& valido,
                                             const std::string& mensajeError, bool permitirVacio,
                                             size_t maxCaracteres, int tipoCampo)
{
   for (;;)
   {
      const std::string t = leerLinea(indicacion, maxCaracteres, tipoCampo);
      if (t.empty() && permitirVacio) return t;
      if (!t.empty() && valido(t)) return t;
      out << "  " << (t.empty() ? "Complete este campo para continuar." : mensajeError) << "\n";
   }
}
int InterfazConsola::leerEntero(const std::string& indicacion, int minimo, int maximo)
{
   for (;;)
   {
      const std::string t = leerLinea(indicacion, 0, consola::CAMPO_DIGITOS, minimo <= 0);
      auto v = validacion::aEntero(t);
      if (v && *v >= minimo && *v <= maximo && t == std::to_string(*v)) return static_cast<int>(*v);
      out << "  Ingrese un número entre " << minimo << " y " << maximo << ", sin ceros a la izquierda.\n";
   }
}
int InterfazConsola::leerOpcion(const std::string& indicacion, int maximo)
{
   for (;;)
   {
      
      const std::string t = leerLinea(indicacion, 1, consola::CAMPO_DIGITOS, true);
      if (t == "9") throw GuardarYSalir;
      if (validacion::esOpcionMenu(t, maximo)) return t[0] - '0';
      out << "  Opción incorrecta. Escriba un solo número del 0 al " << maximo << " o 9 para salir.\n";
   }
}
int InterfazConsola::leerCodigoNRC(const std::string& indicacion)
{
   for (;;)
   {
      const std::string t = leerLinea(indicacion, 5, consola::CAMPO_DIGITOS);
      if (validacion::esCodigoNRC(t)) return std::stoi(t);
      out << "  " << (t.empty() ? "Complete este campo para continuar."
          : "NRC incorrecto. Escriba los 5 dígitos del código (por ejemplo, 32500).") << "\n";
   }
}
bool InterfazConsola::leerSiNo(const std::string& indicacion)
{
   for (;;)
   {
      const std::string t = minusculas(leerLinea(indicacion + " (s/n, 0 para volver): ", 8));
      if (t == "s" || t == "si" || t == "sí") return true;
      if (t == "n" || t == "no") return false;
      out << "  Escriba s para confirmar, n para no hacerlo o 0 para volver.\n";
   }
}
std::string InterfazConsola::leerCedula(const std::string& indicacion)
{
   return leerTextoValido(indicacion, validacion::esCedulaEcuatoriana,
                          "Cédula incorrecta. Revise los 10 dígitos e intente de nuevo.",
                          false, 10, consola::CAMPO_DIGITOS);
}
std::string InterfazConsola::leerTelefono(const std::string& indicacion, bool permitirVacio)
{
   return leerTextoValido(indicacion, validacion::esTelefono,
                          "Teléfono incorrecto. Use 9 dígitos para un fijo (empieza en 0) o 10 para un celular (empieza en 09).",
                          permitirVacio, 10, consola::CAMPO_DIGITOS);
}
std::string InterfazConsola::leerCarnet(const std::string& actual, const std::string* cedulaExcluida)
{
   
   const bool actualizando = (cedulaExcluida != nullptr);
   const std::string indicacion = actualizando
      ? ("  Carné [" + (actual.empty() ? std::string("Sin asignar") : actual) + "] (Enter conserva): " + validacion::PREFIJO_CARNET)
      : ("Carné: " + validacion::PREFIJO_CARNET);
   for (;;)
   {
      const std::string t = leerLinea(indicacion, 4, consola::CAMPO_DIGITOS);
      if (t.empty() && actualizando) return actual;
      if (!validacion::esSufijoCarnet(t))
      {
         out << "  " << (t.empty() ? "Complete este campo para continuar."
             : "Escriba los 4 dígitos que siguen a L0040 (por ejemplo, 1245).") << "\n";
         continue;
      }
      const std::string carnet = validacion::PREFIJO_CARNET + t;
      bool duplicado = false;
      for (Nodo<Docente>* n = listaDocentes.getCabeza(); n; n = n->getSiguiente())
      {
         const Docente& o = n->getDocente();
         if (cedulaExcluida && o.getCedula() == *cedulaExcluida) continue;
         if (o.getIdCarnet() == carnet)
         {
            out << "  El carné " << carnet << " ya pertenece al docente " << o.getCedula() << ". Escriba otro.\n";
            duplicado = true;
            break;
         }
      }
      if (!duplicado) return carnet;
   }
}
std::vector<int> InterfazConsola::leerDias(void)
{
   out << "  Días de clase: 1. Lunes  2. Martes  3. Miércoles  4. Jueves  5. Viernes\n";
   for (;;)
   {
      const std::string t = leerLinea("  Elija los días separados por comas (ej. 1,3,5): ", 20, consola::CAMPO_DIAS);
      std::vector<int> dias;
      bool correcto = !t.empty();
      std::string token;
      std::istringstream ss(t);
      while (correcto && std::getline(ss, token, ','))
      {
         const std::string limpio = validacion::normalizarEspacios(token);
         if (limpio.size() != 1 || limpio[0] < '1' || limpio[0] > '9') correcto = false;
         else dias.push_back(limpio[0] - '0');
      }
      if (!correcto) { out << "  Escriba números del 1 al 5 separados por comas. Ejemplo: 1,3,5.\n"; continue; }
      const std::string m = NRC::motivoDiasInvalidos(dias);
      if (m.empty()) return dias;
      out << "  " << m << ".\n";
   }
}
void InterfazConsola::imprimirResultado(const Resultado& r)
{
   imprimirAjustado(out, "  " + r.mensaje, anchoActual());
}
int InterfazConsola::submenu(const std::string& titulo, const std::vector<std::string>& opciones)
{
   out << "\n" << LINEA << "\n   " << titulo << "\n" << LINEA << "\n";
   for (size_t i = 0; i < opciones.size(); ++i)
      out << "   " << (i + 1) << ". " << opciones[i] << "\n";
   out << "   0. Volver\n   9. Guardar y salir del sistema\n";
   return leerOpcion("Seleccione una opción: ", static_cast<int>(opciones.size()));
}
void InterfazConsola::mostrarMenu(void)
{
   Fecha f; Tiempo t;
   capturarAhora(f, t);
   const std::string noLab = f.motivoNoLaborable();
   out << "\n" << LINEA << "\n"
       << "   Asistencia docente\n"
       << "   Fecha y hora: " << f << " " << t << " (" << NRC::nombreDia(f.diaSemana()) << ")\n";
   if (!noLab.empty()) out << "   Aviso: " << noLab << "\n";
   out << LINEA << "\n"
       << "   1. Docentes, NRC y horarios\n"
       << "   2. Registrar entrada o salida\n"
       << "   3. Listados\n"
       << "   4. Consultas y rutas\n"
       << "   0. Guardar y salir\n"
       << LINEA << "\n";
}
void InterfazConsola::ejecutar(void)
{
   for (const auto& a : advertenciasCarga) imprimirAjustado(out, "  Aviso: " + a, anchoActual());
   if (archivoProtegido)
   {
      imprimirAjustado(out, "  [AVISO] " + std::to_string(lineasConProblema) + " línea(s) de " + rutaDatos +
                       " no se pudieron leer tal como están. Para no perder esa información, ese archivo no se modificará.", anchoActual());
      imprimirAjustado(out, "  Los cambios de esta sesión se guardarán en " + rutaGuardado +
                       ". Revise y corrija el original antes de volver a usarlo.", anchoActual());
   }
   else if (!advertenciasCarga.empty()) out << "  Se omitieron o corrigieron datos al cargar " << rutaDatos << ".\n";
   for (;;)
   {
      try
      {
         mostrarMenu();
         const int op = leerOpcion("Seleccione una opción: ", 4);
         if (op == 0) throw GuardarYSalir;
         for (;;)
         {
            int sub = 0;
            try
            {
               if (op == 1)
               {
                  sub = submenu("Docentes, NRC y horarios", { "Registrar docente", "Actualizar datos del docente",
                     "Eliminar o desactivar docente", "Generar NRC", "Asignar un NRC a un docente", "Liberar NRC",
                     "Administrar franjas horarias" });
                  switch (sub)
                  {
                  case 1: solicitarRegistroDocente(); break;
                  case 2: solicitarActualizarDocente(); break;
                  case 3: solicitarEliminacionDocente(); break;
                  case 4: solicitarRegistroNRC(); break;
                  case 5: solicitarAsignacionNRC(); break;
                  case 6: solicitarLiberacionNRC(); break;
                  case 7: solicitarRegistroFranjaHoraria(); break;
                  default: break;
                  }
               }
               else if (op == 2)
               {
                  sub = submenu("Asistencia", { "Registrar entrada", "Registrar salida" });
                  if (sub == 1) solicitarIngreso();
                  else if (sub == 2) solicitarSalida();
               }
               else if (op == 3)
               {
                  sub = submenu("Listados", { "Todos los docentes",
                     "Docentes por apellido", "Docentes por cédula",
                     "NRC disponibles y ocupados", "Ver tabla hash de docentes" });
                  if (sub == 1) flujoListados(false);
                  else if (sub == 2) flujoDocentesOrdenados(true);
                  else if (sub == 3) flujoDocentesOrdenados(false);
                  else if (sub == 4) flujoListados(true);
                  else if (sub == 5) out << describirHash();
               }
               else
               {
                  sub = submenu("Consultas y rutas", { "Docente y horario semanal por cédula",
                     "Clases y asistencia por fecha", "Feriados nacionales entre dos fechas",
                     "Clases por fecha y hora de inicio",
                     "Asistencias por materia y fechas (árbol B+)", "Ver estructura del árbol B+",
                     "Mapa y ruta más corta entre dos lugares", "Próxima clase de un NRC" });
                  switch (sub)
                  {
                  case 1: solicitarConsultaDocente(); break;
                  case 2:
                  {
                     out << "  " << AVISO_VOLVER << "\n";
                     const Fecha f = leerFecha("  Fecha de consulta (dd/mm/aaaa) (Enter = hoy): ");
                     consultarAsistenciaPorFecha(f);
                     break;
                  }
                  case 3: flujoFeriados(); break;
                  case 4: flujoBusquedaBinaria(); break;
                  case 5: flujoArbolBPlus(false); break;
                  case 6: flujoArbolBPlus(true); break;
                  case 7: flujoRutas(); break;
                  case 8: flujoProximaClase(); break;
                  default: break;
                  }
               }
            }
            catch (const OperacionCancelada&)
            {
               out << "  Operación cancelada. No se guardaron cambios de esta operación.\n";
               continue;
            }
            if (sub == 0) break;
         }
      }
      catch (const OperacionCancelada&)
      {
         out << "  Operación cancelada. No se guardaron cambios de esta operación.\n";
      }
      catch (ComandoNavegacion)
      {
         std::string err;
         if (guardarDatos(&err))
         {
            out << "\n";
            imprimirAjustado(out, "  Datos guardados en " + rutaGuardado + ". Hasta luego.", anchoActual());
            if (archivoProtegido) out << "  El archivo original " << rutaDatos << " quedó sin cambios.\n";
         }
         else out << "  No se pudo guardar " << rutaGuardado << ": " << err << "\n";
         return;
      }
      catch (const EntradaFinalizada&)
      {
         std::string err;
         if (!guardarDatos(&err)) out << "\n  No se pudo guardar: " << err << "\n";
         out << "\n  Fin de la entrada.\n";
         return;
      }
   }
}
Fecha InterfazConsola::leerFecha(const std::string& indicacion, bool permitirHoy)
{
   const std::string t = leerTextoValido(indicacion,
      [](const std::string& s) { return Fecha::desdeTexto(s).has_value(); },
      "Fecha incorrecta. Use dd/mm/aaaa y un año entre 1900 y 9999.", permitirHoy, 10);
   if (t.empty())
   {
      Fecha f; Tiempo h;
      capturarAhora(f, h);
      return f;
   }
   return *Fecha::desdeTexto(t);
}
void InterfazConsola::mostrarCargaSemanal(const Docente& d)
{
   out << "  Franjas por día:";
   for (int dia = 1; dia <= 5; ++dia)
      out << "  " << NRC::nombreDia(dia).substr(0, (dia == 3 || dia == 6) ? 4 : 3) << ": " << franjasDelDocenteEnDia(d.getCedula(), dia);
   out << "  (máximo 3 por día)\n";
}
std::string InterfazConsola::estadoAsignacionTexto(const NRC& n) const
{
   if (n.estaDisponible()) return "Disponible";
   if (!n.getFechaAsignacion()) return "Vigente (inicio desconocido)";
   Fecha hoy; Tiempo ahora;
   capturarAhora(hoy, ahora);
   if (hoy < *n.getFechaAsignacion()) return "Programada desde " + n.getFechaAsignacion()->toString();
   return "Vigente desde " + n.getFechaAsignacion()->toString();
}
void InterfazConsola::mostrarDocenteYNRC(const Docente& d)
{
   
   auto dato = [](const std::string& v, const char* vacio) { return v.empty() ? std::string(vacio) : v; };
   out << LINEA << "\n"
       << "  Docente  : " << d.getNombre() << " " << d.getApellidos() << "\n"
       << "  Cédula   : " << d.getCedula() << "\n"
       << "  Carné    : " << dato(d.getIdCarnet(), "Sin asignar") << "\n"
       << "  Correo   : " << d.getEmail() << "\n"
       << "  Teléfono : " << dato(d.getTelefono(), "Sin dato") << "\n"
       << "  Dirección: " << dato(d.getDireccion(), "Sin dato") << "\n"
       << "  Estado   : " << (d.getActivo() ? "ACTIVO" : "INACTIVO") << "\n";
   const auto lista = nrcDeDocente(d.getCedula());
   if (lista.empty()) { out << "  El docente aún no tiene NRC asignados.\n"; return; }
   out << "  NRC asignados:\n";
   for (const NRC* n : lista)
      imprimirAsignacion(out, anchoActual(), *n, estadoAsignacionTexto(*n), false);
   mostrarCargaSemanal(d);
}
void InterfazConsola::mostrarFichaResumida(const Docente& d)
{
   
   out << LINEA << "\n"
       << "  Docente : " << d.getNombre() << " " << d.getApellidos() << "\n"
       << "  Cédula  : " << d.getCedula() << "\n"
       << "  Correo  : " << d.getEmail() << "\n"
       << "  Estado  : " << (d.getActivo() ? "ACTIVO" : "INACTIVO") << "\n";
   const auto lista = nrcDeDocente(d.getCedula());
   if (lista.empty()) { out << "\n  El docente aún no tiene NRC asignados.\n"; return; }
   out << "\n  NRC asignados:\n";
   for (const NRC* n : lista)
      imprimirAsignacion(out, anchoActual(), *n, estadoAsignacionTexto(*n), false);
}
void InterfazConsola::flujoRegistroDocente(const std::string& cedulaPrevia)
{
   
   out << "\n========== REGISTRAR DOCENTE ==========\n"
       << "  " << AVISO_VOLVER << "\n\n"
       << "DATOS PERSONALES\n";
   std::string cedula = cedulaPrevia;
   if (cedula.empty())
   {
      for (;;)
      {
         cedula = leerCedula("Cédula: ");
         if (!consultarDocente(cedula)) break;
         out << "  Ya se registró un docente con la cédula " << cedula << ". Revise el número.\n";
      }
   }
   else out << "Cédula: " << cedula << "\n";
   const std::string errorNombre = "Use solo letras (se admiten tildes y ñ) y al menos dos por palabra.";
   const std::string nombre = leerTextoValido("Nombres: ", validacion::esNombrePropio, errorNombre, false, 50,
                                              consola::CAMPO_NOMBRE);
   const std::string apellidos = leerTextoValido("Apellidos: ", validacion::esNombrePropio, errorNombre, false, 50,
                                                 consola::CAMPO_NOMBRE);
   const std::string direccion = leerTextoValido("Dirección: ", validacion::esDireccion,
                                                 "Escriba una dirección de 3 a 120 caracteres.", false, 120);
   const std::string telefono = leerTelefono("Teléfono: ");
   out << "\nDATOS INSTITUCIONALES\n";
   const std::string carnet = leerCarnet();
   const std::string correo = correoPropuesto(nombre, apellidos);
   out << "Correo: " << correo << " (generado automáticamente)\n"
       << "Estado: ACTIVO\n\n"
       << "  Se registrará a " << validacion::normalizarNombrePropio(nombre) << " "
       << validacion::normalizarNombrePropio(apellidos) << ".\n";
   if (!leerSiNo("¿Confirmar registro?"))
   {
      out << "  Registro cancelado: no se guardó ningún dato.\n";
      return;
   }
   imprimirResultado(registrarDocente(cedula, nombre, apellidos, direccion, telefono, carnet));
}
void InterfazConsola::solicitarRegistroDocente(void) { flujoRegistroDocente(""); }
void InterfazConsola::solicitarConsultaDocente(void)
{
   out << "  " << AVISO_VOLVER << "\n";
   const std::string cedula = leerCedula("  Cédula del docente: ");
   int comparaciones = 0;
   const Docente* d = buscarDocenteHash(cedula, &comparaciones);
   out << "  Búsqueda hash: posición " << posicionHash(cedula, getCapacidadHash()) << " de " << getCapacidadHash()
       << ". Comparaciones: " << comparaciones << "\n";
   if (!d) { out << "  No se encontró ningún docente con la cédula " << cedula << ".\n"; return; }
   mostrarDocenteYNRC(*d);
   const auto cursos = nrcDeDocente(cedula);
   if (!cursos.empty())
   {
      out << "\n  Horario semanal por NRC (incluye asignaciones programadas)\n";
      std::vector<std::vector<std::string>> semana;
      for (int id = 1; id <= FranjaHoraria::NUM_FRANJAS_ASIGNABLES; ++id)
      {
         std::vector<std::string> fila(6, "-");
         fila[0] = FranjaHoraria::crearAutorizada(id).toString();
         for (const auto* curso : cursos)
            if (curso->getFranjaHoraria()->getIdFranja() == id)
               for (int dia = 1; dia <= 5; ++dia)
                  if (curso->tieneDia(dia)) fila[dia] = std::to_string(curso->getNrc());
         semana.push_back(fila);
      }
      imprimirTabla(out, anchoActual(), {"Franja", "Lunes", "Martes", "Miércoles", "Jueves", "Viernes"}, semana);
   }
   out << "  Asistencias registradas: " << contarAsistenciasDocente(cedula) << "\n";
}
void InterfazConsola::solicitarActualizarDocente(void)
{
   out << "\n  Actualizar datos del docente · " << AVISO_VOLVER << "\n";
   const std::string cedula = leerCedula("  Cédula del docente a actualizar: ");
   const Docente* d = consultarDocente(cedula);
   if (!d) { out << "  No se encontró ningún docente con la cédula " << cedula << ".\n"; return; }
   mostrarDocenteYNRC(*d);
   out << "  Presione Enter para conservar cada dato. La cédula y el correo no cambian.\n";
   auto campo = [&](const std::string& etiqueta, const std::string& actual,
                    const std::function<bool(const std::string&)>& valido, const std::string& err,
                    size_t maximo, int tipo) {
      const std::string mostrado = actual.empty() ? std::string("Sin dato") : actual;
      const std::string v = leerTextoValido("  " + etiqueta + " [" + mostrado + "]: ", valido, err, true, maximo, tipo);
      return v.empty() ? actual : v;
   };
   const std::string errorNombre = "Use solo letras (se admiten tildes y ñ) y al menos dos por palabra.";
   const std::string nombre = campo("Nombres", d->getNombre(), validacion::esNombrePropio, errorNombre, 50, consola::CAMPO_NOMBRE);
   const std::string apellidos = campo("Apellidos", d->getApellidos(), validacion::esNombrePropio, errorNombre, 50, consola::CAMPO_NOMBRE);
   const std::string direccion = campo("Dirección", d->getDireccion(), validacion::esDireccion,
                                       "Escriba una dirección de 3 a 120 caracteres.", 120, consola::CAMPO_LIBRE);
   const std::string telNuevo = leerTelefono("  Teléfono [" + (d->getTelefono().empty() ? std::string("Sin dato") : d->getTelefono()) +
                                             "]: ", true);
   const std::string telefono = telNuevo.empty() ? d->getTelefono() : telNuevo;
   const std::string carnet = leerCarnet(d->getIdCarnet(), &cedula);
   
   const bool reactivar = !d->getActivo() && leerSiNo("  El docente está inactivo. ¿Desea reactivarlo?");
   const Resultado r = actualizarDocente(cedula, nombre, apellidos, direccion, telefono, carnet);
   imprimirResultado(r);
   if (r.exito && reactivar) imprimirResultado(cambiarEstadoDocente(cedula, true));
}
void InterfazConsola::solicitarEliminacionDocente(void)
{
   out << "\n  Eliminar o desactivar docente · " << AVISO_VOLVER << "\n";
   const std::string cedula = leerCedula("  Cédula del docente a eliminar: ");
   const Docente* d = consultarDocente(cedula);
   if (!d) { out << "  No se encontró ningún docente con la cédula " << cedula << ".\n"; return; }
   mostrarDocenteYNRC(*d);
   out << "  Si tiene asignaciones o asistencias, se desactivará para conservar su historial.\n";
   if (leerSiNo("  ¿Desea continuar?")) imprimirResultado(eliminarDocente(cedula));
   else out << "  No se eliminó ni desactivó al docente.\n";
}
void InterfazConsola::solicitarRegistroFranjaHoraria(void)
{
   
   out << "\n  Franjas horarias · Duración: 2 horas · Tolerancia: 10 minutos\n";
   for (int id = 1; id <= FranjaHoraria::NUM_FRANJAS_ASIGNABLES; ++id)
   {
      const FranjaHoraria* f = consultarFranja(id);
      out << "   " << id << ". " << FranjaHoraria::crearAutorizada(id).toString() << "  "
          << (f ? (f->getActivo() ? "ACTIVA" : "INACTIVA") : "no registrada") << "\n";
   }
   out << "  1. Activar franja   2. Desactivar franja   0. Volver\n  9. Guardar y salir del sistema\n";
   const int op = leerOpcion("  Opción: ", 2);
   if (op == 0) return;
   const int id = leerOpcion("  Franja (1-4, 0 para volver, 9 para salir): ", FranjaHoraria::NUM_FRANJAS_ASIGNABLES);
   if (id == 0) return;
   if (op == 1 && !consultarFranja(id)) imprimirResultado(registrarFranjaAutorizada(id));
   else imprimirResultado(cambiarEstadoFranja(id, op == 1));
}
void InterfazConsola::flujoGenerarNRC(void)
{
   out << "\n  Generar NRC · " << AVISO_VOLVER << "\n";
   const int disponibles = codigosNRCDisponibles();
   if (disponibles == 0)
   {
      out << "  Se agotaron los códigos NRC de cinco cifras (último " << NRC::NRC_MAXIMO << ").\n";
      return;
   }
   out << "  Siguiente código: " << getSiguienteCodigoNRC() << ". Códigos disponibles: " << disponibles << ".\n";
   const int maximo = disponibles < 50 ? disponibles : 50;
   int cantidad = 0;
   for (;;)
   {
      const std::string t = leerLinea("  Cantidad de NRC (1-" + std::to_string(maximo) + ", 0 para volver): ", 2,
                                      consola::CAMPO_DIGITOS);
      if (validacion::esCantidadNRC(t, maximo)) { cantidad = std::stoi(t); break; }
      out << "  " << (t.empty() ? "Complete este campo para continuar."
          : "Escriba un número entero de 1 a " + std::to_string(maximo) + " sin ceros a la izquierda.") << "\n";
   }
   std::vector<std::string> materias;
   for (int i = 0; i < cantidad; ++i)
      materias.push_back(leerTextoValido("  Nombre de la materia " + std::to_string(i + 1) + ": ", validacion::esNombreMateria,
         "Use de 2 a 80 caracteres con letras; los números solo al final y separados por un espacio (ej. Programación 2).",
         false, 80));
   out << "  NRC por generar: " << cantidad << " a partir del código " << getSiguienteCodigoNRC() << ":\n";
   for (int i = 0; i < cantidad; ++i)
      out << "   - " << validacion::normalizarMateria(materias[static_cast<size_t>(i)]) << "\n";
   if (!leerSiNo("  ¿Desea generar los NRC?")) { out << "  No se generó ningún NRC.\n"; return; }
   imprimirResultado(generarNRC(materias));
}
void InterfazConsola::solicitarRegistroNRC(void) { flujoGenerarNRC(); }
static std::string diasEnComun(const NRC& curso, const std::vector<int>& dias)
{
   std::string resultado;
   for (int dia : dias)
      if (curso.tieneDia(dia))
         resultado += (resultado.empty() ? "" : ", ") + NRC::nombreDia(dia);
   return resultado;
}
std::string InterfazConsola::ocupacionAula(const std::string& aula, const std::string& cedula, int codigo,
                                           const std::vector<int>& dias, int idFranja) const
{
   std::string conflictos;
   const FranjaHoraria* f = consultarFranja(idFranja);
   if (!f) return "";
   const std::string clave = validacion::normalizarClave(aula);
   for (Nodo<NRC>* n = listaNRC.getCabeza(); n; n = n->getSiguiente())
   {
      const NRC& o = n->getDocente();
      if (o.getNrc() == codigo || o.estaDisponible() || !o.getFranjaHoraria()) continue;
      if (validacion::normalizarClave(o.getAula()) != clave || !o.getFranjaHoraria()->seSuperponeCon(*f)) continue;
      const auto comunes = diasEnComun(o, dias);
      if (!comunes.empty())
         conflictos += (conflictos.empty() ? "ocupada el " : "; ") + comunes + " por el NRC " + std::to_string(o.getNrc()) +
                   (o.getDocente() && o.getDocente()->getCedula() == cedula ? " del mismo docente" : "");
   }
   return conflictos;
}
std::string InterfazConsola::seleccionarAula(const std::string& cedula, int codigo, const std::vector<int>& dias, int idFranja)
{
   
   const auto& aulas = mapa::aulas();
   for (;;)
   {
      out << "\n========== AULAS DISPONIBLES ==========\n\n";
      for (size_t i = 0; i < aulas.size(); ++i)
      {
         const std::string ocupada = ocupacionAula(aulas[i], cedula, codigo, dias, idFranja);
         out << (i + 1) << ". " << aulas[i] << (ocupada.empty() ? "" : "  (" + ocupada + ")") << "\n";
      }
      out << "0. Volver\n9. Guardar y salir del sistema\n";
      const int op = leerOpcion("Seleccione un aula: ", static_cast<int>(aulas.size()));
      if (op == 0) throw OperacionCancelada{};
      const std::string elegida = aulas[static_cast<size_t>(op - 1)];
      const std::string ocupada = ocupacionAula(elegida, cedula, codigo, dias, idFranja);
      if (ocupada.empty()) return elegida;
      out << "  El aula " << elegida << " está " << ocupada << ". Elija otra aula o 0 para volver.\n";
   }
}
void InterfazConsola::solicitarAsignacionNRC(void)
{
   out << "\n  Asignar un NRC · " << AVISO_VOLVER << "\n";
   const std::string cedula = leerCedula("  Cédula del docente: ");
   const Docente* d = buscarDocenteHash(cedula);
   if (!d) { out << "  No se encontró ningún docente con la cédula " << cedula << ". Regístrelo primero.\n"; return; }
   mostrarFichaResumida(*d);
   if (!d->getActivo()) { out << "  " << nombreDocente(*d) << " está inactivo. Reactívelo antes de asignarle un NRC.\n"; return; }
   if (listaNRC.estaVacia())
   {
      out << "  Aún no hay NRC. Puede crearlos en Docentes, NRC y horarios > Generar NRC.\n";
      return;
   }
   int libres = 0;
   std::vector<std::vector<std::string>> filas;
   for (Nodo<NRC>* n = listaNRC.getCabeza(); n; n = n->getSiguiente())
   {
      const NRC& c = n->getDocente();
      libres += c.estaDisponible() ? 1 : 0;
      filas.push_back({ std::to_string(c.getNrc()), c.getNombreMateria(),
                        c.estaDisponible() ? "Disponible" : "Ocupado (" + nombreDocente(*c.getDocente()) + ")" });
   }
   out << "\n  NRC existentes:\n";
   imprimirTabla(out, anchoActual(), { "NRC", "Materia", "Estado" }, filas, "   ");
   if (libres == 0) { out << "  Todos los NRC están ocupados. Libere uno o genere otro.\n"; return; }
   int codigo = 0;
   for (;;)
   {
      codigo = leerCodigoNRC("  Elija un NRC disponible: ");
      const NRC* n = consultarNRC(codigo);
      if (!n) { out << "  El NRC " << codigo << " no existe. Elija uno de la lista.\n"; continue; }
      if (!n->estaDisponible())
      { out << "  El NRC " << codigo << " está ocupado por " << nombreDocente(*n->getDocente()) << ". Elija uno disponible.\n"; continue; }
      break;
   }
   out << "  Franjas por día de " << nombreDocente(*d) << ":\n   ";
   for (int dia = 1; dia <= 5; ++dia)
      out << "  " << NRC::nombreDia(dia).substr(0, (dia == 3 || dia == 6) ? 4 : 3) << " " << franjasDelDocenteEnDia(cedula, dia) << "/3";
   out << "\n";
   std::vector<int> dias;
   for (;;)
   {
      dias = leerDias();
      std::string llenos;
      for (int dia : dias)
         if (franjasDelDocenteEnDia(cedula, dia) >= 3) llenos += (llenos.empty() ? "" : ", ") + NRC::nombreDia(dia);
      if (llenos.empty()) break;
      out << "  " << nombreDocente(*d) << " ya tiene tres franjas el " << llenos
          << ". Elija otros días o escriba 0 para cancelar.\n";
   }
   out << "  Franjas para los días elegidos:\n";
   std::vector<std::string> estados(static_cast<size_t>(FranjaHoraria::NUM_FRANJAS_ASIGNABLES) + 1);
   for (int id = 1; id <= FranjaHoraria::NUM_FRANJAS_ASIGNABLES; ++id)
   {
      const FranjaHoraria* f = consultarFranja(id);
      std::string estado = "Disponible";
      if (!f) estado = "No registrada";
      else if (!f->getActivo()) estado = "Inactiva";
      else
         for (const NRC* o : nrcDeDocente(cedula))
         {
            const auto comunes = diasEnComun(*o, dias);
            if (comunes.empty() || !o->getFranjaHoraria()->seSuperponeCon(*f)) continue;
            if (estado == "Disponible") estado = "Ocupada el ";
            else estado += "; ";
            estado += comunes + " por el NRC " + std::to_string(o->getNrc());
         }
      estados[static_cast<size_t>(id)] = estado;
      imprimirAjustado(out, "   " + std::to_string(id) + ". " + FranjaHoraria::crearAutorizada(id).toString() + "  " + estado, anchoActual());
   }
   int idFranja = 0;
   for (;;)
   {
      idFranja = leerOpcion("  Franja para todos los días (1-4, 0 para volver, 9 para salir): ", FranjaHoraria::NUM_FRANJAS_ASIGNABLES);
      if (idFranja == 0) throw OperacionCancelada{};
      if (estados[static_cast<size_t>(idFranja)] == "Disponible") break;
      out << "  Esa franja no está libre para los días elegidos (" << estados[static_cast<size_t>(idFranja)]
          << "). Elija otra o 0 para volver.\n";
   }
   const std::string aula = seleccionarAula(cedula, codigo, dias, idFranja);
   const std::string problema = validarAsignacion(cedula, codigo, dias, idFranja, aula);
   if (!problema.empty())
   {
      out << "  No se pudo asignar el NRC. " << problema << " El NRC " << codigo << " sigue disponible.\n";
      return;
   }
   std::string diasTxt;
   for (int dia : dias) diasTxt += (diasTxt.empty() ? "" : ", ") + NRC::nombreDia(dia);
   out << "\n";
   imprimirAjustado(out, "  Resumen: NRC " + std::to_string(codigo) + " (" + consultarNRC(codigo)->getNombreMateria() + ")", anchoActual());
   imprimirAjustado(out, "           Docente: " + nombreDocente(*d), anchoActual());
   imprimirAjustado(out, "           " + diasTxt + " · " + FranjaHoraria::crearAutorizada(idFranja).toString() +
                    (aula == "Laboratorio 1" ? " · " : " · aula ") + aula, anchoActual());
   if (!leerSiNo("  ¿Confirma la asignación?")) { out << "  No se asignó: el NRC sigue disponible.\n"; return; }
   imprimirResultado(asignarDocenteNRC(cedula, codigo, dias, idFranja, aula));
}
void InterfazConsola::solicitarLiberacionNRC(void)
{
   out << "\n  Liberar NRC · " << AVISO_VOLVER << "\n";
   const std::string cedula = leerCedula("  Cédula del docente: ");
   const Docente* d = buscarDocenteHash(cedula);
   if (!d) { out << "  No se encontró ningún docente con la cédula " << cedula << ".\n"; return; }
   mostrarFichaResumida(*d);
   const auto lista = nrcDeDocente(cedula);
   if (lista.empty()) { out << "  " << nombreDocente(*d) << " no tiene NRC asignados.\n"; return; }
   int codigo = 0;
   for (;;)
   {
      codigo = leerCodigoNRC("  NRC a liberar: ");
      bool propio = false;
      for (const NRC* n : lista) propio = propio || n->getNrc() == codigo;
      if (propio) break;
      out << "  El NRC " << codigo << " no está asignado a " << nombreDocente(*d) << ".\n";
   }
   imprimirAjustado(out, "  Se conservarán las marcaciones de " + nombreDocente(*d) + ".", anchoActual());
   if (!leerSiNo("  ¿Desea liberar el NRC " + std::to_string(codigo) + "?")) { out << "  El NRC sigue asignado.\n"; return; }
   imprimirResultado(liberarNRC(cedula, codigo));
}
void InterfazConsola::flujoMarcacion(TipoMarcacion tipo)
{
   const bool entrada = (tipo == TipoMarcacion::ENTRADA);
   const std::string operacion = entrada ? "entrada" : "salida";
   out << "\n  Registrar " << operacion << " · " << AVISO_VOLVER << "\n";
   Fecha hoy; Tiempo ahora;
   capturarAhora(hoy, ahora);
   const std::string noLab = hoy.motivoNoLaborable();
   if (!noLab.empty())
   {
      out << "  " << noLab << " Puede seguir haciendo consultas.\n";
      return;
   }
   const std::string cedula = leerCedula("  Ingrese su cédula: ");
   const Docente* d = consultarDocente(cedula);
   if (!d)
   {
      out << "  Su cédula no está registrada.\n";
      if (leerSiNo("  ¿Desea registrarse ahora?")) flujoRegistroDocente(cedula);
      return;
   }
   mostrarFichaResumida(*d);
   if (!d->getActivo()) { out << "  Su registro está inactivo: no puede marcar asistencia.\n"; return; }
   
   std::vector<const NRC*> habilitados;
   std::vector<std::string> motivos;
   bool claseHoy = false;
   for (Nodo<NRC>* n = listaNRC.getCabeza(); n; n = n->getSiguiente())
   {
      const NRC& c = n->getDocente();
      if (c.getDocente() && c.getDocente()->getCedula() == cedula && c.getFechaAsignacion() && hoy < *c.getFechaAsignacion())
         motivos.push_back("NRC " + std::to_string(c.getNrc()) + " (" + c.getNombreMateria() + "): le fue asignado el " +
                           c.getFechaAsignacion()->toString() + "; desde ese día podrá marcar.");
      const int k = c.asignacionEn(hoy);
      if (k == NRC::SIN_ASIGNACION || cedulaProgramada(c, k) != cedula) continue;
      const std::vector<int> dias = k >= 0 ? c.getDiasHistoricos(k) : c.getDiasClase();
      if (std::find(dias.begin(), dias.end(), hoy.diaSemana()) == dias.end()) continue;
      claseHoy = true;
      const FranjaHoraria* f = k >= 0 ? consultarFranja(c.getIdFranjaHistorica(k)) : c.getFranjaHoraria();
      const std::string materia = k >= 0 ? c.getMateriaHistorica(k) : c.getNombreMateria();
      const std::string cabecera = "NRC " + std::to_string(c.getNrc()) + " (" + materia + ", " + franjaProgramada(c, k) + "): ";
      if (!f || !f->getActivo()) { motivos.push_back(cabecera + "la franja está inactiva."); continue; }
      const RegistroAsistencia* r = consultarRegistro(cedula, c.getNrc(), hoy);
      const std::optional<Tiempo> previa = r ? (entrada ? r->getHoraLogueo() : r->getHoraSalida()) : std::nullopt;
      if (previa) { motivos.push_back(cabecera + "ya registró su " + operacion + " a las " + previa->toString() + "."); continue; }
      if (!entrada && r && r->getHoraLogueo() && !(*r->getHoraLogueo() < ahora))
      { motivos.push_back(cabecera + "la salida debe ser posterior a su entrada."); continue; }
      const bool enVentana = entrada ? f->validarVentanaEntrada(ahora) : f->validarVentanaSalida(ahora);
      if (!enVentana)
      {
         const std::string ventana = entrada ? f->inicioVentanaEntrada().toString() + " a " + f->finVentanaEntrada().toString()
                                             : f->inicioVentanaSalida().toString() + " a " + f->finVentanaSalida().toString();
         motivos.push_back(cabecera + "la " + operacion + " se registra de " + ventana + ".");
         continue;
      }
      habilitados.push_back(&c);
   }
   if (habilitados.empty())
   {
      imprimirAjustado(out, "  Ahora (" + NRC::nombreDia(hoy.diaSemana()) + " " + hoy.toString() + ", " + ahora.toString() +
                       ") no tiene ninguna clase habilitada para registrar su " + operacion + ".", anchoActual());
      if (!claseHoy) imprimirAjustado(out, "      Hoy no tiene clases asignadas o su asignación todavía no empieza.", anchoActual());
      for (const auto& m : motivos) imprimirAjustado(out, "      " + m, anchoActual());
      return;
   }
   const NRC* elegido = habilitados.front();
   if (habilitados.size() == 1)
   {
      const int k = elegido->asignacionEn(hoy);
      out << "  Clase habilitada: NRC " << elegido->getNrc() << " · "
          << (k >= 0 ? elegido->getMateriaHistorica(k) : elegido->getNombreMateria()) << " · " << franjaProgramada(*elegido, k) << "\n";
      if (k >= 0) out << "  Su asignación de este NRC termina hoy; puede completar sus marcaciones de hoy.\n";
      if (!leerSiNo("  ¿Registrar su " + operacion + " en este NRC?")) { out << "  No se registró ninguna marcación.\n"; return; }
   }
   else
   {
      out << "  Clases habilitadas para su " << operacion << ":\n";
      for (size_t i = 0; i < habilitados.size(); ++i)
      {
         const int k = habilitados[i]->asignacionEn(hoy);
         out << "   " << (i + 1) << ". NRC " << habilitados[i]->getNrc() << " · "
             << (k >= 0 ? habilitados[i]->getMateriaHistorica(k) : habilitados[i]->getNombreMateria()) << " · "
             << franjaProgramada(*habilitados[i], k) << "\n";
      }
      out << "   0. Volver\n   9. Guardar y salir del sistema\n";
      const int op = leerOpcion("  Elija la clase: ", static_cast<int>(habilitados.size()));
      if (op == 0) throw OperacionCancelada{};
      elegido = habilitados[static_cast<size_t>(op - 1)];
   }
   Fecha fecha; Tiempo hora;
   capturarAhora(fecha, hora);
   imprimirResultado(registrarMarcacion(cedula, elegido->getNrc(), tipo, fecha, hora));
}
void InterfazConsola::solicitarIngreso(void) { flujoMarcacion(TipoMarcacion::ENTRADA); }
void InterfazConsola::solicitarSalida(void) { flujoMarcacion(TipoMarcacion::SALIDA); }
void InterfazConsola::consultarAsistenciaPorFecha(const Fecha& fecha)
{
   out << "\n  Asistencia del " << fecha << " (" << NRC::nombreDia(fecha.diaSemana()) << ")\n" << LINEA << "\n";
   const auto registros = asistenciasPorFecha(fecha);
   const std::string noLab = fecha.motivoNoLaborable();
   if (!noLab.empty())
   {
      out << "  " << noLab << "\n";
      if (!registros.empty())
      {
         out << "  Revise estas marcaciones. La fecha figura como no laborable:\n";
         for (const RegistroAsistencia* r : registros) out << "   [REVISAR] " << *r << "\n";
      }
      return;
   }
   std::vector<int> asignaciones;
   const auto clases = clasesProgramadasEn(fecha, &asignaciones);
   if (clases.empty() && registros.empty()) { out << "  No hay clases programadas ni marcaciones en esa fecha.\n"; return; }
   if (!clases.empty())
   {
      out << "  Clases programadas y asistencia registrada\n";
      std::vector<std::vector<std::string>> filas;
      for (size_t i = 0; i < clases.size(); ++i)
      {
         const NRC* n = clases[i];
         const int k = asignaciones[i];
         const std::string cedula = cedulaProgramada(*n, k);
         const std::string materia = k >= 0 ? n->getMateriaHistorica(k) : n->getNombreMateria();
         const std::string aula = k >= 0 ? n->getAulaHistorica(k) : n->getAula();
         const RegistroAsistencia* r = consultarRegistro(cedula, n->getNrc(), fecha);
         std::string situacion = "Sin registro";
         if (r && r->getHoraLogueo() && r->getHoraSalida()) situacion = "Completa";
         else if (r && r->getHoraLogueo()) situacion = "Solo entrada";
         else if (r && r->getHoraSalida()) situacion = "Solo salida";
         filas.push_back({ franjaProgramada(*n, k), cedula, docenteProgramado(*n, k), std::to_string(n->getNrc()), materia,
                           aula.empty() ? "-" : aula,
                           r && r->getHoraLogueo() ? r->getHoraLogueo()->toString() : "-",
                           r && r->getHoraSalida() ? r->getHoraSalida()->toString() : "-", situacion });
      }
      imprimirTabla(out, anchoActual(), { "Franja", "Cédula", "Docente", "NRC", "Materia", "Aula", "Entrada", "Salida", "Situación" },
                    filas);
   }
   std::vector<const RegistroAsistencia*> otros;
   for (const RegistroAsistencia* r : registros)
   {
      bool programado = false;
      for (size_t i = 0; i < clases.size(); ++i)
         programado = programado || (clases[i]->getNrc() == r->getCodigoNRC() && cedulaProgramada(*clases[i], asignaciones[i]) == r->getCedulaDocente());
      if (!programado) otros.push_back(r);
   }
   if (!otros.empty())
   {
      out << "  Marcaciones fuera del horario programado\n";
      for (const RegistroAsistencia* r : otros)
      {
         std::ostringstream linea;
         linea << "   " << *r;
         imprimirAjustado(out, linea.str(), anchoActual());
      }
   }
   out << "  Clases programadas: " << clases.size() << " | Marcaciones: " << registros.size() << "\n";
}
void InterfazConsola::flujoListados(bool nrc)
{
   if (nrc)
   {
      out << "\n  NRC registrados (" << listaNRC.getTamano() << ") - siguiente código " << siguienteCodigoNRC << "\n";
      if (listaNRC.estaVacia()) { out << "  Aún no hay NRC. Elija Docentes, NRC y horarios > Generar NRC.\n"; return; }
      for (Nodo<NRC>* n = listaNRC.getCabeza(); n; n = n->getSiguiente())
      {
         const NRC& c = n->getDocente();
         imprimirAsignacion(out, anchoActual(), c, estadoAsignacionTexto(c), true);
      }
      bool hayHistorial = false;
      for (Nodo<NRC>* n = listaNRC.getCabeza(); n; n = n->getSiguiente())
      {
         if (n->getDocente().getNumeroAsignacionesHistoricas() == 0) continue;
         if (!hayHistorial) out << "\n  Historial de asignaciones (los periodos cerrados incluyen su último día)\n";
         hayHistorial = true;
         out << "   NRC " << n->getDocente().getNrc() << " - " << n->getDocente().getNombreMateria() << ":\n"
             << historialAsignaciones(n->getDocente().getNrc());
      }
      return;
   }
   out << "\n  Docentes registrados (" << listaDocentes.getTamano() << ", con o sin clases asignadas)\n";
   if (listaDocentes.estaVacia()) { out << "  Aún no hay docentes registrados.\n"; return; }
   
   std::vector<std::vector<std::string>> filas;
   std::function<void(Nodo<Docente>*)> recorrer = [&](Nodo<Docente>* nodo) {
      if (!nodo) return;
      const Docente& d = nodo->getDocente();
      filas.push_back({ d.getCedula(), d.getNombre() + " " + d.getApellidos(), d.getEmail(),
                        d.getIdCarnet().empty() ? "Sin asignar" : d.getIdCarnet(), d.getActivo() ? "ACTIVO" : "INACTIVO" });
      recorrer(nodo->getSiguiente());
   };
   recorrer(listaDocentes.getCabeza());
   imprimirTabla(out, anchoActual(), { "Cédula", "Docente", "Correo", "Carné", "Estado" }, filas);
}
void InterfazConsola::flujoDocentesOrdenados(bool porApellidos)
{
   const auto lista = docentesOrdenados(porApellidos);
   out << "\n  Docentes por " << (porApellidos ? "APELLIDOS" : "CÉDULA") << " (Merge Sort estable, "
       << lista.size() << ")\n";
   if (lista.empty()) { out << "  Aún no hay docentes registrados.\n"; return; }
   std::vector<std::vector<std::string>> filas;
   for (const Docente* d : lista)
      filas.push_back({ d->getCedula(), d->getApellidos(), d->getNombre(), std::to_string(nrcDeDocente(d->getCedula()).size()),
                        d->getActivo() ? "ACTIVO" : "INACTIVO" });
   imprimirTabla(out, anchoActual(), { "Cédula", "Apellidos", "Nombres", "NRC", "Estado" }, filas);
}
void InterfazConsola::flujoFeriados(void)
{
   out << "  " << AVISO_VOLVER << "\n";
   const Fecha desde = leerFecha("  Desde dd/mm/aaaa: ", false);
   Fecha hasta = desde;
   for (;;)
   {
      hasta = leerFecha("  Hasta dd/mm/aaaa: ", false);
      if (!(hasta < desde)) break;
      out << "  La fecha final debe ser igual o posterior a " << desde << ".\n";
   }
   std::vector<std::string> nombres, originales;
   const auto feriados = Fecha::feriadosEntre(desde, hasta, &nombres, &originales);
   out << "\n  Feriados nacionales del Ecuador del " << desde << " al " << hasta << "\n";
   std::vector<std::vector<std::string>> filas;
   for (size_t i = 0; i < feriados.size(); ++i)
      filas.push_back({ feriados[i].toString(), NRC::nombreDia(feriados[i].diaSemana()), nombres[i],
                        originales[i].empty() ? "-" : "trasladado desde el " + originales[i] });
   if (!filas.empty()) imprimirTabla(out, anchoActual(), { "Fecha", "Día", "Feriado", "Observación" }, filas, "   ");
   out << "  Total de feriados: " << feriados.size() << "\n";
   const auto faltan = Fecha::aniosSinCobertura(desde, hasta);
   if (!faltan.empty())
   {
      out << "  Consulta parcial. Falta el calendario de";
      for (int a : faltan) out << " " << a;
      out << ". No se pueden confirmar los feriados ni los días laborables de esos años.\n";
   }
   for (int a = desde.getAnio(); a <= hasta.getAnio(); ++a)
      if (Fecha::estadoCobertura(a) == "programado")
         out << "  Nota: el calendario " << a << " es provisional y puede cambiar por decreto.\n";
}
void InterfazConsola::flujoBusquedaBinaria(void)
{
   out << "  " << AVISO_VOLVER << "\n";
   const Fecha fecha = leerFecha("  Fecha dd/mm/aaaa (Enter = hoy): ");
   const std::string t = leerTextoValido("  Hora de inicio (ej. 07:00): ",
      [](const std::string& s) { return Tiempo::desdeTexto(s).has_value(); }, "Hora incorrecta. Use el formato HH:MM.", false, 8);
   const Tiempo hora = *Tiempo::desdeTexto(t);
   std::vector<const NRC*> programadas;
   std::vector<const RegistroAsistencia*> reales;
   std::vector<int> asignaciones;
   int pasos = 0;
   buscarClasesPorHorario(fecha, hora, programadas, reales, &pasos, &asignaciones);
   out << "\n  Clases del " << fecha << " (" << NRC::nombreDia(fecha.diaSemana()) << ") a las "
       << hora.toString().substr(0, 5) << "  [Pasos de búsqueda binaria: " << pasos << "]\n";
   const std::string noLab = fecha.motivoNoLaborable();
   if (!noLab.empty()) out << "  " << noLab << "\n";
   out << "  Clases programadas (" << programadas.size() << "):\n";
   std::vector<std::vector<std::string>> filas;
   for (size_t i = 0; i < programadas.size(); ++i)
   {
      const NRC* n = programadas[i];
      const int k = asignaciones[i];
      const std::string aula = k >= 0 ? n->getAulaHistorica(k) : n->getAula();
      filas.push_back({ cedulaProgramada(*n, k), docenteProgramado(*n, k), std::to_string(n->getNrc()),
                        k >= 0 ? n->getMateriaHistorica(k) : n->getNombreMateria(), franjaProgramada(*n, k), aula.empty() ? "-" : aula });
   }
   if (programadas.empty()) out << "   (ninguna)\n";
   else imprimirTabla(out, anchoActual(), { "Cédula", "Docente", "NRC", "Materia", "Franja", "Aula" }, filas, "   ");
   out << "  Marcaciones registradas (" << reales.size() << "):\n";
   for (const RegistroAsistencia* r : reales)
   {
      std::ostringstream linea;
      linea << "   " << *r;
      imprimirAjustado(out, linea.str(), anchoActual());
   }
   if (reales.empty()) out << "   (ninguna)\n";
}
void InterfazConsola::flujoArbolBPlus(bool soloEstructura)
{
   if (soloEstructura)
   {
      out << "\n";
      std::istringstream dibujo(describirArbolBPlus());
      for (std::string l; std::getline(dibujo, l);) imprimirAjustado(out, l, anchoActual());
      return;
   }
   out << "  " << AVISO_VOLVER << "\n";
   const Fecha desde = leerFecha("  Desde dd/mm/aaaa: ", false);
   const Fecha hasta = leerFecha("  Hasta dd/mm/aaaa: ", false);
   const std::string materia = leerTextoValido("  Materia (Enter = todas): ", validacion::esNombreMateriaHeredado,
      "Escriba la materia con letras (y números si los tiene) o pulse Enter para ver todas.", true, 80);
   std::string recorrido;
   const auto r = consultarAsistenciasBPlus(desde, hasta, materia, &recorrido);
   out << "\n";
   imprimirAjustado(out, "  Asistencias del " + desde.toString() + " al " + hasta.toString() +
                    (materia.empty() ? "" : " | materia " + materia) + " (árbol B+ de orden 4)", anchoActual());
   imprimirAjustado(out, "  Traza de la búsqueda (ver claves en la opción 6):", anchoActual());
   std::istringstream rec(recorrido);
   for (std::string l; std::getline(rec, l);) imprimirAjustado(out, "   " + l, anchoActual());
   std::vector<std::vector<std::string>> filas;
   for (const RegistroAsistencia* a : r)
      filas.push_back({ a->getFecha().toString(), a->getCedulaDocente(),
                        a->getDocente() ? nombreDocente(*a->getDocente()) : "-", std::to_string(a->getCodigoNRC()),
                        a->getMateria(), a->getHoraLogueo() ? a->getHoraLogueo()->toString() : "-",
                        a->getHoraSalida() ? a->getHoraSalida()->toString() : "-",
                        std::string(a->getEstado() ? "Completa" : (a->getHoraLogueo() ? "Solo entrada" : "Solo salida")) +
                           (a->getFecha().esLaborable() ? "" : " [REVISAR: día no laborable]") });
   if (!filas.empty())
      imprimirTabla(out, anchoActual(), { "Fecha", "Cédula", "Docente", "NRC", "Materia", "Entrada", "Salida", "Estado" }, filas);
   out << "  Total de registros: " << r.size() << "\n";
}
void InterfazConsola::flujoRutas(void)
{
   const auto& u = mapa::ubicaciones();
   const auto m = mapa::matrizEjemplo();
   size_t anchoNombre = 0;
   for (const auto& x : u) anchoNombre = std::max(anchoNombre, visibles(x));
   
   auto dibujarMapa = [&](const std::vector<int>& ruta, const std::vector<int>& alternativa) {
      std::vector<std::string> g(9, std::string(66, ' '));
      auto poner = [&](int fila, int col, const std::string& t) {
         for (size_t k = 0; k < t.size(); ++k) g[static_cast<size_t>(fila)][static_cast<size_t>(col) + k] = t[k];
      };
      auto trazo = [&](const char* a, const char* b, char normal) {
         const int x = mapa::indiceUbicacion(a), y = mapa::indiceUbicacion(b);
         const bool enRuta = mapa::rutaUsaArista(ruta, x, y), enAlt = mapa::rutaUsaArista(alternativa, x, y);
         return enRuta && enAlt ? '@' : enRuta ? '*' : enAlt ? 'o' : normal;
      };
      auto peso = [&](const char* a, const char* b) {
         return std::to_string(m[static_cast<size_t>(mapa::indiceUbicacion(a))][static_cast<size_t>(mapa::indiceUbicacion(b))]);
      };
      auto horizontal = [&](int fila, int c1, int c2, const char* a, const char* b) {
         const char ch = trazo(a, b, '-');
         for (int c = c1; c <= c2; ++c) g[static_cast<size_t>(fila)][static_cast<size_t>(c)] = ch;
         const std::string w = " " + peso(a, b) + " ";
         poner(fila, (c1 + c2 + 1) / 2 - static_cast<int>(w.size()) / 2, w);
      };
      auto vertical = [&](int col, int f1, int f2, const char* a, const char* b, bool etiqueta) {
         const char ch = trazo(a, b, '|');
         for (int f = f1; f <= f2; ++f) g[static_cast<size_t>(f)][static_cast<size_t>(col)] = ch;
         if (etiqueta) poner((f1 + f2) / 2, col + 2, peso(a, b) + " m");
      };
      poner(0, 9, "[G404]"); poner(0, 33, "[G405]"); poner(0, 57, "[G406]");
      poner(4, 5, "[Laboratorio 1]"); poner(4, 32, "[Pasillo]"); poner(4, 57, "[G407]");
      poner(8, 32, "[Entrada]");
      horizontal(0, 15, 32, "G404", "G405");
      horizontal(0, 39, 56, "G405", "G406");
      horizontal(4, 20, 31, "Laboratorio 1", "Pasillo");
      horizontal(4, 41, 56, "Pasillo", "G407");
      vertical(12, 1, 3, "G404", "Laboratorio 1", true);
      vertical(36, 1, 3, "G405", "Pasillo", true);
      vertical(60, 1, 3, "G406", "G407", true);
      vertical(36, 5, 7, "Pasillo", "Entrada", true);
      vertical(12, 5, 7, "Laboratorio 1", "Entrada", false);
      vertical(60, 5, 7, "G407", "Entrada", false);
      horizontal(8, 12, 31, "Laboratorio 1", "Entrada");
      horizontal(8, 41, 60, "G407", "Entrada");
      if (trazo("Laboratorio 1", "Entrada", '+') == '+') g[8][12] = '+';
      if (trazo("G407", "Entrada", '+') == '+') g[8][60] = '+';
      out << "  Mapa (distancias en metros):\n\n";
      for (std::string& linea : g)
      {
         while (!linea.empty() && linea.back() == ' ') linea.pop_back();
         out << "  " << linea << "\n";
      }
      out << "\n";
   };
   auto dibujarConexiones = [&](const std::vector<int>& ruta, const std::vector<int>& alternativa) {
      out << "  Conexiones (doble sentido, metros):\n";
      for (size_t a = 0; a < u.size(); ++a)
         for (size_t b = a + 1; b < u.size(); ++b)
         {
            const int w = m[a][b];
            if (w == mapa::SIN_CAMINO) continue;
            const bool enRuta = mapa::rutaUsaArista(ruta, static_cast<int>(a), static_cast<int>(b));
            const bool enAlt = mapa::rutaUsaArista(alternativa, static_cast<int>(a), static_cast<int>(b));
            if (!enRuta && !enAlt) continue;
            const std::string marca = enRuta && enAlt ? "[@]" : enRuta ? "[*]" : "[o]";
            std::string metros = std::to_string(w) + " m";
            metros = std::string(metros.size() < 5 ? 5 - metros.size() : 0, ' ') + metros;
            out << "   " << marca << " " << rellenar(u[a], anchoNombre) << " <--" << metros << " --> " << u[b] << "\n";
         }
   };
   out << "\n  Mapa de ejemplo (ficticio) · Distancias en metros\n  " << AVISO_VOLVER << "\n";
   out << "  Lugares:";
   for (size_t i = 0; i < u.size(); ++i) out << (i ? ", " : " ") << u[i];
   out << "\n  Las " << mapa::aulas().size() << " aulas son las mismas del menú de asignación.\n"
       << "  Entrada y Pasillo son solo puntos de paso.\n";
   dibujarMapa({}, {});
   auto leerUbicacion = [&](const std::string& ind) {
      for (;;)
      {
         const std::string t = leerLinea(ind, 40);
         const int i = mapa::indiceUbicacion(t);
         if (i >= 0) return i;
         out << "  '" << t << "' no está en el mapa de ejemplo. Escriba uno de los lugares de la lista.\n";
      }
   };
   const int o = leerUbicacion("  Origen: ");
   const int d = leerUbicacion("  Destino: ");
   std::vector<int> ruta, alt;
   const int dist = mapa::dijkstra(m, o, d, ruta);
   if (o == d) { out << "  Ya está en el destino. Distancia: 0 m.\n"; return; }
   if (dist == mapa::INALCANZABLE)
   { out << "  No hay una ruta entre " << u[static_cast<size_t>(o)] << " y " << u[static_cast<size_t>(d)] << ".\n"; return; }
   const int dAlt = mapa::rutaAlternativa(m, o, d, ruta, alt);
   out << "\n  Origen y destino: " << u[static_cast<size_t>(o)] << " a " << u[static_cast<size_t>(d)] << "\n"
       << "  Leyenda: [*] ruta mínima · [o] ruta alternativa · [@] tramo compartido\n";
   dibujarMapa(ruta, dAlt == mapa::INALCANZABLE ? std::vector<int>() : alt);
   dibujarConexiones(ruta, dAlt == mapa::INALCANZABLE ? std::vector<int>() : alt);
   out << "  [*] Ruta mínima (Dijkstra): " << mapa::rutaComoTexto(ruta) << "\n"
       << "      Total: " << mapa::sumaDeTramos(m, ruta) << "\n";
   if (dAlt == mapa::INALCANZABLE) out << "  [o] No hay otra ruta disponible.\n";
   else out << "  [o] Ruta alternativa: " << mapa::rutaComoTexto(alt) << "\n"
            << "      Total: " << mapa::sumaDeTramos(m, alt) << "\n";
}
void InterfazConsola::flujoProximaClase(void)
{
   out << "  " << AVISO_VOLVER << "\n";
   const int codigo = leerCodigoNRC("  NRC: ");
   const NRC* n = consultarNRC(codigo);
   if (!n) { out << "  No existe el NRC " << codigo << ".\n"; return; }
   if (n->estaDisponible()) { out << "  El NRC " << codigo << " está disponible (sin horario).\n"; return; }
   Fecha hoy; Tiempo ahora;
   capturarAhora(hoy, ahora);
   const auto* franja = n->getFranjaHoraria();
   if (!franja || !franja->getActivo()) { out << "  El NRC no tiene una franja activa.\n"; return; }
   auto mostrar = [&](const Fecha& base, bool actual) {
      const bool pendiente = actual && Fecha::anioCubierto(base.getAnio()) && base.esLaborable() &&
         n->vigenteEn(base) && n->tieneDia(base.diaSemana()) && ahora <= franja->getHoraInicio();
      const auto prox = pendiente ? std::optional<Fecha>(base) : proximaClaseHabitual(codigo, base);
      if (!prox) { out << "  Falta el calendario del siguiente periodo para confirmar la próxima clase.\n"; return; }
      imprimirAjustado(out, "  NRC " + std::to_string(codigo) + " · " + n->getNombreMateria() + " · " +
                       nombreDocente(*n->getDocente()), anchoActual());
      imprimirAjustado(out, "  Próxima clase habitual el " + NRC::nombreDia(prox->diaSemana()) + " " +
                       prox->toString() + " · " + franja->toString() + " · " +
                       (n->getAula().empty() ? "Sin aula" : n->getAula()), anchoActual());
   };
   mostrar(hoy, true);
   while (submenu("Próxima clase", {"Consultar desde otra fecha"}) == 1)
      mostrar(leerFecha("  Buscar después del día (dd/mm/aaaa, Enter = hoy): "), false);
}
