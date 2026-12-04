#include "app_state.hpp"
#include "imgui.h"
#include "tinyfiledialogs.h"

void renderStemWindow(StemWindowState& sw, AppState& app_state, bool allow_drilldown) {
    if (!sw.is_open || sw.tracks.empty()) return;

    ImGui::SetNextWindowSize(ImVec2(1050, 660), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin(sw.title.c_str(), &sw.is_open)) {
        ImGui::End();
        return;
    }

    size_t K = sw.tracks.size();
    size_t N = sw.tracks[0].size();
    float dur = static_cast<float>(N) / sw.sample_rate;

    bool any_solo = false;
    for (size_t j = 0; j < K; ++j) {
        if (sw.solo[j]) any_solo = true;
    }

    // Barra superiore trasporto e salvataggio
    if (ImGui::Button(sw.player.isPlaying() ? "PAUSA##st" : "PLAY##st", ImVec2(75, 28))) {
        app_state.main_player.pause();
        sw.player.togglePlay();
    }
    ImGui::SameLine();
    if (ImGui::Button("STOP##st", ImVec2(65, 28))) sw.player.stop();
    ImGui::SameLine();

    float pos = sw.player.getCurrentSeconds();
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 245);
    if (ImGui::SliderFloat("##stem_time", &pos, 0.0f, dur > 0 ? dur : 1.0f, "%.2f s")) {
        sw.player.seekSeconds(pos);
    }
    ImGui::SameLine();
    if (ImGui::Button("RESET VOL/PAN", ImVec2(115, 28))) {
        for (size_t j = 0; j < K; ++j) { sw.volumes[j] = 1.0f; sw.pans[j] = 0.0f; }
        rebuildStemMix(sw);
    }
    ImGui::SameLine();
    std::string exp_label = "ESPORTA " + std::to_string(K) + " .WAV";
    if (ImGui::Button(exp_label.c_str(), ImVec2(115, 28))) {
        const char* dir = tinyfd_selectFolderDialog("Scegli cartella di esportazione", "");
        if (dir) exportAllStems(sw, dir);
    }

    ImGui::Separator();
    ImGui::BeginChild("StemsScroll", ImVec2(0, 0), false);

    bool mix_changed = false;
    for (size_t k = 0; k < K; ++k) {
        mix_changed |= renderStemRow(sw, app_state, k, any_solo, allow_drilldown, pos, dur);
    }
    if (mix_changed) rebuildStemMix(sw);

    ImGui::EndChild();
    ImGui::End();
}
