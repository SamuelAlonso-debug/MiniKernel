#pragma once
#include <string>
#include <vector>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <memory>

using FnLog = std::function<void(const std::string&)>;

// Dispositivo de E/S con semaforo binario propio (mutex+cv)
struct DispositivoES {
    int                     id;
    std::string             nombre;
    bool                    ocupado{false};
    int                     pidActual{-1};
    std::mutex              mtxDisp;
    std::condition_variable cvDisp;

    // No copiable ni movible (mutex/cv lo impiden)
    DispositivoES(int i, std::string n) : id(i), nombre(std::move(n)) {}
    DispositivoES(const DispositivoES&) = delete;
    DispositivoES& operator=(const DispositivoES&) = delete;
};

class GestorES {
public:
    GestorES(FnLog fnLog);

    // Bloqueo: suspende el hilo hasta obtener el dispositivo y completar E/S
    void solicitarES(int pid, int idDisp, int duracionTicks, FnLog fnLog);

    // Snapshot para GUI (datos planos, sin mutex/cv)
    struct InfoDispositivo { int id; std::string nombre; bool ocupado; int pidActual; };
    std::vector<InfoDispositivo> obtenerSnapshot();

private:
    // unique_ptr para evitar copias de DispositivoES
    std::vector<std::unique_ptr<DispositivoES>> dispositivos;
    FnLog                                        fnLog;
    std::mutex                                   mtxLista;
};
