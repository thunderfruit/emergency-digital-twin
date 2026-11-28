#include "voice/VoiceSession.h"

#include <filesystem>
#include <utility>

#include "ai/KeywordModel.h"
#include "voice/Wav.h"

namespace {

using Clock = std::chrono::steady_clock;

double msSince(Clock::time_point from) {
    return std::chrono::duration<double, std::milli>(Clock::now() - from).count();
}

template <class T>
bool ready(const std::future<T>& future) {
    return future.valid() && future.wait_for(std::chrono::seconds(0)) == std::future_status::ready;
}

}  // namespace

VoiceSession::VoiceSession(const std::string& external) : paths_(VoicePaths::under(external)) {
    status_ = paths_.ready() ? "voz lista: C para hablar" : "sin voz: ejecuta tools/setup_voice.sh";
}

void VoiceSession::talk(const std::string& scene) {
    if (!available()) return;
    if (audio_.playing() || synthesizing_.valid()) {
        silence();
        return;
    }
    if (listening_) {
        audio_.stopRecording();
        listening_ = false;
        status_ = "escucha cancelada";
        return;
    }
    if (thinking_.valid()) {
        discard_ = true;
        status_ = "orden cancelada";
        return;
    }
    scene_ = scene;
    listening_ = audio_.startRecording();
    status_ = listening_ ? "ESCUCHANDO... (C cancela)" : "no hay microfono";
}

std::optional<Heard> VoiceSession::update() {
    if (listening_) {
        const TurnDetector::State turn = audio_.turn();
        if (turn == TurnDetector::State::Nothing) {
            audio_.stopRecording();
            listening_ = false;
            status_ = "no escuche nada";
        } else if (turn == TurnDetector::State::Done) {
            const std::vector<float> samples = audio_.stopRecording();
            listening_ = false;
            discard_ = false;
            status_ = "transcribiendo e interpretando...";
            const bool model = useModel;
            thinking_ = std::async(std::launch::async, [paths = paths_, samples, model, scene = scene_] {
                Heard heard;
                heard.speechEnd = Clock::now();
                heard.keywordsOnly = !model;
                std::filesystem::create_directories(paths.work);
                const std::string wav = (std::filesystem::path(paths.work) / "turn.wav").string();
                writeWav(wav, samples, 16000);
                heard.transcript = WhisperStt(paths).transcribe(wav);
                std::filesystem::remove(wav);  // audio is not kept
                heard.sttMs = msSince(heard.speechEnd);
                if (heard.transcript.text.empty()) return heard;
                const auto start = Clock::now();
                if (model) {
                    OllamaModel ollama(paths.work);
                    ollama.setScene(scene);
                    heard.intents = ollama.interpret(heard.transcript.text);
                    heard.keywordsOnly = ollama.usedFallback();
                } else {
                    heard.intents = KeywordModel().interpret(heard.transcript.text);
                }
                heard.modelMs = msSince(start);
                return heard;
            });
        }
    }

    if (ready(synthesizing_)) {
        const Speech speech = synthesizing_.get();
        if (!discard_ && !speech.wavPath.empty() && audio_.play(speech.wavPath)) {
            visemes_ = visemeTimeline(lastAnswer_, speech.seconds);
            status_ = "hablando (C interrumpe)";
        } else if (!discard_) {
            status_ = "no se pudo sintetizar o reproducir la voz";
        }
        if (!waiting_.empty()) say(std::exchange(waiting_, std::string()));
    }
    if (status_.rfind("hablando", 0) == 0 && !audio_.playing()) status_ = "voz lista: C para hablar";

    if (ready(thinking_)) {
        try {
            Heard heard = thinking_.get();
            if (!discard_) {
                status_ = "voz lista: C para hablar";
                return heard;
            }
        } catch (const std::exception& error) {
            status_ = error.what();
        }
    }
    return std::nullopt;
}

void VoiceSession::say(const std::string& text) {
    if (!available() || text.empty()) return;
    silence();
    if (synthesizing_.valid()) {  // do not block the render loop: say it when the other one ends
        waiting_ = text;
        return;
    }
    lastAnswer_ = text;
    discard_ = false;
    status_ = "preparando respuesta...";
    synthesizing_ = std::async(std::launch::async, [paths = paths_, text] { return PiperTts(paths).synthesize(text); });
}

void VoiceSession::repeat() { say(lastAnswer_); }

void VoiceSession::silence() {
    audio_.stopPlaying();
    visemes_.clear();
    waiting_.clear();
    if (synthesizing_.valid()) discard_ = true;
    if (available()) status_ = "voz lista: C para hablar";
}

Viseme VoiceSession::mouth() const {
    if (!lipSync || !audio_.playing()) return Viseme::Rest;
    return shapeAt(visemes_, audio_.playedSeconds());
}
