#include "dsp_engine.hpp"
#include "kiss_fft.h"
#include <cmath>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static size_t nextPow2(size_t n) {
    size_t p = 1;
    while (p < n) p <<= 1;
    return p;
}

static std::vector<float> resampleSpeed(const std::vector<float>& x, float speed) {
    if (x.empty() || std::abs(speed - 1.0f) < 1e-4f) return x;
    size_t N_orig = x.size();
    size_t N_new = static_cast<size_t>(std::floor((N_orig - 1) / speed)) + 1;
    std::vector<float> out(N_new, 0.0f);

    for (size_t m = 0; m < N_new; ++m) {
        double pos = m * static_cast<double>(speed);
        size_t idx0 = static_cast<size_t>(std::floor(pos));
        size_t idx1 = std::min(idx0 + 1, N_orig - 1);
        double frac = pos - idx0;
        out[m] = static_cast<float>(x[idx0] + frac * (x[idx1] - x[idx0]));
    }
    return out;
}

static float computeEQGainLinear(float freq_hz, const DSPParams& params) {
    const float centers[5] = {50.0f, 150.0f, 800.0f, 3500.0f, 11000.0f};
    const float widths[5]  = {1.2f, 1.0f, 1.4f, 1.2f, 1.3f};

    float f_safe = std::max(20.0f, freq_hz);
    float f_log = std::log2(f_safe);
    float total_dB = 0.0f;

    for (int b = 0; b < 5; ++b) {
        if (std::abs(params.eq_gains_dB[b]) < 1e-3f) continue;
        float weight = 0.0f;
        if (b == 0) {
            weight = 1.0f / (1.0f + std::pow(f_safe / 70.0f, 4.0f));
        } else if (b == 4) {
            weight = 1.0f / (1.0f + std::pow(8500.0f / f_safe, 4.0f));
        } else {
            float diff = (f_log - std::log2(centers[b])) / widths[b];
            weight = std::exp(-0.5f * diff * diff);
        }
        total_dB += params.eq_gains_dB[b] * weight;
    }
    return params.volume * std::pow(10.0f, total_dB / 20.0f);
}

void DSPEngine::processAudio(AudioData& data, const DSPParams& params) {
    if (data.x_orig.empty()) return;

    std::vector<float> x_vel = resampleSpeed(data.x_orig, params.speed);
    size_t N = x_vel.size();
    int fs = data.sample_rate;

    // 1. Elaborazione EQ + Anti-Aliasing veloce a blocchi da 16384 campioni (Overlap-Add)
    const size_t B = 16384;
    const size_t hop = B / 2;
    kiss_fft_cfg cfg_fwd = kiss_fft_alloc(B, 0, nullptr, nullptr);
    kiss_fft_cfg cfg_inv = kiss_fft_alloc(B, 1, nullptr, nullptr);

    std::vector<float> win(B);
    for (size_t i = 0; i < B; ++i) {
        win[i] = 0.5f * (1.0f - std::cos(2.0f * static_cast<float>(M_PI) * i / B));
    }

    data.x_unclipped.assign(N, 0.0f);
    std::vector<kiss_fft_cpx> in_cpx(B), spec_cpx(B), out_cpx(B);
    float f_cutoff = (params.speed > 1.0f) ? (fs * 0.5f) / params.speed : (fs * 0.5f);

    // Pre-calcola il filtro EQ per i B bin
    std::vector<float> filter_gain(B, 0.0f);
    for (size_t k = 0; k < B; ++k) {
        int k_s = (k <= B / 2) ? static_cast<int>(k) : static_cast<int>(k) - static_cast<int>(B);
        float freq = std::abs(k_s) * (static_cast<float>(fs) / B);
        if (freq <= f_cutoff) filter_gain[k] = computeEQGainLinear(freq, params);
    }

    for (size_t pos = 0; pos < N; pos += hop) {
        for (size_t i = 0; i < B; ++i) {
            float s = (pos + i < N) ? x_vel[pos + i] : 0.0f;
            in_cpx[i] = {s * win[i], 0.0f};
        }
        kiss_fft(cfg_fwd, in_cpx.data(), spec_cpx.data());
        for (size_t k = 0; k < B; ++k) {
            spec_cpx[k].r *= filter_gain[k];
            spec_cpx[k].i *= filter_gain[k];
        }
        kiss_fft(cfg_inv, spec_cpx.data(), out_cpx.data());
        for (size_t i = 0; i < B && (pos + i) < N; ++i) {
            data.x_unclipped[pos + i] += (out_cpx[i].r / static_cast<float>(B));
        }
    }

    // 2. Hard Clipping fisico a ±1.0
    data.x_mod.resize(N);
    data.is_clipping = false;
    for (size_t i = 0; i < N; ++i) {
        float val = data.x_unclipped[i];
        if (std::abs(val) > 1.0f) {
            data.is_clipping = true;
            val = std::max(-1.0f, std::min(1.0f, val));
        }
        data.x_mod[i] = val;
    }

    // 3. Dati sottocampionati per Grafico 1 (Dominio del Tempo)
    size_t step_t = std::max<size_t>(1, N / 25000);
    size_t num_t = (N + step_t - 1) / step_t;
    data.time_axis.resize(num_t);
    data.plot_unclipped.resize(num_t);
    data.plot_mod.resize(num_t);
    for (size_t i = 0, idx = 0; idx < N; ++i, idx += step_t) {
        data.time_axis[i] = static_cast<float>(idx) / fs;
        data.plot_unclipped[i] = data.x_unclipped[idx];
        data.plot_mod[i] = data.x_mod[idx];
    }

    // 4. Spettri di Ampiezza e Fase (mediati su 16384 campioni: istantanei e puliti)
    size_t n_half = B / 2 + 1;
    size_t step_f = std::max<size_t>(1, n_half / 2000);
    size_t num_f = (n_half + step_f - 1) / step_f;

    data.freq_axis.resize(num_f);
    data.spec_orig_dB.assign(num_f, -110.0f);
    data.spec_mod_dB.assign(num_f, -110.0f);
    data.spec_phase.assign(num_f, 0.0f);
    data.eq_curve_dB.resize(num_f);

    // Calcola spettro rappresentativo al centro del brano (dove suona il beat)
    size_t mid_orig = (data.x_orig.size() > B) ? (data.x_orig.size() / 2 - B / 2) : 0;
    size_t mid_mod  = (N > B) ? (N / 2 - B / 2) : 0;

    std::vector<kiss_fft_cpx> orig_cpx(B), mod_cpx(B), spec_o(B), spec_m(B);
    for (size_t i = 0; i < B; ++i) {
        float so = (mid_orig + i < data.x_orig.size()) ? data.x_orig[mid_orig + i] : 0.0f;
        float sm = (mid_mod + i < N) ? data.x_mod[mid_mod + i] : 0.0f;
        orig_cpx[i] = {so * win[i], 0.0f};
        mod_cpx[i]  = {sm * win[i], 0.0f};
    }
    kiss_fft(cfg_fwd, orig_cpx.data(), spec_o.data());
    kiss_fft(cfg_fwd, mod_cpx.data(), spec_m.data());

    for (size_t i = 0, k = 0; k < n_half; ++i, k += step_f) {
        float f = std::max(20.0f, static_cast<float>(k) * (static_cast<float>(fs) / B));
        data.freq_axis[i]    = f;
        data.spec_orig_dB[i] = 20.0f * std::log10(std::hypot(spec_o[k].r, spec_o[k].i) / B + 1e-12f);
        data.spec_mod_dB[i]  = 20.0f * std::log10(std::hypot(spec_m[k].r, spec_m[k].i) / B + 1e-12f);
        data.spec_phase[i]   = std::atan2(spec_m[k].i, spec_m[k].r);
        data.eq_curve_dB[i]  = 20.0f * std::log10(computeEQGainLinear(f, params) + 1e-12f) - 35.0f;
    }

    kiss_fft_free(cfg_fwd);
    kiss_fft_free(cfg_inv);
}


void DSPEngine::applyCompressor(const std::vector<float>& in, std::vector<float>& out, int fs, const CompressorParams& comp, std::vector<float>& gain_red_dB) {
    size_t N = in.size();
    out.resize(N);
    gain_red_dB.assign(N, 0.0f);
    if (N == 0) return;

    float alpha_att = std::exp(-1.0f / std::max(1.0f, (comp.attack_ms / 1000.0f) * fs));
    float alpha_rel = std::exp(-1.0f / std::max(1.0f, (comp.release_ms / 1000.0f) * fs));
    float makeup_lin = std::pow(10.0f, comp.makeup_dB / 20.0f);
    float env = 0.0f;

    for (size_t n = 0; n < N; ++n) {
        float val_abs = std::abs(in[n]);
        if (val_abs > env)
            env = alpha_att * env + (1.0f - alpha_att) * val_abs;
        else
            env = alpha_rel * env + (1.0f - alpha_rel) * val_abs;

        float env_dB = 20.0f * std::log10(env + 1e-12f);
        float red_dB = 0.0f;
        if (env_dB > comp.threshold_dB) {
            red_dB = (env_dB - comp.threshold_dB) * (1.0f - 1.0f / comp.ratio);
        }
        gain_red_dB[n] = -red_dB;
        out[n] = in[n] * std::pow(10.0f, -red_dB / 20.0f) * makeup_lin;
    }
}

void DSPEngine::splitStemsFFT(const std::vector<float>& x, int fs, std::vector<std::vector<float>>& stems_out) {
    size_t N = x.size();
    stems_out.assign(4, std::vector<float>(N, 0.0f));
    if (N == 0) return;

    size_t N_fft = nextPow2(N);
    kiss_fft_cfg cfg_fwd = kiss_fft_alloc(static_cast<int>(N_fft), 0, nullptr, nullptr);
    kiss_fft_cfg cfg_inv = kiss_fft_alloc(static_cast<int>(N_fft), 1, nullptr, nullptr);

    std::vector<kiss_fft_cpx> in_cpx(N_fft, {0.0f, 0.0f}), spec(N_fft);
    for (size_t i = 0; i < N; ++i) in_cpx[i].r = x[i];
    kiss_fft(cfg_fwd, in_cpx.data(), spec.data());

    std::vector<kiss_fft_cpx> band_spec(N_fft), band_time(N_fft);
    for (int b = 0; b < 4; ++b) {
        for (size_t k = 0; k < N_fft; ++k) {
            int k_s = (k <= N_fft / 2) ? static_cast<int>(k) : static_cast<int>(k) - static_cast<int>(N_fft);
            float f = std::abs(k_s) * (static_cast<float>(fs) / N_fft);

            float m1 = 1.0f / (1.0f + std::pow(f / 180.0f, 8.0f));
            float m2 = (1.0f / (1.0f + std::pow(f / 800.0f, 8.0f))) - m1;
            float m3 = (1.0f / (1.0f + std::pow(f / 4000.0f, 8.0f))) - m1 - m2;
            float m4 = std::max(0.0f, 1.0f - m1 - m2 - m3);
            float mask = (b == 0) ? m1 : (b == 1) ? m2 : (b == 2) ? m3 : m4;

            band_spec[k].r = spec[k].r * mask;
            band_spec[k].i = spec[k].i * mask;
        }
        kiss_fft(cfg_inv, band_spec.data(), band_time.data());
        for (size_t i = 0; i < N; ++i) stems_out[b][i] = band_time[i].r / static_cast<float>(N_fft);
    }

    kiss_fft_free(cfg_fwd);
    kiss_fft_free(cfg_inv);
}

void DSPEngine::splitSubStems(const std::vector<float>& section, int fs, int section_idx, std::vector<std::vector<float>>& sub_out) {
    size_t N = section.size();
    sub_out.assign(3, std::vector<float>(N, 0.0f));
    if (N == 0) return;

    float f1 = 130.0f, f2 = 3500.0f;
    if (section_idx == 1) { f1 = 85.0f; f2 = 250.0f; }
    else if (section_idx == 2) { f1 = 350.0f; f2 = 4000.0f; }
    else if (section_idx == 3) { f1 = 300.0f; f2 = 2500.0f; }

    size_t N_fft = nextPow2(N);
    kiss_fft_cfg cfg_fwd = kiss_fft_alloc(static_cast<int>(N_fft), 0, nullptr, nullptr);
    kiss_fft_cfg cfg_inv = kiss_fft_alloc(static_cast<int>(N_fft), 1, nullptr, nullptr);

    std::vector<kiss_fft_cpx> in_cpx(N_fft, {0.0f, 0.0f}), spec(N_fft);
    for (size_t i = 0; i < N; ++i) in_cpx[i].r = section[i];
    kiss_fft(cfg_fwd, in_cpx.data(), spec.data());

    std::vector<kiss_fft_cpx> band_spec(N_fft), band_time(N_fft);
    for (int b = 0; b < 3; ++b) {
        for (size_t k = 0; k < N_fft; ++k) {
            int k_s = (k <= N_fft / 2) ? static_cast<int>(k) : static_cast<int>(k) - static_cast<int>(N_fft);
            float f = std::abs(k_s) * (static_cast<float>(fs) / N_fft);

            float m1 = 1.0f / (1.0f + std::pow(f / f1, 8.0f));
            float m2 = (1.0f / (1.0f + std::pow(f / f2, 8.0f))) - m1;
            float m3 = std::max(0.0f, 1.0f - m1 - m2);
            float mask = (b == 0) ? m1 : (b == 1) ? m2 : m3;

            band_spec[k].r = spec[k].r * mask;
            band_spec[k].i = spec[k].i * mask;
        }
        kiss_fft(cfg_inv, band_spec.data(), band_time.data());
        for (size_t i = 0; i < N; ++i) sub_out[b][i] = band_time[i].r / static_cast<float>(N_fft);
    }

     kiss_fft_free(cfg_fwd);
    kiss_fft_free(cfg_inv);
}
