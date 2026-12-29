/***********************************************************************
 * Module:  Validaciones.cpp
 * Purpose: Implementacion de funciones auxiliares de validacion y texto.
 ***********************************************************************/

#include "Validaciones.h"

#include <cctype>
#include <regex>
#include <sstream>

namespace
{
   // Clase de caracteres de letras en espanol (escapes \u para que el
   // archivo compile igual en MSVC, MinGW, g++ y clang++).
   const std::wstring LETRAS =
      L"A-Za-z"
      L"ÁÉÍÓÚÜÑ"   // Á É Í Ó Ú Ü Ñ
      L"áéíóúüñ";  // á é í ó ú ü ñ

   bool coincide(const std::string& utf8, const std::wstring& patron)
   {
      if (!validacion::esUtf8Valido(utf8)) return false;
      const std::wstring w = validacion::utf8AWide(utf8);
      return std::regex_match(w, std::wregex(patron));
   }

   void anexarUtf8(std::string& salida, char32_t cp)
   {
      if (cp < 0x80) salida.push_back(static_cast<char>(cp));
      else if (cp < 0x800)
      {
         salida.push_back(static_cast<char>(0xC0 | (cp >> 6)));
         salida.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
      }
      else if (cp < 0x10000)
      {
         salida.push_back(static_cast<char>(0xE0 | (cp >> 12)));
         salida.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
         salida.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
      }
      else
      {
         salida.push_back(static_cast<char>(0xF0 | (cp >> 18)));
         salida.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
         salida.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
         salida.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
      }
   }

   // Decodifica UTF-8 a puntos de codigo. Devuelve false si es invalido.
   bool decodificar(const std::string& s, std::u32string& out)
   {
      out.clear();
      size_t i = 0;
      while (i < s.size())
      {
         unsigned char c = static_cast<unsigned char>(s[i]);
         char32_t cp; int extra;
         if (c < 0x80) { cp = c; extra = 0; }
         else if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; extra = 1; }
         else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; extra = 2; }
         else if ((c & 0xF8) == 0xF0) { cp = c & 0x07; extra = 3; }
         else return false;
         for (int k = 1; k <= extra; ++k)
         {
            if (i + k >= s.size()) return false;
            unsigned char cc = static_cast<unsigned char>(s[i + k]);
            if ((cc & 0xC0) != 0x80) return false;
            cp = (cp << 6) | (cc & 0x3F);
         }
         // Rechaza codificaciones sobrelargas y sustitutos.
         if ((extra == 1 && cp < 0x80) || (extra == 2 && cp < 0x800) ||
             (extra == 3 && cp < 0x10000) || cp > 0x10FFFF ||
             (cp >= 0xD800 && cp <= 0xDFFF))
            return false;
         out.push_back(cp);
         i += extra + 1;
      }
      return true;
   }

   // Tabla Windows-1252 para 0x80-0x9F (resto coincide con Latin-1).
   const char32_t CP1252[32] = {
      0x20AC, 0xFFFD, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021,
      0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0xFFFD, 0x017D, 0xFFFD,
      0xFFFD, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014,
      0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0xFFFD, 0x017E, 0x0178 };

   // Mayusculas y minusculas de ASCII y Latin-1 (incluye Á, É, Í, Ó, Ú, Ü, Ñ).
   char32_t aMinuscula(char32_t c)
   {
      if (c >= 'A' && c <= 'Z') return c + 32;
      if (c >= 0xC0 && c <= 0xDE && c != 0xD7) return c + 0x20;
      return c;
   }

   char32_t aMayuscula(char32_t c)
   {
      if (c >= 'a' && c <= 'z') return c - 32;
      if (c >= 0xE0 && c <= 0xFE && c != 0xF7) return c - 0x20;
      return c;
   }

   char quitarTilde(char32_t cp)
   {
      switch (cp)
      {
      case 0xC1: case 0xC0: case 0xC4: case 0xC2: case 0xE1: case 0xE0: case 0xE4: case 0xE2: return 'a';
      case 0xC9: case 0xC8: case 0xCB: case 0xCA: case 0xE9: case 0xE8: case 0xEB: case 0xEA: return 'e';
      case 0xCD: case 0xCC: case 0xCF: case 0xCE: case 0xED: case 0xEC: case 0xEF: case 0xEE: return 'i';
      case 0xD3: case 0xD2: case 0xD6: case 0xD4: case 0xF3: case 0xF2: case 0xF6: case 0xF4: return 'o';
      case 0xDA: case 0xD9: case 0xDC: case 0xDB: case 0xFA: case 0xF9: case 0xFC: case 0xFB: return 'u';
      case 0xD1: case 0xF1: return 'n';
      default: break;
      }
      if (cp < 0x80)
      {
         char c = static_cast<char>(cp);
         if (std::isalpha(static_cast<unsigned char>(c))) return static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
         if (std::isdigit(static_cast<unsigned char>(c))) return c;
         if (c == ' ') return ' ';
      }
      return '\0';
   }
}

namespace validacion
{
   bool esCedulaEcuatoriana(const std::string& cedula)
   {
      if (cedula.size() != 10 || !esSoloDigitos(cedula)) return false;
      const int provincia = (cedula[0] - '0') * 10 + (cedula[1] - '0');
      if ((provincia < 1 || provincia > 24) && provincia != 30) return false;
      if (cedula[2] - '0' >= 6) return false;
      const int coef[9] = { 2, 1, 2, 1, 2, 1, 2, 1, 2 };
      int suma = 0;
      for (int i = 0; i < 9; ++i)
      {
         int p = (cedula[i] - '0') * coef[i];
         if (p >= 10) p -= 9;
         suma += p;
      }
      const int verificador = (10 - (suma % 10)) % 10;
      return verificador == cedula[9] - '0';
   }

   bool esNombrePropio(const std::string& textoUtf8)
   {
      if (textoUtf8.size() > 100) return false;
      return coincide(textoUtf8, L"[" + LETRAS + L"]{2,}( [" + LETRAS + L"]{2,})*");
   }

   bool esSoloDigitos(const std::string& texto)
   {
      if (texto.empty()) return false;
      return std::regex_match(texto, std::regex("[0-9]+"));
   }

   const std::string PREFIJO_CARNET = "L0040";

   bool esTelefono(const std::string& texto)
   {
      return std::regex_match(texto, std::regex("(0[0-9]{8})|(09[0-9]{8})"));
   }

   bool esSufijoCarnet(const std::string& texto)
   {
      return std::regex_match(texto, std::regex("[0-9]{4}"));
   }

   bool esIdCarnet(const std::string& texto)
   {
      return std::regex_match(texto, std::regex("L0040[0-9]{4}"));
   }

   bool esCodigoNRC(const std::string& texto)
   {
      return std::regex_match(texto, std::regex("[1-9][0-9]{4}"));
   }

   bool esNombreMateria(const std::string& textoUtf8)
   {
      // Se cuentan caracteres, no bytes: "Á" ocupa dos bytes pero es una sola letra.
      if (!esUtf8Valido(textoUtf8)) return false;
      const size_t n = contarCaracteres(textoUtf8);
      if (n < 2 || n > 80) return false;
      // Palabras de letras; las cifras solo como ultimo bloque separado por un espacio.
      return coincide(textoUtf8, L"[" + LETRAS + L"]+( [" + LETRAS + L"]+)*( [0-9]+)?");
   }

   bool esNombreMateriaHeredado(const std::string& textoUtf8)
   {
      if (textoUtf8.size() < 2 || textoUtf8.size() > 160) return false;
      return coincide(textoUtf8, L"[" + LETRAS + L"0-9]+( [" + LETRAS + L"0-9]+)*");
   }

   size_t contarCaracteres(const std::string& textoUtf8)
   {
      std::u32string cps;
      if (decodificar(textoUtf8, cps)) return cps.size();
      size_t n = 0;   // texto danado: se cuentan los bytes que inician caracter
      for (unsigned char c : textoUtf8) if ((c & 0xC0) != 0x80) ++n;
      return n;
   }

   bool esCaracterDeNombre(const std::string& caracterUtf8)
   {
      if (caracterUtf8 == " ") return true;
      return coincide(caracterUtf8, L"[" + LETRAS + L"]");
   }

   bool esOpcionMenu(const std::string& texto, int maximo)
   {
      return texto.size() == 1 && texto[0] >= '0' && texto[0] <= '9' && texto[0] - '0' <= maximo;
   }

   bool esCantidadNRC(const std::string& texto, int maximo)
   {
      if (!std::regex_match(texto, std::regex("[1-9][0-9]?"))) return false;
      return std::stoi(texto) <= maximo;
   }

   std::string normalizarNombrePropio(const std::string& textoUtf8)
   {
      // Particulas que van en minuscula dentro de un nombre ("Ana de la Cruz"),
      // salvo cuando abren el texto ("De la Torre").
      static const char* const PARTICULAS[] = { "de", "del", "la", "las", "los", "y", "e", "da", "van", "von" };
      const auto palabras = dividirPalabras(normalizarEspacios(repararEntrada(textoUtf8)));
      std::string r;
      for (size_t i = 0; i < palabras.size(); ++i)
      {
         std::u32string cps;
         if (!decodificar(palabras[i], cps)) return normalizarEspacios(textoUtf8);
         for (char32_t& c : cps) c = aMinuscula(c);
         bool particula = false;
         if (i > 0)
         {
            std::string ascii;
            for (char32_t c : cps) ascii.push_back(c < 0x80 ? static_cast<char>(c) : '?');
            for (const char* p : PARTICULAS) particula = particula || ascii == p;
         }
         if (!particula && !cps.empty()) cps[0] = aMayuscula(cps[0]);
         if (i) r.push_back(' ');
         for (char32_t c : cps) anexarUtf8(r, c);
      }
      return r;
   }

   std::string normalizarMateria(const std::string& textoUtf8)
   {
      // Criterio de siglas (E10): una palabra escrita TODA en mayusculas, de 2 a 5
      // letras y que no sea conector se conserva tal cual (POO, TIC, II). Si toda la
      // materia viene en mayusculas y tiene varias palabras ("BASES DE DATOS") no se
      // interpreta como siglas: es el teclado en mayusculas y se normaliza.
      static const char* const CONECTORES[] = { "de", "del", "la", "las", "los", "el", "y", "e", "o", "u",
                                                "en", "a", "al", "con", "para", "por", "sin" };
      const auto palabras = dividirPalabras(normalizarEspacios(repararEntrada(textoUtf8)));
      bool todoMayusculas = true;
      for (const auto& p : palabras)
      {
         std::u32string cps;
         if (!decodificar(p, cps)) return normalizarEspacios(textoUtf8);
         for (char32_t c : cps)
            if (aMayuscula(c) != c) todoMayusculas = false;   // hay al menos una minuscula
      }
      std::string r;
      for (size_t i = 0; i < palabras.size(); ++i)
      {
         std::u32string cps;
         decodificar(palabras[i], cps);
         std::string asciiMin;
         bool mayus = true, letras = true;
         for (char32_t c : cps)
         {
            if (aMayuscula(c) != c) mayus = false;
            if (aMayuscula(c) == c && aMinuscula(c) == c) letras = false;   // cifra u otro
            const char32_t m = aMinuscula(c);
            asciiMin.push_back(m < 0x80 ? static_cast<char>(m) : '?');
         }
         bool conector = false;
         for (const char* c : CONECTORES) conector = conector || asciiMin == c;
         const bool sigla = letras && mayus && cps.size() >= 2 && cps.size() <= 5 && !conector &&
                            (!todoMayusculas || palabras.size() == 1);
         if (!sigla)
         {
            for (char32_t& c : cps) c = aMinuscula(c);
            if (!(conector && i > 0) && !cps.empty()) cps[0] = aMayuscula(cps[0]);
         }
         if (i) r.push_back(' ');
         for (char32_t c : cps) anexarUtf8(r, c);
      }
      return r;
   }

   bool esAula(const std::string& textoUtf8)
   {
      if (textoUtf8.empty() || textoUtf8.size() > 60) return false;
      return coincide(textoUtf8, L"[" + LETRAS + L"0-9]+([ -][" + LETRAS + L"0-9]+)*");
   }

   bool esDireccion(const std::string& textoUtf8)
   {
      if (!esUtf8Valido(textoUtf8)) return false;
      const std::wstring w = utf8AWide(textoUtf8);
      if (w.size() < 3 || w.size() > 120) return false;
      for (wchar_t c : w)
         if (c < 0x20 || c == 0x7F) return false;
      return normalizarEspacios(textoUtf8) == textoUtf8;
   }

   std::string normalizarEspacios(const std::string& texto)
   {
      std::string r;
      bool espacio = false;
      for (char c : texto)
      {
         if (c == ' ' || c == '\t')
         {
            espacio = !r.empty();
            continue;
         }
         if (espacio) { r.push_back(' '); espacio = false; }
         r.push_back(c);
      }
      return r;
   }

   std::optional<long long> aEntero(const std::string& texto)
   {
      if (!std::regex_match(texto, std::regex("[+-]?[0-9]{1,15}"))) return std::nullopt;
      return std::stoll(texto);
   }

   bool esUtf8Valido(const std::string& bytes)
   {
      std::u32string tmp;
      return decodificar(bytes, tmp);
   }

   std::string repararEntrada(const std::string& bytes)
   {
      if (esUtf8Valido(bytes)) return bytes;
      std::string r;
      for (unsigned char c : bytes)
      {
         char32_t cp = c;
         if (c >= 0x80 && c <= 0x9F) cp = CP1252[c - 0x80];
         anexarUtf8(r, cp);
      }
      return r;
   }

   std::wstring utf8AWide(const std::string& utf8)
   {
      std::u32string cps;
      if (!decodificar(utf8, cps)) return std::wstring();
      std::wstring w;
      for (char32_t cp : cps)
      {
         if (sizeof(wchar_t) == 2 && cp > 0xFFFF)
         {
            cp -= 0x10000;
            w.push_back(static_cast<wchar_t>(0xD800 + (cp >> 10)));
            w.push_back(static_cast<wchar_t>(0xDC00 + (cp & 0x3FF)));
         }
         else
            w.push_back(static_cast<wchar_t>(cp));
      }
      return w;
   }

   std::string wideAUtf8(const std::wstring& w)
   {
      std::string r;
      for (size_t i = 0; i < w.size(); ++i)
      {
         char32_t cp = static_cast<char32_t>(w[i]);
         if (sizeof(wchar_t) == 2 && cp >= 0xD800 && cp <= 0xDBFF && i + 1 < w.size())
         {
            char32_t bajo = static_cast<char32_t>(w[i + 1]);
            cp = 0x10000 + ((cp - 0xD800) << 10) + (bajo - 0xDC00);
            ++i;
         }
         anexarUtf8(r, cp);
      }
      return r;
   }

   std::string normalizarClave(const std::string& textoUtf8)
   {
      std::u32string cps;
      if (!decodificar(repararEntrada(textoUtf8), cps)) return std::string();
      std::string r;
      for (char32_t cp : cps)
      {
         char c = quitarTilde(cp);
         if (c != '\0') r.push_back(c);
      }
      return normalizarEspacios(r);
   }

   std::vector<std::string> dividirPalabras(const std::string& t)
   {
      std::vector<std::string> palabras;
      std::istringstream ss(t);
      std::string p;
      while (ss >> p) palabras.push_back(p);
      return palabras;
   }
}

namespace texto
{
   std::string escapar(const std::string& valor)
   {
      std::string r;
      for (char c : valor)
      {
         switch (c)
         {
         case '\\': r += "\\\\"; break;
         case '|':  r += "\\p"; break;
         case '\n': r += "\\n"; break;
         case '\r': r += "\\r"; break;
         default:   r.push_back(c);
         }
      }
      return r;
   }

   std::optional<std::string> desescapar(const std::string& valor)
   {
      std::string r;
      for (size_t i = 0; i < valor.size(); ++i)
      {
         if (valor[i] != '\\') { r.push_back(valor[i]); continue; }
         if (i + 1 >= valor.size()) return std::nullopt;
         switch (valor[++i])
         {
         case '\\': r.push_back('\\'); break;
         case 'p':  r.push_back('|'); break;
         case 'n':  r.push_back('\n'); break;
         case 'r':  r.push_back('\r'); break;
         default:   return std::nullopt;
         }
      }
      return r;
   }

   std::vector<std::string> dividirCampos(const std::string& linea)
   {
      std::vector<std::string> campos;
      std::string actual;
      for (char c : linea)
      {
         if (c == '|') { campos.push_back(actual); actual.clear(); }
         else actual.push_back(c);
      }
      campos.push_back(actual);
      return campos;
   }
}
