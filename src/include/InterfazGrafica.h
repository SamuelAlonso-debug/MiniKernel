#pragma once
#include "GestorProcesos.h"
#include "GestorMemoria.h"
#include "GestorES.h"
#include "GestorArchivos.h"
#include <deque>
#include <mutex>
#include <string>

class InterfazGrafica {
public:
    InterfazGrafica(GestorProcesos& gp, GestorMemoria& gm,
                    GestorES& ges, GestorArchivos& ga);

    bool inicializar();
    void ejecutar();
    void destruir();

    // Thread-safe: llamado desde cualquier hilo
    void agregarLog(const std::string& msg);

private:
    GestorProcesos& gp;
    GestorMemoria&  gm;
    GestorES&       ges;
    GestorArchivos& ga;

    std::deque<std::string> logMensajes;
    std::mutex              mtxLog;
    static constexpr int    MAX_LOG = 300;

    // Formulario proceso
    char nombreProc[64]{"Proceso"};
    int  rafagaProc{5};
    int  memoriaProc{128};
    int  dispESProc{-1};
    int  durESProc{2};
    int  quantumVal{2};

    // Formulario archivo
    char nombreArchivo[64]{"archivo.bin"};
    int  tamanoArchivo{100};
    char nombreEliminar[64]{""};

    void dibujarPanelControl();
    void dibujarPanelProcesos(float alto); // alto dinamico en px
    void dibujarPanelLog();
    void dibujarPanelMemoria(float alto);  // alto dinamico en px
    void dibujarPanelArchivos(float alto); // alto dinamico en px
    void dibujarPanelES();

    void aplicarEstiloMinimalista();
};
