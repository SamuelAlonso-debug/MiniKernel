#pragma once
#include <vector>
#include <mutex>
#include <functional>
#include <string>
#include <array>

using FnLog = std::function<void(const std::string&)>;

static constexpr int TAM_MEMORIA   = 2048;
static constexpr int TAM_PAGINA    = 64;
static constexpr int NUM_MARCOS    = TAM_MEMORIA / TAM_PAGINA;  // 32 marcos

struct BloqueMemoria {
    int base;
    int tamano;
    int pid;   // -1 = libre
};

class GestorMemoria {
public:
    GestorMemoria(FnLog fnLog);

    // First-Fit thread-safe; retorna base o -1
    int  asignar(int pid, int tamano);

    // Libera bloque y fusiona vecinos libres
    void liberar(int pid);

    // Traduccion logica->fisica con paginacion simple
    int  logicoAFisico(int base, int dirLogica) const;

    // Snapshot de bloques para GUI (lista)
    std::vector<BloqueMemoria> obtenerSnapshot();

    // Snapshot del mapa de marcos: indice=marco, valor=pid(-1=libre)
    std::array<int, NUM_MARCOS> obtenerMapaMarcos();

private:
    std::vector<BloqueMemoria> bloques;
    mutable std::mutex         mtx;
    FnLog                      fnLog;

    void fusionar(); // llamar con mtx bloqueado
};
