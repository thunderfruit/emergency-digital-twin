#pragma once
#include <cmath>
#include <vector>

// Finds the start and end of a spoken turn by loudness, 16 kHz mono samples.
// shortcut: a fixed energy threshold; use a trained voice detector if room noise causes false turns.
class TurnDetector {
public:
    enum class State { Waiting, Speaking, Done, Nothing };

    State feed(const std::vector<float>& samples) {
        constexpr size_t kBlock = 320;  // 20 ms
        for (float sample : samples) {
            energy_ += sample * sample;
            if (++count_ < kBlock) continue;
            const bool loud = std::sqrt(energy_ / kBlock) > kThreshold;
            energy_ = 0.0f;
            count_ = 0;
            if (state_ == State::Done || state_ == State::Nothing) break;
            elapsed_ += 0.02;
            quiet_ = loud ? 0.0 : quiet_ + 0.02;
            loudRun_ = loud ? loudRun_ + 1 : 0;
            if (state_ == State::Waiting) {
                if (loudRun_ >= 5) state_ = State::Speaking;  // 100 ms, so a click does not count
                else if (elapsed_ > 6.0) state_ = State::Nothing;
            } else if (quiet_ > 1.1 || elapsed_ > 15.0) {
                state_ = State::Done;
            }
        }
        return state_;
    }

private:
    static constexpr float kThreshold = 0.015f;
    State state_ = State::Waiting;
    float energy_ = 0.0f;
    size_t count_ = 0;
    int loudRun_ = 0;
    double elapsed_ = 0.0, quiet_ = 0.0;
};
