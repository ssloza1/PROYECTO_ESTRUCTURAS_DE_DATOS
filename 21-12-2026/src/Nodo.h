#ifndef __Control_Asistencia_Nodo_h
#define __Control_Asistencia_Nodo_h
#include <utility>
template <typename T>
class Nodo
{
public:
   // Constructores
   explicit Nodo(T docente) : docente(std::move(docente)), siguiente(nullptr), anterior(nullptr) {}
   Nodo(const Nodo&) = delete;
   Nodo& operator=(const Nodo&) = delete;
   Nodo(Nodo&&) = delete;
   Nodo& operator=(Nodo&&) = delete;
   ~Nodo() = default;   
   Nodo<T>* getSiguiente(void) const { return siguiente; }
   void setSiguiente(Nodo<T>* newSiguiente) { siguiente = newSiguiente; }
   Nodo<T>* getAnterior(void) const { return anterior; }
   void setAnterior(Nodo<T>* newAnterior) { anterior = newAnterior; }
   T& getDocente(void) { return docente; }
   const T& getDocente(void) const { return docente; }
   void setDocente(T newDocente) { docente = std::move(newDocente); }
private:
   // Atributos
   T docente;
   Nodo<T>* siguiente;
   Nodo<T>* anterior;
};
#endif
