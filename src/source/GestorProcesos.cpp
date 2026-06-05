#include "GestorProcesos.h"
#include "GestorMemoria.h"
#include "GestorES.h"
#include <chrono>
#include <sstream>

extern GestorMemoria* gestorMem;
extern GestorES*      gestorES;

GestorProcesos::GestorProcesos(int q, FnLog fn)
    : quantum(q), fnLog(fn)
{
    hiloplanificador = std::thread(&GestorProcesos::bucleplanificador, this);
}

GestorProcesos::~GestorProcesos() { detener(); }

void GestorProcesos::lanzarProceso(const std::string& nombre, int rafaga,
                                    int memoria, int dispES, int durES)
{
    auto* e = new EntradaHilo();
    {
        std::lock_guard<std::mutex> lk(mtxLista);
        e->bcp = BCP{siguientePid++, nombre, EstadoProceso::NUEVO,
                     rafaga, rafaga, memoria, -1, dispES, durES};
        entradas.push_back(e);
    }
    std::ostringstream oss;
    oss << "[GP] PID " << e->bcp.pid << " (" << nombre << ") NUEVO->LISTO";
    fnLog(oss.str());

    e->bcp.estado = EstadoProceso::LISTO;
    {
        std::lock_guard<std::mutex> lk(mtxCola);
        colaListos.push(e->bcp.pid);
    }
    // FIX 1: notify_one() despierta el planificador dormido en cvCola.wait()
    cvCola.notify_one();

    e->hilo = std::thread(&GestorProcesos::ejecutarProceso, this, e);
}

// FIX 1: el planificador NUNCA sale del bucle while(activo);
// cuando la cola se vacia, duerme en cvCola.wait() hasta recibir notify_one().
void GestorProcesos::bucleplanificador() {
    while (activo) {
        int pid = -1;
        {
            std::unique_lock<std::mutex> lkCola(mtxCola);
            // Duerme aqui si la cola esta vacia; se despierta con lanzarProceso()
            cvCola.wait(lkCola, [this]{ return !colaListos.empty() || !activo; });
            if (!activo) break;
            pid = colaListos.front();
            colaListos.pop();
        }

        auto* e = buscarEntrada(pid);
        if (!e || e->bcp.estado == EstadoProceso::TERMINADO) continue;

        {
            std::lock_guard<std::mutex> lkCPU(mtxCPU);
            pidEnCPU = pid;
            e->bcp.estado = EstadoProceso::EJECUTANDO;
        }
        cvCPU.notify_all();

        // Ejecutar quantum ticks de 200ms
        for (int t = 0; t < quantum && activo; ++t) {
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
            std::lock_guard<std::mutex> lkCPU(mtxCPU);
            if (e->bcp.estado != EstadoProceso::EJECUTANDO) break;

            e->bcp.rafagaRestante--;
            std::ostringstream oss;
            oss << "[GP] PID " << pid << " cpu tick. Rafaga=" << e->bcp.rafagaRestante;
            fnLog(oss.str());

            if (e->bcp.rafagaRestante <= 0) {
                e->bcp.estado = EstadoProceso::TERMINADO;
                if (gestorMem && e->bcp.baseMemoria != -1)
                    gestorMem->liberar(pid);
                fnLog("[GP] PID " + std::to_string(pid) + " TERMINADO");
                pidEnCPU = -1;
                cvCPU.notify_all();
                goto siguiente; // sale del for y del bloque de CPU
            }
        }

        // Quantum agotado o interrumpido por E/S
        {
            std::lock_guard<std::mutex> lkCPU(mtxCPU);
            if (e->bcp.estado == EstadoProceso::EJECUTANDO) {
                e->bcp.estado = EstadoProceso::LISTO;
                fnLog("[GP] PID " + std::to_string(pid) + " quantum agotado -> LISTO");
                {
                    std::lock_guard<std::mutex> lk2(mtxCola);
                    colaListos.push(pid);
                }
                cvCola.notify_one();
            }
            pidEnCPU = -1;
        }
        cvCPU.notify_all();

        siguiente:;
    }
}

void GestorProcesos::ejecutarProceso(EntradaHilo* e) {
    // Asignar memoria antes de entrar a la CPU
    if (gestorMem) {
        int base = gestorMem->asignar(e->bcp.pid, e->bcp.tamanoMemoria);
        std::lock_guard<std::mutex> lk(mtxLista);
        e->bcp.baseMemoria = base;
    }

    // Esperar primera vez que el planificador asigne la CPU
    {
        std::unique_lock<std::mutex> lkCPU(mtxCPU);
        cvCPU.wait(lkCPU, [&]{
            return e->bcp.estado == EstadoProceso::EJECUTANDO ||
                   e->bcp.estado == EstadoProceso::TERMINADO  || !activo;
        });
    }

    // Solicitar E/S si corresponde (bloqueo real)
    if (e->bcp.dispositivoES >= 0 && gestorES &&
        e->bcp.estado != EstadoProceso::TERMINADO)
    {
        {
            std::lock_guard<std::mutex> lkCPU(mtxCPU);
            e->bcp.estado = EstadoProceso::ESPERANDO;
            pidEnCPU = -1;
        }
        cvCPU.notify_all();
        fnLog("[GP] PID " + std::to_string(e->bcp.pid) +
              " ESPERANDO E/S dispositivo " + std::to_string(e->bcp.dispositivoES));

        gestorES->solicitarES(e->bcp.pid, e->bcp.dispositivoES, e->bcp.duracionES, fnLog);

        fnLog("[GP] PID " + std::to_string(e->bcp.pid) + " E/S OK -> LISTO");
        e->bcp.estado = EstadoProceso::LISTO;
        {
            std::lock_guard<std::mutex> lk(mtxCola);
            colaListos.push(e->bcp.pid);
        }
        cvCola.notify_one();

        // Esperar segunda asignacion de CPU para terminar rafaga
        std::unique_lock<std::mutex> lkCPU(mtxCPU);
        cvCPU.wait(lkCPU, [&]{
            return e->bcp.estado == EstadoProceso::EJECUTANDO ||
                   e->bcp.estado == EstadoProceso::TERMINADO  || !activo;
        });
    }
}

void GestorProcesos::detener() {
    activo = false;
    cvCola.notify_all();
    cvCPU.notify_all();
    if (hiloplanificador.joinable()) hiloplanificador.join();
    std::lock_guard<std::mutex> lk(mtxLista);
    for (auto* e : entradas) {
        if (e->hilo.joinable()) e->hilo.join();
        delete e;
    }
    entradas.clear();
}

std::vector<BCP> GestorProcesos::obtenerSnapshot() {
    std::lock_guard<std::mutex> lk(mtxLista);
    std::vector<BCP> snap;
    snap.reserve(entradas.size());
    for (auto* e : entradas) snap.push_back(e->bcp);
    return snap;
}

GestorProcesos::EntradaHilo* GestorProcesos::buscarEntrada(int pid) {
    std::lock_guard<std::mutex> lk(mtxLista);
    for (auto* e : entradas)
        if (e->bcp.pid == pid) return e;
    return nullptr;
}
