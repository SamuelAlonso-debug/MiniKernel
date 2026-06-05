#include "InterfazGrafica.h"
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include <GLFW/glfw3.h>
#include <sstream>

static GLFWwindow* ventana = nullptr;

InterfazGrafica::InterfazGrafica(GestorProcesos& gp_, GestorMemoria& gm_,
                                  GestorES& ges_, GestorArchivos& ga_)
    : gp(gp_), gm(gm_), ges(ges_), ga(ga_) {}

void InterfazGrafica::agregarLog(const std::string& msg) {
    std::lock_guard<std::mutex> lk(mtxLog);
    logMensajes.push_back(msg);
    if ((int)logMensajes.size() > MAX_LOG) logMensajes.pop_front();
}

bool InterfazGrafica::inicializar() {
    if (!glfwInit()) return false;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    ventana = glfwCreateWindow(1400, 800, "Mini-Kernel", nullptr, nullptr);
    if (!ventana) { glfwTerminate(); return false; }
    glfwMakeContextCurrent(ventana);
    glfwSwapInterval(1);
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    // Escalar fuente base para que los controles sean proporcionales a 1.5x
    io.FontGlobalScale = 1.0f; // el usuario puede ajustar; layout usa GetContentRegionAvail
    aplicarEstiloMinimalista();
    ImGui_ImplGlfw_InitForOpenGL(ventana, true);
    ImGui_ImplOpenGL3_Init("#version 330");
    return true;
}

void InterfazGrafica::aplicarEstiloMinimalista() {
    ImGui::StyleColorsDark();
    ImGuiStyle& s = ImGui::GetStyle();
    const ImVec4 negro  = {0.00f,0.00f,0.00f,1.0f};
    const ImVec4 trans  = {0.00f,0.00f,0.00f,0.0f};
    const ImVec4 grisO  = {0.10f,0.10f,0.10f,1.0f};
    const ImVec4 grisM  = {0.20f,0.20f,0.20f,1.0f};
    const ImVec4 blanco = {0.85f,0.85f,0.85f,1.0f};
    const ImVec4 verde  = {0.30f,0.75f,0.30f,1.0f};

    s.Colors[ImGuiCol_WindowBg]         = negro;
    s.Colors[ImGuiCol_TitleBg]          = trans;
    s.Colors[ImGuiCol_TitleBgActive]    = trans;
    s.Colors[ImGuiCol_TitleBgCollapsed] = trans;
    s.Colors[ImGuiCol_ChildBg]          = negro;
    s.Colors[ImGuiCol_PopupBg]          = grisO;
    s.Colors[ImGuiCol_Border]           = grisM;
    s.Colors[ImGuiCol_FrameBg]          = grisO;
    s.Colors[ImGuiCol_FrameBgHovered]   = grisM;
    s.Colors[ImGuiCol_FrameBgActive]    = grisM;
    s.Colors[ImGuiCol_Header]           = grisO;
    s.Colors[ImGuiCol_HeaderHovered]    = grisM;
    s.Colors[ImGuiCol_HeaderActive]     = grisM;
    s.Colors[ImGuiCol_Button]           = grisO;
    s.Colors[ImGuiCol_ButtonHovered]    = grisM;
    s.Colors[ImGuiCol_ButtonActive]     = verde;
    s.Colors[ImGuiCol_Text]             = blanco;
    s.Colors[ImGuiCol_ScrollbarBg]      = negro;
    s.Colors[ImGuiCol_ScrollbarGrab]    = grisM;
    s.Colors[ImGuiCol_SliderGrab]       = verde;
    s.Colors[ImGuiCol_CheckMark]        = verde;
    s.Colors[ImGuiCol_Tab]              = grisO;
    s.Colors[ImGuiCol_TabHovered]       = grisM;
    s.Colors[ImGuiCol_TabActive]        = grisM;
    s.WindowBorderSize = 1.0f;
    s.FrameBorderSize  = 0.0f;
    s.WindowRounding   = 0.0f;
    s.FrameRounding    = 2.0f;
    s.ItemSpacing      = {6, 6};
    s.WindowPadding    = {10, 10};
}

// ── Bucle principal ───────────────────────────────────────────────────────────
void InterfazGrafica::ejecutar() {
    ImGuiIO& io = ImGui::GetIO();
    while (!glfwWindowShouldClose(ventana)) {
        glfwPollEvents();
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // Ventana raiz cubre 100% de la pantalla, sin decoraciones
        ImGui::SetNextWindowPos({0, 0});
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::Begin("##raiz", nullptr,
            ImGuiWindowFlags_NoTitleBar  | ImGuiWindowFlags_NoResize   |
            ImGuiWindowFlags_NoMove      | ImGuiWindowFlags_NoScrollbar |
            ImGuiWindowFlags_NoBringToFrontOnFocus);

        // 3 columnas proporcionales: 30% | 40% | 30%
        float totalW = ImGui::GetContentRegionAvail().x;
        float col0W  = totalW * 0.28f;
        float col1W  = totalW * 0.42f;
        // col2 toma el resto automaticamente

        ImGui::Columns(3, "cols", true);
        ImGui::SetColumnWidth(0, col0W);
        ImGui::SetColumnWidth(1, col1W);
        float posY_inicial = ImGui::GetCursorPosY();

        // Col 1: Controles proceso + archivos
        ImGui::SetCursorPosY(posY_inicial);
        dibujarPanelControl();

        ImGui::NextColumn();

        // Col 2: Lista procesos (30% alto) + log (resto)
        ImGui::SetCursorPosY(posY_inicial);
        {
            float altoDisp = ImGui::GetContentRegionAvail().y;
            float altoProc = altoDisp * 0.30f;
            dibujarPanelProcesos(altoProc);
            ImGui::Spacing();
            dibujarPanelLog(); // usa todo el espacio restante
        }

        ImGui::NextColumn();

        // Col 3: Memoria + Disco + ES distribuidos verticalmente
        ImGui::SetCursorPosY(posY_inicial);
        {
            float altoDisp = ImGui::GetContentRegionAvail().y;
            float altoMem  = altoDisp * 0.35f;
            float altoArch = altoDisp * 0.40f;
            // ES toma el resto
            dibujarPanelMemoria(altoMem);
            ImGui::Spacing();
            dibujarPanelArchivos(altoArch);
            ImGui::Spacing();
            dibujarPanelES();
        }

        ImGui::Columns(1);
        ImGui::End();

        ImGui::Render();
        int w, h;
        glfwGetFramebufferSize(ventana, &w, &h);
        glViewport(0, 0, w, h);
        glClearColor(0, 0, 0, 1);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(ventana);
    }
}

void InterfazGrafica::destruir() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(ventana);
    glfwTerminate();
}

// ── Col 1: Panel control ──────────────────────────────────────────────────────
void InterfazGrafica::dibujarPanelControl() {
    float anchoUtil = ImGui::GetContentRegionAvail().x;

    ImGui::TextDisabled("PROCESOS");
    ImGui::Separator();

    // Quantum — input ancho completo menos etiqueta
    ImGui::SetNextItemWidth(anchoUtil * 0.45f);
    ImGui::InputInt("Quantum##q", &quantumVal);
    if (quantumVal < 1) quantumVal = 1;

    ImGui::Spacing();

    // Inputs de proceso: ancho = 55% del panel para dejar espacio a la etiqueta
    float wInput = anchoUtil * 0.55f;

    ImGui::SetNextItemWidth(wInput);
    ImGui::InputText("Nombre##p", nombreProc, sizeof(nombreProc));

    ImGui::SetNextItemWidth(wInput);
    ImGui::InputInt("Rafaga##p", &rafagaProc);
    if (rafagaProc < 1) rafagaProc = 1;

    ImGui::SetNextItemWidth(wInput);
    ImGui::InputInt("Memoria B##p", &memoriaProc);
    if (memoriaProc < 1) memoriaProc = 1;

    ImGui::SetNextItemWidth(wInput);
    ImGui::InputInt("Disp. E/S##p", &dispESProc);
    if (dispESProc < -1) dispESProc = -1;
    if (dispESProc >  2) dispESProc = 2;

    ImGui::SetNextItemWidth(wInput);
    ImGui::InputInt("Dur. E/S##p", &durESProc);
    if (durESProc < 1) durESProc = 1;

    ImGui::Spacing();
    // Boton ancho completo
    if (ImGui::Button("Lanzar proceso##btn", {-1, 0})) {
        gp.quantum = quantumVal;
        gp.lanzarProceso(nombreProc, rafagaProc, memoriaProc, dispESProc, durESProc);
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::TextDisabled("ARCHIVOS");

    ImGui::SetNextItemWidth(wInput);
    ImGui::InputText("Nombre##a", nombreArchivo, sizeof(nombreArchivo));

    ImGui::SetNextItemWidth(wInput);
    ImGui::InputInt("Tamano B##a", &tamanoArchivo);
    if (tamanoArchivo < 1) tamanoArchivo = 1;

    if (ImGui::Button("Crear archivo##btn", {-1, 0}))
        ga.crearArchivo(nombreArchivo, tamanoArchivo);

    ImGui::Spacing();
    ImGui::TextDisabled("Eliminar por nombre:");
    ImGui::SetNextItemWidth(anchoUtil);
    ImGui::InputText("##eliminar", nombreEliminar, sizeof(nombreEliminar));
    if (ImGui::Button("Eliminar archivo##btn", {-1, 0})) {
        if (nombreEliminar[0] != '\0')
            ga.eliminarArchivo(nombreEliminar);
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::TextDisabled("Sistemas Operativos");
    ImGui::TextDisabled("Proyecto: Simualación MiniKernel");    
    ImGui::TextDisabled("Samuel Enrique Alonso Hernández");

}

// ── Col 2a: Lista de procesos ─────────────────────────────────────────────────
void InterfazGrafica::dibujarPanelProcesos(float alto) {
    ImGui::TextDisabled("PROCESOS");
    ImGui::Separator();

    auto estadoStr = [](EstadoProceso e) -> const char* {
        switch(e) {
            case EstadoProceso::NUEVO:      return "NUEVO";
            case EstadoProceso::LISTO:      return "LISTO";
            case EstadoProceso::EJECUTANDO: return "EJEC ";
            case EstadoProceso::ESPERANDO:  return "ESPER";
            case EstadoProceso::TERMINADO:  return "TERM ";
        }
        return "?";
    };

    // BeginChild con alto dinamico pasado desde ejecutar()
    ImVec2 sz = {ImGui::GetContentRegionAvail().x, alto};
    ImGui::BeginChild("##procs", sz, false);
    for (auto& b : gp.obtenerSnapshot()) {
        ImVec4 c = {0.6f,0.6f,0.6f,1.0f};
        if (b.estado == EstadoProceso::EJECUTANDO) c = {0.3f,0.9f,0.3f,1.0f};
        if (b.estado == EstadoProceso::ESPERANDO)  c = {0.9f,0.7f,0.1f,1.0f};
        if (b.estado == EstadoProceso::TERMINADO)  c = {0.3f,0.3f,0.3f,1.0f};
        std::ostringstream oss;
        oss << "PID" << b.pid << " " << b.nombre
            << "  [" << estadoStr(b.estado) << "]"
            << "  cpu=" << b.rafagaRestante << "/" << b.rafagaTotal
            << "  mem=" << b.tamanoMemoria << "B";
        ImGui::TextColored(c, "%s", oss.str().c_str());
    }
    ImGui::EndChild();
}

// ── Col 2b: Log — ocupa TODO el espacio vertical restante ────────────────────
void InterfazGrafica::dibujarPanelLog() {
    ImGui::TextDisabled("LOG");
    ImGui::Separator();
    // {0,0} = expandir hasta el borde de la columna/ventana
    ImVec2 sz = {ImGui::GetContentRegionAvail().x, ImGui::GetContentRegionAvail().y};
    ImGui::BeginChild("##log", sz, false, ImGuiWindowFlags_HorizontalScrollbar);
    {
        std::lock_guard<std::mutex> lk(mtxLog);
        for (auto& msg : logMensajes)
            ImGui::TextUnformatted(msg.c_str());
    }
    if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
        ImGui::SetScrollHereY(1.0f);
    ImGui::EndChild();
}

// ── Col 3a: Mapa de marcos de memoria ────────────────────────────────────────
void InterfazGrafica::dibujarPanelMemoria(float alto) {
    ImGui::TextDisabled("MEMORIA  (%d marcos x %d B)", NUM_MARCOS, TAM_PAGINA);
    ImGui::Separator();

    ImVec2 sz = {ImGui::GetContentRegionAvail().x, alto};
    ImGui::BeginChild("##mem", sz, false);

    auto mapa = gm.obtenerMapaMarcos();
    // Calcular cuantos marcos caben por fila segun el ancho disponible
    float anchoCol  = ImGui::GetContentRegionAvail().x;
    float anchoCelda = ImGui::CalcTextSize("[P00]").x + 4.0f;
    int   porFila   = std::max(1, (int)(anchoCol / anchoCelda));

    for (int i = 0; i < NUM_MARCOS; ++i) {
        int pid = mapa[i];
        std::string lbl = (pid == -1) ? "[--]" : "[P" + std::to_string(pid) + "]";
        ImVec4 c = (pid == -1)
            ? ImVec4{0.30f,0.30f,0.30f,1.0f}
            : ImVec4{0.30f,0.80f,0.30f,1.0f};
        ImGui::TextColored(c, "%s", lbl.c_str());
        if ((i + 1) % porFila != 0) ImGui::SameLine(0, 2);
    }
    ImGui::EndChild();
}

// ── Col 3b: Archivos + mapa de disco ─────────────────────────────────────────
void InterfazGrafica::dibujarPanelArchivos(float alto) {
    ImGui::TextDisabled("ARCHIVOS / DISCO (%d bloques)", NUM_BLOQUES_DISCO);
    ImGui::Separator();

    ImVec2 sz = {ImGui::GetContentRegionAvail().x, alto};
    ImGui::BeginChild("##arch", sz, false);

    // Directorio de archivos
    for (auto& a : ga.obtenerSnapshot()) {
        std::ostringstream oss;
        oss << "[A" << a.id << "] " << a.nombre
            << "  " << a.tamano << "B"
            << "  " << a.bloquesOcupados << " bloq"
            << (a.abierto ? "  [P" + std::to_string(a.pidPropietario) + "]" : "");
        ImVec4 c = a.abierto
            ? ImVec4{0.9f,0.7f,0.1f,1.0f}
            : ImVec4{0.6f,0.6f,0.9f,1.0f};
        ImGui::TextColored(c, "%s", oss.str().c_str());
    }

    ImGui::Spacing();
    ImGui::TextDisabled("mapa:");

    // Cuadricula de disco — ancho dinamico igual que memoria
    float anchoCol   = ImGui::GetContentRegionAvail().x;
    float anchoCelda = ImGui::CalcTextSize("[A00]").x + 4.0f;
    int   porFila    = std::max(1, (int)(anchoCol / anchoCelda));
    auto  mapaDisco  = ga.obtenerMapaDisco();

    for (int i = 0; i < NUM_BLOQUES_DISCO; ++i) {
        int id = mapaDisco[i];
        std::string lbl = (id == -1) ? "[--]" : "[A" + std::to_string(id) + "]";
        ImVec4 c = (id == -1)
            ? ImVec4{0.30f,0.30f,0.30f,1.0f}
            : ImVec4{0.50f,0.50f,0.95f,1.0f};
        ImGui::TextColored(c, "%s", lbl.c_str());
        if ((i + 1) % porFila != 0) ImGui::SameLine(0, 2);
    }
    ImGui::EndChild();
}

// ── Col 3c: Estado E/S ────────────────────────────────────────────────────────
void InterfazGrafica::dibujarPanelES() {
    ImGui::TextDisabled("E/S");
    ImGui::Separator();
    for (auto& d : ges.obtenerSnapshot()) {
        std::ostringstream oss;
        oss << d.nombre << " (" << d.id << ")  "
            << (d.ocupado ? "OCUPADO  PID " + std::to_string(d.pidActual) : "libre");
        ImVec4 c = d.ocupado
            ? ImVec4{0.9f,0.5f,0.1f,1.0f}
            : ImVec4{0.4f,0.4f,0.4f,1.0f};
        ImGui::TextColored(c, "%s", oss.str().c_str());
    }
}
