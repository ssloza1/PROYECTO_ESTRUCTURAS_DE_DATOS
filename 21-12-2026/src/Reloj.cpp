/***********************************************************************
 * Module:  Reloj.cpp
 * Purpose: Captura de fecha/hora local (portable Windows / Linux / macOS).
 ***********************************************************************/

#include "Reloj.h"

#include <ctime>

namespace reloj
{
   void ahora(Fecha& fecha, Tiempo& hora)
   {
      const std::time_t t = std::time(nullptr);
      std::tm local{};
#if defined(_MSC_VER)
      localtime_s(&local, &t);
#elif defined(_WIN32)
      // MinGW: localtime_s depende de la configuracion de la libreria; localtime
      // es suficiente (programa de un solo hilo) y siempre esta disponible.
      if (const std::tm* p = std::localtime(&t)) local = *p;
#else
      localtime_r(&t, &local);
#endif
      fecha.establecer(local.tm_mday, local.tm_mon + 1, local.tm_year + 1900);
      // tm_sec puede valer 60 en un segundo intercalar; se acota a 59.
      hora = Tiempo(local.tm_hour, local.tm_min, local.tm_sec > 59 ? 59 : local.tm_sec);
   }

   Fecha fechaActual(void)
   {
      Fecha f; Tiempo t;
      ahora(f, t);
      return f;
   }

   Tiempo horaActual(void)
   {
      Fecha f; Tiempo t;
      ahora(f, t);
      return t;
   }
}
