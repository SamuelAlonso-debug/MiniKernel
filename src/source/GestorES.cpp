#include "GestorES.h"
#include <sstream>
#include <chrono>
#include <thread>

GestorES::GestorES(FnLog fn) : fnLog(fn) {
    dispositivos.push_back(std::make_unique<DispositivoES>(0, "Teclado"));
    dispositivos.push_back(std::make_unique<DispositivoES>(1, "Disco"));
    dispositivos.push_back(std::make_unique<DispositivoES>(2, "Red"));
    fnLog("[ES] Dispositivos: Teclado(0) Disco(1) Red(2)");
}

void GestorES::solicitarES(int pid, int idDisp, int duracionTicks, FnLog log) {
    if (idDisp < 0 || idDisp >= (int)dispositivos.size()) {
        log("[ES] Dispositivo invalido: " + std::to_string(idDisp));
        return;
    }
    auto& disp = *dispositivos[idDisp];

    // Bloqueo real: esperar hasta que el dispositivo quede libre
    std::unique_lock<std::mutex> lk(disp.mtxDisp);
    disp.cvDisp.wait(lk, [&]{ return !disp.ocupado; });

    disp.ocupado   = true;
    disp.pidActual = pid;

    std::ostringstream oss;
    oss << "[ES] PID " << pid << " usando " << disp.nombre
        << " por " << duracionTicks << " ticks";
    log(oss.str());

    lk.unlock();
    // Simular duracion de E/S (cada tick = 200ms)
    std::this_thread::sleep_for(std::chrono::milliseconds(200 * duracionTicks));
    lk.lock();

    disp.ocupado   = false;
    disp.pidActual = -1;

    oss.str("");
    oss << "[ES] Interrupcion: " << disp.nombre << " libre (PID " << pid << ")";
    log(oss.str());

    disp.cvDisp.notify_one();
}

std::vector<GestorES::InfoDispositivo> GestorES::obtenerSnapshot() {
    std::lock_guard<std::mutex> lk(mtxLista);
    std::vector<InfoDispositivo> snap;
    for (auto& d : dispositivos)
        snap.push_back({d->id, d->nombre, d->ocupado, d->pidActual});
    return snap;
}
