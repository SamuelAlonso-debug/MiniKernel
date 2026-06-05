#pragma once
#include <string>
#include <vector>
#include <array>
#include <mutex>
#include <functional>

using FnLog = std::function<void(const std::string&)>;

static constexpr int NUM_BLOQUES_DISCO = 32;  // Disco virtual de 32 bloques

// Bloque de Control de Archivo
struct BCA {
    int         id;
    std::string nombre;
    int         tamano;
    bool        abierto{false};
    int         pidPropietario{-1};
    int         bloquesOcupados{0}; // cuantos bloques de disco usa
};

class GestorArchivos {
public:
    GestorArchivos(FnLog fnLog);

    int  crearArchivo(const std::string& nombre, int tamano);
    int  eliminarArchivo(const std::string& nombre);   // FIX 2: eliminacion
    int  abrirArchivo(const std::string& nombre, int pid);
    int  cerrarArchivo(const std::string& nombre, int pid);
    void listarDirectorio();

    // Snapshots para GUI
    std::vector<BCA>                        obtenerSnapshot();
    std::array<int, NUM_BLOQUES_DISCO>      obtenerMapaDisco(); // id archivo o -1

private:
    std::vector<BCA>                   directorio;
    std::array<int, NUM_BLOQUES_DISCO> disco;  // -1=libre, id=archivo
    std::mutex                         mtx;
    FnLog                              fnLog;
    int                                siguienteId{1};

    BCA* buscar(const std::string& nombre);      // con mtx bloqueado
    BCA* buscarPorId(int id);                    // con mtx bloqueado
    int  calcularBloques(int tamanoBytes) const;
    bool asignarBloquesDisco(int idArchivo, int cantidad);  // true si ok
    void liberarBloquesDisco(int idArchivo);
};
