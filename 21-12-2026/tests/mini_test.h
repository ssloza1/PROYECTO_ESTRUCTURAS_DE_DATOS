/***********************************************************************
 * Module:  mini_test.h
 * Purpose: Micro-framework de pruebas unitarias sin dependencias externas
 *          (compila igual en Windows con MinGW/MSVC y en Linux).
 *          TEST(nombre) { CHECK(cond); CHECK_EQ(a, b); CHECK_THROWS(expr); }
 ***********************************************************************/

#ifndef MINI_TEST_H
#define MINI_TEST_H

#include <chrono>
#include <functional>
#include <random>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace mini_test
{
   class Caso
   {
   public:
      std::string nombre;
      std::function<void()> fn;
   };

   // Sufijo unico por ejecucion para las carpetas temporales: asi dos ejecuciones
   // simultaneas (por ejemplo make sanitizers y CMake a la vez) no comparten archivos.
   inline const std::string& sufijoEjecucion()
   {
      static const std::string s = std::to_string(static_cast<unsigned long long>(
         std::chrono::steady_clock::now().time_since_epoch().count()) % 1000000007ULL) + "_" +
         std::to_string(std::random_device{}() % 100000U);
      return s;
   }

   inline std::vector<Caso>& casos() { static std::vector<Caso> v; return v; }
   inline int& fallosCaso() { static int f = 0; return f; }
   inline int& comprobaciones() { static int c = 0; return c; }

   class Registro
   {
   public:
      Registro(const std::string& n, std::function<void()> f) { casos().push_back({ n, std::move(f) }); }
   };

   inline void fallo(const char* archivo, int linea, const std::string& msg)
   {
      ++fallosCaso();
      std::cout << "    FALLO " << archivo << ":" << linea << ": " << msg << "\n";
   }

   template <typename A, typename B>
   std::string describir(const A& a, const B& b)
   {
      std::ostringstream os;
      os << "obtenido [" << a << "] esperado [" << b << "]";
      return os.str();
   }

   inline int ejecutarTodo(const std::string& filtro = "")
   {
      int ok = 0, mal = 0;
      for (auto& c : casos())
      {
         if (!filtro.empty() && c.nombre.find(filtro) == std::string::npos) continue;
         fallosCaso() = 0;
         try { c.fn(); }
         catch (const std::exception& e) { fallo(__FILE__, __LINE__, std::string("excepcion no esperada: ") + e.what()); }
         catch (...) { fallo(__FILE__, __LINE__, "excepcion desconocida"); }
         if (fallosCaso() == 0) { ++ok; std::cout << "[ OK ] " << c.nombre << "\n"; }
         else { ++mal; std::cout << "[FALLA] " << c.nombre << "\n"; }
      }
      std::cout << "\n==== RESUMEN: " << ok << " pruebas aprobadas, " << mal << " fallidas, "
                << comprobaciones() << " comprobaciones ====\n";
      return mal == 0 ? 0 : 1;
   }
}

#define MT_CONCAT2(a, b) a##b
#define MT_CONCAT(a, b) MT_CONCAT2(a, b)
#define TEST(nombre)                                                                   \
   static void MT_CONCAT(prueba_, nombre)();                                           \
   static mini_test::Registro MT_CONCAT(registro_, nombre)(#nombre, MT_CONCAT(prueba_, nombre)); \
   static void MT_CONCAT(prueba_, nombre)()

#define CHECK(cond)                                                                    \
   do { ++mini_test::comprobaciones();                                                 \
        if (!(cond)) mini_test::fallo(__FILE__, __LINE__, "CHECK(" #cond ")"); } while (0)

#define CHECK_EQ(a, b)                                                                 \
   do { ++mini_test::comprobaciones(); const auto va_ = (a); const auto vb_ = (b);             \
        if (!(va_ == vb_)) mini_test::fallo(__FILE__, __LINE__,                        \
            std::string(#a " == " #b ": ") + mini_test::describir(va_, vb_)); } while (0)

#define CHECK_THROWS(expr)                                                             \
   do { ++mini_test::comprobaciones(); bool lanzo_ = false;                            \
        try { (void)(expr); } catch (...) { lanzo_ = true; }                           \
        if (!lanzo_) mini_test::fallo(__FILE__, __LINE__, "se esperaba excepcion: " #expr); } while (0)

#define CHECK_NO_THROW(expr)                                                           \
   do { ++mini_test::comprobaciones();                                                 \
        try { (void)(expr); } catch (const std::exception& e_) {                       \
           mini_test::fallo(__FILE__, __LINE__, std::string("excepcion: ") + e_.what()); } } while (0)

#endif
