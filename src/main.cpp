#include "icon_data.hpp"
#include "app_state.hpp"
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include "implot.h"
#include <GLFW/glfw3.h>
#include <cstdio>

static AppState* g_state = nullptr;

static void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    (void)window; (void)scancode; (void)mods;
    if (key == GLFW_KEY_SPACE && action == GLFW_PRESS && g_state) {
        if (!ImGui::GetIO().WantTextInput && !g_state->is_loading.load()) {
            g_state->main_player.togglePlay();
        }
    }
}

static void applyFLStudioTheme() {
    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 5.0f;
    style.FrameRounding  = 4.0f;
    style.GrabRounding   = 4.0f;

    ImVec4* colors = style.Colors;
    colors[ImGuiCol_WindowBg]         = ImVec4(0.13f, 0.14f, 0.16f, 1.00f);
    colors[ImGuiCol_ChildBg]          = ImVec4(0.17f, 0.18f, 0.21f, 1.00f);
    colors[ImGuiCol_FrameBg]          = ImVec4(0.22f, 0.24f, 0.28f, 1.00f);
    colors[ImGuiCol_FrameBgHovered]   = ImVec4(0.28f, 0.30f, 0.35f, 1.00f);
    colors[ImGuiCol_SliderGrab]       = ImVec4(1.00f, 0.60f, 0.15f, 1.00f);
    colors[ImGuiCol_SliderGrabActive] = ImVec4(1.00f, 0.75f, 0.25f, 1.00f);
    colors[ImGuiCol_Button]           = ImVec4(0.24f, 0.26f, 0.31f, 1.00f);
    colors[ImGuiCol_ButtonHovered]    = ImVec4(0.32f, 0.35f, 0.42f, 1.00f);
    colors[ImGuiCol_Header]           = ImVec4(0.95f, 0.55f, 0.15f, 0.80f);
    colors[ImGuiCol_HeaderHovered]    = ImVec4(1.00f, 0.65f, 0.20f, 0.90f);
}

static void loadWindowIcon(GLFWwindow* window) {
    GLFWimage img{APP_ICON_W, APP_ICON_H, APP_ICON_PIXELS};
    glfwSetWindowIcon(window, 1, &img);
}

int main(int argc, char** argv) {
    (void)argc; (void)argv;

    if (!glfwInit()) return 1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1280, 800, "FL-DSP Studio - Audio Workstation", nullptr, nullptr);
    if (!window) {
        glfwTerminate();
        return 1;
    }

    loadWindowIcon(window);
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    glfwSetKeyCallback(window, keyCallback);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImPlot::CreateContext();

    applyFLStudioTheme();

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    AppState state;
    state.demucs_installed = checkDemucsAvailable();
    g_state = &state;

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        renderMenuBar(state);
        renderMainWindow(state);
        renderStemWindow(state.stems_win, state, state.stems_win.is_ai);
        renderStemWindow(state.sub_stems_win, state, false);
        renderCompressorWindow(state);
        renderLoadingModal(state);

        ImGui::Render();
        int display_w, display_h;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(0.11f, 0.12f, 0.14f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImPlot::DestroyContext();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}

#ifdef _WIN32
#include <windows.h>
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    return main(__argc, __argv);
}
#endif
