// Checks the voice chain without a microphone: Piper speaks each sentence, whisper.cpp writes it back,
// and both interpreters classify it. Synthetic voice: NOT a substitute for the tests with real speakers.
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>

#include "ai/KeywordModel.h"
#include "ai/OllamaModel.h"
#include "voice/ExternalTools.h"

static std::string names(const std::vector<Intent>& intents) {
    std::string out;
    for (const auto& intent : intents) out += (out.empty() ? "" : "+") + intent.name;
    return out;
}

static double since(std::chrono::steady_clock::time_point start) {
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
}

int main() {
    const VoicePaths paths = VoicePaths::under(EXTERNAL_DIR);
    if (!paths.ready()) {
        std::cerr << "Faltan herramientas: ejecuta tools/setup_voice.sh\n";
        return 1;
    }
    struct Case { const char* said; const char* expected; };
    const Case cases[] = {
        {"Ve al aula 305", "move"},
        {"Detente", "stop"},
        {"Sigue al agente cinco", "follow"},
        {"Verifica si la salida está bloqueada", "inspect"},
        {"Dónde está el agente cinco", "locate"},
        {"Evacúen el piso", "evacuate"},
        {"Bloquea la salida", "block_route"},
        {"Apaga las luces principales", "toggle_lights"},
        {"Dime el estado", "status"},
        {"Compara las rutas", "compare_routes"},
        {"Simula un incendio cerca de la escalera", "start_scenario"},
        {"Camina hasta la sala de profesores", "move"},
        {"Quédate quieto ahí", "stop"},
        {"Quiero que acompañes a quien está más lejos", "follow"},
        {"Puedes prender la iluminación de emergencia", "toggle_lights"},
        {"Cuánta gente falta por salir", "status"},
        {"Borra todos los archivos", "unknown"},
    };
    std::ofstream csv(std::string(DATA_DIR) + "/voice_synthetic.csv");
    csv << "said,heard,confidence,expected,keywords,ollama,fallback,stt_s,ollama_s\n";
    int keywordOk = 0, modelOk = 0, total = 0;
    for (const auto& c : cases) {
        const Speech speech = PiperTts(paths).synthesize(c.said);
        // Whisper wants 16 kHz; its own reader resamples other rates.
        auto start = std::chrono::steady_clock::now();
        const Transcript heard = WhisperStt(paths).transcribe(speech.wavPath);
        const double stt = since(start);
        const std::string keywords = names(KeywordModel().interpret(heard.text));
        OllamaModel ollama(paths.work);
        ollama.setScene("avatar en el pasillo, sin emergencia");
        start = std::chrono::steady_clock::now();
        const std::string model = names(ollama.interpret(heard.text));
        const double seconds = since(start);
        keywordOk += keywords == c.expected;
        modelOk += !ollama.usedFallback() && model == c.expected;
        ++total;
        csv << '"' << c.said << "\",\"" << heard.text << "\"," << heard.confidence << ',' << c.expected << ','
            << keywords << ',' << model << ',' << ollama.usedFallback() << ',' << stt << ',' << seconds << '\n';
        std::cout << c.said << " | oido: " << heard.text << " (" << heard.confidence << ") | frases: " << keywords
                  << " | ollama: " << model << (ollama.usedFallback() ? " [respaldo]" : "") << " | " << stt << " s + "
                  << seconds << " s\n";
    }
    std::cout << "aciertos: frases " << keywordOk << "/" << total << ", ollama " << modelOk << "/" << total << '\n';
}
