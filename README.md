# Mini-Kernel — Simulador Concurrente de Sistema Operativo

Proyecto universitario de Sistemas Operativos que implementa un simulador multihilo de los cuatro subsistemas clásicos de un kernel: gestión de procesos, memoria, archivos y entrada/salida. Toda la lógica corre en hilos reales del sistema operativo y se visualiza en tiempo real a través de una interfaz gráfica construida con Dear ImGui.

---

## Tecnologías

| Capa | Tecnología | Versión mínima |
|---|---|---|
| Lenguaje | C++ | C++20 |
| Compilador | GCC / MinGW-w64 | 12.0 |
| Concurrencia | `std::thread`, `std::mutex`, `std::condition_variable` | stdlib C++20 |
| GUI | [Dear ImGui](https://github.com/ocornut/imgui) | 1.89+ |
| Backend ventana | GLFW | 3.3+ |
| Backend gráfico | OpenGL 3.3 Core + `imgui_impl_opengl3` | OpenGL 3.3 |
| Build | script BAT (`compilar.bat`) | Windows |

---

## Arquitectura del proyecto

```
minikernel/
├── principal.cpp          # Punto de entrada: inicializa gestores y lanza GUI
├── GestorProcesos.h/.cpp  # Planificador Round-Robin concurrente (hilo por proceso)
├── GestorMemoria.h/.cpp   # Memoria principal: First-Fit + paginación + mapa de marcos
├── GestorES.h/.cpp        # Dispositivos E/S con bloqueo real por condition_variable
├── GestorArchivos.h/.cpp  # Sistema de archivos simulado + disco virtual en bloques
├── InterfazGrafica.h/.cpp # Bucle ImGui: controles, mapas de memoria/disco, log
└── compilar.bat           # Script de compilación con MinGW
```

### Descripción de cada módulo

#### `GestorProcesos`
Implementa un planificador **Round-Robin** real. Cada proceso lanzado desde la GUI se convierte en un `std::thread` independiente. Un hilo planificador separado duerme en `std::condition_variable::wait()` cuando la cola de listos está vacía y se despierta mediante `notify_one()` cada vez que se inyecta un nuevo proceso, garantizando que el planificador nunca muera entre rondas. Las transiciones de estado son: `NUEVO → LISTO → EJECUTANDO → ESPERANDO → TERMINADO`.

#### `GestorMemoria`
Simula **2048 bytes** de memoria principal dividida en **32 marcos de 64 bytes** cada uno. La asignación usa el algoritmo **First-Fit**; al liberar, los bloques adyacentes libres se fusionan (coalescencia) para mitigar la fragmentación externa. Expone `obtenerMapaMarcos()` que retorna un `std::array<int, 32>` con el PID dueño de cada marco (o `-1` si libre), usado por la GUI para dibujar la cuadrícula.

#### `GestorES`
Define tres dispositivos: `Teclado (0)`, `Disco (1)` y `Red (2)`. Cada uno posee su propio par `std::mutex` + `std::condition_variable`. Cuando un proceso solicita E/S, su hilo se suspende realmente en `cvDisp.wait()` hasta que el dispositivo queda libre, simulando un bloqueo real de I/O. Al completarse, se dispara `notify_one()` para desbloquear el siguiente proceso en espera.

#### `GestorArchivos`
Mantiene un directorio raíz en memoria y un **disco virtual de 32 bloques**. Al crear un archivo se asignan bloques contiguos con First-Fit; al eliminar se liberan. Permite crear, abrir, cerrar y eliminar archivos. La eliminación rechaza archivos abiertos. Expone `obtenerMapaDisco()` para visualizar la ocupación del disco bloque a bloque.

#### `InterfazGrafica`
Bucle Dear ImGui sobre GLFW/OpenGL3. La pantalla se divide en **3 columnas proporcionales** (28% / 42% / 30%) calculadas dinámicamente con `GetContentRegionAvail()` para adaptarse a cualquier resolución o escala de fuente sin dejar huecos. Todos los inputs numéricos tienen ancho proporcional al panel y todos los botones principales usan `ImVec2(-1, 0)` para ocupar el ancho completo.

---

## Requisitos previos

### 1. MinGW-w64 con GCC ≥ 12
Descarga desde [winlibs.com](https://winlibs.com) o instala via [MSYS2](https://www.msys2.org/):
```bash
pacman -S mingw-w64-x86_64-gcc
```
Asegúrate de que `g++` esté en el `PATH`:
```cmd
g++ --version
```

### 2. GLFW 3 (precompilado para MinGW)
Descarga los binarios desde [glfw.org/download](https://www.glfw.org/download.html) → **Windows pre-compiled binaries → 64-bit MinGW**.

Extrae y copia:
- `include/GLFW/` → a la carpeta del proyecto (o a un path incluido con `-I`)
- `lib-mingw-w64/libglfw3.a` → a la carpeta del proyecto (o a un path incluido con `-L`)

### 3. Dear ImGui
Clona o descarga desde [github.com/ocornut/imgui](https://github.com/ocornut/imgui).

Copia estos archivos directamente en la carpeta del proyecto:
```
imgui.h
imgui.cpp
imgui_internal.h
imgui_draw.cpp
imgui_tables.cpp
imgui_widgets.cpp
imconfig.h
imgui_impl_glfw.h
imgui_impl_glfw.cpp
imgui_impl_opengl3.h
imgui_impl_opengl3.cpp
imgui_impl_opengl3_loader.h
```
Los backends GLFW/OpenGL3 están en `imgui/backends/` dentro del repositorio de ImGui.

---

## Estructura de archivos esperada antes de compilar

```
proyecto/
├── compilar.bat
├── principal.cpp
├── GestorProcesos.h / .cpp
├── GestorMemoria.h  / .cpp
├── GestorES.h       / .cpp
├── GestorArchivos.h / .cpp
├── InterfazGrafica.h / .cpp
├── imgui.h / imgui.cpp
├── imgui_internal.h
├── imgui_draw.cpp
├── imgui_tables.cpp
├── imgui_widgets.cpp
├── imconfig.h
├── imgui_impl_glfw.h / .cpp
├── imgui_impl_opengl3.h / .cpp
├── imgui_impl_opengl3_loader.h
├── GLFW/
│   └── glfw3.h
└── libglfw3.a
```

---

## Compilación

Desde una terminal con MinGW en el `PATH`, dentro de la carpeta del proyecto:

```cmd
compilar.bat
```

El script ejecuta internamente:
```cmd
g++ -std=c++20 -O2 -Wall -o minikernel.exe ^
    principal.cpp GestorProcesos.cpp GestorMemoria.cpp ^
    GestorES.cpp GestorArchivos.cpp InterfazGrafica.cpp ^
    imgui.cpp imgui_draw.cpp imgui_tables.cpp imgui_widgets.cpp ^
    imgui_impl_glfw.cpp imgui_impl_opengl3.cpp ^
    -I. -lglfw3 -lopengl32 -lgdi32 -luser32 -lkernel32
```

Si la compilación es exitosa se genera `minikernel.exe` en la misma carpeta.

> **Nota:** Si `libglfw3.a` no está en la carpeta del proyecto, agrega `-L<ruta>` al script. Por ejemplo: `-LC:/glfw/lib-mingw-w64`.

---

## Ejecución

```cmd
minikernel.exe
```

O simplemente haciendo doble clic en `minikernel.exe` desde el Explorador de Windows.

No requiere argumentos, no usa consola (toda la salida es visual en la ventana ImGui) y no genera archivos externos.

---

## Uso de la interfaz

La ventana se divide en tres columnas visibles en todo momento:

### Columna izquierda — Controles

**Sección Procesos:**
| Campo | Descripción |
|---|---|
| Quantum | Ticks de CPU que recibe cada proceso antes de ser desalojado |
| Nombre | Nombre identificador del proceso |
| Rafaga | Número total de ticks de CPU que necesita el proceso |
| Memoria B | Bytes de memoria principal requeridos (máx. 2048) |
| Disp. E/S | ID del dispositivo de E/S a usar: `0`=Teclado, `1`=Disco, `2`=Red, `-1`=ninguno |
| Dur. E/S | Ticks que el proceso permanecerá bloqueado esperando E/S |

Pulsa **Lanzar proceso** para inyectarlo inmediatamente en la cola del planificador. Puede lanzarse en cualquier momento, incluso mientras otros procesos están corriendo.

**Sección Archivos:**
- Ingresa nombre y tamaño en bytes, pulsa **Crear archivo** para registrarlo en el directorio y asignarle bloques en el disco virtual.
- Para eliminar, escribe el nombre exacto del archivo en el campo inferior y pulsa **Eliminar archivo**. No es posible eliminar archivos abiertos.

### Columna central — Procesos y Log

- **Lista de procesos:** muestra cada BCP con PID, nombre, estado coloreado (`EJEC` en verde, `ESPER` en naranja, `TERM` en gris), ráfaga restante/total y memoria asignada.
- **Log de eventos:** registro cronológico en tiempo real de todas las operaciones del kernel (asignaciones de memoria, ticks de CPU, bloqueos/desbloqueos de E/S, creación/eliminación de archivos). Se auto-desplaza al final.

### Columna derecha — Mapas y E/S

- **Mapa de Memoria:** cuadrícula de 32 marcos. Cada celda muestra `[P1]`, `[P2]`... en verde si está ocupada, o `[--]` en gris si está libre. El número de columnas se adapta automáticamente al ancho de la columna.
- **Mapa de Disco:** cuadrícula de 32 bloques del disco virtual. Muestra `[A1]`, `[A2]`... en azul para bloques ocupados por archivos, o `[--]` en gris para libres.
- **E/S:** estado de los tres dispositivos en tiempo real: `libre` (gris) u `OCUPADO PID X` (naranja).

---

## Parámetros de simulación configurables en código

| Constante | Archivo | Valor por defecto | Descripción |
|---|---|---|---|
| `TAM_MEMORIA` | `GestorMemoria.h` | `2048` | Bytes totales de memoria simulada |
| `TAM_PAGINA` | `GestorMemoria.h` | `64` | Bytes por marco/página |
| `NUM_MARCOS` | `GestorMemoria.h` | `32` | Total de marcos (`TAM_MEMORIA / TAM_PAGINA`) |
| `NUM_BLOQUES_DISCO` | `GestorArchivos.h` | `32` | Bloques del disco virtual |
| `MAX_LOG` | `InterfazGrafica.h` | `300` | Máximo de líneas en el panel de log |
| tick de CPU | `GestorProcesos.cpp` | `200 ms` | Duración real de cada tick de CPU |
| tick de E/S | `GestorES.cpp` | `200 ms` | Duración real de cada tick de E/S |

---

## Conceptos de Sistemas Operativos demostrados

- **Planificación de CPU Round-Robin** con quantum configurable en tiempo de ejecución.
- **Transiciones de estado de proceso** (`NUEVO → LISTO → EJECUTANDO → ESPERANDO → TERMINADO`) visibles en tiempo real.
- **Asignación de memoria First-Fit** con coalescencia de bloques libres para reducir fragmentación externa.
- **Paginación simple**: traducción de dirección lógica a física mediante número de página y desplazamiento.
- **Bloqueo real de E/S**: los hilos se suspenden en `condition_variable::wait()` simulando una interrupción hardware al completarse.
- **Disco virtual con gestión de bloques**: asignación First-Fit contigua y liberación explícita al eliminar archivos.
- **Sincronización con mutex**: todos los recursos compartidos (cola de listos, lista de procesos, bloques de memoria, dispositivos) están protegidos con `std::mutex` para evitar race conditions.

---

## Notas y limitaciones conocidas

- La memoria es de **2048 bytes simulados**, no bytes reales del sistema; es suficiente para visualizar fragmentación y paginación a escala reducida.
- El disco virtual usa asignación **contigua**; si el disco está muy fragmentado, archivos grandes pueden fallar aunque haya bloques libres suficientes en total.
- Cada tick equivale a **200 ms reales**; con procesos de ráfaga alta la simulación puede tardar varios segundos en terminar. Ajusta la constante en `GestorProcesos.cpp` si necesitas mayor velocidad.
- El planificador no implementa prioridades; todos los procesos compiten en igualdad de condiciones.
- La GUI no soporta redimensionado de columnas manual en tiempo de ejecución (las proporciones se recalculan automáticamente al cambiar el tamaño de la ventana).
