#include "app_state.hpp"
#include "imgui.h"
#include <cmath>

void renderLoadingModal(AppState& state) {
    if (!state.is_loading.load()) return;

    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(450, 110), ImGuiCond_Always);
    ImGui::SetNextWindowFocus();

    ImGui::Begin("##LoadingOverlay", nullptr,
                 ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                 ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings);

    ImGui::Spacing();
    ImGui::TextColored(ImVec4(1.0f, 0.65f, 0.2f, 1.0f), "%s", state.loading_message.c_str());
    ImGui::Spacing();

    float progress = static_cast<float>(std::fmod(ImGui::GetTime() * 0.7, 1.0));
    ImGui::ProgressBar(progress, ImVec2(-1.0f, 24.0f), "Elaborazione in corso...");

    ImGui::End();
}
