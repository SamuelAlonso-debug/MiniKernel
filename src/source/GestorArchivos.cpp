#include "GestorArchivos.h"
#include <sstream>
#include <algorithm>

GestorArchivos::GestorArchivos(FnLog fn) : fnLog(fn) {
    disco.fill(-1);
}

int GestorArchivos::calcularBloques(int tamanoBytes) const {
    // 1 bloque de disco = 64 bytes simulados
    return std::max(1, (tamanoBytes + 63) / 64);
}

bool GestorArchivos::asignarBloquesDisco(int idArchivo, int cantidad) {
    // Busca 'cantidad' bloques libres contiguos (First-Fit)
    int libresConsecutivos = 0;
    int inicio = -1;
    for (int i = 0; i < NUM_BLOQUES_DISCO; ++i) {
        if (disco[i] == -1) {
            if (libresConsecutivos == 0) inicio = i;
            if (++libresConsecutivos == cantidad) {
                for (int j = inicio; j < inicio + cantidad; ++j)
                    disco[j] = idArchivo;
                return true;
            }
        } else {
            libresConsecutivos = 0;
            inicio = -1;
        }
    }
    return false; // fragmentacion o disco lleno
}

void GestorArchivos::liberarBloquesDisco(int idArchivo) {
    for (auto& b : disco)
        if (b == idArchivo) b = -1;
}

int GestorArchivos::crearArchivo(const std::string& nombre, int tamano) {
    std::lock_guard<std::mutex> lk(mtx);
    if (buscar(nombre)) {
        fnLog("[GA] Crear FALLIDO: '" + nombre + "' ya existe");
        return -1;
    }
    int bloques = calcularBloques(tamano);
    int id = siguienteId++;
    if (!asignarBloquesDisco(id, bloques)) {
        fnLog("[GA] Disco lleno para '" + nombre + "'");
        --siguienteId;
        return -1;
    }
    directorio.push_back({id, nombre, tamano, false, -1, bloques});
    std::ostringstream oss;
    oss << "[GA] Archivo '" << nombre << "' creado (ID=" << id
        << ", " << tamano << "B, " << bloques << " bloques disco)";
    fnLog(oss.str());
    return id;
}

// FIX 2: eliminar archivo por nombre, liberar bloques de disco
int GestorArchivos::eliminarArchivo(const std::string& nombre) {
    std::lock_guard<std::mutex> lk(mtx);
    auto it = std::find_if(directorio.begin(), directorio.end(),
        [&](const BCA& a){ return a.nombre == nombre; });
    if (it == directorio.end()) {
        fnLog("[GA] Eliminar FALLIDO: '" + nombre + "' no existe");
        return -1;
    }
    if (it->abierto) {
        fnLog("[GA] Eliminar FALLIDO: '" + nombre + "' esta abierto");
        return -1;
    }
    liberarBloquesDisco(it->id);
    fnLog("[GA] Archivo '" + nombre + "' (ID=" + std::to_string(it->id) + ") eliminado");
    directorio.erase(it);
    return 0;
}

int GestorArchivos::abrirArchivo(const std::string& nombre, int pid) {
    std::lock_guard<std::mutex> lk(mtx);
    BCA* a = buscar(nombre);
    if (!a) { fnLog("[GA] Abrir FALLIDO: '" + nombre + "' no existe"); return -1; }
    if (a->abierto) { fnLog("[GA] Abrir FALLIDO: '" + nombre + "' ya abierto"); return -1; }
    a->abierto = true; a->pidPropietario = pid;
    fnLog("[GA] PID " + std::to_string(pid) + " abrio '" + nombre + "'");
    return 0;
}

int GestorArchivos::cerrarArchivo(const std::string& nombre, int pid) {
    std::lock_guard<std::mutex> lk(mtx);
    BCA* a = buscar(nombre);
    if (!a || !a->abierto || a->pidPropietario != pid) {
        fnLog("[GA] Cerrar FALLIDO: '" + nombre + "'");
        return -1;
    }
    a->abierto = false; a->pidPropietario = -1;
    fnLog("[GA] PID " + std::to_string(pid) + " cerro '" + nombre + "'");
    return 0;
}

void GestorArchivos::listarDirectorio() {
    std::lock_guard<std::mutex> lk(mtx);
    fnLog("[GA] Directorio: " + std::to_string(directorio.size()) + " archivo(s)");
}

std::vector<BCA> GestorArchivos::obtenerSnapshot() {
    std::lock_guard<std::mutex> lk(mtx);
    return directorio;
}

std::array<int, NUM_BLOQUES_DISCO> GestorArchivos::obtenerMapaDisco() {
    std::lock_guard<std::mutex> lk(mtx);
    return disco;
}

BCA* GestorArchivos::buscar(const std::string& nombre) {
    for (auto& a : directorio)
        if (a.nombre == nombre) return &a;
    return nullptr;
}

BCA* GestorArchivos::buscarPorId(int id) {
    for (auto& a : directorio)
        if (a.id == id) return &a;
    return nullptr;
}
