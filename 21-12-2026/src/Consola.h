/***********************************************************************
 * Module:  Consola.h
 * Purpose: Funciones auxiliares de E/S de consola (no es clase de dominio).
 *          En Windows configura UTF-8 y lee la consola en UTF-16 para que
 *          tildes y ñ lleguen correctamente; en otros sistemas usa getline.
 ***********************************************************************/

#ifndef CONSOLA_H
#define CONSOLA_H

#include <cstddef>
#include <istream>
#include <ostream>
#include <string>

namespace consola
{
   // Tipo de campo para la lectura interactiva (enteros, no clases nuevas).
   const int CAMPO_LIBRE = 0;     // cualquier texto (con limite opcional)
   const int CAMPO_DIGITOS = 1;   // cifras 0-9 y comandos completos cancelar/salir
   const int CAMPO_DIAS = 3;      // cifras y comas
   const int CAMPO_NOMBRE = 2;    // letras, tildes, ñ y espacios simples (E05)

   // Activa UTF-8 en la consola de Windows (sin efecto en otros sistemas).
   void configurar(void);
   // Indica si el flujo es std::cin conectado a una terminal interactiva real.
   bool esInteractiva(const std::istream& in);
   // Procesa una secuencia de pulsaciones como en consola interactiva (para pruebas
   // deterministas del filtrado de digitos, Backspace, pegado y "cancelar").
   bool procesarEntradaInteractiva(const std::string& pulsacionesUtf8, std::ostream& out,
                                   std::string& linea, size_t maxCaracteres = 0,
                                   int tipoCampo = CAMPO_LIBRE);
   // Lee una linea completa. Devuelve false en fin de entrada (EOF / Ctrl+Z / Ctrl+D).
   // En consola interactiva soporta Backspace, permite escribir "cancelar" y bloquea en
   // silencio las letras. Si quedaron signos, decimales o cifras de más sin
   // borrar, la linea se devuelve terminada en '!' para que el campo pida corregirla.
   // En flujos no interactivos (pruebas / tuberias) usa std::getline sin truncar.
   bool leerLinea(std::istream& in, std::ostream& out, std::string& linea,
                  size_t maxCaracteres = 0, int tipoCampo = CAMPO_LIBRE);
   // Columnas visibles de la terminal (E19). Usa la consola real si existe, si no la
   // variable COLUMNS y, en ultimo caso, 80. El resultado queda entre 40 y 250.
   int anchoTerminal(void);
   // Sobrecarga compatible.
   bool leerLinea(std::istream& in, std::string& linea);
}

#endif
