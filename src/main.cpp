#include "GestorProcesos.h"
#include "GestorMemoria.h"
#include "GestorES.h"
#include "GestorArchivos.h"
#include "InterfazGrafica.h"
#include "imgui.h"
#include <memory>

// Punteros globales accedidos desde GestorProcesos.cpp
GestorMemoria* gestorMem = nullptr;
GestorES*      gestorES  = nullptr;

int main() {
    // Crear interfaz primero para capturar el log desde el inicio
    // El log se comparte como lambda capture
    // Orden de construccion importa: GUI primero para tener fnLog disponible

    // Temporal: creamos la GUI despues de los gestores para poder capturar referencia
    std::unique_ptr<InterfazGrafica> gui;

    FnLog fnLog = [&gui](const std::string& msg) {
        if (gui) gui->agregarLog(msg);
    };

    auto gm  = std::make_unique<GestorMemoria>(fnLog);
    auto ges = std::make_unique<GestorES>(fnLog);
    auto ga  = std::make_unique<GestorArchivos>(fnLog);
    auto gp  = std::make_unique<GestorProcesos>(2, fnLog);

    // Asignar punteros globales para acceso desde hilos de proceso
    gestorMem = gm.get();
    gestorES  = ges.get();

    gui = std::make_unique<InterfazGrafica>(*gp, *gm, *ges, *ga);

    if (!gui->inicializar()) return 1;
    ImGuiIO& io = ImGui::GetIO();
    io.FontGlobalScale = 1.5f;

    // Archivos iniciales de demostración
    ga->crearArchivo("sistema.bin", 256);
    ga->crearArchivo("datos.txt",   128);

    gui->ejecutar();
    gui->destruir();

    gp->detener();
    return 0;
}
