#include "voice/Audio.h"

#include <mutex>

#define MINIAUDIO_IMPLEMENTATION
#include <miniaudio.h>

struct Audio::State {
    std::mutex lock;  // the capture callback runs on its own thread
    std::vector<float> samples;
    TurnDetector detector;
    TurnDetector::State turn = TurnDetector::State::Waiting;
    ma_device microphone{};
    bool recording = false;
    ma_engine engine{};
    bool hasEngine = false;
    ma_sound sound{};
    bool hasSound = false;

    static void capture(ma_device* device, void*, const void* input, ma_uint32 frames) {
        auto& state = *static_cast<State*>(device->pUserData);
        const float* data = static_cast<const float*>(input);
        const std::vector<float> block(data, data + frames);
        const std::lock_guard<std::mutex> guard(state.lock);
        state.samples.insert(state.samples.end(), block.begin(), block.end());
        state.turn = state.detector.feed(block);
    }
};

Audio::Audio() : state_(std::make_unique<State>()) {
    state_->hasEngine = ma_engine_init(nullptr, &state_->engine) == MA_SUCCESS;
}

Audio::~Audio() {
    stopRecording();
    stopPlaying();
    if (state_->hasEngine) ma_engine_uninit(&state_->engine);
}

bool Audio::startRecording() {
    stopRecording();
    state_->samples.clear();
    state_->detector = TurnDetector();
    state_->turn = TurnDetector::State::Waiting;
    ma_device_config config = ma_device_config_init(ma_device_type_capture);
    config.capture.format = ma_format_f32;
    config.capture.channels = 1;
    config.sampleRate = 16000;
    config.dataCallback = State::capture;
    config.pUserData = state_.get();
    if (ma_device_init(nullptr, &config, &state_->microphone) != MA_SUCCESS) return false;
    if (ma_device_start(&state_->microphone) != MA_SUCCESS) {
        ma_device_uninit(&state_->microphone);
        return false;
    }
    state_->recording = true;
    return true;
}

TurnDetector::State Audio::turn() const {
    const std::lock_guard<std::mutex> guard(state_->lock);
    return state_->turn;
}

std::vector<float> Audio::stopRecording() {
    if (!state_->recording) return {};
    ma_device_uninit(&state_->microphone);  // waits for the callback to finish
    state_->recording = false;
    return std::move(state_->samples);
}

bool Audio::play(const std::string& wavPath) {
    stopPlaying();
    if (!state_->hasEngine) return false;
    // Fully decoded at once, so the file can be overwritten by the next answer.
    if (ma_sound_init_from_file(&state_->engine, wavPath.c_str(), MA_SOUND_FLAG_DECODE, nullptr, nullptr,
                                &state_->sound) != MA_SUCCESS)
        return false;
    state_->hasSound = true;
    return ma_sound_start(&state_->sound) == MA_SUCCESS;
}

void Audio::stopPlaying() {
    if (!state_->hasSound) return;
    ma_sound_uninit(&state_->sound);
    state_->hasSound = false;
}

bool Audio::playing() const { return state_->hasSound && !ma_sound_at_end(&state_->sound); }

double Audio::playedSeconds() const {
    float seconds = 0.0f;
    if (state_->hasSound) ma_sound_get_cursor_in_seconds(&state_->sound, &seconds);
    return seconds;
}
