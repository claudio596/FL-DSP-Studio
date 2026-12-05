#pragma once
#include "dsp_engine.hpp"
#include "audio_player.hpp"
#include <string>
#include <vector>
#include <atomic>

struct StemWindowState {
    bool is_open = false;
    bool is_ai = false;
    std::string title;
    std::vector<std::string> names;
    std::vector<std::vector<float>> tracks;
    std::vector<bool> active;
    std::vector<bool> solo;
    std::vector<float> volumes;
    std::vector<float> pans;
    AudioPlayer player;
    int sample_rate = 44100;
};

struct AppState {
    AudioData audio;
    DSPParams dsp_params;
    CompressorParams comp_params;
    AudioPlayer main_player;
    std::string current_file;

    // Stato interfaccia di caricamento animata
    std::atomic<bool> is_loading{false};
    std::string loading_message;

    // Stato Estensione Demucs AI
    bool demucs_installed = false;

    // Finestra Compressore
    bool show_compressor = false;
    std::vector<float> comp_out;
    std::vector<float> comp_gr_dB;
    AudioPlayer comp_player;

    // Finestre Stems (Principale e Dettaglio Sotto-componenti)
    StemWindowState stems_win;
    StemWindowState sub_stems_win;
};

// Dichiarazione delle funzioni di tutti i moduli UI, Menu e Stems
void openAudioFileDialog(AppState& state);
void saveAudioFileDialog(AppState& state);
void startFFTSplitter(AppState& state);
void startDemucsAISplitter(AppState& state);
void rebuildStemMix(StemWindowState& sw);
void exportAllStems(StemWindowState& sw, const std::string& folder);
bool renderStemRow(StemWindowState& sw, AppState& app_state, size_t k, bool any_solo, bool allow_drilldown, float pos, float dur);
void renderMenuBar(AppState& state);
void renderMainWindow(AppState& state);
void renderStemWindow(StemWindowState& sw, AppState& app_state, bool allow_drilldown);
void renderCompressorWindow(AppState& state);
void renderLoadingModal(AppState& state);

// Gestione estensioni e collegamento Desktop
bool checkDemucsAvailable();
void createWindowsDesktopShortcut();
void triggerInstallDemucsAI(AppState& state);
