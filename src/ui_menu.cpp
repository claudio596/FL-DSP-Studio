#include "app_state.hpp"
#include "imgui.h"
#include "tinyfiledialogs.h"
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <thread>

#ifdef _WIN32
#include <windows.h>
#include <commdlg.h>
#endif

namespace fs = std::filesystem;

static std::string cleanPath(const char* raw_path) {
    std::string s(raw_path ? raw_path : "");
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) {
        s.pop_back();
    }
    return s;
}

void openAudioFileDialog(AppState& state) {
    if (state.is_loading.load()) return;

#ifdef _WIN32
    wchar_t szFile[MAX_PATH] = {0};
    OPENFILENAMEW ofn = {0};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = nullptr;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFilter = L"Audio Files (*.wav;*.mp3;*.flac;*.m4a)\0*.wav;*.mp3;*.flac;*.m4a\0All Files (*.*)\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;

    if (GetOpenFileNameW(&ofn)) {
        std::wstring wpath(szFile);
        int len = WideCharToMultiByte(CP_UTF8, 0, wpath.c_str(), -1, nullptr, 0, nullptr, nullptr);
        std::string utf8_path(len > 0 ? len - 1 : 0, '\0');
        if (len > 0) WideCharToMultiByte(CP_UTF8, 0, wpath.c_str(), -1, &utf8_path[0], len, nullptr, nullptr);

        state.current_file = utf8_path;
        state.loading_message = "Caricamento file audio e calcolo spettri FFT...";
        state.is_loading.store(true);

        std::thread([&state, wpath]() {
            bool ok = state.main_player.loadFileW(wpath, state.audio);
            if (ok) {
                DSPEngine::processAudio(state.audio, state.dsp_params);
                state.main_player.setMonoBuffer(state.audio.x_mod, state.audio.sample_rate);
            }
            state.is_loading.store(false);
            if (!ok) {
                MessageBoxW(nullptr, L"Impossibile decodificare questo file audio.\nVerifica che non sia protetto da DRM o danneggiato.", L"FL-DSP Studio - Errore Caricamento", MB_ICONERROR | MB_OK);
            }
        }).detach();
    }
#else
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
#endif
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
                fs::path p = fs::u8path(file_copy);
                std::string stem_name = p.stem().u8string();
                std::string out_dir = (fs::temp_directory_path() / "cpp_demucs_out").u8string();

#ifdef _WIN32
                std::string cmd = "demucs --segment 7 -o \"" + out_dir + "\" \"" + file_copy + "\"";
                int ret = std::system(cmd.c_str());
#else
                std::string cmd = "LD_LIBRARY_PATH=\"\" demucs --segment 7 -o \"" + out_dir + "\" \"" + file_copy + "\"";
                int ret = std::system(cmd.c_str());
#endif
                bool ok = false;
                if (ret == 0) {
                    const char* files[4] = {"drums.wav", "bass.wav", "vocals.wav", "other.wav"};
                    std::vector<std::vector<float>> loaded_tracks(4);
                    ok = true;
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
#ifdef _WIN32
                if (!ok) {
                    MessageBoxW(nullptr,
                        L"Demucs AI non è installato o non è nel PATH di Windows.\n\n"
                        L"Per attivarlo, apri PowerShell ed esegui:\n"
                        L"pip install demucs soundfile\n\n"
                        L"(Puoi comunque usare subito '1. Scomponi per Bande di Frequenza FFT').",
                        L"FL-DSP Studio - Demucs AI non trovato", MB_ICONINFORMATION | MB_OK);
                }
#endif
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
