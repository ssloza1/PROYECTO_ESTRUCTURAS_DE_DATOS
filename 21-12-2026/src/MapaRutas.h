/***********************************************************************
 * Module:  MapaRutas.h
 * Purpose: Segunda unidad. Funciones auxiliares (NO son clases) para el
 *          grafo de busqueda de rutas.
 *
 * Mapa FICTICIO y FIJO reutilizado de la segunda unidad (datos_mapa.txt):
 * siete ubicaciones y diez caminos con distancias positivas en metros. Es
 * solo un EJEMPLO; no representa el plano real de la universidad. No hay
 * administracion del mapa (no se agregan ni eliminan nodos o aristas).
 *
 * E13/E20: las cinco primeras ubicaciones son el UNICO catalogo de aulas del
 * sistema (G404, G405, G406, G407 y Laboratorio 1). La asignacion de NRC y
 * Dijkstra leen la misma lista, asi que no pueden desalinearse. Entrada y
 * Pasillo son solo puntos de paso para las rutas. Los nombres cortos de la
 * version anterior (G4, G5, G6, G7, Lab1) se siguen aceptando al escribir.
 *
 * Representacion: matriz de adyacencia std::vector<std::vector<int>>,
 * 0 = sin camino directo. Dijkstra manual O(V^2) (adecuado para pocas
 * ubicaciones), sin colas de prioridad de la biblioteca.
 *
 * Ruta alternativa: se toma la ruta minima P. Para cada arista (u,v) de P
 * se ejecuta Dijkstra sobre una copia de la matriz SIN esa arista; entre
 * todas las rutas obtenidas que sean distintas de P se elige la de menor
 * distancia (desempate: la que se encontro primero). Es la idea de la
 * segunda mejor ruta de Yen con k = 2.
 ***********************************************************************/

#ifndef MAPA_RUTAS_H
#define MAPA_RUTAS_H

#include <string>
#include <vector>

namespace mapa
{
   const int SIN_CAMINO = 0;
   const int INALCANZABLE = -1;

   // Catalogo de aulas compartido (E13): G404, G405, G406, G407, Laboratorio 1.
   const std::vector<std::string>& aulas(void);
   // Nombre del catalogo para un texto escrito por el usuario (sin distinguir
   // mayusculas ni espacios, acepta G4..Lab1); "" si no es un aula del catalogo.
   std::string aulaDelCatalogo(const std::string& texto);
   // Nombres de las ubicaciones del mapa ficticio (indices 0..n-1): aulas + Pasillo y Entrada.
   const std::vector<std::string>& ubicaciones(void);
   // Matriz de distancias del mapa ficticio.
   std::vector<std::vector<int>> matrizEjemplo(void);
   // Indice de una ubicacion (sin distinguir mayusculas) o -1 si no existe.
   int indiceUbicacion(const std::string& nombre);
   // Dijkstra: distancia minima de origen a destino o INALCANZABLE. ruta recibe
   // los indices de la ruta (incluye origen y destino). Origen == destino -> 0.
   int dijkstra(const std::vector<std::vector<int>>& m, int origen, int destino, std::vector<int>& ruta);
   // Ruta alternativa distinta de 'principal' (ver encabezado). INALCANZABLE si no existe.
   int rutaAlternativa(const std::vector<std::vector<int>>& m, int origen, int destino,
                       const std::vector<int>& principal, std::vector<int>& alternativa);
   // "G404 -> G405 -> Pasillo"
   std::string rutaComoTexto(const std::vector<int>& ruta);
   // "35 + 20 + 25 = 80 m" con los pesos reales de la matriz.
   std::string sumaDeTramos(const std::vector<std::vector<int>>& m, const std::vector<int>& ruta);
   // true si la arista (a,b) forma parte de la ruta (en cualquier sentido).
   bool rutaUsaArista(const std::vector<int>& ruta, int a, int b);
}

#endif
