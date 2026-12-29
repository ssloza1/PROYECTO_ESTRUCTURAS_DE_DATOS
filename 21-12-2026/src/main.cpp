/***********************************************************************
 * Module:  main.cpp
 * Purpose: Punto de entrada del Sistema de Control de Asistencia Docente.
 *
 * Uso:  asistencia            -> usa datos.txt en la carpeta actual
 *       asistencia ruta.txt   -> usa otro archivo de datos
 ***********************************************************************/

#include "Consola.h"
#include "InterfazConsola.h"

#include <exception>
#include <iostream>

int main(int argc, char* argv[])
{
   consola::configurar();
   try
   {
      const std::string ruta = (argc > 1) ? argv[1] : "datos.txt";
      InterfazConsola interfaz(ruta);
      interfaz.ejecutar();
   }
   catch (const std::exception& e)
   {
      std::cerr << "Error inesperado: " << e.what() << "\n";
      return 1;
   }
   return 0;
}
