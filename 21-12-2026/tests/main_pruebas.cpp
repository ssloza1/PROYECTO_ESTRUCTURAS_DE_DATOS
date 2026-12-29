// Ejecutor de todas las pruebas. Uso: pruebas [filtro]
#include "mini_test.h"
#include "../src/Consola.h"

#include <filesystem>

int main(int argc, char* argv[])
{
   consola::configurar();
   const int r = mini_test::ejecutarTodo(argc > 1 ? argv[1] : "");
   // Las carpetas temporales de esta ejecucion quedan vacias: se quitan (solo si estan vacias).
   std::error_code ec;
   const auto tmp = std::filesystem::temp_directory_path(ec);
   if (!ec)
      for (const char* base : { "asistencia_u2_pruebas_", "asistencia_u2_e01_e20_" })
         std::filesystem::remove(tmp / (std::string(base) + mini_test::sufijoEjecucion()), ec);
   return r;
}
