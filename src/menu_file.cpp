#include "app_state.hpp"
#include "tinyfiledialogs.h"
#include <string>
#include <thread>

#ifdef _WIN32
#include <windows.h>
#include <commdlg.h>
#endif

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

void saveAudioFileDialog(AppState& state) {
    if (state.audio.x_mod.empty()) return;

#ifdef _WIN32
    wchar_t szFile[MAX_PATH] = L"beat_studio.wav";
    OPENFILENAMEW ofn = {0};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = nullptr;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFilter = L"WAV Audio (*.wav)\0*.wav\0";
    ofn.lpstrDefExt = L"wav";
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_NOCHANGEDIR;

    if (GetSaveFileNameW(&ofn)) {
        std::wstring wpath(szFile);
        int len = WideCharToMultiByte(CP_UTF8, 0, wpath.c_str(), -1, nullptr, 0, nullptr, nullptr);
        std::string utf8_path(len > 0 ? len - 1 : 0, '\0');
        if (len > 0) WideCharToMultiByte(CP_UTF8, 0, wpath.c_str(), -1, &utf8_path[0], len, nullptr, nullptr);
        state.main_player.saveWavMono(utf8_path, state.audio.x_mod, state.audio.sample_rate);
    }
#else
    const char* flt[] = {"*.wav"};
    const char* sp = tinyfd_saveFileDialog("Salva Audio Modificato", "beat_studio.wav", 1, flt, "WAV Audio");
    std::string save_str = cleanPath(sp);
    if (!save_str.empty()) {
        state.main_player.saveWavMono(save_str, state.audio.x_mod, state.audio.sample_rate);
    }
#endif
}
