/***********************************************************************
 * Module:  Validaciones.h
 * Purpose: Funciones auxiliares (NO es una clase de dominio): validacion
 *          de cedula ecuatoriana, textos con tildes/ñ mediante expresiones
 *          regulares, normalizacion UTF-8 y escape de campos de datos.txt.
 *          Se agrupan en un namespace para no introducir clases nuevas
 *          ajenas al UML.
 ***********************************************************************/

#ifndef VALIDACIONES_H
#define VALIDACIONES_H

#include <optional>
#include <string>
#include <vector>

namespace validacion
{
   // ---------- Cedula ecuatoriana (modulo 10) ----------
   // 10 digitos, provincia 01-24 o 30 (ecuatorianos registrados en el
   // exterior), tercer digito < 6 (persona natural) y digito verificador
   // calculado con coeficientes 2,1,2,1,2,1,2,1,2.
   bool esCedulaEcuatoriana(const std::string& cedula);

   // ---------- Textos ----------
   // Nombres o apellidos: una o mas palabras de letras (A-Z, a-z, vocales
   // con tilde, Ü/ü, Ñ/ñ) separadas por un unico espacio. Usa std::wregex.
   bool esNombrePropio(const std::string& textoUtf8);
   bool esSoloDigitos(const std::string& texto);
   // Telefono ecuatoriano: solo digitos, 9 digitos iniciando en 0 (convencional)
   // o 10 digitos iniciando en 09 (celular).
   bool esTelefono(const std::string& texto);
   // Carnet institucional: prefijo fijo L0040 seguido de exactamente 4 digitos (ej. L00401234).
   extern const std::string PREFIJO_CARNET;
   bool esSufijoCarnet(const std::string& texto);
   bool esIdCarnet(const std::string& texto);
   // Codigo NRC: exactamente 5 digitos numericos, de 10000 a 99999.
   bool esCodigoNRC(const std::string& texto);
   // Materia nueva (E10/E11): de 2 a 80 caracteres (no bytes), UTF-8 valido,
   // palabras de letras separadas por un espacio y, como maximo, un bloque final
   // de cifras separado por espacio ("Programación 2", "Cálculo 1", "POO").
   // Rechaza "123456", "ESTRUCTURAS123", "123Estructuras", "@@@" y "---".
   bool esNombreMateria(const std::string& textoUtf8);
   // Regla anterior (letras/cifras y espacios, hasta 160 bytes). Solo se usa al
   // cargar datos guardados para no perder NRC antiguos.
   bool esNombreMateriaHeredado(const std::string& textoUtf8);
   // Mayusculas iniciales en cada palabra, conectores en minuscula (de, del, la,
   // y...) y siglas conservadas: "eStrUCtUra De DaTos" -> "Estructura de Datos",
   // "programación POO" -> "Programación POO". Ver criterio en Validaciones.cpp.
   std::string normalizarMateria(const std::string& textoUtf8);
   // Nombres y apellidos (E06): "StEvEN sOLÍs" -> "Steven Solís",
   // "jOsÉ mArÍA" -> "José María", "ana DE LA cruz" -> "Ana de la Cruz".
   std::string normalizarNombrePropio(const std::string& textoUtf8);
   // Caracteres visibles (puntos de codigo UTF-8), no bytes: "Á" cuenta 1.
   size_t contarCaracteres(const std::string& textoUtf8);
   // Un caracter que se puede escribir en un nombre o apellido (letra o espacio).
   bool esCaracterDeNombre(const std::string& caracterUtf8);
   // Opcion de menu (E01/E02): exactamente un digito ASCII entre 0 y maximo.
   // "01", "0001", "-1", "1.5", "+1", " 1x" y cadenas largas se rechazan.
   bool esOpcionMenu(const std::string& texto, int maximo);
   // Cantidad de NRC (E09): 1 a 2 cifras sin cero inicial, entre 1 y maximo.
   bool esCantidadNRC(const std::string& texto, int maximo);
   // Aula: letras/digitos con espacios simples o guiones; 1-30 caracteres.
   bool esAula(const std::string& textoUtf8);
   // Direccion: texto no vacio sin caracteres de control; 3-120 caracteres.
   bool esDireccion(const std::string& textoUtf8);

   // Elimina espacios iniciales/finales y colapsa espacios internos.
   std::string normalizarEspacios(const std::string& texto);
   // Convierte a entero si el texto es un entero decimal (con signo opcional) sin basura.
   std::optional<long long> aEntero(const std::string& texto);

   // ---------- UTF-8 ----------
   bool esUtf8Valido(const std::string& bytes);
   // Si los bytes no son UTF-8 valido, se interpretan como Windows-1252/Latin-1
   // (codificacion habitual de consolas Windows) y se convierten a UTF-8.
   std::string repararEntrada(const std::string& bytes);
   std::wstring utf8AWide(const std::string& utf8);
   std::string wideAUtf8(const std::wstring& w);
   // Minusculas ASCII sin tildes; conserva solo a-z, digitos y espacios.
   // "José Ñúñez" -> "jose nunez". Base del correo y comparacion de homonimos.
   std::string normalizarClave(const std::string& textoUtf8);
   std::vector<std::string> dividirPalabras(const std::string& texto);
}

namespace texto
{
   // Escape para el formato de datos.txt: '\\' -> "\\\\", '|' -> "\\p",
   // salto de linea -> "\\n", retorno de carro -> "\\r".
   std::string escapar(const std::string& valor);
   // Devuelve std::nullopt si la secuencia de escape es invalida.
   std::optional<std::string> desescapar(const std::string& valor);
   // Divide una linea por '|' (los '|' de los datos van escapados como \p).
   std::vector<std::string> dividirCampos(const std::string& linea);
}

#endif
