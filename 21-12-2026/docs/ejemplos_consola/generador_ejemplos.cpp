/***********************************************************************
 * generador_ejemplos.cpp  (herramienta de documentacion, no es parte del
 * programa ni de las pruebas). Ejecuta el programa REAL con un reloj fijo
 * y entradas escritas, y guarda la consola tal como sale. Lo escrito por
 * el usuario se muestra en la misma linea, como en una terminal.
 *
 * Compilar desde la carpeta del proyecto:
 *   g++ -std=c++17 -Isrc (todos los .cpp de src excepto main.cpp) docs/ejemplos_consola/generador_ejemplos.cpp -o gen
 *   ./gen docs/ejemplos_consola
 * Usa solo datos FICTICIOS en archivos temporales.
 ***********************************************************************/
#include "../../src/InterfazConsola.h"

#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <streambuf>

namespace
{
   // Flujo de entrada que, al leer cada caracter, lo copia en la salida (eco).
   class EntradaConEco : public std::streambuf
   {
   public:
      EntradaConEco(const std::string& datos, std::ostream& eco) : datos(datos), pos(0), eco(eco) {}
   protected:
      int_type underflow() override { return pos < datos.size() ? traits_type::to_int_type(datos[pos]) : traits_type::eof(); }
      int_type uflow() override
      {
         if (pos >= datos.size()) return traits_type::eof();
         const char c = datos[pos++];
         eco << c;
         return traits_type::to_int_type(c);
      }
   private:
      std::string datos;
      size_t pos;
      std::ostream& eco;
   };

   void ejecutar(const std::string& carpeta, const std::string& nombre, const std::string& datosIniciales,
                 const Fecha& f, const Tiempo& t, const std::string& entradas, int ancho)
   {
      const std::string ruta = carpeta + "/_tmp_" + nombre + ".txt";
      { std::ofstream(ruta, std::ios::binary) << datosIniciales; }
      std::ostringstream salida;
      EntradaConEco buf(entradas, salida);
      std::istream in(&buf);
      {
         InterfazConsola s(ruta, in, salida);
         s.setReloj([f, t](Fecha& ff, Tiempo& tt) { ff = f; tt = t; });
         s.setAnchoConsola(ancho);
         s.ejecutar();
      }
      std::string texto = salida.str();
      // La ruta temporal no aporta nada al ejemplo.
      for (size_t p; (p = texto.find(ruta)) != std::string::npos;) texto.replace(p, ruta.size(), "datos_demo.txt");
      std::ofstream(carpeta + "/" + nombre + ".txt", std::ios::binary)
         << "Ejemplo real generado con el programa (reloj fijo " << f << " " << t << ", ancho " << ancho
         << " columnas, datos ficticios).\n\n" << texto;
      std::remove(ruta.c_str());
      std::remove((ruta + ".tmp").c_str());
   }

   const std::string BASE_SOLIS =
      "[META]\nversion|3\nsiguienteNRC|32504\n[DOCENTES]\n"
      "1700000027|Fernando|Solis|puembo|0987654321|L00401245|fsolis@espe.edu.ec|1\n"
      "[FRANJAS]\n1|07:00:00|09:00:00|10|1\n2|09:00:00|11:00:00|10|1\n3|11:00:00|13:00:00|10|1\n4|13:00:00|15:00:00|10|1\n"
      "[NRC]\n32500|Estructura de Datos|G404|1,3,5|1700000027|2|14/12/2026\n"
      "32501|Estructura de Datos|G405|1,3,5|1700000027|1|14/12/2026\n"
      "32502|POO|G406|1,2,3,4|1700000027|3|14/12/2026\n32503|Fundamentos de Programación|-|-|-|-|-\n"
      "[HISTORIAL_NRC]\n[ASISTENCIAS]\n"
      "1700000027|32501|16/12/2026|07:00:00|-|0|Estructura de Datos|G405|07:00:00|09:00:00\n";
} // namespace

int main(int argc, char* argv[])
{
   const std::string carpeta = argc > 1 ? argv[1] : ".";
   // E15: registro en una sola operacion (primero se responde n, luego s).
   ejecutar(carpeta, "E15_registro_docente", "", Fecha(18, 12, 2026), Tiempo(10, 0, 0),
            "1\n1\n1700000050\nStEvEN\nsOLÍs\nab\nQuito centro\n0891234567\n0991234567\n0001\nn\n"
            "1\n1700000050\nStEvEN\nsOLÍs\nQuito centro\n0991234567\n0001\ns\n"
            "1\n1700000068\nsantiago\nSOLÍS\nCumbayá\n022345678\n0001\n0002\ns\n0\n0\n", 100);
   // E14/E16/E13: asignacion con aviso temprano del lunes lleno y menu de aulas.
   ejecutar(carpeta, "E13_E14_E16_asignacion", BASE_SOLIS, Fecha(18, 12, 2026), Tiempo(10, 0, 0),
            "1\n5\n1700000027\n32503\n1\n5\n2\n3\n\n2\n4\ns\n0\n0\n", 100);
   // E17: miercoles 16/12/2026 a las 08:55 (salida de 07-09 y entrada de 09-11) y 07:11.
   ejecutar(carpeta, "E17_marcacion_0855", BASE_SOLIS, Fecha(16, 12, 2026), Tiempo(8, 55, 0),
            "2\n2\n1700000027\ns\n1\n1700000027\ns\n0\n0\n", 100);
   ejecutar(carpeta, "E17_marcacion_0711_rechazada", BASE_SOLIS, Fecha(18, 12, 2026), Tiempo(7, 11, 0),
            "2\n1\n1700000027\n0\n0\n", 100);
   // E19: tablas a 80 columnas y dibujo del arbol B+.
   std::ifstream pb(carpeta + "/../../ejemplos/prueba_bplus.txt", std::ios::binary);
   std::stringstream ss; ss << pb.rdbuf();
   ejecutar(carpeta, "E19_tablas_80_columnas_y_arbol_BPlus", ss.str(), Fecha(18, 12, 2026), Tiempo(10, 0, 0),
            "3\n4\n0\n4\n6\n5\n21/12/2026\n23/12/2026\nEstructura de Datos\n0\n0\n", 80);
   // E20: grafo, ruta minima y alternativa de Entrada a G404.
   ejecutar(carpeta, "E20_grafo_y_rutas", "", Fecha(18, 12, 2026), Tiempo(10, 0, 0),
            "4\n7\nENTRADA\ng404\n0\n0\n", 100);
   // Demostracion completa del caso Fernando Solis (aceptacion 2): base limpia.
   ejecutar(carpeta, "sesion_demo_solis", "", Fecha(14, 12, 2026), Tiempo(6, 0, 0),
            "1\n1\n1700000027\nFernando\nSolis\npuembo\n0987654321\n1245\ns\n"
            "4\n5\nEstructura de Datos\nEstructura de Datos\nPOO\nFundamentos de Programación\nRedes\ns\n"
            "5\n1700000027\n32500\n1,3,5\n2\n1\ns\n"
            "5\n1700000027\n32501\n1,3,5\n1\n2\ns\n"
            "5\n1700000027\n32502\n1,2,3,4\n3\n3\ns\n"
            "5\n1700000027\n32503\n1\n5\n3\n4\ns\n"
            "0\n4\n1\n1700000027\n0\n0\n", 100);
   std::cout << "Ejemplos generados en " << carpeta << "\n";
   return 0;
}
