#include "app_state.hpp"
#include <cmath>

void rebuildStemMix(StemWindowState& sw) {
    if (sw.tracks.empty() || sw.tracks[0].empty()) return;
    size_t N = sw.tracks[0].size();
    size_t K = sw.tracks.size();

    bool any_solo = false;
    for (size_t j = 0; j < K; ++j) {
        if (sw.solo[j]) any_solo = true;
    }

    std::vector<float> stereo(N * 2, 0.0f);
    for (size_t j = 0; j < K; ++j) {
        bool audible = any_solo ? sw.solo[j] : sw.active[j];
        if (!audible) continue;

        float theta = (sw.pans[j] + 1.0f) * (3.14159265f / 4.0f);
        float gL = sw.volumes[j] * std::cos(theta);
        float gR = sw.volumes[j] * std::sin(theta);

        for (size_t i = 0; i < N; ++i) {
            stereo[i * 2]     += sw.tracks[j][i] * gL;
            stereo[i * 2 + 1] += sw.tracks[j][i] * gR;
        }
    }
    sw.player.setStereoBuffer(stereo, sw.sample_rate);
}

void exportAllStems(StemWindowState& sw, const std::string& folder) {
    if (sw.tracks.empty() || sw.tracks[0].empty()) return;
    size_t N = sw.tracks[0].size();
    size_t K = sw.tracks.size();

    for (size_t j = 0; j < K; ++j) {
        std::vector<float> st_buf(N * 2);
        float theta = (sw.pans[j] + 1.0f) * (3.14159265f / 4.0f);
        float gL = sw.volumes[j] * std::cos(theta);
        float gR = sw.volumes[j] * std::sin(theta);

        for (size_t i = 0; i < N; ++i) {
            st_buf[i * 2]     = sw.tracks[j][i] * gL;
            st_buf[i * 2 + 1] = sw.tracks[j][i] * gR;
        }
        std::string out_p = folder + "/stem_" + std::to_string(j + 1) + ".wav";
        sw.player.saveWavStereo(out_p, st_buf, sw.sample_rate);
    }
}
