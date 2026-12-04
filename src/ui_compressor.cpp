#include "app_state.hpp"
#include "ui_knobs.hpp"
#include "imgui.h"
#include "implot.h"
#include "tinyfiledialogs.h"
#include <algorithm>

void renderCompressorWindow(AppState& state) {
    if (!state.show_compressor || state.audio.x_mod.empty()) return;

    ImGui::SetNextWindowSize(ImVec2(980, 600), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Plugin Esterno: Compressore Dinamico DSP", &state.show_compressor)) {
        ImGui::End();
        return;
    }

    int fs = state.audio.sample_rate;
    float dur = static_cast<float>(state.comp_out.size()) / fs;

    if (ImGui::Button(state.comp_player.isPlaying() ? "PAUSA##cmp" : "PLAY##cmp", ImVec2(75, 28))) {
        state.main_player.pause();
        state.comp_player.togglePlay();
    }
    ImGui::SameLine();
    if (ImGui::Button("STOP##cmp", ImVec2(65, 28))) state.comp_player.stop();
    ImGui::SameLine();
    float pos = state.comp_player.getCurrentSeconds();
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 130);
    if (ImGui::SliderFloat("##cmp_time", &pos, 0.0f, dur > 0 ? dur : 1.0f, "%.2f s")) {
        state.comp_player.seekSeconds(pos);
    }
    ImGui::SameLine();
    if (ImGui::Button("SALVA .WAV", ImVec2(115, 28))) {
        const char* flt[] = {"*.wav"};
        const char* sp = tinyfd_saveFileDialog("Salva Compresso", "output_compresso.wav", 1, flt, "WAV Audio");
        if (sp) state.comp_player.saveWavMono(sp, state.comp_out, fs);
    }

    ImGui::Separator();
    ImGui::Columns(2, "CompCols", true);
    ImGui::SetColumnWidth(0, 290);

    bool changed = false;
    ImGui::TextColored(ImVec4(1.0f, 0.65f, 0.2f, 1.0f), "PARAMETRI COMPRESSORE");
    ImGui::Spacing();

    ImGui::BeginGroup();
    changed |= FLKnob("THRESH", &state.comp_params.threshold_dB, -40.0f, 0.0f, "%.1f dB", 24.0f, IM_COL32(245, 90, 75, 255));
    ImGui::EndGroup();
    ImGui::SameLine(0.0f, 25.0f);
    ImGui::BeginGroup();
    changed |= FLKnob("RATIO", &state.comp_params.ratio, 1.0f, 20.0f, "%.1f : 1", 24.0f, IM_COL32(255, 185, 50, 255));
    ImGui::EndGroup();

    ImGui::Spacing();
    ImGui::BeginGroup();
    changed |= FLKnob("ATTACK", &state.comp_params.attack_ms, 0.5f, 100.0f, "%.1f ms", 24.0f, IM_COL32(75, 210, 255, 255));
    ImGui::EndGroup();
    ImGui::SameLine(0.0f, 25.0f);
    ImGui::BeginGroup();
    changed |= FLKnob("RELEASE", &state.comp_params.release_ms, 10.0f, 500.0f, "%.0f ms", 24.0f, IM_COL32(75, 210, 255, 255));
    ImGui::EndGroup();

    ImGui::Spacing();
    changed |= ImGui::SliderFloat("Make-up Gain", &state.comp_params.makeup_dB, 0.0f, 18.0f, "+%.1f dB");

    ImGui::Spacing();
    if (ImGui::Button("Reset Compressore", ImVec2(-1, 28))) {
        state.comp_params = CompressorParams{};
        changed = true;
    }

    if (changed) {
        DSPEngine::applyCompressor(state.audio.x_mod, state.comp_out, fs, state.comp_params, state.comp_gr_dB);
        state.comp_player.setMonoBuffer(state.comp_out, fs);
    }

    ImGui::NextColumn();
    float h = (ImGui::GetContentRegionAvail().y - 15) * 0.5f;
    size_t N = state.comp_out.size();
    size_t step = std::max<size_t>(1, N / 15000);
    size_t count = (N + step - 1) / step;

    std::vector<float> p_orig(count), p_comp(count), p_gr(count);
    for (size_t i = 0, idx = 0; idx < N; ++i, idx += step) {
        p_orig[i] = state.audio.x_mod[idx];
        p_comp[i] = state.comp_out[idx];
        p_gr[i]   = state.comp_gr_dB[idx];
    }

    if (ImPlot::BeginPlot("Confronto Dinamica (Originale vs Compresso)", ImVec2(-1, h))) {
        ImPlot::SetupAxes("Tempo [s]", "Ampiezza");
        ImPlot::SetupAxisLimits(ImAxis_Y1, -1.25, 1.25, ImGuiCond_Once);
        ImPlot::PlotLine("Prima", p_orig.data(), static_cast<int>(count), static_cast<double>(step) / fs, 0.0);
        ImPlot::PlotLine("Compresso", p_comp.data(), static_cast<int>(count), static_cast<double>(step) / fs, 0.0);
        double ph = pos;
        if (ImPlot::DragLineX(0, &ph, ImVec4(1, 0.3f, 0.1f, 1), 2.0f)) state.comp_player.seekSeconds(static_cast<float>(ph));
        ImPlot::EndPlot();
    }

    if (ImPlot::BeginPlot("Gain Reduction [dB]", ImVec2(-1, h))) {
        ImPlot::SetupAxes("Tempo [s]", "Riduzione [dB]");
        ImPlot::PlotLine("Riduzione dB", p_gr.data(), static_cast<int>(count), static_cast<double>(step) / fs, 0.0);
        ImPlot::EndPlot();
    }

    ImGui::End();
}
