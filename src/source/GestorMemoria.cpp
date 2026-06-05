#include "GestorMemoria.h"
#include <sstream>
#include <algorithm>

GestorMemoria::GestorMemoria(FnLog fn) : fnLog(fn) {
    bloques.push_back({0, TAM_MEMORIA, -1});
}

int GestorMemoria::asignar(int pid, int tamano) {
    std::lock_guard<std::mutex> lk(mtx);
    for (auto& b : bloques) {
        if (b.pid == -1 && b.tamano >= tamano) {
            int base = b.base;
            if (b.tamano > tamano) {
                BloqueMemoria resto{base + tamano, b.tamano - tamano, -1};
                b.tamano = tamano;
                b.pid    = pid;
                auto it = std::find_if(bloques.begin(), bloques.end(),
                    [base](const BloqueMemoria& x){ return x.base == base; });
                bloques.insert(it + 1, resto);
            } else {
                b.pid = pid;
            }
            std::ostringstream oss;
            oss << "[GM] PID " << pid << " -> " << tamano << "B en base " << base;
            fnLog(oss.str());
            return base;
        }
    }
    fnLog("[GM] Sin espacio para PID " + std::to_string(pid));
    return -1;
}

void GestorMemoria::liberar(int pid) {
    std::lock_guard<std::mutex> lk(mtx);
    bool encontrado = false;
    for (auto& b : bloques)
        if (b.pid == pid) { b.pid = -1; encontrado = true; }
    if (encontrado) {
        fusionar();
        fnLog("[GM] PID " + std::to_string(pid) + " libero memoria");
    }
}

void GestorMemoria::fusionar() {
    for (size_t i = 0; i + 1 < bloques.size(); ) {
        if (bloques[i].pid == -1 && bloques[i+1].pid == -1) {
            bloques[i].tamano += bloques[i+1].tamano;
            bloques.erase(bloques.begin() + i + 1);
        } else { ++i; }
    }
}

int GestorMemoria::logicoAFisico(int base, int dirLogica) const {
    int pagina = dirLogica / TAM_PAGINA;
    int desp   = dirLogica % TAM_PAGINA;
    int marco  = (base / TAM_PAGINA) + pagina;
    return marco * TAM_PAGINA + desp;
}

std::vector<BloqueMemoria> GestorMemoria::obtenerSnapshot() {
    std::lock_guard<std::mutex> lk(mtx);
    return bloques;
}

// Construye un array de NUM_MARCOS entradas indicando que pid ocupa cada marco
std::array<int, NUM_MARCOS> GestorMemoria::obtenerMapaMarcos() {
    std::lock_guard<std::mutex> lk(mtx);
    std::array<int, NUM_MARCOS> mapa;
    mapa.fill(-1);
    for (auto& b : bloques) {
        if (b.pid == -1) continue;
        int marcoInicio = b.base / TAM_PAGINA;
        int numMarcos   = (b.tamano + TAM_PAGINA - 1) / TAM_PAGINA;
        for (int i = 0; i < numMarcos && (marcoInicio + i) < NUM_MARCOS; ++i)
            mapa[marcoInicio + i] = b.pid;
    }
    return mapa;
}
