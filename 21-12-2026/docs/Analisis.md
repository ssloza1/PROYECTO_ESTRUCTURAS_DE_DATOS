# Analisis del proyecto

## 1. Objetivo y alcance

Este documento analiza la organizacion completa del proyecto **Sistema de Asistencia Docente - Unidad 2** y se concentra en las tres estructuras requeridas: grafo, busqueda binaria y arbol B+.

El proyecto esta escrito en C++17 y usa una arquitectura central alrededor de `InterfazConsola`, con clases de dominio, listas enlazadas dobles, validaciones y persistencia. La compilacion principal esta definida en `CMakeLists.txt` y genera:

- `asistencia`: aplicacion de consola.
- `pruebas`: pruebas unitarias e integracion.
- `asistencia_nucleo`: biblioteca estatica que contiene el dominio y la interfaz.

No se utiliza una biblioteca externa de estructuras de datos para las implementaciones principales; varios algoritmos se realizan manualmente.

## 2. Estructura general del proyecto

### Codigo fuente

| Archivo o grupo | Responsabilidad |
|---|---|
| `src/main.cpp` | Punto de entrada. Recibe opcionalmente la ruta del archivo de datos y crea `InterfazConsola`. |
| `src/InterfazConsola.{h,cpp}` | Coordinacion general del sistema y datos cargados. Contiene las listas de docentes, NRC, franjas y asistencias. |
| `src/InterfazConsola_Menu.cpp` | Presentacion de menus y flujos interactivos. |
| `src/InterfazConsola_Persistencia.cpp` | Lectura, validacion y escritura del archivo de datos. |
| `src/InterfazConsola_Busquedas.cpp` | Busquedas, ordenamientos, tabla hash, indices de asistencia y busqueda binaria. |
| `src/ListaDoble.h`, `src/Nodo.h` | Almacenamiento de entidades en listas doblemente enlazadas. |
| `src/Ordenamiento.h` | Merge sort estable y limites inferior/superior para busqueda binaria. |
| `src/MapaRutas.{h,cpp}` | Representacion del grafo, Dijkstra y ruta alternativa. |
| `src/Persona`, `Docente`, `NRC`, `FranjaHoraria`, `RegistroAsistencia` | Modelos del dominio. |
| `src/Fecha`, `Tiempo`, `Reloj`, `Fecha_Calendario` | Fechas, horas y calendario nacional. |
| `src/Validaciones.cpp`, `src/Consola.cpp` | Reglas de validacion y utilidades de consola. |

### Archivos de apoyo

- `tests/`: pruebas unitarias y de integracion.
- `ejemplos/`: archivos ficticios utilizados para demostraciones y pruebas.
- `calendario/feriados_ecuador.txt`: datos de feriados.
- `docs/`: informes, auditorias, pruebas y evidencia.
- `UML/`: diagramas de clases y documentacion PowerDesigner.
- `bin/`: ejecutables generados.
- `CMakeLists.txt`, `Makefile`, `compilar.bat`: configuracion de compilacion.

## 3. Grafo

### Ubicacion

El grafo se implementa principalmente en:

- `src/MapaRutas.h`: declaraciones y descripcion de la API.
- `src/MapaRutas.cpp`: construccion de ubicaciones, matriz de adyacencia y algoritmos.
- `src/InterfazConsola_Menu.cpp`: opcion interactiva **4. Consultas y rutas -> 7. Mapa y ruta mas corta**.
- `src/InterfazConsola.h`: declaracion de `flujoRutas()`.

Tambien participa el catalogo compartido de aulas de `MapaRutas.cpp`, usado por asignacion de NRC y consulta de rutas.

### Representacion

El proyecto representa el grafo como una **matriz de adyacencia**:

```cpp
std::vector<std::vector<int>>
```

El mapa contiene siete vertices:

1. G404
2. G405
3. G406
4. G407
5. Laboratorio 1
6. Pasillo
7. Entrada

Las cinco primeras ubicaciones forman el catalogo oficial de aulas. Los valores de la matriz representan metros:

- Un numero positivo indica una arista con ese peso.
- `0` indica que no existe camino directo.
- Las aristas son bidireccionales.

Las rutas se crean con la funcion `matrizEjemplo()` en `src/MapaRutas.cpp`. El grafo es fijo y ficticio; no permite agregar o eliminar vertices o aristas durante la ejecucion.

### Algoritmo Dijkstra

La implementacion esta en `mapa::dijkstra()` dentro de `src/MapaRutas.cpp`.

Utiliza:

- Un vector `dist` con la distancia mas corta conocida.
- Un vector `previo` para reconstruir el camino.
- Un vector `visitado` para registrar los vertices procesados.
- Seleccion manual del vertice no visitado con menor distancia.

El proceso tiene complejidad **O(V^2)** por recorrer todos los vertices y buscar manualmente el minimo. Es apropiada para el mapa de siete ubicaciones, aunque no seria eficiente para grafos grandes.

El mismo archivo ofrece:

- `indiceUbicacion()` para resolver nombres y alias.
- `rutaComoTexto()` para convertir indices en nombres.
- `sumaDeTramos()` para calcular y mostrar la distancia total.
- `rutaUsaArista()` para marcar rutas en la salida grafica.

### Ruta alternativa

`mapa::rutaAlternativa()` intenta obtener una segunda ruta. Para cada arista de la ruta principal crea una copia de la matriz y elimina temporalmente esa arista. Ejecuta Dijkstra sobre cada copia y conserva la ruta distinta mas corta encontrada.

Aunque esta implementacion conserva la idea general de una **segunda mejor ruta tipo Yen con k = 2**, no es una implementacion general de Yen: solo elimina una arista por intento y no reordena trayectos complejos.

### Integracion con consola

La funcion `InterfazConsola::flujoRutas()` permite seleccionar origen y destino, calcula la ruta minima y muestra:

- Ruta principal con Dijkstra.
- Ruta alternativa, si existe.
- Distancia total.
- Representacion textual y dibujo del mapa.

## 4. Busqueda binaria

### Ubicacion

La implementacion general esta en `src/Ordenamiento.h`, dentro del namespace `ordenamiento`.

Las aplicaciones del proyecto se encuentran en:

- `InterfazConsola::buscarClasesPorHorario()` en `src/InterfazConsola_Busquedas.cpp`.
- `InterfazConsola::flujoBusquedaBinaria()` en `src/InterfazConsola_Menu.cpp`.
- Opcion interactiva **4. Consultas y rutas -> 4. Clases por fecha y hora de inicio**.

### Funciones disponibles

`Ordenamiento.h` contiene dos funciones binarias manuales:

- `limiteInferior()`: devuelve el primer elemento que no cumple `elemento < clave`; es decir, el primer elemento mayor o igual.
- `limiteSuperior()`: devuelve el primer indice donde `clave < elemento`; es decir, la posicion posterior al ultimo elemento igual.

Ambas usan el patron:

```cpp
bajo + (alto - bajo) / 2
```

Esto evita desbordamientos propios de `bajo + alto / 2`. La complejidad es **O(log n)** por busqueda, ademas de poder contar las iteraciones mediante el parametro `pasos`.

### Aplicacion a clases y marcaciones

Primero `clasesProgramadasEn()` obtiene y ordena las clases programadas para una fecha. Luego crea el vector `inicios` con la hora de inicio de cada clase.

`buscarClasesPorHorario()` aplica:

1. Limite inferior con la hora consultada.
2. Limite superior con la hora consultada.
3. Recuperacion del intervalo `[ini, fin)`.

El mismo proceso se usa para filtrar marcaciones reales del dia por hora de inicio. Las listas se ordenan previamente con merge sort estable.

### Ordenamiento previo

La busqueda binaria solo es valida si los datos estan ordenados. El proyecto usa `ordenamiento::mergeSort()` manual:

- Complejidad **O(n log n)**.
- Complejidad auxiliar **O(n)**.
- Estable: conserva el orden relativo de elementos equivalentes.
- No usa `std::sort` ni `std::stable_sort`.

Las clases se ordenan por hora de inicio, apellidos, cedula y NRC segun corresponda. Las asistencias reales se ordenan por hora de inicio y cedula.

## 5. Arbol B+

### Ubicacion

El indice B+ esta integrado en `InterfazConsola`:

- Estados y vectores en `src/InterfazConsola.h`, aproximadamente lineas 234-241.
- Construccion en `src/InterfazConsola_Busquedas.cpp`: `construirIndiceBPlus()`.
- Consulta en `src/InterfazConsola_Busquedas.cpp`: `consultarAsistenciasBPlus()`.
- Dibujo en `describirArbolBPlus()`.
- Validacion estructural en `verificarArbolBPlus()`.
- Flujos interactivos en `src/InterfazConsola_Menu.cpp`.

Las opciones son:

- **4 -> 5**: buscar asistencias por rango de fechas y materia.
- **4 -> 6**: visualizar la estructura real del indice.

### Datos indexados

El indice no guarda objetos duplicados en sus nodos. Primero obtiene `asistenciasOrdenadas()` y guarda punteros constantes en `bpRefs`. Las hojas contienen indices dentro de este vector; por eso el contenido de las hojas son claves o referencias K01, K02, etc.

El orden usado al construir referencias es:

1. Fecha.
2. Cedula del docente.
3. Codigo NRC.

Este orden hace que el recorrido principal del indice pueda organizarse cronologicamente y por criterios secundarios.

### Representacion interna

`InterfazConsola` mantiene:

- `bpRefs`: punteros a los registros de asistencia ordenados.
- `bpEsHoja`: indica si cada nodo es hoja o interno.
- `bpClaves`: indices de registros en hojas y separadores en nodos internos.
- `bpHijos`: hijos de cada nodo interno.
- `bpSiguiente`: enlace entre hojas consecutivas.
- `bpRaiz`: indice del nodo raiz.
- `bpAltura`: altura logica del indice.
- `bpValido`: cache para reconstruir solo cuando cambien los datos.

### Construccion

`construirIndiceBPlus()` divide los registros en hojas. El proyecto usa:

- Hasta tres claves por hoja.
- Desde dos claves por hoja en hojas no raiz.
- Una hoja si existen tres registros o menos.
- Numero inicial de hojas calculado como `(n + 2) / 3`.

Luego distribuye de forma balanceada los registros entre las hojas. El enlace `bpSiguiente` conecta cada hoja con la siguiente.

Sobre el nivel de hojas se crean nodos internos con:

- Como maximo cuatro hijos por nodo.
- Separadores iguales a la primera clave de cada hijo a partir del segundo.

El proceso se repite hasta que quede una sola raiz. La altura comienza en 1 para una sola hoja y aumenta por cada nivel interno creado.

### Consulta por rango

`consultarAsistenciasBPlus()` realiza el descenso desde la raiz:

1. Recorre separadores hasta encontrar el primer hijo cuyo rango puede contener la fecha inicial.
2. Entra en la hoja correspondiente.
3. Sigue por `bpSiguiente` mientras pueda haber coincidencias.
4. Compara fechas y, opcionalmente, normaliza y filtra materia.
5. Termina al superar la fecha final.

El recorrido produce una traza consultable desde la consola. Cada coincidencia conserva el puntero al registro original.

### Propiedades y validacion

`verificarArbolBPlus()` valida:

- Hojas con el limite correcto de claves.
- Nodos internos con entre dos y cuatro hijos.
- Coherencia entre separadores y hijos.
- Misma profundidad para todas las hojas.
- Secuencia completa y continua en los enlaces entre hojas.
- Ausencia de claves perdidas o duplicadas.

Si se detecta un error, devuelve un motivo explicito. Esta comprobacion se usa tambien por las pruebas.

### Cache e invalidacion

El indice es mutable por razones de cache y se construye bajo demanda. `invalidarIndices()` desactiva simultaneamente el indice hash y el arbol B+ cuando cambian los datos. Los metodos que modifican asistencias llaman a la invalidacion antes o despues de actualizar la lista, segun el flujo.

Esto evita reconstruir el indice en cada lectura, pero obliga a mantener sincronizados datos e indice.

## 6. Uso en el menu

Las opciones principales relacionadas son:

| Menu | Funcionalidad | Implementacion |
|---|---|---|
| `4 -> 4` | Busqueda binaria por fecha y hora | `flujoBusquedaBinaria()` y `buscarClasesPorHorario()` |
| `4 -> 5` | Consultas B+ por fechas y materia | `flujoArbolBPlus(false)` y `consultarAsistenciasBPlus()` |
| `4 -> 6` | Dibujo y ocupacion del arbol B+ | `flujoArbolBPlus(true)` y `describirArbolBPlus()` |
| `4 -> 7` | Grafo y ruta mas corta | `flujoRutas()`, Dijkstra y ruta alternativa |

## 7. Pruebas relacionadas

Las pruebas se encuentran en `tests/`:

- `tests/test_unidad2.cpp`: cobertura de merge sort, busqueda binaria, arbol B+ y grafo.
- `tests/test_correcciones_e01_e20.cpp`: requisitos corregidos, dibujo B+, rutas y consultas.
- `tests/test_auditoria_independiente.cpp`: datos ficticios y validaciones adicionales.
- `tests/test_interfaz_integracion.cpp`: integracion de consola y persistencia.

Casos relevantes del arbol B+ incluyen:

- Arbol vacio.
- Una sola hoja.
- Varias alturas.
- Fechas repetidas.
- Rangos invertidos.
- Filtros por materia.
- Ocupacion y enlaces de hojas.
- Recorrido por todos los tamanos de datos.

Los ejemplos `ejemplos/prueba_bplus.txt` y `ejemplos/prueba_bplus_3_niveles.txt` permiten demostrar consultas y dibujo del indice con datos ficticios.

## 8. Complejidades

| Operacion | Complejidad aproximada |
|---|---|
| Merge sort estable | `O(n log n)` tiempo y `O(n)` memoria auxiliar |
| Limite inferior o superior | `O(log n)` |
| Consulta por horario | `O(n log n)` por el orden previo mas `O(log n)` para ambos limites |
| Dijkstra sin cola de prioridad | `O(V^2)` |
| Ruta alternativa por aristas principales | `O(k * V^2)`, con `k` igual al numero de aristas de la ruta principal |
| Construccion del arbol B+ | `O(n log n)` en cantidad de niveles; el vector se reconstruye completo |
| Consulta en el arbol B+ | `O(log n)` para encontrar la hoja inicial mas el recorrido de hojas coincidentes |
| Verificacion del arbol B+ | `O(nodos + claves)` |

## 9. Observaciones tecnicas

- Las implementaciones son deliberadamente manuales y didacticas. Evitan clases contenedoras de biblioteca para el algoritmo central.
- El grafo es una matriz adecuada al numero pequeno de ubicaciones. Para un mapa mayor seria preferible una lista de adyacencia y una cola de prioridad.
- La busqueda binaria requiere mantener ordenados los vectores auxiliares de clases y asistencias.
- El arbol B+ no modifica ni elimina registros directamente: actua como un indice construido a partir de la lista de asistencias.
- La validez del arbol depende de invalidarlo al modificar datos.
- La prueba de estructura permite confirmar separadores, profundidad, ocupacion y enlaces entre hojas.
