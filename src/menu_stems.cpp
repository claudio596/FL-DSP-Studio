#include "app_state.hpp"
#include <cstdlib>
#include <filesystem>
#include <thread>

#ifdef _WIN32
#include <windows.h>
#include <shlobj.h>

static int runProcessHiddenW(const std::wstring& cmdline) {
    STARTUPINFOW si = {0};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;

    PROCESS_INFORMATION pi = {0};
    std::wstring mutable_cmd = cmdline;
    if (!CreateProcessW(nullptr, &mutable_cmd[0], nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
        return -1;
    }

    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD exit_code = 1;
    GetExitCodeProcess(pi.hProcess, &exit_code);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return static_cast<int>(exit_code);
}
#endif

namespace fs = std::filesystem;

void startFFTSplitter(AppState& state) {
    if (state.is_loading.load() || state.audio.x_orig.empty()) return;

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

void startDemucsAISplitter(AppState& state) {
    if (state.is_loading.load() || state.current_file.empty()) return;

    state.demucs_installed = checkDemucsAvailable();
    if (!state.demucs_installed) {
#ifdef _WIN32
        int ans = MessageBoxW(nullptr,
            L"L'estensione Demucs AI (~2 GB) non e' ancora installata su questo PC.\n\n"
            L"Vuoi scaricarla e installarla ora automaticamente in background senza aprire terminali?",
            L"FL-DSP Studio - Estensione Demucs AI", MB_YESNO | MB_ICONQUESTION);
        if (ans == IDYES) {
            triggerInstallDemucsAI(state);
        }
#else
        triggerInstallDemucsAI(state);
#endif
        return;
    }

    std::string file_copy = state.current_file;
    state.loading_message = "Intelligenza Artificiale Demucs: separazione Batteria, Basso, Voce e Melodia...";
    state.is_loading.store(true);

    std::thread([&state, file_copy]() {
#ifdef _WIN32
        int wlen = MultiByteToWideChar(CP_UTF8, 0, file_copy.c_str(), -1, nullptr, 0);
        std::wstring wfile(wlen > 0 ? wlen - 1 : 0, L'\0');
        if (wlen > 0) MultiByteToWideChar(CP_UTF8, 0, file_copy.c_str(), -1, &wfile[0], wlen);

        fs::path p(wfile);
        std::wstring wstem = p.stem().wstring();
        fs::path wout_dir = fs::temp_directory_path() / L"cpp_demucs_out";

        std::wstring demucs_bin = L"demucs";
        wchar_t local_app[MAX_PATH] = {0};
        if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, local_app))) {
            fs::path py_demucs = fs::path(local_app) / L"Programs" / L"Python" / L"Python311" / L"Scripts" / L"demucs.exe";
            if (fs::exists(py_demucs)) demucs_bin = L"\"" + py_demucs.wstring() + L"\"";
        }

        std::wstring wcmd = demucs_bin + L" --segment 7 -o \"" + wout_dir.wstring() + L"\" \"" + wfile + L"\"";
        int ret = runProcessHiddenW(wcmd);

        bool ok = false;
        if (ret == 0) {
            const wchar_t* wfiles[4] = {L"drums.wav", L"bass.wav", L"vocals.wav", L"other.wav"};
            std::vector<std::vector<float>> loaded_tracks(4);
            ok = true;
            for (int k = 0; k < 4; ++k) {
                AudioData tmp;
                fs::path fp = wout_dir / L"htdemucs" / wstem / wfiles[k];
                if (state.stems_win.player.loadFileW(fp.wstring(), tmp)) loaded_tracks[k] = std::move(tmp.x_orig);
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
        if (!ok) {
            MessageBoxW(nullptr, L"Errore durante la separazione con Demucs AI. Prova a reinstallare l'estensione dal menu Estensioni.", L"FL-DSP Studio - Errore AI", MB_ICONERROR | MB_OK);
        }
#else
        fs::path p(file_copy);
        std::string stem_name = p.stem().string();
        std::string out_dir = (fs::temp_directory_path() / "cpp_demucs_out").string();
        std::string cmd = "LD_LIBRARY_PATH=\"\" demucs --segment 7 -o \"" + out_dir + "\" \"" + file_copy + "\"";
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
#endif
    }).detach();
}
