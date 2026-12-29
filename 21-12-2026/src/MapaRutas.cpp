/***********************************************************************
 * Module:  MapaRutas.cpp
 * Purpose: Implementacion del grafo de ejemplo y de Dijkstra manual.
 ***********************************************************************/

#include "MapaRutas.h"
#include "Validaciones.h"

#include <climits>

namespace
{
   std::string sinEspacios(const std::string& s)
   {
      std::string r;
      for (char c : s) if (c != ' ' && c != '\t') r.push_back(c);
      return r;
   }

   std::string minus(const std::string& s)
   {
      std::string r = s;
      for (char& c : r) if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
      return r;
   }
}

namespace mapa
{
   const std::vector<std::string>& aulas(void)
   {
      static const std::vector<std::string> nombres = { "G404", "G405", "G406", "G407", "Laboratorio 1" };
      return nombres;
   }

   const std::vector<std::string>& ubicaciones(void)
   {
      // Las aulas van primero y en el mismo orden: el indice i del mapa es el aula i+1 del menu.
      static const std::vector<std::string> nombres = [] {
         std::vector<std::string> v = aulas();
         v.push_back("Pasillo");
         v.push_back("Entrada");
         return v;
      }();
      return nombres;
   }

   std::string aulaDelCatalogo(const std::string& texto)
   {
      const int i = indiceUbicacion(texto);
      return (i >= 0 && i < static_cast<int>(aulas().size())) ? aulas()[static_cast<size_t>(i)] : std::string();
   }

   std::vector<std::vector<int>> matrizEjemplo(void)
   {
      const size_t n = ubicaciones().size();
      std::vector<std::vector<int>> m(n, std::vector<int>(n, SIN_CAMINO));
      // origen, destino, metros (caminos de doble sentido) - datos_mapa.txt de la segunda unidad
      const int caminos[][3] = {
         { 0, 1, 25 }, { 0, 4, 40 }, { 1, 2, 60 }, { 1, 5, 20 }, { 2, 3, 30 },
         { 3, 5, 25 }, { 3, 6, 50 }, { 4, 5, 30 }, { 4, 6, 80 }, { 5, 6, 35 } };
      for (const auto& c : caminos)
      {
         m[static_cast<size_t>(c[0])][static_cast<size_t>(c[1])] = c[2];
         m[static_cast<size_t>(c[1])][static_cast<size_t>(c[0])] = c[2];
      }
      return m;
   }

   int indiceUbicacion(const std::string& nombre)
   {
      // Se comparan sin espacios ni mayusculas: "laboratorio 1", "LABORATORIO1" y " g404 " valen.
      const std::string buscado = sinEspacios(minus(nombre));
      if (buscado.empty()) return -1;
      const auto& u = ubicaciones();
      for (size_t i = 0; i < u.size(); ++i)
         if (sinEspacios(minus(u[i])) == buscado) return static_cast<int>(i);
      // Nombres cortos de la version anterior del mapa (G4..G7, Lab1).
      static const char* const ALIAS[] = { "g4", "g5", "g6", "g7", "lab1" };
      for (size_t i = 0; i < 5; ++i)
         if (buscado == ALIAS[i]) return static_cast<int>(i);
      return -1;
   }

   int dijkstra(const std::vector<std::vector<int>>& m, int origen, int destino, std::vector<int>& ruta)
   {
      ruta.clear();
      const int n = static_cast<int>(m.size());
      if (origen < 0 || destino < 0 || origen >= n || destino >= n) return INALCANZABLE;
      if (origen == destino) { ruta.push_back(origen); return 0; }
      std::vector<int> dist(static_cast<size_t>(n), INT_MAX), previo(static_cast<size_t>(n), -1);
      std::vector<bool> visitado(static_cast<size_t>(n), false);
      dist[static_cast<size_t>(origen)] = 0;
      for (int vuelta = 0; vuelta < n; ++vuelta)
      {
         // Selecciona manualmente el no visitado con menor distancia (desempate: menor indice).
         int u = -1;
         for (int i = 0; i < n; ++i)
            if (!visitado[static_cast<size_t>(i)] && dist[static_cast<size_t>(i)] != INT_MAX &&
                (u == -1 || dist[static_cast<size_t>(i)] < dist[static_cast<size_t>(u)])) u = i;
         if (u == -1) break;
         visitado[static_cast<size_t>(u)] = true;
         if (u == destino) break;
         for (int v = 0; v < n; ++v)
         {
            const int w = m[static_cast<size_t>(u)][static_cast<size_t>(v)];
            if (w <= 0 || visitado[static_cast<size_t>(v)]) continue;
            const int nd = dist[static_cast<size_t>(u)] + w;
            if (nd < dist[static_cast<size_t>(v)]) { dist[static_cast<size_t>(v)] = nd; previo[static_cast<size_t>(v)] = u; }
         }
      }
      if (dist[static_cast<size_t>(destino)] == INT_MAX) return INALCANZABLE;
      std::vector<int> inversa;
      for (int v = destino; v != -1; v = previo[static_cast<size_t>(v)]) inversa.push_back(v);
      for (size_t i = inversa.size(); i-- > 0;) ruta.push_back(inversa[i]);
      return dist[static_cast<size_t>(destino)];
   }

   int rutaAlternativa(const std::vector<std::vector<int>>& m, int origen, int destino,
                       const std::vector<int>& principal, std::vector<int>& alternativa)
   {
      alternativa.clear();
      int mejor = INALCANZABLE;
      for (size_t i = 0; i + 1 < principal.size(); ++i)
      {
         std::vector<std::vector<int>> copia = m;
         const size_t a = static_cast<size_t>(principal[i]), b = static_cast<size_t>(principal[i + 1]);
         copia[a][b] = SIN_CAMINO;
         copia[b][a] = SIN_CAMINO;
         std::vector<int> ruta;
         const int d = dijkstra(copia, origen, destino, ruta);
         if (d == INALCANZABLE || ruta == principal) continue;
         if (mejor == INALCANZABLE || d < mejor) { mejor = d; alternativa = ruta; }
      }
      return mejor;
   }

   std::string rutaComoTexto(const std::vector<int>& ruta)
   {
      std::string r;
      for (size_t i = 0; i < ruta.size(); ++i)
      {
         if (i) r += " -> ";
         const int k = ruta[i];
         r += (k >= 0 && k < static_cast<int>(ubicaciones().size())) ? ubicaciones()[static_cast<size_t>(k)] : "?";
      }
      return r;
   }

   std::string sumaDeTramos(const std::vector<std::vector<int>>& m, const std::vector<int>& ruta)
   {
      if (ruta.size() < 2) return "0 m";
      std::string r;
      int total = 0;
      for (size_t i = 0; i + 1 < ruta.size(); ++i)
      {
         const int w = m[static_cast<size_t>(ruta[i])][static_cast<size_t>(ruta[i + 1])];
         total += w;
         r += (i ? " + " : "") + std::to_string(w);
      }
      return r + " = " + std::to_string(total) + " m";
   }

   bool rutaUsaArista(const std::vector<int>& ruta, int a, int b)
   {
      for (size_t i = 0; i + 1 < ruta.size(); ++i)
         if ((ruta[i] == a && ruta[i + 1] == b) || (ruta[i] == b && ruta[i + 1] == a)) return true;
      return false;
   }
}
