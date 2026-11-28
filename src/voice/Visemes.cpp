#include "voice/Visemes.h"

#include <cctype>
#include <utility>

#include "ai/KeywordModel.h"

std::vector<VisemeKey> visemeTimeline(const std::string& text, double seconds) {
    // normalizeOrder lowercases, removes accents and turns punctuation into '|'.
    const std::string clean = normalizeOrder(text);
    std::vector<std::pair<Viseme, double>> sounds;
    bool pause = false, started = false;
    for (char c : clean) {
        if (c == '|' || c == ' ') {
            pause = pause || c == '|';
            continue;
        }
        if (c == 'h') continue;  // silent in Spanish
        if (pause && started) sounds.push_back({Viseme::Rest, 3.0});
        pause = false;
        started = true;
        switch (c) {
            case 'a': sounds.push_back({Viseme::A, 1.5}); break;
            case 'e': case 'i': case 'y': sounds.push_back({Viseme::EI, 1.5}); break;
            case 'o': sounds.push_back({Viseme::O, 1.5}); break;
            case 'u': case 'w': sounds.push_back({Viseme::U, 1.5}); break;
            case 'm': case 'b': case 'p': sounds.push_back({Viseme::Closed, 1.0}); break;
            case 'f': case 'v': sounds.push_back({Viseme::LipTeeth, 1.0}); break;
            default: sounds.push_back({Viseme::Tongue, 1.0}); break;
        }
    }
    double total = 0.0;
    for (const auto& sound : sounds) total += sound.second;
    std::vector<VisemeKey> timeline;
    double at = 0.0, weight = 0.0;
    for (const auto& [shape, length] : sounds) {
        weight += length;
        const double end = seconds * weight / total;
        timeline.push_back({at, end, shape});
        at = end;
    }
    return timeline;
}

Viseme shapeAt(const std::vector<VisemeKey>& timeline, double time) {
    for (const auto& key : timeline)
        if (time >= key.start && time < key.end) return key.shape;
    return Viseme::Rest;
}
