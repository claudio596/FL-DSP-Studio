#pragma once
#include "dsp_engine.hpp"
#include "audio_player.hpp"
#include <string>
#include <vector>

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

    // Finestra Compressore
    bool show_compressor = false;
    std::vector<float> comp_out;
    std::vector<float> comp_gr_dB;
    AudioPlayer comp_player;

    // Finestre Stems (Principale e Dettaglio Sotto-componenti)
    StemWindowState stems_win;
    StemWindowState sub_stems_win;
};

void renderAllUI(AppState& state);
