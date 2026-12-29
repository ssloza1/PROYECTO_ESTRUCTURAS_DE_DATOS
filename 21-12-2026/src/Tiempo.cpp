#include "Tiempo.h"
#include <cstdio>
#include <regex>
#include <stdexcept>
Tiempo::Tiempo() : hora(0), minuto(0), segundo(0) {}
Tiempo::Tiempo(int h, int m, int s) : hora(0), minuto(0), segundo(0)
{
   if (!esValido(h, m, s))
      throw std::invalid_argument("Hora fuera de rango (00:00:00 - 23:59:59)");
   hora = h; minuto = m; segundo = s;
}
int Tiempo::getHora(void) const { return hora; }
void Tiempo::setHora(int newHora)
{
   if (newHora < 0 || newHora > 23) throw std::invalid_argument("La hora debe estar entre 0 y 23");
   hora = newHora;
}
int Tiempo::getMinuto(void) const { return minuto; }
void Tiempo::setMinuto(int newMinuto)
{
   if (newMinuto < 0 || newMinuto > 59) throw std::invalid_argument("El minuto debe estar entre 0 y 59");
   minuto = newMinuto;
}
int Tiempo::getSegundo(void) const { return segundo; }
void Tiempo::setSegundo(int newSegundo)
{
   if (newSegundo < 0 || newSegundo > 59) throw std::invalid_argument("El segundo debe estar entre 0 y 59");
   segundo = newSegundo;
}
bool Tiempo::esValido(int h, int m, int s)
{
   return h >= 0 && h <= 23 && m >= 0 && m <= 59 && s >= 0 && s <= 59;
}
int Tiempo::aSegundos(void) const { return hora * 3600 + minuto * 60 + segundo; }
Tiempo Tiempo::desdeSegundos(int s)
{
   if (s < 0 || s >= 86400) throw std::invalid_argument("Segundos fuera del dia");
   return Tiempo(s / 3600, (s / 60) % 60, s % 60);
}
std::string Tiempo::toString(void) const
{
   char buf[16];
   std::snprintf(buf, sizeof(buf), "%02d:%02d:%02d", hora, minuto, segundo);
   return buf;
}
std::optional<Tiempo> Tiempo::desdeTexto(const std::string& t)
{
   std::smatch m;
   if (!std::regex_match(t, m, std::regex("([0-9]{2}):([0-9]{2})(:([0-9]{2}))?"))) return std::nullopt;
   const int h = std::stoi(m[1].str()), mi = std::stoi(m[2].str());
   const int s = m[4].matched ? std::stoi(m[4].str()) : 0;
   if (!esValido(h, mi, s)) return std::nullopt;
   return Tiempo(h, mi, s);
}
bool Tiempo::operator==(const Tiempo& o) const { return aSegundos() == o.aSegundos(); }
bool Tiempo::operator!=(const Tiempo& o) const { return !(*this == o); }
bool Tiempo::operator<(const Tiempo& o) const { return aSegundos() < o.aSegundos(); }
bool Tiempo::operator<=(const Tiempo& o) const { return aSegundos() <= o.aSegundos(); }
bool Tiempo::operator>(const Tiempo& o) const { return aSegundos() > o.aSegundos(); }
bool Tiempo::operator>=(const Tiempo& o) const { return aSegundos() >= o.aSegundos(); }
std::ostream& operator<<(std::ostream& os, const Tiempo& t) { return os << t.toString(); }
