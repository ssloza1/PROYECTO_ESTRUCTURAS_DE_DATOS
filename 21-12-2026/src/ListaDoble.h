#ifndef __Control_Asistencia_ListaDoble_h
#define __Control_Asistencia_ListaDoble_h
#include "Nodo.h"
#include <iostream>
#include <utility>
template <typename T>
class ListaDoble
{
public:
   // Constructores
   ListaDoble() : cabeza(nullptr), cola(nullptr), tamano(0) {}
   ~ListaDoble() { vaciar(); }
   ListaDoble(const ListaDoble&) = delete;
   ListaDoble& operator=(const ListaDoble&) = delete;
   ListaDoble(ListaDoble&& otra) noexcept : cabeza(otra.cabeza), cola(otra.cola), tamano(otra.tamano)
   {
      otra.cabeza = otra.cola = nullptr;
      otra.tamano = 0;
   }
   ListaDoble& operator=(ListaDoble&& otra) noexcept
   {
      if (this != &otra)
      {
         vaciar();
         cabeza = otra.cabeza; cola = otra.cola; tamano = otra.tamano;
         otra.cabeza = otra.cola = nullptr;
         otra.tamano = 0;
      }
      return *this;
   }
   
   void insertar(T dato)
   {
      Nodo<T>* nuevo = new Nodo<T>(std::move(dato));
      if (cola == nullptr)
         cabeza = cola = nuevo;
      else
      {
         nuevo->setAnterior(cola);
         cola->setSiguiente(nuevo);
         cola = nuevo;
      }
      ++tamano;
   }
   
   bool eliminar(T dato)
   {
      Nodo<T>* n = buscar(dato);
      if (n == nullptr) return false;
      desenlazarYBorrar(n);
      return true;
   }
   
   bool eliminarNodo(Nodo<T>* objetivo)
   {
      for (Nodo<T>* n = cabeza; n != nullptr; n = n->getSiguiente())
         if (n == objetivo) { desenlazarYBorrar(n); return true; }
      return false;
   }
   Nodo<T>* buscar(T dato) const
   {
      for (Nodo<T>* n = cabeza; n != nullptr; n = n->getSiguiente())
         if (n->getDocente() == dato) return n;
      return nullptr;
   }
   template <typename Predicado>
   Nodo<T>* buscarSi(Predicado pred) const
   {
      for (Nodo<T>* n = cabeza; n != nullptr; n = n->getSiguiente())
         if (pred(n->getDocente())) return n;
      return nullptr;
   }
   
   void imprimir(std::ostream& os = std::cout) const
   {
      if (cabeza == nullptr) { os << "(lista vacia)\n"; return; }
      int i = 1;
      for (Nodo<T>* n = cabeza; n != nullptr; n = n->getSiguiente(), ++i)
         os << i << ". " << n->getDocente() << "\n";
   }
   
   void mostrarRecursivo(Nodo<T>* actual, std::ostream& os = std::cout) const
   {
      if (actual == nullptr) return;
      os << actual->getDocente() << "\n";
      mostrarRecursivo(actual->getSiguiente(), os);
   }
   Nodo<T>* getCabeza(void) const { return cabeza; }
   Nodo<T>* getCola(void) const { return cola; }
   int getTamano(void) const { return tamano; }
   bool estaVacia(void) const { return tamano == 0; }
   void vaciar(void)
   {
      Nodo<T>* n = cabeza;
      while (n != nullptr)
      {
         Nodo<T>* sig = n->getSiguiente();
         delete n;
         n = sig;
      }
      cabeza = cola = nullptr;
      tamano = 0;
   }
private:
   void desenlazarYBorrar(Nodo<T>* n)
   {
      if (n->getAnterior()) n->getAnterior()->setSiguiente(n->getSiguiente());
      else cabeza = n->getSiguiente();
      if (n->getSiguiente()) n->getSiguiente()->setAnterior(n->getAnterior());
      else cola = n->getAnterior();
      delete n;
      --tamano;
   }
   // Atributos
   Nodo<T>* cabeza;
   Nodo<T>* cola;
   int tamano;
};
#endif
