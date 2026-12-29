/***********************************************************************
 * Module:  Reloj.h
 * Purpose: Funciones auxiliares (no es clase de dominio) para capturar la
 *          fecha y hora del equipo. Separar la captura del reloj de la
 *          evaluacion de ventanas permite probar horarios de forma
 *          determinista: las reglas reciben Fecha/Tiempo como parametros.
 ***********************************************************************/

#ifndef RELOJ_H
#define RELOJ_H

#include "Fecha.h"
#include "Tiempo.h"

namespace reloj
{
   // Fecha y hora local actuales del sistema operativo.
   void ahora(Fecha& fecha, Tiempo& hora);
   Fecha fechaActual(void);
   Tiempo horaActual(void);
}

#endif
