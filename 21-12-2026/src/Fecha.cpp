#include "Fecha.h"
#include "FranjaHoraria.h"
#include <algorithm>
#include <cstdio>
#include <regex>
#include <stdexcept>
Fecha::Fecha() : dia(1), mes(1), anio(2000) {}
Fecha::Fecha(int d, int m, int a) : dia(1), mes(1), anio(2000)
{
   establecer(d, m, a);
}
int Fecha::getDia(void) const { return dia; }
void Fecha::setDia(int newDia) { establecer(newDia, mes, anio); }
int Fecha::getMes(void) const { return mes; }
void Fecha::setMes(int newMes) { establecer(dia, newMes, anio); }
int Fecha::getAnio(void) const { return anio; }
void Fecha::setAnio(int newAnio) { establecer(dia, mes, newAnio); }
void Fecha::establecer(int d, int m, int a)
{
   if (!esValida(d, m, a))
      throw std::invalid_argument("Fecha inexistente: " + std::to_string(d) + "/" +
                                  std::to_string(m) + "/" + std::to_string(a));
   dia = d; mes = m; anio = a;
}
const std::vector<FranjaHoraria*>& Fecha::getFranjaHorarias(void) const { return franjaHorarias; }
void Fecha::agregarFranjaHoraria(FranjaHoraria* franja)
{
   if (franja == nullptr) return;
   if (std::find(franjaHorarias.begin(), franjaHorarias.end(), franja) == franjaHorarias.end())
      franjaHorarias.push_back(franja);
}
bool Fecha::esBisiesto(int a) { return (a % 4 == 0 && a % 100 != 0) || a % 400 == 0; }
int Fecha::diasDelMes(int m, int a)
{
   static const int dias[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
   if (m < 1 || m > 12) return 0;
   return (m == 2 && esBisiesto(a)) ? 29 : dias[m - 1];
}
bool Fecha::esValida(int d, int m, int a)
{
   return a >= 1900 && a <= 9999 && m >= 1 && m <= 12 && d >= 1 && d <= diasDelMes(m, a);
}
int Fecha::diaSemana(void) const
{
   static const int t[12] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
   int a = anio;
   if (mes < 3) a -= 1;
   const int w = (a + a / 4 - a / 100 + a / 400 + t[mes - 1] + dia) % 7;
   return w == 0 ? 7 : w;
}
std::string Fecha::toString(void) const
{
   char buf[16];
   std::snprintf(buf, sizeof(buf), "%02d/%02d/%04d", dia, mes, anio);
   return buf;
}
std::optional<Fecha> Fecha::desdeTexto(const std::string& t)
{
   std::smatch m;
   if (!std::regex_match(t, m, std::regex("([0-9]{1,2})/([0-9]{1,2})/([0-9]{4})"))) return std::nullopt;
   const int d = std::stoi(m[1].str()), me = std::stoi(m[2].str()), a = std::stoi(m[3].str());
   if (!esValida(d, me, a)) return std::nullopt;
   return Fecha(d, me, a);
}
bool Fecha::operator==(const Fecha& o) const { return dia == o.dia && mes == o.mes && anio == o.anio; }
bool Fecha::operator!=(const Fecha& o) const { return !(*this == o); }
bool Fecha::operator<=(const Fecha& o) const { return !(o < *this); }
bool Fecha::operator<(const Fecha& o) const
{
   if (anio != o.anio) return anio < o.anio;
   if (mes != o.mes) return mes < o.mes;
   return dia < o.dia;
}
std::ostream& operator<<(std::ostream& os, const Fecha& f) { return os << f.toString(); }
