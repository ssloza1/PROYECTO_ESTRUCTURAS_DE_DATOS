// Pruebas unitarias de FranjaHoraria, NRC y RegistroAsistencia.
#include "mini_test.h"
#include "../src/Docente.h"
#include "../src/FranjaHoraria.h"
#include "../src/NRC.h"
#include "../src/RegistroAsistencia.h"

// ---------------- FranjaHoraria ----------------
TEST(Franja_getters_setters)
{
   FranjaHoraria f(9, Tiempo(9, 0, 0), Tiempo(11, 0, 0));
   CHECK_EQ(f.getIdFranja(), 9);
   f.setIdFranja(2); CHECK_EQ(f.getIdFranja(), 2);
   CHECK(f.getHoraInicio() == Tiempo(9, 0, 0));
   CHECK(f.getHoraFin() == Tiempo(11, 0, 0));
   CHECK_EQ(f.getToleranciaMinutos(), 10);
   f.setToleranciaMinutos(5); CHECK_EQ(f.getToleranciaMinutos(), 5);
   CHECK_THROWS(f.setToleranciaMinutos(60));
   CHECK_THROWS(f.setToleranciaMinutos(-1));
   CHECK(f.getActivo());
   f.setActivo(false); CHECK(!f.getActivo());
   f.setHoraFin(Tiempo(12, 0, 0)); CHECK(f.getHoraFin() == Tiempo(12, 0, 0));
   f.setHoraInicio(Tiempo(10, 0, 0)); CHECK(f.getHoraInicio() == Tiempo(10, 0, 0));
   CHECK_THROWS(f.setHoraInicio(Tiempo(12, 0, 0)));
   CHECK_THROWS(f.setHoraFin(Tiempo(9, 0, 0)));
   CHECK_THROWS(FranjaHoraria(1, Tiempo(11, 0, 0), Tiempo(9, 0, 0)));
}

TEST(Franja_autorizadas)
{
   CHECK_EQ(FranjaHoraria::crearAutorizada(1).toString(), std::string("07:00-09:00"));
   CHECK_EQ(FranjaHoraria::crearAutorizada(2).toString(), std::string("09:00-11:00"));
   CHECK_EQ(FranjaHoraria::crearAutorizada(3).toString(), std::string("11:00-13:00"));
   CHECK_EQ(FranjaHoraria::crearAutorizada(4).toString(), std::string("13:00-15:00"));
   CHECK_THROWS(FranjaHoraria::crearAutorizada(0));
   CHECK_THROWS(FranjaHoraria::crearAutorizada(8));
   CHECK(FranjaHoraria::crearAutorizada(3).esAutorizada());
   CHECK(!FranjaHoraria(2, Tiempo(9, 0, 0), Tiempo(10, 0, 0)).esAutorizada());
}

TEST(Franja_contieneHora_intervalo_semiabierto)
{
   FranjaHoraria f = FranjaHoraria::crearAutorizada(2);
   CHECK(!f.contieneHora(Tiempo(8, 59, 59)));
   CHECK(f.contieneHora(Tiempo(9, 0, 0)));
   CHECK(f.contieneHora(Tiempo(10, 59, 59)));
   CHECK(!f.contieneHora(Tiempo(11, 0, 0)));
}

TEST(Franja_ventana_entrada_limites_exactos_09h00)
{
   FranjaHoraria f = FranjaHoraria::crearAutorizada(2);   // 09:00-11:00
   CHECK(!f.validarVentanaEntrada(Tiempo(8, 49, 59)));
   CHECK(f.validarVentanaEntrada(Tiempo(8, 50, 0)));      // extremo incluido
   CHECK(f.validarVentanaEntrada(Tiempo(9, 0, 0)));
   CHECK(f.validarVentanaEntrada(Tiempo(9, 10, 0)));      // extremo incluido
   CHECK(!f.validarVentanaEntrada(Tiempo(9, 10, 1)));
   CHECK(f.inicioVentanaEntrada() == Tiempo(8, 50, 0));
   CHECK(f.finVentanaEntrada() == Tiempo(9, 10, 0));
}

TEST(Franja_ventana_salida_limites_exactos_11h00)
{
   FranjaHoraria f = FranjaHoraria::crearAutorizada(2);   // fin 11:00
   CHECK(!f.validarVentanaSalida(Tiempo(10, 49, 59)));
   CHECK(f.validarVentanaSalida(Tiempo(10, 50, 0)));
   CHECK(f.validarVentanaSalida(Tiempo(10, 59, 59)));
   CHECK(f.validarVentanaSalida(Tiempo(11, 0, 0)));
   CHECK(f.finVentanaSalida() == Tiempo(11, 10, 0));
}

TEST(Franja_inactiva_no_habilita_marcacion)
{
   FranjaHoraria f = FranjaHoraria::crearAutorizada(1);
   f.setActivo(false);
   CHECK(!f.validarVentanaEntrada(Tiempo(7, 0, 0)));
   CHECK(!f.validarVentanaSalida(Tiempo(8, 55, 0)));
}

TEST(Franja_superposicion_consecutivas_no_se_solapan)
{
   const FranjaHoraria f1 = FranjaHoraria::crearAutorizada(1), f2 = FranjaHoraria::crearAutorizada(2);
   CHECK(!f1.seSuperponeCon(f2));
   CHECK(!f2.seSuperponeCon(f1));
   CHECK(f1.seSuperponeCon(FranjaHoraria::crearAutorizada(1)));
   CHECK(FranjaHoraria(9, Tiempo(8, 0, 0), Tiempo(10, 0, 0)).seSuperponeCon(f1));
}

TEST(Franja_ventanas_de_clases_seguidas_se_tocan_sin_ser_conflicto)
{
   // Salida de 07-09 (08:50:00-09:10:00) y entrada de 09-11 (08:50:00-09:10:00) se solapan.
   const FranjaHoraria f1 = FranjaHoraria::crearAutorizada(1), f2 = FranjaHoraria::crearAutorizada(2);
   CHECK(f1.validarVentanaSalida(Tiempo(8, 55, 0)));
   CHECK(f2.validarVentanaEntrada(Tiempo(8, 55, 0)));
   CHECK(!f1.seSuperponeCon(f2));   // las horas lectivas no se superponen
}

TEST(Franja_asociacion_fechas_sin_repetidos)
{
   FranjaHoraria f = FranjaHoraria::crearAutorizada(1);
   f.agregarFecha(Fecha(4, 11, 2026));
   f.agregarFecha(Fecha(2, 11, 2026));
   f.agregarFecha(Fecha(2, 11, 2026));
   CHECK_EQ(f.getFechas().size(), static_cast<size_t>(2));
   CHECK(f.getFechas()[0] == Fecha(2, 11, 2026));   // ordenadas
   CHECK(f.tieneFecha(Fecha(4, 11, 2026)));
   f.limpiarFechas();
   CHECK(f.getFechas().empty());
}

// ---------------- NRC ----------------
TEST(NRC_getters_setters)
{
   NRC n(15477, "Programación II", "B-204", { 5, 1, 3 });
   CHECK_EQ(n.getNrc(), 15477);
   CHECK_EQ(n.getNombreMateria(), std::string("Programación II"));
   CHECK_EQ(n.getAula(), std::string("B-204"));
   CHECK(n.getDiasClase() == std::vector<int>({ 1, 3, 5 }));   // ordenados
   n.setNrc(15478); CHECK_EQ(n.getNrc(), 15478);
   n.setNombreMateria("  Estructura   de Datos "); CHECK_EQ(n.getNombreMateria(), std::string("Estructura de Datos"));
   n.setAula("Lab 3"); CHECK_EQ(n.getAula(), std::string("Lab 3"));
   n.setDiasClase({ 2, 4 }); CHECK(n.getDiasClase() == std::vector<int>({ 2, 4 }));
   CHECK_THROWS(n.setNrc(0));
   CHECK_THROWS(n.setNrc(NRC::NRC_MINIMO - 1));
   CHECK_THROWS(n.setNrc(NRC::NRC_MAXIMO + 1));
   CHECK(n.validarNombreMateria());
   CHECK(n.validarAula());
   n.setAula("B/204"); CHECK(!n.validarAula());
}

TEST(NRC_rango_cinco_digitos_etapa3)
{
   CHECK_EQ(NRC::NRC_MINIMO, 10000);
   CHECK_EQ(NRC::NRC_MAXIMO, 99999);
   CHECK(NRC::validarCodigo(10000));
   CHECK(NRC::validarCodigo(99999));
   CHECK(!NRC::validarCodigo(9999));
   CHECK(!NRC::validarCodigo(100000));
   CHECK_NO_THROW(NRC(10000, "Calculo", "A1", { 1 }));
   CHECK_NO_THROW(NRC(99999, "Calculo", "A1", { 1 }));
   CHECK_THROWS(NRC(9999, "Calculo", "A1", { 1 }));
   CHECK_THROWS(NRC(100000, "Calculo", "A1", { 1 }));
}

TEST(NRC_dias_invalidos)
{
   NRC n(10001, "Calculo", "A1", { 1 });
   CHECK_THROWS(n.setDiasClase({}));
   CHECK_THROWS(n.setDiasClase({ 0 }));
   CHECK_THROWS(n.setDiasClase({ 6 }));          // sabado
   CHECK_THROWS(n.setDiasClase({ 7 }));          // domingo
   CHECK_THROWS(n.setDiasClase({ 1, 3, 1 }));    // repetido
   CHECK(n.getDiasClase() == std::vector<int>({ 1 }));   // sin cambios
   CHECK(!NRC::validarDias({ -1 }));
   CHECK(NRC::validarDias({ 1, 2, 3, 4, 5 }));
   CHECK(!NRC::motivoDiasInvalidos({ 1, 1 }).empty());
}

TEST(NRC_dias_compartidos_y_texto)
{
   NRC a(10001, "Calculo", "A1", { 1, 3, 5 }), b(10002, "Fisica", "A2", { 2, 4 }), c(10003, "Quimica", "A3", { 5 });
   CHECK(!a.compartenDia(b));
   CHECK(a.compartenDia(c));
   CHECK(a.tieneDia(3)); CHECK(!a.tieneDia(2));
   CHECK_EQ(a.diasComoTexto(), std::string("Lun, Mié, Vie"));
   CHECK_EQ(NRC::nombreDia(4), std::string("Jueves"));
   CHECK_EQ(NRC::nombreDia(9), std::string("?"));
}

TEST(NRC_asociaciones_no_propietarias)
{
   Docente d("1712345675", "Ana", "Mora", "Quito centro", "0991234567", "L00400001");
   FranjaHoraria f = FranjaHoraria::crearAutorizada(1);
   NRC n(10010, "Calculo", "A1", { 1 });
   CHECK(n.getDocente() == nullptr);
   CHECK(n.getFranjaHoraria() == nullptr);
   n.setDocente(&d); n.setFranjaHoraria(&f);
   CHECK(n.getDocente() == &d);
   CHECK(n.getFranjaHoraria() == &f);
   NRC copia = n;   // copia el enlace, no el objeto: ambos apuntan al mismo docente
   CHECK(copia.getDocente() == &d);
   CHECK(n == copia);
}

// ---------------- RegistroAsistencia ----------------
TEST(Registro_horas_ausentes_no_son_00_00_00)
{
   RegistroAsistencia r;
   CHECK(!r.getHoraLogueo().has_value());
   CHECK(!r.getHoraSalida().has_value());
   CHECK(!r.getEstado());
   CHECK_EQ(RegistroAsistencia::textoHora(r.getHoraLogueo()), std::string("No registrada"));
   r.setHoraLogueo(Tiempo(0, 0, 0));           // medianoche es una hora real
   CHECK(r.getHoraLogueo().has_value());
   CHECK_EQ(RegistroAsistencia::textoHora(r.getHoraLogueo()), std::string("00:00:00"));
   r.setHoraLogueo(std::nullopt);
   CHECK(!r.getHoraLogueo().has_value());
}

TEST(Registro_marcar_entrada_y_duplicado)
{
   RegistroAsistencia r(nullptr, nullptr, Fecha(2, 11, 2026));
   CHECK(r.marcarEntrada(Tiempo(6, 55, 0)));
   CHECK(!r.marcarEntrada(Tiempo(7, 0, 0)));   // solo una entrada
   CHECK(*r.getHoraLogueo() == Tiempo(6, 55, 0));
   CHECK(!r.getEstado());
   CHECK(r.marcarSalida(Tiempo(8, 52, 0)));
   CHECK(r.getEstado());
   CHECK(!r.marcarSalida(Tiempo(8, 53, 0)));   // solo una salida
}

TEST(Registro_salida_sin_entrada_es_valida)
{
   RegistroAsistencia r(nullptr, nullptr, Fecha(2, 11, 2026));
   CHECK(r.marcarSalida(Tiempo(8, 55, 0)));
   CHECK(!r.getEstado());
   CHECK_EQ(RegistroAsistencia::textoHora(r.getHoraLogueo()), std::string("No registrada"));
   CHECK(!r.marcarEntrada(Tiempo(9, 0, 0)));   // entrada posterior a la salida: incoherente
   CHECK(r.marcarEntrada(Tiempo(6, 55, 0)));
   CHECK(r.getEstado());
}

TEST(Registro_setEstado_solo_acepta_valor_coherente)
{
   RegistroAsistencia r;
   CHECK_THROWS(r.setEstado(true));
   CHECK_NO_THROW(r.setEstado(false));
   r.setHoraLogueo(Tiempo(7, 0, 0));
   r.setHoraSalida(Tiempo(8, 55, 0));
   CHECK(r.getEstado());
   CHECK_THROWS(r.setEstado(false));
   CHECK_THROWS(r.setHoraSalida(Tiempo(6, 0, 0)));   // salida antes de entrada
   CHECK_THROWS(r.setHoraLogueo(Tiempo(9, 0, 0)));   // entrada despues de salida
   r.setHoraSalida(std::nullopt);
   CHECK(!r.getEstado());
}

TEST(Registro_fecha_unica_y_asociaciones)
{
   Docente d("1712345675", "Ana", "Mora", "Quito centro", "0991234567", "L00400001");
   NRC n(10010, "Calculo", "A1", { 1 });
   RegistroAsistencia r(&d, &n, Fecha(2, 11, 2026));
   CHECK(r.getDocente() == &d);
   CHECK(r.getNrc() == &n);
   CHECK(r.getFecha() == Fecha(2, 11, 2026));
   r.setFecha(Fecha(9, 11, 2026));
   CHECK(r.getFecha() == Fecha(9, 11, 2026));
   CHECK(r.mismaClave("1712345675", 10010, Fecha(9, 11, 2026)));
   CHECK(!r.mismaClave("1712345675", 10010, Fecha(2, 11, 2026)));
   RegistroAsistencia otro(&d, &n, Fecha(9, 11, 2026));
   CHECK(r == otro);
   // U2: la identidad historica (cedula, NRC, fecha) es propia del registro y
   // no depende de los punteros; quitar los punteros no borra el historial.
   r.setDocente(nullptr); r.setNrc(nullptr);
   CHECK(r.getDocente() == nullptr);
   CHECK(r.mismaClave("1712345675", 10010, Fecha(9, 11, 2026)));
   CHECK_EQ(r.getCedulaDocente(), std::string("1712345675"));
   CHECK_EQ(r.getCodigoNRC(), 10010);
}

TEST(Registro_marcacion_con_reloj_del_sistema)
{
   RegistroAsistencia r;
   CHECK(r.marcarEntrada());      // usa la hora del equipo
   CHECK(r.getHoraLogueo().has_value());
   CHECK(!r.marcarEntrada());
}
