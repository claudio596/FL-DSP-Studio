#include "app_state.hpp"
#include "ui_knobs.hpp"
#include "imgui.h"
#include "implot.h"
#include "tinyfiledialogs.h"
#include <algorithm>

bool renderStemRow(StemWindowState& sw, AppState& app_state, size_t k, bool any_solo, bool allow_drilldown, float pos, float dur) {
    const ImVec4 track_colors[4] = {
        ImVec4(0.95f, 0.35f, 0.25f, 1.0f), // Rosso/Arancio
        ImVec4(0.98f, 0.68f, 0.20f, 1.0f), // Ambra
        ImVec4(0.25f, 0.88f, 0.48f, 1.0f), // Verde
        ImVec4(0.25f, 0.78f, 0.98f, 1.0f)  // Azzurro
    };

    size_t N = sw.tracks[k].size();
    bool is_muted_btn = !sw.active[k];
    bool is_solo_btn  = sw.solo[k];
    bool is_audible   = any_solo ? is_solo_btn : !is_muted_btn;

    ImVec4 active_col = track_colors[k % 4];
    ImVec4 bg_panel   = is_audible ? ImVec4(0.18f, 0.19f, 0.22f, 1.0f) : ImVec4(0.11f, 0.11f, 0.13f, 1.0f);
    ImVec4 border_col = is_solo_btn ? ImVec4(0.98f, 0.75f, 0.10f, 1.0f) :
                        (is_audible ? ImVec4(0.30f, 0.32f, 0.36f, 1.0f) : ImVec4(0.45f, 0.15f, 0.15f, 0.6f));

    ImGui::PushID(static_cast<int>(k));
    ImGui::BeginGroup();

    ImGui::PushStyleColor(ImGuiCol_ChildBg, bg_panel);
    ImGui::PushStyleColor(ImGuiCol_Border, border_col);
    ImGui::BeginChild("Ctrl", ImVec2(385, 175), true);

    ImGui::TextColored(is_audible ? active_col : ImVec4(0.45f, 0.45f, 0.48f, 1.0f), "%s", sw.names[k].c_str());
    if (is_audible) {
        ImGui::TextColored(ImVec4(0.25f, 0.90f, 0.45f, 1.0f), "[IN ASCOLTO]");
    } else {
        ImGui::TextColored(ImVec4(0.95f, 0.28f, 0.28f, 1.0f), is_muted_btn ? "[SILENZIATO - MUTE]" : "[ESCLUSO DA SOLO]");
    }

    bool mod = false;
    ImGui::BeginGroup();

    // Pulsante MUTE (Rosso acceso quando attivo)
    if (is_muted_btn) {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.85f, 0.15f, 0.15f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.95f, 0.25f, 0.25f, 1.0f));
    } else {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.25f, 0.27f, 0.31f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.35f, 0.38f, 0.43f, 1.0f));
    }
    if (ImGui::Button("MUTE", ImVec2(68, 28))) {
        sw.active[k] = !sw.active[k];
        mod = true;
    }
    ImGui::PopStyleColor(2);

    ImGui::SameLine();

    // Pulsante SOLO (Oro brillante con testo nero quando attivo)
    if (is_solo_btn) {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.98f, 0.75f, 0.10f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(1.00f, 0.82f, 0.25f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.05f, 0.05f, 0.05f, 1.0f));
    } else {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.25f, 0.27f, 0.31f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.35f, 0.38f, 0.43f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.92f, 0.92f, 0.92f, 1.0f));
    }
    if (ImGui::Button("SOLO", ImVec2(68, 28))) {
        sw.solo[k] = !sw.solo[k];
        mod = true;
    }
    ImGui::PopStyleColor(3);

    if (ImGui::Button("Salva .WAV", ImVec2(144, 26))) {
        const char* flt[] = {"*.wav"};
        const char* sp = tinyfd_saveFileDialog("Salva Stem", "stem.wav", 1, flt, "WAV Audio");
        if (sp) sw.player.saveWavMono(sp, sw.tracks[k], sw.sample_rate);
    }
    ImGui::EndGroup();

    ImGui::SameLine(0.0f, 18.0f);
    ImGui::BeginGroup();
    mod |= FLKnob("VOL", &sw.volumes[k], 0.0f, 2.0f, "%.2fx", 21.0f, is_audible ? IM_COL32(70, 215, 130, 255) : IM_COL32(100, 105, 115, 255));
    ImGui::EndGroup();

    ImGui::SameLine(0.0f, 16.0f);
    ImGui::BeginGroup();
    mod |= FLKnob("PAN L/R", &sw.pans[k], -1.0f, 1.0f, "%.2f", 21.0f, is_audible ? IM_COL32(255, 185, 50, 255) : IM_COL32(100, 105, 115, 255));
    ImGui::EndGroup();

    if (allow_drilldown) {
        if (ImGui::Button("Esplodi Sotto-Componenti ->", ImVec2(-1, 24))) {
            app_state.sub_stems_win.is_open = true;
            app_state.sub_stems_win.is_ai = false;
            app_state.sub_stems_win.title = "Dettaglio Sezione: " + sw.names[k];
            app_state.sub_stems_win.sample_rate = sw.sample_rate;
            DSPEngine::splitSubStems(sw.tracks[k], sw.sample_rate, static_cast<int>(k), app_state.sub_stems_win.tracks);

            if (k == 0) app_state.sub_stems_win.names = {"1. KICK (< 130 Hz)", "2. SNARE / CLAP (130-3.5k Hz)", "3. HI-HAT / PIATTI (> 3.5k Hz)"};
            else if (k == 1) app_state.sub_stems_win.names = {"1. SUB / 808 (< 85 Hz)", "2. PUNCH BASSO (85-250 Hz)", "3. ARMONICHE (> 250 Hz)"};
            else if (k == 2) app_state.sub_stems_win.names = {"1. CORPO VOCE (< 350 Hz)", "2. PRESENZA (350-4k Hz)", "3. ARIA (> 4k Hz)"};
            else app_state.sub_stems_win.names = {"1. PAD / ACCORDI (< 300 Hz)", "2. SYNTH / LEAD (300-2.5k Hz)", "3. BRILLANTEZZA (> 2.5k Hz)"};

            app_state.sub_stems_win.active.assign(3, true);
            app_state.sub_stems_win.solo.assign(3, false);
            app_state.sub_stems_win.volumes.assign(3, 1.0f);
            app_state.sub_stems_win.pans.assign(3, 0.0f);
            rebuildStemMix(app_state.sub_stems_win);
        }
    }

    ImGui::EndChild();
    ImGui::PopStyleColor(2);

    ImGui::SameLine();

    size_t step = std::max<size_t>(1, N / 10000);
    size_t count = (N + step - 1) / step;
    std::vector<float> p_stem(count);
    for (size_t i = 0, idx = 0; idx < N; ++i, idx += step) {
        p_stem[i] = sw.tracks[k][idx] * sw.volumes[k];
    }

    ImVec4 wave_col = is_audible ? active_col : ImVec4(0.32f, 0.34f, 0.38f, 0.45f);
    ImPlotStyle& plot_style = ImPlot::GetStyle();
    ImVec4 old_bg = plot_style.Colors[ImPlotCol_PlotBg];
    plot_style.Colors[ImPlotCol_PlotBg] = is_audible ? ImVec4(0.10f, 0.11f, 0.12f, 1.0f) : ImVec4(0.07f, 0.07f, 0.08f, 1.0f);

    if (ImPlot::BeginPlot("##wave", ImVec2(-1, 175), ImPlotFlags_NoLegend)) {
        ImPlot::SetupAxes("Tempo [s]", "Ampiezza");
        ImPlot::SetupAxisLimits(ImAxis_X1, 0, dur, ImGuiCond_Always);
        ImPlot::SetupAxisLimits(ImAxis_Y1, -1.2, 1.2, ImGuiCond_Always);

        ImPlotSpec spec;
        spec.LineColor  = wave_col;
        spec.LineWeight = is_audible ? 1.5f : 0.8f;
        ImPlot::PlotLine("Stem", p_stem.data(), static_cast<int>(count), static_cast<double>(step) / sw.sample_rate, 0.0, spec);

        double ph = pos;
        if (ImPlot::DragLineX(0, &ph, ImVec4(1.0f, 0.3f, 0.1f, 1.0f), 2.0f)) {
            sw.player.seekSeconds(static_cast<float>(ph));
        }
        ImPlot::EndPlot();
    }

    plot_style.Colors[ImPlotCol_PlotBg] = old_bg;

    ImGui::EndGroup();
    ImGui::PopID();
    return mod;
}
