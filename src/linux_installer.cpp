#include "icon_data.hpp"
#include "../build/embedded_app.hpp"
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include <GLFW/glfw3.h>
#include <filesystem>
#include <fstream>
#include <string>
#include <thread>
#include <atomic>
#include <cstdlib>

namespace fs = std::filesystem;

int main() {
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

    GLFWwindow* window = glfwCreateWindow(560, 380, "Installazione FL-DSP Studio v1.0.0", nullptr, nullptr);
    if (!window) { glfwTerminate(); return 1; }

    GLFWimage img{APP_ICON_W, APP_ICON_H, APP_ICON_PIXELS};
    glfwSetWindowIcon(window, 1, &img);
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 0.0f;
    style.FrameRounding = 4.0f;
    style.Colors[ImGuiCol_WindowBg] = ImVec4(0.13f, 0.14f, 0.16f, 1.00f);
    style.Colors[ImGuiCol_Button] = ImVec4(0.92f, 0.50f, 0.12f, 1.00f);
    style.Colors[ImGuiCol_ButtonHovered] = ImVec4(1.00f, 0.62f, 0.20f, 1.00f);

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    int step = 0; // 0 = Benvenuto, 1 = Componenti, 2 = Installazione, 3 = Fine
    bool opt_desktop = true;
    bool opt_ai = false;
    std::atomic<bool> installing{false};
    std::atomic<bool> done{false};
    std::string status_text = "Preparazione file...";

    const char* home_env = std::getenv("HOME");
    std::string home_dir = home_env ? home_env : "/tmp";
    fs::path install_dir = fs::path(home_dir) / ".local" / "share" / "FL-DSP-Studio";

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(ImVec2(560, 380));
        ImGui::Begin("Wizard", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove);

        // Intestazione stile Setup Windows
        ImGui::TextColored(ImVec4(1.0f, 0.65f, 0.20f, 1.0f), "FL-DSP STUDIO v1.0.0 - INSTALLAZIONE GUIDATA");
        ImGui::Separator();
        ImGui::Spacing();

        if (step == 0) {
            ImGui::TextWrapped("Benvenuto nell'installazione guidata di FL-DSP Studio.");
            ImGui::Spacing();
            ImGui::TextWrapped("Questo programma installera' FL-DSP Studio (Workstation Audio C++, Equalizzatore Parametrico, Stem Splitter FFT/AI e Compressore Dinamico) sul tuo computer Linux.");
            ImGui::Spacing();
            ImGui::TextDisabled("Percorso di destinazione: %s", install_dir.c_str());

            ImGui::SetCursorPos(ImVec2(320, 325));
            if (ImGui::Button("Annulla", ImVec2(100, 34))) glfwSetWindowShouldClose(window, 1);
            ImGui::SameLine();
            if (ImGui::Button("Avanti >", ImVec2(110, 34))) step = 1;
        }
        else if (step == 1) {
            ImGui::Text("Seleziona i componenti e le opzioni da installare:");
            ImGui::Spacing();
            bool core_true = true;
            ImGui::BeginDisabled();
            ImGui::Checkbox("FL-DSP Studio (Programma Principale e Menu Applicazioni)", &core_true);
            ImGui::EndDisabled();
            ImGui::Spacing();
            ImGui::Checkbox("Crea icona sul Desktop (FL-DSP Studio)", &opt_desktop);
            ImGui::Spacing();
            ImGui::Checkbox("Estensione Demucs AI (~2 GB - Separazione Strumenti AI)", &opt_ai);
            ImGui::TextDisabled("   Scarica e configura automaticamente la rete neurale Demucs.");

            ImGui::SetCursorPos(ImVec2(210, 325));
            if (ImGui::Button("< Indietro", ImVec2(100, 34))) step = 0;
            ImGui::SameLine();
            if (ImGui::Button("Installa", ImVec2(110, 34))) {
                step = 2;
                installing.store(true);
                std::thread([&]() {
                    std::error_code ec;
                    fs::create_directories(install_dir / "assets", ec);

                    status_text = "Estrazione eseguibile FL_DSP_Studio...";
                    std::ofstream f_bin(install_dir / "FL_DSP_Studio", std::ios::binary);
                    f_bin.write(reinterpret_cast<const char*>(APP_BIN_DATA), APP_BIN_DATA_LEN);
                    f_bin.close();
                    fs::permissions(install_dir / "FL_DSP_Studio", fs::perms::owner_all | fs::perms::group_read | fs::perms::group_exec | fs::perms::others_read | fs::perms::others_exec, ec);

                    status_text = "Estrazione risorse grafiche...";
                    std::ofstream f_png(install_dir / "assets" / "icon.png", std::ios::binary);
                    f_png.write(reinterpret_cast<const char*>(APP_PNG_DATA), APP_PNG_DATA_LEN);
                    f_png.close();

                    // Crea lanciatore .desktop
                    fs::path app_menu = fs::path(home_dir) / ".local" / "share" / "applications";
                    fs::create_directories(app_menu, ec);
                    fs::path desktop_file = app_menu / "FL-DSP-Studio.desktop";
                    std::ofstream f_desk(desktop_file);
                    f_desk << "[Desktop Entry]\nVersion=1.0\nType=Application\nName=FL-DSP Studio\n"
                           << "Exec=" << (install_dir / "FL_DSP_Studio").string() << "\n"
                           << "Path=" << install_dir.string() << "\n"
                           << "Icon=" << (install_dir / "assets" / "icon.png").string() << "\n"
                           << "Terminal=false\nCategories=AudioVideo;Audio;\n";
                    f_desk.close();
                    fs::permissions(desktop_file, fs::perms::owner_all | fs::perms::group_read | fs::perms::others_read, ec);

                    if (opt_desktop) {
                        fs::path desk_dir = fs::path(home_dir) / "Scrivania";
                        if (!fs::exists(desk_dir)) desk_dir = fs::path(home_dir) / "Desktop";
                        if (fs::exists(desk_dir)) {
                            fs::copy_file(desktop_file, desk_dir / "FL-DSP-Studio.desktop", fs::copy_options::overwrite_existing, ec);
                            fs::permissions(desk_dir / "FL-DSP-Studio.desktop", fs::perms::owner_all, ec);
                        }
                    }

                    if (opt_ai) {
                        status_text = "Download e installazione Demucs AI (~2 GB) in corso...";
                        int r = std::system("pip install --user --break-system-packages demucs torchcodec soundfile >/dev/null 2>&1");
                        if (r != 0) std::system("pip3 install --user --break-system-packages demucs torchcodec soundfile >/dev/null 2>&1");
                    }

                    installing.store(false);
                    done.store(true);
                    step = 3;
                }).detach();
            }
            ImGui::SameLine();
            if (ImGui::Button("Annulla", ImVec2(100, 34))) glfwSetWindowShouldClose(window, 1);
        }
        else if (step == 2) {
            ImGui::Text("Installazione in corso, attendere...");
            ImGui::Spacing();
            ImGui::TextColored(ImVec4(0.4f, 0.85f, 1.0f, 1.0f), "%s", status_text.c_str());
            ImGui::Spacing();
            float progress = -1.0f * (float)ImGui::GetTime();
            ImGui::ProgressBar(progress, ImVec2(-1, 24), "Elaborazione...");
        }
        else if (step == 3) {
            ImGui::TextColored(ImVec4(0.25f, 0.90f, 0.45f, 1.0f), "Installazione completata con successo!");
            ImGui::Spacing();
            ImGui::TextWrapped("FL-DSP Studio e' stato installato sul tuo computer. Puoi avviarlo ora oppure dal Menu Applicazioni / Desktop.");

            ImGui::SetCursorPos(ImVec2(270, 325));
            if (ImGui::Button("Avvia FL-DSP Studio", ImVec2(160, 34))) {
                std::string launch = "\"" + (install_dir / "FL_DSP_Studio").string() + "\" &";
                std::system(launch.c_str());
                glfwSetWindowShouldClose(window, 1);
            }
            ImGui::SameLine();
            if (ImGui::Button("Fine", ImVec2(100, 34))) glfwSetWindowShouldClose(window, 1);
        }

        ImGui::End();
        ImGui::Render();
        int dw, dh;
        glfwGetFramebufferSize(window, &dw, &dh);
        glViewport(0, 0, dw, dh);
        glClearColor(0.11f, 0.12f, 0.14f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
