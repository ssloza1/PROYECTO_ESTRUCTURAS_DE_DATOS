// Pruebas unitarias de Tiempo y Fecha.
#include "mini_test.h"
#include "../src/Fecha.h"
#include "../src/FranjaHoraria.h"
#include "../src/Tiempo.h"

// ---------------- Tiempo ----------------
TEST(Tiempo_constructor_por_defecto_es_medianoche)
{
   Tiempo t;
   CHECK_EQ(t.getHora(), 0); CHECK_EQ(t.getMinuto(), 0); CHECK_EQ(t.getSegundo(), 0);
}

TEST(Tiempo_constructor_valida_rangos)
{
   CHECK_NO_THROW(Tiempo(23, 59, 59));
   CHECK_THROWS(Tiempo(24, 0, 0));
   CHECK_THROWS(Tiempo(-1, 0, 0));
   CHECK_THROWS(Tiempo(10, 60, 0));
   CHECK_THROWS(Tiempo(10, 0, 60));
}

TEST(Tiempo_getters_setters_y_rechazo_sin_modificar)
{
   Tiempo t(8, 30, 15);
   t.setHora(9); CHECK_EQ(t.getHora(), 9);
   t.setMinuto(5); CHECK_EQ(t.getMinuto(), 5);
   t.setSegundo(59); CHECK_EQ(t.getSegundo(), 59);
   CHECK_THROWS(t.setHora(25)); CHECK_EQ(t.getHora(), 9);
   CHECK_THROWS(t.setMinuto(-1)); CHECK_EQ(t.getMinuto(), 5);
   CHECK_THROWS(t.setSegundo(61)); CHECK_EQ(t.getSegundo(), 59);
}

TEST(Tiempo_conversion_segundos_y_texto)
{
   Tiempo t(8, 50, 0);
   CHECK_EQ(t.aSegundos(), 8 * 3600 + 50 * 60);
   CHECK(Tiempo::desdeSegundos(t.aSegundos()) == t);
   CHECK_THROWS(Tiempo::desdeSegundos(86400));
   CHECK_EQ(t.toString(), std::string("08:50:00"));
   CHECK(Tiempo::desdeTexto("10:59:59").has_value());
   CHECK(*Tiempo::desdeTexto("07:05") == Tiempo(7, 5, 0));
   CHECK(!Tiempo::desdeTexto("7:05").has_value());
   CHECK(!Tiempo::desdeTexto("24:00:00").has_value());
   CHECK(!Tiempo::desdeTexto("ab:cd:ef").has_value());
}

TEST(Tiempo_comparaciones)
{
   Tiempo a(9, 0, 0), b(9, 0, 1);
   CHECK(a < b); CHECK(a <= b); CHECK(b > a); CHECK(b >= a); CHECK(a != b); CHECK(a == Tiempo(9, 0, 0));
}

// ---------------- Fecha ----------------
TEST(Fecha_validacion_calendario_real)
{
   CHECK(Fecha::esValida(29, 2, 2024));
   CHECK(!Fecha::esValida(29, 2, 2026));
   CHECK(!Fecha::esValida(29, 2, 1900));   // no bisiesto (divisible para 100)
   CHECK(Fecha::esValida(29, 2, 2000));    // bisiesto (divisible para 400)
   CHECK(!Fecha::esValida(31, 4, 2026));
   CHECK(!Fecha::esValida(0, 1, 2026));
   CHECK(!Fecha::esValida(1, 13, 2026));
   CHECK(!Fecha::esValida(1, 1, 1899));
   CHECK_THROWS(Fecha(31, 11, 2026));
   CHECK_EQ(Fecha::diasDelMes(2, 2028), 29);
}

TEST(Fecha_getters_setters_validan_y_no_modifican_si_falla)
{
   Fecha f(31, 1, 2026);
   CHECK_EQ(f.getDia(), 31); CHECK_EQ(f.getMes(), 1); CHECK_EQ(f.getAnio(), 2026);
   CHECK_THROWS(f.setMes(2));               // 31/02 no existe
   CHECK_EQ(f.getMes(), 1);
   f.setDia(28); f.setMes(2);
   CHECK_EQ(f.toString(), std::string("28/02/2026"));
   f.setAnio(2024); CHECK_EQ(f.getAnio(), 2024);
   CHECK_THROWS(f.setDia(30));
   f.establecer(2, 11, 2026);
   CHECK_EQ(f.toString(), std::string("02/11/2026"));
}

TEST(Fecha_dia_de_semana_ISO)
{
   CHECK_EQ(Fecha(2, 11, 2026).diaSemana(), 1);   // lunes
   CHECK_EQ(Fecha(3, 11, 2026).diaSemana(), 2);   // martes
   CHECK_EQ(Fecha(6, 11, 2026).diaSemana(), 5);   // viernes
   CHECK_EQ(Fecha(7, 11, 2026).diaSemana(), 6);   // sabado
   CHECK_EQ(Fecha(8, 11, 2026).diaSemana(), 7);   // domingo
   CHECK_EQ(Fecha(1, 1, 2000).diaSemana(), 6);    // sabado
   CHECK_EQ(Fecha(29, 2, 2024).diaSemana(), 4);   // jueves
}

TEST(Fecha_texto_y_comparaciones)
{
   CHECK(Fecha::desdeTexto("2/11/2026").has_value());
   CHECK(!Fecha::desdeTexto("31/02/2026").has_value());
   CHECK(!Fecha::desdeTexto("2026-11-02").has_value());
   CHECK(Fecha(1, 1, 2026) < Fecha(2, 1, 2026));
   CHECK(Fecha(31, 12, 2025) < Fecha(1, 1, 2026));
   CHECK(Fecha(2, 11, 2026) == *Fecha::desdeTexto("02/11/2026"));
}

TEST(Fecha_asociacion_con_FranjaHoraria_no_propietaria)
{
   FranjaHoraria f1 = FranjaHoraria::crearAutorizada(1);
   FranjaHoraria f2 = FranjaHoraria::crearAutorizada(2);
   Fecha f(2, 11, 2026);
   f.agregarFranjaHoraria(&f1);
   f.agregarFranjaHoraria(&f1);        // repetido ignorado
   f.agregarFranjaHoraria(nullptr);    // ignorado
   f.agregarFranjaHoraria(&f2);
   CHECK_EQ(f.getFranjaHorarias().size(), static_cast<size_t>(2));
   Fecha copia = f;                    // copiar no libera ni duplica franjas
   CHECK(copia == f);
   CHECK(copia.getFranjaHorarias()[0] == &f1);
}
