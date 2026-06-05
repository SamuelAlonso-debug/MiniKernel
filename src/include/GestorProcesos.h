#pragma once
#include <string>
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <atomic>
#include <queue>

// Estado del ciclo de vida del proceso
enum class EstadoProceso { NUEVO, LISTO, EJECUTANDO, ESPERANDO, TERMINADO };

// Bloque de Control de Proceso
struct BCP {
    int           pid;
    std::string   nombre;
    EstadoProceso estado;
    int           rafagaTotal;
    int           rafagaRestante;
    int           tamanoMemoria;
    int           baseMemoria;    // -1 = sin asignar
    int           dispositivoES;  // -1 = ninguno
    int           duracionES;
};

// Firma del callback de log
using FnLog = std::function<void(const std::string&)>;

class GestorProcesos {
public:
    GestorProcesos(int quantum, FnLog fnLog);
    ~GestorProcesos();

    // Crea BCP y lanza hilo del proceso
    void lanzarProceso(const std::string& nombre, int rafaga,
                       int memoria, int dispES, int durES);

    // Detiene todos los hilos ordenadamente
    void detener();

    // Snapshot thread-safe de BCPs para la GUI
    std::vector<BCP> obtenerSnapshot();

    // Accesible desde los gestores de Memoria y E/S
    std::mutex              mtxCPU;
    std::condition_variable cvCPU;
    int                     pidEnCPU{-1};
    int                     quantum;
    std::atomic<bool>       activo{true};

private:
    // Hilo + BCP agrupados
    struct EntradaHilo {
        BCP         bcp;
        std::thread hilo;
    };

    std::vector<EntradaHilo*> entradas;
    std::mutex                mtxLista;
    FnLog                     fnLog;
    std::atomic<int>          siguientePid{1};

    // Cola Round-Robin y hilo planificador
    std::queue<int>           colaListos;
    std::mutex                mtxCola;
    std::condition_variable   cvCola;
    std::thread               hiloplanificador;

    void bucleplanificador();
    void ejecutarProceso(EntradaHilo* e);
    EntradaHilo* buscarEntrada(int pid);
};
