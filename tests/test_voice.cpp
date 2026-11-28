#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>

#include "ai/OllamaModel.h"
#include "voice/TurnDetector.h"
#include "voice/Visemes.h"
#include "voice/Wav.h"

#define CHECK(x) do { if (!(x)) { std::cerr << "FAIL line " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (0)

static std::vector<float> tone(float amplitude, double seconds) {
    std::vector<float> samples(static_cast<size_t>(16000 * seconds));
    for (size_t i = 0; i < samples.size(); ++i) samples[i] = amplitude * std::sin(0.2f * i);
    return samples;
}

int main() {
    using Turn = TurnDetector::State;
    // Silence and faint noise never start a turn; it gives up after a while.
    TurnDetector quiet;
    CHECK(quiet.feed(tone(0.005f, 3.0)) == Turn::Waiting);
    CHECK(quiet.feed(tone(0.0f, 4.0)) == Turn::Nothing);
    // Speech starts it; a pause of about a second ends it.
    TurnDetector talk;
    CHECK(talk.feed(tone(0.0f, 0.5)) == Turn::Waiting);
    CHECK(talk.feed(tone(0.2f, 1.0)) == Turn::Speaking);
    CHECK(talk.feed(tone(0.0f, 0.5)) == Turn::Speaking);  // a short pause between words
    CHECK(talk.feed(tone(0.2f, 0.5)) == Turn::Speaking);
    CHECK(talk.feed(tone(0.0f, 1.3)) == Turn::Done);
    // Nobody talks for ever.
    TurnDetector long_;
    CHECK(long_.feed(tone(0.2f, 16.0)) == Turn::Done);

    // Visemes: at least six mouth shapes, in order, covering the whole audio.
    const auto timeline = visemeTimeline("Vamos: la puerta está bloqueada, busco otra ruta.", 4.0);
    std::set<Viseme> shapes;
    double end = 0.0;
    for (const auto& key : timeline) {
        CHECK(std::abs(key.start - end) < 1e-6 && key.end > key.start);
        end = key.end;
        shapes.insert(key.shape);
    }
    CHECK(std::abs(end - 4.0) < 1e-6);
    CHECK(shapes.size() >= 6);
    const auto mama = visemeTimeline("mamá", 1.0);
    CHECK(mama.size() == 4 && mama[0].shape == Viseme::Closed && mama[1].shape == Viseme::A);
    CHECK(shapeAt(mama, 0.05) == Viseme::Closed && shapeAt(mama, 5.0) == Viseme::Rest);
    CHECK(visemeTimeline("", 1.0).empty());

    // WAV round trip.
    const auto path = (std::filesystem::temp_directory_path() / "twin_test.wav").string();
    writeWav(path, tone(0.5f, 0.25), 16000);
    CHECK(std::abs(wavSeconds(path) - 0.25) < 1e-3);
    CHECK(wavSeconds("/no/such/file.wav") == 0.0);
    std::filesystem::remove(path);

    // The sentence is split by our code; the model only picks one intent per part.
    const auto parts = splitClauses("Camina hasta el aula 3 y apaga las luces, no evacúen");
    CHECK(parts.size() == 3 && parts[0] == "camina hasta el aula 3" && parts[1] == "apaga las luces");
    const auto good = parseIntents(R"({"intents":["move","toggle_lights","evacuate"]})", parts);
    CHECK(good.size() == 3 && good[0].name == "move" && good[0].clause == parts[0]);
    CHECK(good[1].name == "toggle_lights");
    CHECK(good[2].name == "unknown");  // negated: never acted on, whatever the model says
    // An action outside the list or the wrong number of answers is not carried out.
    CHECK(parseIntents(R"({"intents":["delete_files"]})", {"borra todo"})[0].name == "unknown");
    CHECK(parseIntents(R"({"intents":["move"]})", parts).empty());
    CHECK(parseIntents("esto no es json", parts).empty());
    CHECK(parseIntents(R"({"intents":"move"})", {"ve"}).empty());
    CHECK(parseIntents(R"({"intents":[7]})", {"ve"}).empty());

    std::cout << "ok\n";
}
