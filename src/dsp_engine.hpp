#pragma once
#include <vector>
#include <string>

struct DSPParams {
    float volume = 1.0f;          // 0.1x -> 2.5x
    float speed = 1.0f;           // 0.5x -> 2.0x
    float eq_gains_dB[5] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f}; // Sub, Bassi, Medi, Presenza, Alti
};

struct CompressorParams {
    float threshold_dB = -12.0f;
    float ratio = 4.0f;
    float attack_ms = 10.0f;
    float release_ms = 120.0f;
    float makeup_dB = 3.0f;
};

struct AudioData {
    std::vector<float> x_orig;
    std::vector<float> x_unclipped;
    std::vector<float> x_mod;
    
    // Dati sottocampionati per i grafici veloci a 60 FPS
    std::vector<float> time_axis;
    std::vector<float> plot_unclipped;
    std::vector<float> plot_mod;

    std::vector<float> freq_axis;
    std::vector<float> spec_orig_dB;
    std::vector<float> spec_mod_dB;
    std::vector<float> spec_phase;
    std::vector<float> eq_curve_dB;
    
    int sample_rate = 44100;
    bool is_clipping = false;
};

class DSPEngine {
public:
    static void processAudio(AudioData& data, const DSPParams& params);
    static void applyCompressor(const std::vector<float>& in, std::vector<float>& out, int fs, const CompressorParams& comp, std::vector<float>& gain_red_dB);
    static void splitStemsFFT(const std::vector<float>& x, int fs, std::vector<std::vector<float>>& stems_out);
    static void splitSubStems(const std::vector<float>& section, int fs, int section_idx, std::vector<std::vector<float>>& sub_out);
};
