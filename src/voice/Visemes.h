#pragma once
#include <string>
#include <vector>

// Mouth shapes: rest, A, E/I, O, U, closed (M B P), teeth on lip (F V), tongue (the other consonants).
enum class Viseme { Rest, A, EI, O, U, Closed, LipTeeth, Tongue };

struct VisemeKey {
    double start, end;  // seconds
    Viseme shape;
};

// Spanish spelling is close to its sounds, so letters stand for phonemes. Timing is ESTIMATED by
// sharing the audio duration among them (vowels longer, pauses longest).
std::vector<VisemeKey> visemeTimeline(const std::string& text, double seconds);
Viseme shapeAt(const std::vector<VisemeKey>& timeline, double time);
