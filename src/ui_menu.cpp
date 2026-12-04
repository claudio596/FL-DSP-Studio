#include "app_state.hpp"
#include "imgui.h"
#include "tinyfiledialogs.h"
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <thread>

namespace fs = std::filesystem;

// Pulisce eventuali ritorni a capo (\n o \r) aggiunti da Zenity su Linux
static std::string cleanPath(const char* raw_path) {
    std::string s(raw_path ? raw_path : "");
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) {
        s.pop_back();
    }
    return s;
}

void openAudioFileDialog(AppState& state) {
    if (state.is_loading.load()) return;

    const char* flt[] = {"*.wav", "*.mp3", "*.flac"};
    const char* p = tinyfd_openFileDialog("Seleziona File Audio", "", 3, flt, "Audio Files", 0);
    std::string path_str = cleanPath(p);

    if (!path_str.empty()) {
        state.current_file = path_str;
        state.loading_message = "Caricamento file audio e calcolo spettri FFT...";
        state.is_loading.store(true);

        std::thread([&state, path_str]() {
            if (state.main_player.loadFile(path_str, state.audio)) {
                DSPEngine::processAudio(state.audio, state.dsp_params);
                state.main_player.setMonoBuffer(state.audio.x_mod, state.audio.sample_rate);
            }
            state.is_loading.store(false);
        }).detach();
    }
}

void renderMenuBar(AppState& state) {
    if (!ImGui::BeginMainMenuBar()) return;

    bool busy = state.is_loading.load();

    if (ImGui::BeginMenu("File", !busy)) {
        if (ImGui::MenuItem("Carica .WAV / .MP3 / .FLAC")) {
            openAudioFileDialog(state);
        }
        if (ImGui::MenuItem("Salva .WAV con nome...", nullptr, false, !state.audio.x_mod.empty())) {
            const char* flt[] = {"*.wav"};
            const char* sp = tinyfd_saveFileDialog("Salva Audio Modificato", "beat_studio.wav", 1, flt, "WAV Audio");
            std::string save_str = cleanPath(sp);
            if (!save_str.empty()) {
                state.main_player.saveWavMono(save_str, state.audio.x_mod, state.audio.sample_rate);
            }
        }
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Stem Splitter (Scomponi)", !busy)) {
        if (ImGui::MenuItem("1. Scomponi per Bande di Frequenza (FFT)", nullptr, false, !state.audio.x_orig.empty())) {
            state.loading_message = "Separazione bande di frequenza FFT in corso...";
            state.is_loading.store(true);

            std::thread([&state]() {
                DSPEngine::splitStemsFFT(state.audio.x_orig, state.audio.sample_rate, state.stems_win.tracks);
                state.stems_win.is_ai = false;
                state.stems_win.title = "FL Stem Splitter [Frequenze FFT]";
                state.stems_win.sample_rate = state.audio.sample_rate;
                state.stems_win.names = {"1. SUB & BASSI (< 180 Hz)", "2. CORPO (180-800 Hz)", "3. MEDI / VOCE (800-4k Hz)", "4. ALTI / PIATTI (> 4k Hz)"};
                state.stems_win.active.assign(4, true);
                state.stems_win.solo.assign(4, false);
                state.stems_win.volumes.assign(4, 1.0f);
                state.stems_win.pans.assign(4, 0.0f);
                rebuildStemMix(state.stems_win);
                state.stems_win.is_open = true;
                state.is_loading.store(false);
            }).detach();
        }

        if (ImGui::MenuItem("2. Scomponi Strumenti (Demucs AI)", nullptr, false, !state.current_file.empty())) {
            std::string file_copy = state.current_file;
            state.loading_message = "Intelligenza Artificiale Demucs: separazione Batteria, Basso, Voce e Melodia...";
            state.is_loading.store(true);

            std::thread([&state, file_copy]() {
                fs::path p(file_copy);
                std::string stem_name = p.stem().string();
                std::string out_dir = (fs::temp_directory_path() / "cpp_demucs_out").string();

#ifdef _WIN32
                std::string cmd = "demucs --segment 7 -o \"" + out_dir + "\" \"" + file_copy + "\"";
#else
                std::string cmd = "LD_LIBRARY_PATH=\"\" demucs --segment 7 -o \"" + out_dir + "\" \"" + file_copy + "\"";
#endif
                if (std::system(cmd.c_str()) == 0) {
                    const char* files[4] = {"drums.wav", "bass.wav", "vocals.wav", "other.wav"};
                    std::vector<std::vector<float>> loaded_tracks(4);
                    bool ok = true;
                    for (int k = 0; k < 4; ++k) {
                        AudioData tmp;
                        std::string fp = out_dir + "/htdemucs/" + stem_name + "/" + files[k];
                        if (state.stems_win.player.loadFile(fp, tmp)) loaded_tracks[k] = std::move(tmp.x_orig);
                        else ok = false;
                    }
                    if (ok) {
                        state.stems_win.tracks = std::move(loaded_tracks);
                        state.stems_win.is_ai = true;
                        state.stems_win.title = "FL Stem Splitter [Demucs AI]";
                        state.stems_win.sample_rate = 44100;
                        state.stems_win.names = {"1. BATTERIA (Drums)", "2. BASSO (Bassline)", "3. VOCE (Vocals)", "4. STRUMENTI / MELODIA"};
                        state.stems_win.active.assign(4, true);
                        state.stems_win.solo.assign(4, false);
                        state.stems_win.volumes.assign(4, 1.0f);
                        state.stems_win.pans.assign(4, 0.0f);
                        rebuildStemMix(state.stems_win);
                        state.stems_win.is_open = true;
                    }
                }
                state.is_loading.store(false);
            }).detach();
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

    ImGui::EndMainMenuBar();
}
