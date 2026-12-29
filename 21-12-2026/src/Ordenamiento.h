/***********************************************************************
 * Module:  Ordenamiento.h
 * Purpose: Segunda unidad. Funciones auxiliares (NO son clases):
 *          - mergeSort: Merge Sort ESTABLE implementado manualmente sobre
 *            un vector de referencias (punteros). Nunca toca las listas
 *            dobles originales y no usa std::sort ni std::stable_sort.
 *          - limiteInferior / limiteSuperior: busqueda binaria manual de
 *            los limites [primero >= clave, primero > clave) en un vector
 *            ya ordenado, para devolver TODAS las coincidencias.
 *
 * Complejidad: mergeSort O(n log n) tiempo, O(n) memoria auxiliar.
 *              limites O(log n) cada uno.
 *
 * Estabilidad: al mezclar, ante elementos equivalentes se toma primero el
 * de la mitad izquierda (se toma el derecho solo si menor(der, izq)), por
 * lo que se conserva el orden relativo previo.
 ***********************************************************************/

#ifndef ORDENAMIENTO_H
#define ORDENAMIENTO_H

#include <cstddef>
#include <vector>

namespace ordenamiento
{
   template <typename T, typename Menor>
   void mezclar(std::vector<T>& v, std::vector<T>& aux, size_t ini, size_t medio, size_t fin, Menor& menor)
   {
      size_t i = ini, j = medio, k = ini;
      while (i < medio && j < fin)
      {
         if (menor(v[j], v[i])) aux[k++] = v[j++];   // solo si el derecho es estrictamente menor
         else aux[k++] = v[i++];                      // empate: gana el izquierdo (estable)
      }
      while (i < medio) aux[k++] = v[i++];
      while (j < fin) aux[k++] = v[j++];
      for (size_t p = ini; p < fin; ++p) v[p] = aux[p];
   }

   template <typename T, typename Menor>
   void mergeSortRec(std::vector<T>& v, std::vector<T>& aux, size_t ini, size_t fin, Menor& menor)
   {
      if (fin - ini < 2) return;
      const size_t medio = ini + (fin - ini) / 2;
      mergeSortRec(v, aux, ini, medio, menor);
      mergeSortRec(v, aux, medio, fin, menor);
      mezclar(v, aux, ini, medio, fin, menor);
   }

   // Ordena v de forma estable segun menor(a, b).
   template <typename T, typename Menor>
   void mergeSort(std::vector<T>& v, Menor menor)
   {
      if (v.size() < 2) return;
      std::vector<T> aux(v.size());
      mergeSortRec(v, aux, 0, v.size(), menor);
   }

   // Primer indice i tal que !(menorQueClave(v[i])); v debe estar ordenado.
   // menorQueClave(x) == true  <=>  x < clave.
   template <typename T, typename MenorQueClave>
   size_t limiteInferior(const std::vector<T>& v, MenorQueClave menorQueClave, int* pasos = nullptr)
   {
      size_t bajo = 0, alto = v.size();
      while (bajo < alto)
      {
         const size_t medio = bajo + (alto - bajo) / 2;
         if (pasos) ++*pasos;
         if (menorQueClave(v[medio])) bajo = medio + 1;
         else alto = medio;
      }
      return bajo;
   }

   // Primer indice i tal que clave < v[i].  claveMenorQue(x) == true <=> clave < x.
   template <typename T, typename ClaveMenorQue>
   size_t limiteSuperior(const std::vector<T>& v, ClaveMenorQue claveMenorQue, int* pasos = nullptr)
   {
      size_t bajo = 0, alto = v.size();
      while (bajo < alto)
      {
         const size_t medio = bajo + (alto - bajo) / 2;
         if (pasos) ++*pasos;
         if (claveMenorQue(v[medio])) alto = medio;
         else bajo = medio + 1;
      }
      return bajo;
   }
}

#endif
