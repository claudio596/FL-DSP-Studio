#include "app_state.hpp"
#include "imgui.h"

#ifdef _WIN32
#include <windows.h>
#endif

void renderMenuBar(AppState& state) {
    if (!ImGui::BeginMainMenuBar()) return;

    bool busy = state.is_loading.load();

    if (ImGui::BeginMenu("File", !busy)) {
        if (ImGui::MenuItem("Carica .WAV / .MP3 / .FLAC")) {
            openAudioFileDialog(state);
        }
        if (ImGui::MenuItem("Salva .WAV con nome...", nullptr, false, !state.audio.x_mod.empty())) {
            saveAudioFileDialog(state);
        }
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Stem Splitter (Scomponi)", !busy)) {
        if (ImGui::MenuItem("1. Scomponi per Bande di Frequenza (FFT)", nullptr, false, !state.audio.x_orig.empty())) {
            startFFTSplitter(state);
        }
        if (ImGui::MenuItem("2. Scomponi Strumenti (Demucs AI)", nullptr, false, !state.current_file.empty())) {
            startDemucsAISplitter(state);
        }
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Plugin Esterni", !busy)) {
        if (ImGui::MenuItem("Compressore Dinamico", nullptr, false, !state.audio.x_mod.empty())) {
            state.show_compressor = true;
            DSPEngine::applyCompressor(state.audio.x_mod, state.comp_out, state.audio.sample_rate, state.comp_params, state.comp_gr_dB);
            state.comp_player.setMonoBuffer(state.comp_out, state.audio.sample_rate);
        }
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Estensioni", !busy)) {
        if (!state.demucs_installed) {
            if (ImGui::MenuItem("Installa Motore Demucs AI (~2 GB)")) {
                triggerInstallDemucsAI(state);
            }
        } else {
            ImGui::MenuItem("[OK] Motore Demucs AI Installato", nullptr, false, false);
        }
#ifdef _WIN32
        if (ImGui::MenuItem("Crea Collegamento sul Desktop (FL-DSP Studio)")) {
            createWindowsDesktopShortcut();
            MessageBoxW(nullptr, L"Collegamento 'FL-DSP Studio' creato sul Desktop!", L"FL-DSP Studio", MB_ICONINFORMATION | MB_OK);
        }
#endif
        ImGui::EndMenu();
    }

    ImGui::EndMainMenuBar();
}
