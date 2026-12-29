/***********************************************************************
 * Module:  Fecha_Calendario.cpp
 * Purpose: Segunda unidad. Metodos de Fecha para el calendario nacional de
 *          Ecuador: fines de semana, feriados efectivos (con traslados),
 *          cobertura por anio y aritmetica de fechas.
 *
 * No se crean clases ni struct nuevos: los datos del calendario se guardan
 * en vectores paralelos de alcance de archivo (fecha efectiva, nombre,
 * fecha original y base legal) y la cobertura en vectores de anios.
 *
 * Politica de cobertura: un anio sin datos NUNCA se certifica como
 * laborable. esLaborable() devuelve false y motivoNoLaborable() indica
 * que falta el calendario de ese anio.
 ***********************************************************************/

#include "Fecha.h"
#include "Validaciones.h"

#include <filesystem>
#include <fstream>
#include <sstream>

namespace
{
   // Copia integrada de calendario/feriados_ecuador.txt (uso sin conexion).
   const char* CALENDARIO_INTEGRADO = R"CAL(
[COBERTURA]
2026|verificado|Calendario del Viceministerio de Turismo 2026-2030 + Decretos Ejecutivos 249, 354, 431 y 507 de 2026
2027|programado|Calendario del Viceministerio de Produccion, Industria y Turismo 2027 (sujeto a decretos posteriores)
2028|programado|Calendario 2026-2030 del Viceministerio de Turismo (01/09/2025), segun prensa; sujeto a decretos
2029|programado|Calendario 2026-2030 del Viceministerio de Turismo (01/09/2025), segun prensa; sujeto a decretos
2030|programado|Calendario 2026-2030 del Viceministerio de Turismo (01/09/2025), segun prensa; sujeto a decretos
[FERIADOS]
01/01/2026|-|Año Nuevo|Ley (no trasladable)
02/01/2026|-|Descanso obligatorio por Año Nuevo|Decreto Ejecutivo 249 (no recuperable)
16/02/2026|-|Carnaval (lunes)|Ley
17/02/2026|-|Carnaval (martes)|Ley
03/04/2026|-|Viernes Santo|Ley
30/04/2026|-|Suspensión nacional de la jornada|Decreto Ejecutivo 354 (no recuperable)
01/05/2026|-|Día del Trabajo|Ley
25/05/2026|24/05/2026|Batalla de Pichincha|Ley (domingo trasladado a lunes)
26/06/2026|-|Suspensión nacional de la jornada|Decreto Ejecutivo 431 (no recuperable)
10/08/2026|-|Primer Grito de Independencia|Ley
09/10/2026|-|Independencia de Guayaquil|Ley
02/11/2026|-|Dia de los Difuntos|Ley
03/11/2026|-|Independencia de Cuenca|Ley
20/11/2026|-|Suspensión nacional de la jornada|Decreto Ejecutivo 507 (no recuperable)
25/12/2026|-|Navidad|Ley (no trasladable)
01/01/2027|-|Año Nuevo|Ley (no trasladable)
08/02/2027|-|Carnaval (lunes)|Ley
09/02/2027|-|Carnaval (martes)|Ley
26/03/2027|-|Viernes Santo|Ley
30/04/2027|01/05/2027|Día del Trabajo|Ley (sábado trasladado a viernes)
24/05/2027|-|Batalla de Pichincha|Ley
09/08/2027|10/08/2027|Primer Grito de Independencia|Ley (martes trasladado a lunes)
08/10/2027|09/10/2027|Independencia de Guayaquil|Ley (sábado trasladado a viernes)
01/11/2027|03/11/2027|Independencia de Cuenca|Calendario oficial 2027 (traslado publicado)
02/11/2027|-|Dia de los Difuntos|Ley
25/12/2027|-|Navidad|Ley (no trasladable; cae en sábado)
01/01/2028|-|Año Nuevo|Ley (no trasladable; cae en sábado)
28/02/2028|-|Carnaval (lunes)|Ley
29/02/2028|-|Carnaval (martes)|Ley
14/04/2028|-|Viernes Santo|Ley
01/05/2028|-|Día del Trabajo|Ley
26/05/2028|24/05/2028|Batalla de Pichincha|Calendario 2026-2030 (miércoles trasladado a viernes)
11/08/2028|10/08/2028|Primer Grito de Independencia|Calendario 2026-2030 (jueves trasladado a viernes)
09/10/2028|-|Independencia de Guayaquil|Ley
02/11/2028|-|Dia de los Difuntos|Ley
03/11/2028|-|Independencia de Cuenca|Ley
25/12/2028|-|Navidad|Ley (no trasladable)
01/01/2029|-|Año Nuevo|Ley (no trasladable)
12/02/2029|-|Carnaval (lunes)|Ley
13/02/2029|-|Carnaval (martes)|Ley
30/03/2029|-|Viernes Santo|Ley
30/04/2029|01/05/2029|Día del Trabajo|Calendario 2026-2030 (martes trasladado a lunes)
25/05/2029|24/05/2029|Batalla de Pichincha|Calendario 2026-2030 (jueves trasladado a viernes)
10/08/2029|-|Primer Grito de Independencia|Ley
09/10/2029|-|Independencia de Guayaquil|PENDIENTE: publicado sin traslado; no confirmado con fuente oficial
01/11/2029|02/11/2029|Dia de los Difuntos|Calendario 2026-2030 (traslado publicado)
02/11/2029|03/11/2029|Independencia de Cuenca|Calendario 2026-2030 (sábado trasladado a viernes)
25/12/2029|-|Navidad|Ley (no trasladable)
01/01/2030|-|Año Nuevo|Ley (no trasladable)
04/03/2030|-|Carnaval (lunes)|Ley
05/03/2030|-|Carnaval (martes)|Ley
19/04/2030|-|Viernes Santo|Ley
03/05/2030|01/05/2030|Día del Trabajo|Calendario 2026-2030 (miércoles trasladado a viernes)
24/05/2030|-|Batalla de Pichincha|Ley
09/08/2030|10/08/2030|Primer Grito de Independencia|Calendario 2026-2030 (sábado trasladado a viernes)
11/10/2030|09/10/2030|Independencia de Guayaquil|Calendario 2026-2030 (miércoles trasladado a viernes)
01/11/2030|02/11/2030|Dia de los Difuntos|Calendario 2026-2030 (sábado trasladado a viernes)
04/11/2030|03/11/2030|Independencia de Cuenca|Calendario 2026-2030 (domingo trasladado a lunes)
25/12/2030|-|Navidad|Ley (no trasladable)
)CAL";

   // Cobertura por anio (vectores paralelos).
   std::vector<int> coberturaAnio;
   std::vector<std::string> coberturaEstado;
   std::vector<std::string> coberturaFuente;
   // Feriados efectivos (vectores paralelos, ordenados cronologicamente).
   std::vector<Fecha> feriadoFecha;
   std::vector<std::string> feriadoNombre;
   std::vector<std::string> feriadoOriginal;
   std::vector<std::string> feriadoBase;
   bool calendarioIniciado = false;

   int posicionCobertura(int anio)
   {
      for (size_t i = 0; i < coberturaAnio.size(); ++i)
         if (coberturaAnio[i] == anio) return static_cast<int>(i);
      return -1;
   }

   // Inserta manteniendo el orden cronologico (insercion directa; pocos datos por anio).
   void insertarFeriado(const Fecha& f, const std::string& n, const std::string& o, const std::string& b)
   {
      size_t i = feriadoFecha.size();
      feriadoFecha.push_back(f); feriadoNombre.push_back(n); feriadoOriginal.push_back(o); feriadoBase.push_back(b);
      while (i > 0 && f < feriadoFecha[i - 1])
      {
         std::swap(feriadoFecha[i], feriadoFecha[i - 1]);
         std::swap(feriadoNombre[i], feriadoNombre[i - 1]);
         std::swap(feriadoOriginal[i], feriadoOriginal[i - 1]);
         std::swap(feriadoBase[i], feriadoBase[i - 1]);
         --i;
      }
   }

   void quitarAnio(int anio)
   {
      const int p = posicionCobertura(anio);
      if (p >= 0)
      {
         coberturaAnio.erase(coberturaAnio.begin() + p);
         coberturaEstado.erase(coberturaEstado.begin() + p);
         coberturaFuente.erase(coberturaFuente.begin() + p);
      }
      for (size_t i = feriadoFecha.size(); i-- > 0;)
         if (feriadoFecha[i].getAnio() == anio)
         {
            feriadoFecha.erase(feriadoFecha.begin() + static_cast<long>(i));
            feriadoNombre.erase(feriadoNombre.begin() + static_cast<long>(i));
            feriadoOriginal.erase(feriadoOriginal.begin() + static_cast<long>(i));
            feriadoBase.erase(feriadoBase.begin() + static_cast<long>(i));
         }
   }

   void asegurarIniciado(void)
   {
      if (calendarioIniciado) return;
      calendarioIniciado = true;
      Fecha::cargarCalendarioDesdeTexto(CALENDARIO_INTEGRADO, nullptr);
   }

   const char* NOMBRES_DIA[] = { "lunes", "martes", "miércoles", "jueves", "viernes", "sábado", "domingo" };
}

// ======================= Aritmetica =======================

long Fecha::diasDesdeEpoca(void) const
{
   long total = 0;
   for (int a = 1900; a < anio; ++a) total += esBisiesto(a) ? 366 : 365;
   for (int m = 1; m < mes; ++m) total += diasDelMes(m, anio);
   return total + (dia - 1);
}

Fecha Fecha::siguiente(void) const
{
   int d = dia + 1, m = mes, a = anio;
   if (d > diasDelMes(m, a)) { d = 1; ++m; }
   if (m > 12) { m = 1; ++a; }
   return Fecha(d, m, a);
}

bool Fecha::esFinDeSemana(void) const { return diaSemana() >= 6; }

Fecha Fecha::domingoPascua(int a)
{
   // Algoritmo anonimo gregoriano (Meeus/Jones/Butcher).
   const int x = a % 19, b = a / 100, c = a % 100, d = b / 4, e = b % 4;
   const int f = (b + 8) / 25, g = (b - f + 1) / 3, h = (19 * x + b - d - g + 15) % 30;
   const int i = c / 4, k = c % 4, l = (32 + 2 * e + 2 * i - h - k) % 7;
   const int m = (x + 11 * h + 22 * l) / 451;
   const int mesP = (h + l - 7 * m + 114) / 31, diaP = ((h + l - 7 * m + 114) % 31) + 1;
   return Fecha(diaP, mesP, a);
}

// ======================= Carga del calendario =======================

void Fecha::restablecerCalendarioIntegrado(void)
{
   coberturaAnio.clear(); coberturaEstado.clear(); coberturaFuente.clear();
   feriadoFecha.clear(); feriadoNombre.clear(); feriadoOriginal.clear(); feriadoBase.clear();
   calendarioIniciado = true;
   cargarCalendarioDesdeTexto(CALENDARIO_INTEGRADO, nullptr);
}

bool Fecha::cargarCalendarioDesdeTexto(const std::string& contenido, std::string* error)
{
   if (!calendarioIniciado) asegurarIniciado();
   // Primera pasada: validar todo antes de cambiar nada (sin cambios parciales).
   std::vector<int> anios; std::vector<std::string> estados, fuentes;
   std::vector<Fecha> fechas; std::vector<std::string> nombres, originales, bases;
   std::istringstream in(contenido);
   std::string linea, seccion;
   int num = 0;
   auto fallo = [&](const std::string& m) {
      if (error) *error = "linea " + std::to_string(num) + ": " + m;
      return false;
   };
   while (std::getline(in, linea))
   {
      ++num;
      if (!linea.empty() && linea.back() == '\r') linea.pop_back();
      if (num == 1 && linea.size() >= 3 && linea.compare(0, 3, "\xEF\xBB\xBF") == 0) linea.erase(0, 3);
      const std::string t = validacion::normalizarEspacios(linea);
      if (t.empty() || t[0] == '#') continue;
      if (t == "[COBERTURA]" || t == "[FERIADOS]") { seccion = t; continue; }
      const std::vector<std::string> c = texto::dividirCampos(t);
      if (seccion == "[COBERTURA]")
      {
         if (c.size() != 3) return fallo("cobertura con campos incorrectos");
         auto a = validacion::aEntero(c[0]);
         if (!a || *a < 1900 || *a > 9999) return fallo("anio de cobertura invalido");
         if (c[1] != "verificado" && c[1] != "programado") return fallo("estado debe ser verificado o programado");
         anios.push_back(static_cast<int>(*a)); estados.push_back(c[1]); fuentes.push_back(c[2]);
      }
      else if (seccion == "[FERIADOS]")
      {
         if (c.size() != 4) return fallo("feriado con campos incorrectos");
         auto f = Fecha::desdeTexto(c[0]);
         if (!f) return fallo("fecha efectiva invalida '" + c[0] + "'");
         if (c[1] != "-" && !Fecha::desdeTexto(c[1])) return fallo("fecha original invalida '" + c[1] + "'");
         if (c[2].empty()) return fallo("feriado sin nombre");
         fechas.push_back(*f); nombres.push_back(c[2]); originales.push_back(c[1] == "-" ? "" : c[1]); bases.push_back(c[3]);
      }
      else return fallo("linea fuera de seccion");
   }
   for (const Fecha& f : fechas)
   {
      bool declarado = false;
      for (int a : anios) declarado = declarado || a == f.getAnio();
      if (!declarado) return fallo("el feriado " + f.toString() + " pertenece a un anio sin [COBERTURA]");
   }
   // Segunda pasada: reemplazo por anio.
   for (int a : anios) quitarAnio(a);
   for (size_t i = 0; i < anios.size(); ++i)
   {
      coberturaAnio.push_back(anios[i]); coberturaEstado.push_back(estados[i]); coberturaFuente.push_back(fuentes[i]);
   }
   for (size_t i = 0; i < fechas.size(); ++i) insertarFeriado(fechas[i], nombres[i], originales[i], bases[i]);
   return true;
}

bool Fecha::cargarCalendario(const std::string& ruta, std::string* error)
{
   std::ifstream f(std::filesystem::u8path(ruta), std::ios::binary);
   if (!f) { if (error) *error = "no existe " + ruta; return false; }
   std::ostringstream os;
   os << f.rdbuf();
   return cargarCalendarioDesdeTexto(os.str(), error);
}

// ======================= Consultas =======================

bool Fecha::anioCubierto(int a)
{
   asegurarIniciado();
   return posicionCobertura(a) >= 0;
}

std::vector<int> Fecha::aniosCubiertos(void)
{
   asegurarIniciado();
   std::vector<int> r = coberturaAnio;
   for (size_t i = 1; i < r.size(); ++i)                       // insercion directa
      for (size_t j = i; j > 0 && r[j] < r[j - 1]; --j) std::swap(r[j], r[j - 1]);
   return r;
}

std::string Fecha::estadoCobertura(int a)
{
   asegurarIniciado();
   const int p = posicionCobertura(a);
   return p >= 0 ? coberturaEstado[static_cast<size_t>(p)] : std::string();
}

std::string Fecha::fuenteCobertura(int a)
{
   asegurarIniciado();
   const int p = posicionCobertura(a);
   return p >= 0 ? coberturaFuente[static_cast<size_t>(p)] : std::string();
}

std::vector<int> Fecha::aniosSinCobertura(const Fecha& desde, const Fecha& hasta)
{
   std::vector<int> r;
   for (int a = desde.getAnio(); a <= hasta.getAnio(); ++a)
      if (!anioCubierto(a)) r.push_back(a);
   return r;
}

bool Fecha::esFeriado(std::string* nombre, std::string* original, std::string* base) const
{
   asegurarIniciado();
   for (size_t i = 0; i < feriadoFecha.size(); ++i)
      if (feriadoFecha[i] == *this)
      {
         if (nombre) *nombre = feriadoNombre[i];
         if (original) *original = feriadoOriginal[i];
         if (base) *base = feriadoBase[i];
         return true;
      }
   return false;
}

bool Fecha::esLaborable(void) const { return motivoNoLaborable().empty(); }

std::string Fecha::motivoNoLaborable(void) const
{
   const std::string diaTxt = std::string(NOMBRES_DIA[diaSemana() - 1]) + " " + toString();
   if (esFinDeSemana()) return "El " + diaTxt + " es fin de semana. No hay clases.";
   if (!anioCubierto(anio))
      return "No hay calendario nacional verificado para el año " + std::to_string(anio) +
             ": no se puede certificar el " + diaTxt + " como laborable. Actualice calendario/feriados_ecuador.txt.";
   std::string nombre, original;
   if (esFeriado(&nombre, &original))
      return "El " + diaTxt + " es feriado nacional (" + nombre +
             (original.empty() ? "" : ", trasladado desde el " + original) + "). No hay clases ni se registran faltas.";
   return "";
}

std::vector<Fecha> Fecha::feriadosEntre(const Fecha& desde, const Fecha& hasta,
                                         std::vector<std::string>* nombres, std::vector<std::string>* originales)
{
   asegurarIniciado();
   std::vector<Fecha> r;
   if (nombres) nombres->clear();
   if (originales) originales->clear();
   for (size_t i = 0; i < feriadoFecha.size(); ++i)          // ya estan en orden cronologico
      if (desde <= feriadoFecha[i] && feriadoFecha[i] <= hasta)
      {
         r.push_back(feriadoFecha[i]);
         if (nombres) nombres->push_back(feriadoNombre[i]);
         if (originales) originales->push_back(feriadoOriginal[i]);
      }
   return r;
}

std::optional<Fecha> Fecha::siguienteDiaHabil(void) const
{
   Fecha f = *this;
   for (int i = 0; i < 400; ++i)
   {
      if (f.getMes() == 12 && f.getDia() == 31 && f.getAnio() == 9999) return std::nullopt;
      f = f.siguiente();
      if (!anioCubierto(f.getAnio())) return std::nullopt;
      if (f.esLaborable()) return f;
   }
   return std::nullopt;
}
