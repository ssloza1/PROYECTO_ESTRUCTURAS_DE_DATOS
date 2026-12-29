#ifndef __Control_Asistencia_InterfazConsola_h
#define __Control_Asistencia_InterfazConsola_h
#include "Docente.h"
#include "Fecha.h"
#include "FranjaHoraria.h"
#include "ListaDoble.h"
#include "NRC.h"
#include "RegistroAsistencia.h"
#include "Tiempo.h"
#include <functional>
#include <iostream>
#include <optional>
#include <string>
#include <vector>
class InterfazConsola
{
public:
   class Resultado
   {
   public:
      // Atributos
      bool exito;
      std::string mensaje;
   };
   enum class TipoMarcacion { ENTRADA, SALIDA };
   using FuenteReloj = std::function<void(Fecha&, Tiempo&)>;
   // Constructores
   explicit InterfazConsola(const std::string& rutaDatos = "datos.txt",
                            std::istream& entrada = std::cin,
                            std::ostream& salida = std::cout,
                            bool cargarAlIniciar = true);
   InterfazConsola(const InterfazConsola&) = delete;
   InterfazConsola& operator=(const InterfazConsola&) = delete;
   
   void mostrarMenu(void);
   void solicitarIngreso(void);                 
   void solicitarSalida(void);                  
   void ejecutar(void);                         
   void solicitarRegistroDocente(void);
   void solicitarAsignacionNRC(void);           
   void consultarAsistenciaPorFecha(const Fecha& fecha);
   void solicitarRegistroNRC(void);
   void solicitarRegistroFranjaHoraria(void);
   void solicitarActualizarDocente(void);
   void solicitarEliminacionDocente(void);
   void solicitarConsultaDocente(void);
   void solicitarLiberacionNRC(void);           
   
   
   Resultado registrarDocente(const std::string& cedula, const std::string& nombre,
                              const std::string& apellidos, const std::string& direccion,
                              const std::string& telefono, const std::string& idCarnet);
   std::string correoPropuesto(const std::string& nombre, const std::string& apellidos) const;
   Resultado actualizarDocente(const std::string& cedula, const std::string& nombre,
                               const std::string& apellidos, const std::string& direccion,
                               const std::string& telefono, const std::string& idCarnet);
   Resultado cambiarEstadoDocente(const std::string& cedula, bool activo);
   Resultado eliminarDocente(const std::string& cedula);
   Resultado registrarFranjaAutorizada(int idFranja);
   Resultado cambiarEstadoFranja(int idFranja, bool activo);
   Resultado generarNRC(const std::vector<std::string>& materias, std::vector<int>* codigosGenerados = nullptr);
   int getSiguienteCodigoNRC(void) const;
   int codigosNRCDisponibles(void) const;        
   
   std::string validarAsignacion(const std::string& cedula, int codigo, const std::vector<int>& dias,
                                 int idFranja, const std::string& aula);
   
   Resultado asignarDocenteNRC(const std::string& cedula, int codigo, const std::vector<int>& dias,
                               int idFranja, const std::string& aula);
   Resultado liberarNRC(const std::string& cedula, int codigo);
   
   Resultado reasignarNRC(int codigo, const std::string& nuevaCedula);
   Resultado registrarMarcacion(const std::string& cedula, int codigoNRC, TipoMarcacion tipo,
                                const Fecha& fecha, const Tiempo& hora);
   
   const Docente* consultarDocente(const std::string& cedula) const;
   const NRC* consultarNRC(int codigo) const;
   const FranjaHoraria* consultarFranja(int idFranja) const;
   const RegistroAsistencia* consultarRegistro(const std::string& cedula, int codigoNRC, const Fecha& fecha) const;
   std::vector<const NRC*> nrcDeDocente(const std::string& cedula) const;
   std::vector<const RegistroAsistencia*> asistenciasPorFecha(const Fecha& fecha) const;
   int contarAsistenciasDocente(const std::string& cedula) const;
   int contarAsistenciasNRC(int codigoNRC) const;
   const ListaDoble<Docente>& getListaDocentes(void) const;
   const ListaDoble<NRC>& getListaNRC(void) const;
   const ListaDoble<RegistroAsistencia>& getListaAsistencia(void) const;
   const ListaDoble<FranjaHoraria>& getListaFranjas(void) const;
   
   int franjasDelDocenteEnDia(const std::string& cedula, int diaSemana) const;
   
   std::vector<const NRC*> clasesProgramadasEn(const Fecha& fecha, std::vector<int>* asignaciones = nullptr) const;
   std::string cedulaProgramada(const NRC& n, int asignacion) const;
   std::string docenteProgramado(const NRC& n, int asignacion) const;
   std::string franjaProgramada(const NRC& n, int asignacion) const;
   int inicioProgramado(const NRC& n, int asignacion) const;     
   std::string historialAsignaciones(int codigoNRC) const;
   std::optional<Fecha> proximaClaseHabitual(int codigoNRC, const Fecha& desde) const;
   std::vector<const Docente*> docentesOrdenados(bool porApellidos) const;
   std::vector<const RegistroAsistencia*> asistenciasOrdenadas(void) const;   
   void buscarClasesPorHorario(const Fecha& fecha, const Tiempo& horaInicio,
                               std::vector<const NRC*>& programadas,
                               std::vector<const RegistroAsistencia*>& reales, int* pasos = nullptr,
                               std::vector<int>* asignaciones = nullptr) const;
   static int posicionHash(const std::string& cedula, int capacidad);
   int getCapacidadHash(void) const;
   const Docente* buscarDocenteHash(const std::string& cedula, int* comparaciones = nullptr) const;
   std::string describirHash(void) const;
   void construirIndiceBPlus(void) const;
   std::vector<const RegistroAsistencia*> consultarAsistenciasBPlus(const Fecha& desde, const Fecha& hasta,
                                                                     const std::string& materia = "",
                                                                     std::string* recorrido = nullptr) const;
   std::string describirArbolBPlus(void) const;
   bool verificarArbolBPlus(std::string* motivo = nullptr) const;
   int getAlturaBPlus(void) const;
   int getNumeroHojasBPlus(void) const;
   
   bool guardarDatos(std::string* error = nullptr) const;
   
   void cargarDatos(void);
   const std::vector<std::string>& getAdvertenciasCarga(void) const;
   const std::string& getRutaDatos(void) const;
   
   bool archivoOriginalProtegido(void) const;
   const std::string& getRutaGuardado(void) const;
   void setGuardadoAutomatico(bool activo);
   void setReloj(FuenteReloj fuente);
   void setAnchoConsola(int columnas);
private:
   friend class AccesoPruebas;   
   
   class EntradaFinalizada {};
   class OperacionCancelada {};
   
   Docente* buscarDocentePorCedula(const std::string& cedula);
   NRC* buscarNRC(int codigo);
   bool asignarNRC(const std::string& cedula, int codigoNRC);
   // Condiciones
   bool validarConflictoHorario(const std::string& cedula, int codigoNRC);
   RegistroAsistencia* buscarRegistroAsistencia(const std::string& cedula, int codigoNRC, const Fecha& fecha);
   
   FranjaHoraria* buscarFranja(int idFranja);
   Resultado decidirCorreo(const Docente& nuevo, std::string& prefijo, int& sufijo) const;
   Resultado validarDatosDocente(const Docente& d, const std::string* cedulaExcluida) const;
   Resultado altaDocente(Docente d);      
   
   
   Resultado registrarDocenteHeredado(const std::string& cedula, const std::string& nombre,
                                      const std::string& apellidos);
   Resultado registrarNRC(int codigo, const std::string& materia, const std::string& aula,
                          const std::vector<int>& dias, int idFranja, const std::string& cedula);
   std::string validarAsignacionInterna(const std::string& cedula, int codigo, const std::vector<int>& dias,
                                        int idFranja, const std::string& aula, bool aulaHeredada);
   Resultado asignarInterno(const std::string& cedula, int codigo, const std::vector<int>& dias,
                            int idFranja, const std::string& aula, bool aulaHeredada);
   std::string persistir(void) const;      
   void limpiarTodo(void);
   void cargarDocente(const std::vector<std::string>& c, int linea);
   void cargarFranja(const std::vector<std::string>& c, int linea);
   void cargarNRC(const std::vector<std::string>& c, int linea);
   void cargarAsistencia(const std::vector<std::string>& c, int linea);
   void cargarHistorialNRC(const std::vector<std::string>& c, int linea);
   Fecha inicioDeNuevaAsignacion(const NRC& n) const;
   
   std::string conflictoEnFechasConcretas(const std::string& cedula, const NRC& candidato, const Fecha& inicio) const;
   void advertir(int linea, const std::string& texto);
   void protegerArchivoOriginal(void);    
   
   std::string leerLinea(const std::string& indicacion, size_t maxCaracteres = 0, int tipoCampo = 0,
                         bool ceroEsDato = false);
   std::string leerTextoValido(const std::string& indicacion, const std::function<bool(const std::string&)>& valido,
                               const std::string& error, bool permitirVacio = false, size_t maxCaracteres = 0,
                               int tipoCampo = 0);
   int leerEntero(const std::string& indicacion, int minimo, int maximo);
   int leerOpcion(const std::string& indicacion, int maximo);
   int leerCodigoNRC(const std::string& indicacion);
   bool leerSiNo(const std::string& indicacion);
   std::string leerCedula(const std::string& indicacion);
   std::string leerTelefono(const std::string& indicacion, bool permitirVacio = false);
   std::string leerCarnet(const std::string& actual = "", const std::string* cedulaExcluida = nullptr);
   std::vector<int> leerDias(void);
   void mostrarDocenteYNRC(const Docente& d);       
   void mostrarFichaResumida(const Docente& d);     
   std::string estadoAsignacionTexto(const NRC& n) const;   
   std::string seleccionarAula(const std::string& cedula, int codigo, const std::vector<int>& dias, int idFranja);
   std::string ocupacionAula(const std::string& aula, const std::string& cedula, int codigo,
                             const std::vector<int>& dias, int idFranja) const;
   int anchoActual(void) const;
   void flujoRegistroDocente(const std::string& cedulaPrevia);
   void flujoMarcacion(TipoMarcacion tipo);
   void flujoListados(bool nrc);
   void imprimirResultado(const Resultado& r);
   void capturarAhora(Fecha& fecha, Tiempo& hora) const;
   
   void asegurarCatalogoFranjas(void);
   void invalidarIndices(void);
   void construirHash(void) const;
   std::string nombreDocente(const Docente& d) const;
   void cargarMeta(const std::vector<std::string>& c, int linea);
   void flujoGenerarNRC(void);
   void flujoFeriados(void);
   void flujoBusquedaBinaria(void);
   void flujoArbolBPlus(bool soloEstructura);
   void flujoRutas(void);
   void flujoProximaClase(void);
   void flujoDocentesOrdenados(bool porApellidos);
   void mostrarCargaSemanal(const Docente& d);
   Fecha leerFecha(const std::string& indicacion, bool permitirHoy = true);
   int submenu(const std::string& titulo, const std::vector<std::string>& opciones);
   // Atributos
   ListaDoble<Docente> listaDocentes;
   ListaDoble<NRC> listaNRC;
   ListaDoble<RegistroAsistencia> listaAsistencia;
   ListaDoble<FranjaHoraria> listaFranjas;
   std::string rutaDatos;
   std::istream& in;
   std::ostream& out;
   bool guardadoAutomatico;
   FuenteReloj relojFuente;
   std::string motivo;                    
   std::vector<std::string> advertenciasCarga;
   int anchoConsola;                      
   bool archivoProtegido;                 
   std::string rutaGuardado;              
   int lineasConProblema;                 
   
   int siguienteCodigoNRC;
   
   mutable bool hashValido;
   mutable std::vector<int> hashCabeza;
   mutable std::vector<int> hashSiguiente;
   mutable std::vector<Docente*> hashRefs;
   
   
   mutable bool bpValido;
   mutable std::vector<const RegistroAsistencia*> bpRefs;
   mutable std::vector<char> bpEsHoja;
   mutable std::vector<std::vector<int>> bpClaves;
   mutable std::vector<std::vector<int>> bpHijos;
   mutable std::vector<int> bpSiguiente;
   mutable int bpRaiz;
   mutable int bpAltura;
};
#endif
