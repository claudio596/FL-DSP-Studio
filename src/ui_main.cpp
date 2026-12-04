#include "app_state.hpp"
#include "ui_knobs.hpp"
#include "imgui.h"
#include "implot.h"
#include <cmath>
#include <cstdio>

void renderMainWindow(AppState& state) {
    ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(vp->WorkPos);
    ImGui::SetNextWindowSize(vp->WorkSize);
    ImGui::Begin("Workstation", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBringToFrontOnFocus);

    // =====================================================================
    // SCHERMATA INIZIALE (Nessun file caricato -> Solo pulsante centrale)
    // =====================================================================
    if (state.audio.plot_mod.empty()) {
        ImVec2 avail = ImGui::GetContentRegionAvail();
        float btn_w = 340.0f;
        float btn_h = 72.0f;

        ImGui::SetCursorPos(ImVec2((avail.x - btn_w) * 0.5f, (avail.y - btn_h) * 0.5f - 25.0f));
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.92f, 0.50f, 0.12f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(1.00f, 0.60f, 0.20f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.80f, 0.40f, 0.08f, 1.0f));
        if (ImGui::Button("CARICA FILE AUDIO\n(.WAV / .MP3 / .FLAC)", ImVec2(btn_w, btn_h))) {
            openAudioFileDialog(state);
        }
        ImGui::PopStyleColor(3);

        const char* hint = "Oppure dal menu in alto: File -> Carica .WAV / .MP3 / .FLAC";
        ImVec2 hint_sz = ImGui::CalcTextSize(hint);
        ImGui::SetCursorPosX((avail.x - hint_sz.x) * 0.5f);
        ImGui::TextDisabled("%s", hint);

        ImGui::End();
        return;
    }

    // =====================================================================
    // WORKSTATION COMPLETA (Visibile non appena un file è caricato)
    // =====================================================================
    if (ImGui::Button(state.main_player.isPlaying() ? "PAUSA (Spazio)" : "PLAY (Spazio)", ImVec2(115, 30))) {
        state.main_player.togglePlay();
    }
    ImGui::SameLine();
    if (ImGui::Button("STOP", ImVec2(65, 30))) state.main_player.stop();
    ImGui::SameLine();

    float pos_sec = state.main_player.getCurrentSeconds();
    float dur_sec = state.main_player.getTotalSeconds();
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 160);
    if (ImGui::SliderFloat("##main_tl", &pos_sec, 0.0f, dur_sec > 0 ? dur_sec : 1.0f, "%.2f s")) {
        state.main_player.seekSeconds(pos_sec);
    }
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(1.0f, 0.65f, 0.2f, 1.0f), "%.1f / %.1f s", pos_sec, dur_sec);

    ImGui::Separator();

    float total_w = ImGui::GetContentRegionAvail().x;
    float right_w = 370.0f;
    float left_w  = std::max(300.0f, total_w - right_w - 10.0f);

    // --- COLONNA SINISTRA: I 3 GRAFICI ---
    ImGui::BeginChild("LeftArea", ImVec2(left_w, 0), false);
    float plot_h = (ImGui::GetContentRegionAvail().y - 16.0f) / 3.0f;

    if (!state.is_loading.load()) {
        if (ImPlot::BeginPlot("1. Dominio del Tempo x(t) (Confronto Clipping)", ImVec2(-1, plot_h))) {
            ImPlot::SetupAxes("Tempo [s]", "Ampiezza [-1, +1]");
            ImPlot::SetupAxisLimits(ImAxis_Y1, -1.35, 1.35, ImGuiCond_Once);
            ImPlot::PlotLine("Senza Clipping", state.audio.time_axis.data(), state.audio.plot_unclipped.data(), static_cast<int>(state.audio.time_axis.size()));
            ImPlot::PlotLine("Modificato", state.audio.time_axis.data(), state.audio.plot_mod.data(), static_cast<int>(state.audio.time_axis.size()));
            double c_pos = 1.0, c_neg = -1.0, ph = pos_sec;
            ImPlot::DragLineY(1, &c_pos, ImVec4(0.9f, 0.2f, 0.2f, 0.8f), 1.0f, ImPlotDragToolFlags_NoInputs);
            ImPlot::DragLineY(2, &c_neg, ImVec4(0.9f, 0.2f, 0.2f, 0.8f), 1.0f, ImPlotDragToolFlags_NoInputs);
            if (ImPlot::DragLineX(0, &ph, ImVec4(1.0f, 0.35f, 0.15f, 1.0f), 2.2f)) {
                state.main_player.seekSeconds(static_cast<float>(ph));
            }
            ImPlot::EndPlot();
        }

        if (ImPlot::BeginPlot("2. Spettro di Ampiezza |X(f)| + Curva EQ + Nyquist", ImVec2(-1, plot_h))) {
            ImPlot::SetupAxisScale(ImAxis_X1, ImPlotScale_Log10);
            ImPlot::SetupAxes("Frequenza [Hz]", "Magnitudo [dB]");
            ImPlot::SetupAxisLimits(ImAxis_Y1, -110.0, 5.0, ImGuiCond_Once);
            ImPlot::PlotLine("Originale", state.audio.freq_axis.data(), state.audio.spec_orig_dB.data(), static_cast<int>(state.audio.freq_axis.size()));
            ImPlot::PlotLine("Modificato", state.audio.freq_axis.data(), state.audio.spec_mod_dB.data(), static_cast<int>(state.audio.freq_axis.size()));
            ImPlot::PlotLine("Curva EQ (-35dB)", state.audio.freq_axis.data(), state.audio.eq_curve_dB.data(), static_cast<int>(state.audio.freq_axis.size()));
            double nyq = state.audio.sample_rate * 0.5;
            ImPlot::DragLineX(3, &nyq, ImVec4(0.2f, 0.85f, 1.0f, 1.0f), 1.5f, ImPlotDragToolFlags_NoInputs);
            ImPlot::EndPlot();
        }

        if (ImPlot::BeginPlot("3. Spettro di Fase <X(f) [rad]", ImVec2(-1, plot_h))) {
            ImPlot::SetupAxisScale(ImAxis_X1, ImPlotScale_Log10);
            ImPlot::SetupAxes("Frequenza [Hz]", "Fase [rad]");
            ImPlot::SetupAxisLimits(ImAxis_Y1, -3.3, 3.3, ImGuiCond_Once);
            ImPlot::PlotLine("Fase", state.audio.freq_axis.data(), state.audio.spec_phase.data(), static_cast<int>(state.audio.freq_axis.size()));
            double nyq = state.audio.sample_rate * 0.5;
            ImPlot::DragLineX(4, &nyq, ImVec4(0.2f, 0.85f, 1.0f, 1.0f), 1.5f, ImPlotDragToolFlags_NoInputs);
            ImPlot::EndPlot();
        }
    }
    ImGui::EndChild();

    ImGui::SameLine();

    // --- COLONNA DESTRA: MIXER & EQUALIZZATORE ---
    ImGui::BeginChild("MixerPanel", ImVec2(right_w, 0), true);

    ImGui::TextColored(ImVec4(1.0f, 0.65f, 0.2f, 1.0f), "MIXER & PARAMETRIC EQ");
    ImGui::Spacing();

    if (state.audio.is_clipping) {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.85f, 0.15f, 0.15f, 1.0f));
        ImGui::Button("CLIPPING ATTIVO (> 1.0)", ImVec2(-1, 26));
        ImGui::PopStyleColor();
    } else {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.15f, 0.50f, 0.25f, 1.0f));
        ImGui::Button("CLIP OK (Dinamica Pulita)", ImVec2(-1, 26));
        ImGui::PopStyleColor();
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    bool changed = false;
    float vol_dB = 20.0f * std::log10(std::max(1e-4f, state.dsp_params.volume));
    float avail_w = ImGui::GetContentRegionAvail().x;

    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 22.0f);
    ImGui::BeginGroup();
    changed |= FLKnob("VOLUME MASTER", &state.dsp_params.volume, 0.1f, 2.5f, "%.2f x", 28.0f, IM_COL32(60, 220, 120, 255));
    ImGui::TextColored(ImVec4(0.3f, 0.9f, 0.5f, 1.0f), "  (%+.1f dB)", vol_dB);
    ImGui::EndGroup();

    ImGui::SameLine(0.0f, 45.0f);

    ImGui::BeginGroup();
    changed |= FLKnob("VELOCITA (SPEED)", &state.dsp_params.speed, 0.5f, 2.0f, "%.2f x", 28.0f, IM_COL32(60, 195, 255, 255));
    float nyq_eff = (state.audio.sample_rate * 0.5f) / std::max(1.0f, state.dsp_params.speed);
    ImGui::TextColored(ImVec4(0.3f, 0.8f, 1.0f, 1.0f), "Cut: %.0f Hz", nyq_eff);
    ImGui::EndGroup();

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    ImGui::TextColored(ImVec4(1.0f, 0.65f, 0.2f, 1.0f), "EQUALIZZATORE PARAMETRICO 5 BANDE (dB)");
    ImGui::Spacing();

    const char* band_names[5] = {"SUB", "BASSI", "MEDI", "PRES", "ALTI"};
    const char* band_freqs[5] = {"50Hz", "150Hz", "800Hz", "3.5kHz", "11kHz"};

    ImGui::BeginGroup();
    ImGui::Dummy(ImVec2(42, 32));
    const char* scale_ticks[7] = {"+18 dB", "+12 dB", " +6 dB", "  0 dB", " -6 dB", "-12 dB", "-24 dB"};
    float slider_h = 200.0f;
    for (int t = 0; t < 7; ++t) {
        ImGui::TextDisabled("%s", scale_ticks[t]);
        if (t < 6) ImGui::Dummy(ImVec2(0, (slider_h / 6.0f) - ImGui::GetTextLineHeight() - 3.5f));
    }
    ImGui::EndGroup();

    float col_w = (avail_w - 54.0f) / 5.0f;
    for (int b = 0; b < 5; ++b) {
        ImGui::SameLine(0.0f, 4.0f);
        ImGui::PushID(b);
        ImGui::BeginGroup();

        ImGui::TextColored(ImVec4(0.9f, 0.9f, 0.9f, 1.0f), " %s", band_names[b]);
        ImGui::TextDisabled("%s", band_freqs[b]);
        changed |= ImGui::VSliderFloat("##eq", ImVec2(col_w - 6.0f, slider_h), &state.dsp_params.eq_gains_dB[b], -24.0f, 18.0f, "%+.0f");
        ImGui::TextColored(ImVec4(1.0f, 0.85f, 0.2f, 1.0f), "%+.1fdB", state.dsp_params.eq_gains_dB[b]);

        ImGui::EndGroup();
        ImGui::PopID();
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    if (ImGui::Button("Reset Manopole e EQ (0 dB)", ImVec2(-1, 32))) {
        state.dsp_params = DSPParams{};
        changed = true;
    }

    ImGui::Spacing();
    ImGui::BeginChild("DSPStats", ImVec2(-1, 95), true);
    ImGui::TextColored(ImVec4(0.7f, 0.8f, 1.0f, 1.0f), "TELEMETRIA SEGNALE DISCRETO:");
    ImGui::Text("Frequenza Campionamento (fs): %d Hz", state.audio.sample_rate);
    ImGui::Text("Campioni Elaborati (N): %zu", state.audio.x_mod.size());
    ImGui::Text("Limite di Nyquist (fs/2): %.0f Hz", state.audio.sample_rate * 0.5f);
    ImGui::EndChild();

    if (changed && !state.is_loading.load() && !state.audio.x_orig.empty()) {
        DSPEngine::processAudio(state.audio, state.dsp_params);
        state.main_player.setMonoBuffer(state.audio.x_mod, state.audio.sample_rate);
    }

    ImGui::EndChild();
    ImGui::End();
}
