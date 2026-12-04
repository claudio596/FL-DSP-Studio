#pragma once
#include "dsp_engine.hpp"
#include <vector>
#include <string>
#include <atomic>
#include <mutex>

class AudioPlayer {
public:
    AudioPlayer();
    ~AudioPlayer();

    bool loadFile(const std::string& path, AudioData& out_data);
#ifdef _WIN32
    bool loadFileW(const std::wstring& wpath, AudioData& out_data);
#endif

    bool saveWavMono(const std::string& path, const std::vector<float>& mono, int fs);
    bool saveWavStereo(const std::string& path, const std::vector<float>& stereo_interleaved, int fs);

    void setMonoBuffer(const std::vector<float>& mono, int fs);
    void setStereoBuffer(const std::vector<float>& stereo_interleaved, int fs);

    void togglePlay();
    void play();
    void pause();
    void stop();
    void seekSeconds(float sec);

    bool isPlaying() const { return playing_.load(); }
    float getCurrentSeconds() const;
    float getTotalSeconds() const;

    void renderAudio(float* out_frames, unsigned int frame_count);

private:
    void* device_ = nullptr;
    std::mutex buf_mutex_;
    std::vector<float> stereo_buffer_;
    int sample_rate_ = 44100;
    std::atomic<size_t> cursor_frame_{0};
    std::atomic<bool> playing_{false};
};
