#include "Consola.h"
#include "Validaciones.h"
#include <cstdlib>
#include <iostream>
#include <vector>
#if defined(_WIN32)
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <windows.h>
#else
#  include <sys/ioctl.h>
#  include <termios.h>
#  include <unistd.h>
#endif
namespace
{
   bool esComando(const std::string& texto, bool admitirPrefijo)
   {
      if (texto.empty() || texto.size() > 8) return false;
      std::string t = texto;
      for (char& c : t)
         if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
      for (const std::string palabra : {"cancelar", "salir"})
         if (admitirPrefijo ? palabra.compare(0, t.size(), t) == 0 : palabra == t) return true;
      return false;
   }
   
   class EstadoLineaInteractiva
   {
   public:
      // Atributos
      std::vector<std::string> caracteres;
      size_t maxCaracteres;
      int tipoCampo;
      std::string comando;
      bool contaminada;
      size_t longitudAlRechazo;
      // Constructor
      EstadoLineaInteractiva(size_t maxC, int tipo)
         : caracteres(), maxCaracteres(maxC), tipoCampo(tipo),
           contaminada(false), longitudAlRechazo(0) {}
      std::string unir(void) const
      {
         std::string s;
         for (const auto& c : caracteres) s += c;
         return s;
      }
      void retroceso(std::ostream& out)
      {
         if (!comando.empty())
         {
            comando.pop_back();
            return;
         }
         if (!caracteres.empty())
         {
            caracteres.pop_back();   
            out << "\b \b" << std::flush;
         }
         
         if (contaminada && caracteres.size() <= longitudAlRechazo)
         {
            contaminada = false;
            longitudAlRechazo = 0;
         }
      }
      void rechazar(void)
      {
         if (!contaminada)
         {
            contaminada = true;
            longitudAlRechazo = caracteres.size();
         }
      }
      void aceptar(const std::string& ch, std::ostream& out)
      {
         caracteres.push_back(ch);
         out << ch << std::flush;
      }
      void agregarCaracter(const std::string& ch, std::ostream& out)
      {
         const bool dentroDeLimite = (maxCaracteres == 0 || caracteres.size() + 1 <= maxCaracteres);
         if (tipoCampo == consola::CAMPO_NOMBRE)
         {
            
            if (caracteres.size() == 1 && caracteres[0] == "0") return;
            if (ch == "0" && caracteres.empty()) { aceptar(ch, out); return; }
            if (!validacion::esCaracterDeNombre(ch)) return;
            if (ch == " " && (caracteres.empty() || caracteres.back() == " ")) return;
            if (!dentroDeLimite) { rechazar(); return; }
            aceptar(ch, out);
            return;
         }
         if (tipoCampo == consola::CAMPO_DIGITOS || tipoCampo == consola::CAMPO_DIAS)
         {
            if ((ch.size() == 1 && ch[0] >= '0' && ch[0] <= '9') ||
                (tipoCampo == consola::CAMPO_DIAS && ch == ","))
            {
               comando.clear();
               if (dentroDeLimite) aceptar(ch, out);
               else rechazar();
               return;
            }
            if (validacion::esCaracterDeNombre(ch))
            {
               if (caracteres.empty() && !contaminada)
               {
                  if (esComando(comando + ch, true)) comando += ch;
                  else comando.clear();
               }
               return;  
            }
            comando.clear();
            rechazar(); 
            return;
         }
         if (dentroDeLimite || (!contaminada && esComando(unir() + ch, true))) aceptar(ch, out);
         else rechazar();
      }
      std::string finalizar(std::ostream& out) const
      {
         if (esComando(comando, false))
         {
            out << comando << "\n" << std::flush;
            return comando;
         }
         out << "\n" << std::flush;
         const std::string base = validacion::repararEntrada(unir());
         return contaminada ? (base + "!") : base;
      }
   };
#if defined(_WIN32)
   class GuardiaModoConsola
   {
   public:
      // Atributos
      HANDLE h;
      DWORD modoOriginal;
      // Constructor
      GuardiaModoConsola(HANDLE handle, DWORD modo) : h(handle), modoOriginal(modo)
      {
         DWORD nuevo = modo & ~static_cast<DWORD>(ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT);
         nuevo |= ENABLE_PROCESSED_INPUT;
         SetConsoleMode(h, nuevo);
      }
      ~GuardiaModoConsola()
      {
         SetConsoleMode(h, modoOriginal);
      }
   };
#else
   class GuardiaTermios
   {
   public:
      // Atributos
      termios original;
      bool activo;
      // Constructor
      GuardiaTermios() : original{}, activo(false)
      {
         if (tcgetattr(STDIN_FILENO, &original) == 0)
         {
            termios crudo = original;
            crudo.c_lflag &= ~static_cast<tcflag_t>(ICANON | ECHO);
            crudo.c_cc[VMIN] = 1;
            crudo.c_cc[VTIME] = 0;
            if (tcsetattr(STDIN_FILENO, TCSANOW, &crudo) == 0) activo = true;
         }
      }
      ~GuardiaTermios()
      {
         if (activo) tcsetattr(STDIN_FILENO, TCSANOW, &original);
      }
   };
#endif
}
namespace consola
{
   void configurar(void)
   {
#if defined(_WIN32)
      SetConsoleOutputCP(CP_UTF8);
      SetConsoleCP(CP_UTF8);
#endif
   }
   int anchoTerminal(void)
   {
      int ancho = 0;
#if defined(_WIN32)
      CONSOLE_SCREEN_BUFFER_INFO info;
      if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info))
         ancho = info.srWindow.Right - info.srWindow.Left + 1;
#else
      winsize w{};
      if (isatty(STDOUT_FILENO) && ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == 0) ancho = w.ws_col;
#endif
      if (ancho <= 0)
      {
         const char* columnas = std::getenv("COLUMNS");
         if (columnas) ancho = std::atoi(columnas);
      }
      if (ancho <= 0) ancho = 80;
      if (ancho < 40) ancho = 40;
      if (ancho > 250) ancho = 250;
      return ancho;
   }
   bool esInteractiva(const std::istream& in)
   {
      if (&in != &std::cin) return false;
#if defined(_WIN32)
      HANDLE h = GetStdHandle(STD_INPUT_HANDLE);
      DWORD modo = 0;
      return h != INVALID_HANDLE_VALUE && GetConsoleMode(h, &modo) != 0;
#else
      return isatty(STDIN_FILENO) != 0;
#endif
   }
   bool procesarEntradaInteractiva(const std::string& pulsacionesUtf8, std::ostream& out,
                                   std::string& linea, size_t maxCaracteres, int tipoCampo)
   {
      EstadoLineaInteractiva estado(maxCaracteres, tipoCampo);
      size_t i = 0;
      while (i < pulsacionesUtf8.size())
      {
         unsigned char b = static_cast<unsigned char>(pulsacionesUtf8[i]);
         if (b == 0x1A || b == 0x04)
         {
            if (estado.caracteres.empty() && !estado.contaminada) { out << "\n" << std::flush; return false; }
            ++i;
            continue;
         }
         if (b == '\r' || b == '\n')
         {
            linea = estado.finalizar(out);
            return true;
         }
         if (b == '\b' || b == 0x7F)
         {
            estado.retroceso(out);
            ++i;
            continue;
         }
         if (b < 0x20)
         {
            ++i;
            continue;
         }
         size_t extra = (b < 0x80) ? 0 : ((b & 0xE0) == 0xC0) ? 1 : ((b & 0xF0) == 0xE0) ? 2 : 3;
         std::string ch(1, static_cast<char>(b));
         for (size_t k = 0; k < extra && (i + 1) < pulsacionesUtf8.size(); ++k)
            ch.push_back(pulsacionesUtf8[++i]);
         estado.agregarCaracter(ch, out);
         ++i;
      }
      if (estado.caracteres.empty() && estado.comando.empty() && !estado.contaminada) return false;
      linea = estado.finalizar(out);
      return true;
   }
   bool leerLinea(std::istream& in, std::ostream& out, std::string& linea,
                  size_t maxCaracteres, int tipoCampo)
   {
#if defined(_WIN32)
      if (&in == &std::cin)
      {
         HANDLE h = GetStdHandle(STD_INPUT_HANDLE);
         DWORD modo = 0;
         if (h != INVALID_HANDLE_VALUE && GetConsoleMode(h, &modo))
         {
            GuardiaModoConsola guardia(h, modo);
            EstadoLineaInteractiva estado(maxCaracteres, tipoCampo);
            for (;;)
            {
               wchar_t wc = 0;
               DWORD leidos = 0;
               if (!ReadConsoleW(h, &wc, 1, &leidos, nullptr) || leidos == 0) return false;
               if (wc == 0x1A || wc == 0x04)   
               {
                  if (estado.caracteres.empty() && !estado.contaminada) { out << "\n" << std::flush; return false; }
                  continue;
               }
               if (wc == L'\r' || wc == L'\n')
               {
                  linea = estado.finalizar(out);
                  return true;
               }
               if (wc == L'\b' || wc == 0x7F)  
               {
                  estado.retroceso(out);
                  continue;
               }
               if (wc < 0x20) continue;        
               std::wstring wch(1, wc);
               if (wc >= 0xD800 && wc <= 0xDBFF)
               {
                  wchar_t bajo = 0;
                  DWORD leidos2 = 0;
                  if (ReadConsoleW(h, &bajo, 1, &leidos2, nullptr) && leidos2 == 1)
                     wch.push_back(bajo);
               }
               estado.agregarCaracter(validacion::wideAUtf8(wch), out);
            }
         }
      }
#else
      if (&in == &std::cin && isatty(STDIN_FILENO))
      {
         GuardiaTermios guardia;
         if (guardia.activo)
         {
            EstadoLineaInteractiva estado(maxCaracteres, tipoCampo);
            for (;;)
            {
               unsigned char b = 0;
               ssize_t n = read(STDIN_FILENO, &b, 1);
               if (n <= 0) return false;
               if (b == 0x04)   
               {
                  if (estado.caracteres.empty() && !estado.contaminada) { out << "\n" << std::flush; return false; }
                  continue;
               }
               if (b == 0x1B)   
               {
                  termios t = guardia.original;
                  t.c_lflag &= ~static_cast<tcflag_t>(ICANON | ECHO);
                  t.c_cc[VMIN] = 0;
                  t.c_cc[VTIME] = 1;
                  tcsetattr(STDIN_FILENO, TCSANOW, &t);
                  unsigned char sig = 0;
                  while (read(STDIN_FILENO, &sig, 1) > 0) {}
                  t.c_cc[VMIN] = 1;
                  t.c_cc[VTIME] = 0;
                  tcsetattr(STDIN_FILENO, TCSANOW, &t);
                  continue;
               }
               if (b == '\r' || b == '\n')
               {
                  linea = estado.finalizar(out);
                  return true;
               }
               if (b == 0x7F || b == '\b')
               {
                  estado.retroceso(out);
                  continue;
               }
               if (b < 0x20) continue;
               int extra = (b < 0x80) ? 0 : ((b & 0xE0) == 0xC0) ? 1 : ((b & 0xF0) == 0xE0) ? 2 : 3;
               std::string ch(1, static_cast<char>(b));
               for (int i = 0; i < extra; ++i)
               {
                  unsigned char cb = 0;
                  if (read(STDIN_FILENO, &cb, 1) == 1) ch.push_back(static_cast<char>(cb));
               }
               estado.agregarCaracter(validacion::repararEntrada(ch), out);
            }
         }
      }
#endif
      if (!std::getline(in, linea)) return false;
      if (!linea.empty() && linea.back() == '\r') linea.pop_back();
      linea = validacion::repararEntrada(linea);
      return true;
   }
   bool leerLinea(std::istream& in, std::string& linea)
   {
      return leerLinea(in, std::cout, linea, 0, CAMPO_LIBRE);
   }
}
