// Pruebas unitarias e de integracion de Nodo<T> y ListaDoble<T>.
#include "mini_test.h"
#include "../src/Docente.h"
#include "../src/ListaDoble.h"

#include <sstream>
#include <type_traits>

namespace
{
   // Tipo que cuenta instancias vivas para detectar fugas o dobles liberaciones.
   class Contado
   {
   public:
      static int vivos;
      int valor;
      explicit Contado(int v = 0) : valor(v) { ++vivos; }
      Contado(const Contado& o) : valor(o.valor) { ++vivos; }
      Contado(Contado&& o) noexcept : valor(o.valor) { ++vivos; }
      Contado& operator=(const Contado&) = default;
      Contado& operator=(Contado&&) = default;
      ~Contado() { --vivos; }
      bool operator==(const Contado& o) const { return valor == o.valor; }
   };
   int Contado::vivos = 0;

   // Verifica coherencia de enlaces en ambos sentidos y del tamano.
   template <typename T>
   bool enlacesCoherentes(const ListaDoble<T>& l)
   {
      int cuenta = 0;
      Nodo<T>* previo = nullptr;
      for (Nodo<T>* n = l.getCabeza(); n; n = n->getSiguiente())
      {
         if (n->getAnterior() != previo) return false;
         previo = n; ++cuenta;
      }
      return previo == l.getCola() && cuenta == l.getTamano();
   }

   std::string contenido(const ListaDoble<int>& l)
   {
      std::string s;
      for (Nodo<int>* n = l.getCabeza(); n; n = n->getSiguiente()) s += std::to_string(n->getDocente());
      return s;
   }
}

static_assert(!std::is_copy_constructible<ListaDoble<int>>::value, "copia superficial prohibida");
static_assert(!std::is_copy_assignable<ListaDoble<int>>::value, "asignacion por copia prohibida");
static_assert(std::is_move_constructible<ListaDoble<int>>::value, "movimiento permitido");
static_assert(!std::is_copy_constructible<Nodo<int>>::value, "un nodo no se copia");

TEST(Nodo_constructor_y_getters_setters)
{
   Nodo<int> a(5), b(7);
   CHECK_EQ(a.getDocente(), 5);
   CHECK(a.getSiguiente() == nullptr);
   CHECK(a.getAnterior() == nullptr);
   a.setSiguiente(&b); b.setAnterior(&a);
   CHECK(a.getSiguiente() == &b);
   CHECK(b.getAnterior() == &a);
   a.setDocente(9);
   CHECK_EQ(a.getDocente(), 9);
   a.getDocente() = 11;   // acceso por referencia
   CHECK_EQ(a.getDocente(), 11);
}

TEST(Nodo_con_Docente_como_T)
{
   Nodo<Docente> n(Docente("1712345675", "Ana", "Mora", "Quito centro", "0991234567", "L00400001"));
   CHECK_EQ(n.getDocente().getCedula(), std::string("1712345675"));
   n.getDocente().setActivo(false);
   CHECK(!n.getDocente().getActivo());
}

TEST(ListaDoble_vacia)
{
   ListaDoble<int> l;
   CHECK(l.getCabeza() == nullptr);
   CHECK(l.getCola() == nullptr);
   CHECK_EQ(l.getTamano(), 0);
   CHECK(l.estaVacia());
   CHECK(l.buscar(1) == nullptr);
   CHECK(!l.eliminar(1));
   std::ostringstream os; l.imprimir(os);
   CHECK_EQ(os.str(), std::string("(lista vacia)\n"));
}

TEST(ListaDoble_insertar_al_final_y_enlaces)
{
   ListaDoble<int> l;
   for (int i = 1; i <= 5; ++i) l.insertar(i);
   CHECK_EQ(l.getTamano(), 5);
   CHECK_EQ(contenido(l), std::string("12345"));
   CHECK_EQ(l.getCabeza()->getDocente(), 1);
   CHECK_EQ(l.getCola()->getDocente(), 5);
   CHECK(enlacesCoherentes(l));
}

TEST(ListaDoble_buscar)
{
   ListaDoble<int> l;
   l.insertar(10); l.insertar(20); l.insertar(30);
   CHECK(l.buscar(20) == l.getCabeza()->getSiguiente());
   CHECK(l.buscar(99) == nullptr);
   CHECK(l.buscarSi([](int v) { return v > 15; })->getDocente() == 20);
}

TEST(ListaDoble_eliminar_cabeza_medio_cola_unico)
{
   ListaDoble<int> l;
   for (int i = 1; i <= 5; ++i) l.insertar(i);
   CHECK(l.eliminar(1)); CHECK_EQ(contenido(l), std::string("2345")); CHECK(enlacesCoherentes(l));
   CHECK(l.eliminar(5)); CHECK_EQ(contenido(l), std::string("234")); CHECK(enlacesCoherentes(l));
   CHECK(l.eliminar(3)); CHECK_EQ(contenido(l), std::string("24")); CHECK(enlacesCoherentes(l));
   CHECK(!l.eliminar(3));
   CHECK(l.eliminar(2)); CHECK(l.eliminar(4));
   CHECK(l.estaVacia()); CHECK(l.getCabeza() == nullptr); CHECK(l.getCola() == nullptr);
   l.insertar(8);
   CHECK(l.getCabeza() == l.getCola());
   CHECK(enlacesCoherentes(l));
}

TEST(ListaDoble_eliminarNodo_solo_si_pertenece)
{
   ListaDoble<int> a, b;
   a.insertar(1); a.insertar(2); b.insertar(3);
   CHECK(!a.eliminarNodo(b.getCabeza()));
   CHECK(a.eliminarNodo(a.getCola()));
   CHECK_EQ(contenido(a), std::string("1"));
   CHECK_EQ(b.getTamano(), 1);
}

TEST(ListaDoble_estabilidad_de_direcciones)
{
   ListaDoble<int> l;
   l.insertar(1); l.insertar(2); l.insertar(3);
   int* direccion = &l.buscar(2)->getDocente();
   l.eliminar(1); l.eliminar(3); l.insertar(4); l.insertar(5);
   CHECK(direccion == &l.buscar(2)->getDocente());
   CHECK_EQ(*direccion, 2);
}

TEST(ListaDoble_imprimir_y_mostrarRecursivo)
{
   ListaDoble<int> l;
   l.insertar(7); l.insertar(8); l.insertar(9);
   std::ostringstream it, rec, parcial;
   l.imprimir(it);
   CHECK_EQ(it.str(), std::string("1. 7\n2. 8\n3. 9\n"));
   l.mostrarRecursivo(l.getCabeza(), rec);
   CHECK_EQ(rec.str(), std::string("7\n8\n9\n"));
   l.mostrarRecursivo(l.getCabeza()->getSiguiente(), parcial);
   CHECK_EQ(parcial.str(), std::string("8\n9\n"));
   std::ostringstream nada;
   l.mostrarRecursivo(nullptr, nada);
   CHECK(nada.str().empty());
}

TEST(ListaDoble_memoria_sin_fugas_ni_doble_liberacion)
{
   const int antes = Contado::vivos;
   {
      ListaDoble<Contado> l;
      for (int i = 0; i < 100; ++i) l.insertar(Contado(i));
      CHECK_EQ(Contado::vivos - antes, 100);
      CHECK(l.eliminar(Contado(50)));
      CHECK_EQ(Contado::vivos - antes, 99);
      ListaDoble<Contado> movida(std::move(l));      // transfiere nodos
      CHECK(l.estaVacia());
      CHECK_EQ(movida.getTamano(), 99);
      ListaDoble<Contado> otra;
      otra.insertar(Contado(-1));
      otra = std::move(movida);                      // libera lo anterior de 'otra'
      CHECK_EQ(Contado::vivos - antes, 99);
      CHECK(enlacesCoherentes(otra));
      otra.vaciar();
      CHECK_EQ(Contado::vivos - antes, 0);
      otra.insertar(Contado(1));
   }
   CHECK_EQ(Contado::vivos, antes);                 // destructor libero todo
}

TEST(ListaDoble_de_Docentes_busqueda_por_identidad)
{
   ListaDoble<Docente> l;
   l.insertar(Docente("1712345675", "Ana", "Mora", "Quito centro", "0991234567", "L00400001"));
   l.insertar(Docente("1700000019", "Luis", "Paz", "Quito norte", "0991234568", "L00400002"));
   Docente sonda; sonda.setCedula("1700000019");
   Nodo<Docente>* n = l.buscar(sonda);
   CHECK(n != nullptr);
   CHECK_EQ(n->getDocente().getNombre(), std::string("Luis"));
   CHECK(l.eliminar(sonda));
   CHECK_EQ(l.getTamano(), 1);
}
