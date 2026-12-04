#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"
#include "audio_player.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>

static void dataCallback(ma_device* pDevice, void* pOutput, const void* pInput, ma_uint32 frameCount) {
    (void)pInput;
    auto* player = static_cast<AudioPlayer*>(pDevice->pUserData);
    if (player && pOutput) {
        player->renderAudio(static_cast<float*>(pOutput), frameCount);
    }
}

AudioPlayer::AudioPlayer() {
    ma_device_config config = ma_device_config_init(ma_device_type_playback);
    config.playback.format   = ma_format_f32;
    config.playback.channels = 2;
    config.sampleRate        = 44100;
    config.dataCallback      = dataCallback;
    config.pUserData         = this;

    auto* dev = new ma_device();
    if (ma_device_init(nullptr, &config, dev) == MA_SUCCESS) {
        device_ = dev;
        ma_device_start(dev);
    } else {
        delete dev;
    }
}

AudioPlayer::~AudioPlayer() {
    if (device_) {
        auto* dev = static_cast<ma_device*>(device_);
        ma_device_uninit(dev);
        delete dev;
    }
}

void AudioPlayer::renderAudio(float* out_frames, unsigned int frame_count) {
    std::fill(out_frames, out_frames + frame_count * 2, 0.0f);
    if (!playing_.load()) return;

    std::lock_guard<std::mutex> lock(buf_mutex_);
    size_t total_frames = stereo_buffer_.size() / 2;
    size_t cur = cursor_frame_.load();

    if (cur >= total_frames) {
        playing_.store(false);
        cursor_frame_.store(0);
        return;
    }

    size_t to_copy = std::min<size_t>(frame_count, total_frames - cur);
    std::copy(stereo_buffer_.begin() + cur * 2,
              stereo_buffer_.begin() + (cur + to_copy) * 2,
              out_frames);

    cur += to_copy;
    cursor_frame_.store(cur);
    if (cur >= total_frames) {
        playing_.store(false);
        cursor_frame_.store(0);
    }
}

bool AudioPlayer::loadFile(const std::string& path, AudioData& out_data) {
    stop();

    // 1. Apri il file mantenendo canali e sample rate nativi (compatibile con WAV 24/32-bit su Windows)
    ma_decoder_config dec_cfg = ma_decoder_config_init(ma_format_f32, 0, 0);
    ma_decoder decoder;
    std::string target_path = path;

    if (ma_decoder_init_file(target_path.c_str(), &dec_cfg, &decoder) != MA_SUCCESS) {
#ifdef _WIN32
        // Su Windows evita di aprire finestre nere del terminale se ffmpeg non è installato
        return false;
#else
        std::string temp_wav = (std::filesystem::temp_directory_path() / "fl_dsp_temp_decode.wav").string();
        std::string cmd = "ffmpeg -y -v error -i \"" + path + "\" -ac 1 -ar 44100 -c:a pcm_s16le \"" + temp_wav + "\"";
        if (std::system(cmd.c_str()) != 0) return false;
        target_path = temp_wav;
        if (ma_decoder_init_file(target_path.c_str(), &dec_cfg, &decoder) != MA_SUCCESS) return false;
#endif
    }

    ma_uint32 channels = decoder.outputChannels;
    ma_uint32 native_sr = decoder.outputSampleRate;
    if (channels == 0) channels = 1;
    if (native_sr == 0) native_sr = 44100;

    out_data.x_orig.clear();
    const ma_uint64 chunk_frames = 16384;
    std::vector<float> temp_buf(chunk_frames * channels);

    while (true) {
        ma_uint64 frames_read = 0;
        ma_result res = ma_decoder_read_pcm_frames(&decoder, temp_buf.data(), chunk_frames, &frames_read);
        if (frames_read > 0) {
            for (ma_uint64 i = 0; i < frames_read; ++i) {
                float mono_sample = 0.0f;
                for (ma_uint32 c = 0; c < channels; ++c) {
                    mono_sample += temp_buf[i * channels + c];
                }
                out_data.x_orig.push_back(mono_sample / static_cast<float>(channels));
            }
        }
        if (res != MA_SUCCESS || frames_read == 0) {
            break;
        }
    }

    out_data.sample_rate = static_cast<int>(native_sr);
    ma_decoder_uninit(&decoder);
    return !out_data.x_orig.empty();
}

bool AudioPlayer::saveWavMono(const std::string& path, const std::vector<float>& mono, int fs) {
    if (mono.empty()) return false;
    float peak = 0.0f;
    for (float v : mono) peak = std::max(peak, std::abs(v));
    float scale = (peak > 1.0f) ? (1.0f / peak) : 1.0f;

    std::vector<float> norm(mono.size());
    for (size_t i = 0; i < mono.size(); ++i) norm[i] = mono[i] * scale;

    ma_encoder_config enc_cfg = ma_encoder_config_init(ma_encoding_format_wav, ma_format_f32, 1, fs);
    ma_encoder encoder;
    if (ma_encoder_init_file(path.c_str(), &enc_cfg, &encoder) != MA_SUCCESS) return false;
    ma_encoder_write_pcm_frames(&encoder, norm.data(), norm.size(), nullptr);
    ma_encoder_uninit(&encoder);
    return true;
}

bool AudioPlayer::saveWavStereo(const std::string& path, const std::vector<float>& stereo_interleaved, int fs) {
    if (stereo_interleaved.empty()) return false;
    float peak = 0.0f;
    for (float v : stereo_interleaved) peak = std::max(peak, std::abs(v));
    float scale = (peak > 1.0f) ? (1.0f / peak) : 1.0f;

    std::vector<float> norm(stereo_interleaved.size());
    for (size_t i = 0; i < stereo_interleaved.size(); ++i) norm[i] = stereo_interleaved[i] * scale;

    ma_encoder_config enc_cfg = ma_encoder_config_init(ma_encoding_format_wav, ma_format_f32, 2, fs);
    ma_encoder encoder;
    if (ma_encoder_init_file(path.c_str(), &enc_cfg, &encoder) != MA_SUCCESS) return false;
    ma_encoder_write_pcm_frames(&encoder, norm.data(), norm.size() / 2, nullptr);
    ma_encoder_uninit(&encoder);
    return true;
}

void AudioPlayer::setMonoBuffer(const std::vector<float>& mono, int fs) {
    std::lock_guard<std::mutex> lock(buf_mutex_);
    sample_rate_ = fs;
    stereo_buffer_.resize(mono.size() * 2);
    for (size_t i = 0; i < mono.size(); ++i) {
        stereo_buffer_[i * 2]     = mono[i];
        stereo_buffer_[i * 2 + 1] = mono[i];
    }
    size_t max_f = mono.size();
    if (cursor_frame_.load() >= max_f) cursor_frame_.store(0);
}

void AudioPlayer::setStereoBuffer(const std::vector<float>& stereo_interleaved, int fs) {
    std::lock_guard<std::mutex> lock(buf_mutex_);
    sample_rate_ = fs;
    stereo_buffer_ = stereo_interleaved;
    size_t max_f = stereo_buffer_.size() / 2;
    if (cursor_frame_.load() >= max_f) cursor_frame_.store(0);
}

void AudioPlayer::togglePlay() {
    if (playing_.load()) pause();
    else play();
}

void AudioPlayer::play() {
    std::lock_guard<std::mutex> lock(buf_mutex_);
    if (!stereo_buffer_.empty()) playing_.store(true);
}

void AudioPlayer::pause() {
    playing_.store(false);
}

void AudioPlayer::stop() {
    playing_.store(false);
    cursor_frame_.store(0);
}

void AudioPlayer::seekSeconds(float sec) {
    std::lock_guard<std::mutex> lock(buf_mutex_);
    size_t total_frames = stereo_buffer_.size() / 2;
    if (total_frames == 0) return;
    long long target = static_cast<long long>(sec * sample_rate_);
    target = std::max<long long>(0, std::min<long long>(target, static_cast<long long>(total_frames) - 1));
    cursor_frame_.store(static_cast<size_t>(target));
}

float AudioPlayer::getCurrentSeconds() const {
    return static_cast<float>(cursor_frame_.load()) / std::max(1, sample_rate_);
}

float AudioPlayer::getTotalSeconds() const {
    return static_cast<float>(stereo_buffer_.size() / 2) / std::max(1, sample_rate_);
}
