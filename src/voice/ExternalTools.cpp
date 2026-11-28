#include "voice/ExternalTools.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

#include <nlohmann/json.hpp>

#include "voice/Wav.h"

namespace fs = std::filesystem;

VoicePaths VoicePaths::under(const std::string& external) {
    const fs::path root(external);
#ifdef _WIN32
    const fs::path whisper = root / "whisper.cpp/build/bin/Release/whisper-cli.exe", piper = root / "venv/Scripts/piper.exe";
#else
    const fs::path whisper = root / "whisper.cpp/build/bin/whisper-cli", piper = root / "venv/bin/piper";
#endif
    return {whisper.string(), (root / "models/ggml-small.bin").string(), piper.string(),
            (root / "models/voice_es.onnx").string(), (fs::temp_directory_path() / "digital_twin").string()};
}

bool VoicePaths::ready() const {
    return fs::exists(whisper) && fs::exists(whisperModel) && fs::exists(piper) && fs::exists(piperVoice);
}

std::string quotePath(const std::string& path) { return "\"" + path + "\""; }

bool runTool(const std::string& command) {
#ifdef _WIN32
    return std::system(("\"" + command + " >NUL 2>&1\"").c_str()) == 0;
#else
    return std::system((command + " >/dev/null 2>&1").c_str()) == 0;
#endif
}

Transcript WhisperStt::transcribe(const std::string& wavPath) {
    fs::create_directories(paths_.work);
    const std::string base = (fs::path(paths_.work) / "heard").string();
    fs::remove(base + ".json");
    if (!runTool(quotePath(paths_.whisper) + " -m " + quotePath(paths_.whisperModel) + " -l es -nt -t 6 -bs 1 -bo 1 -ac 768 --prompt "
                 "\"Ordenes al avatar: ve al aula, sigue al agente, bloquea la salida, escalera, luces, rutas, incendio.\""
                 " -ojf -of " +
                 quotePath(base) + " -f " + quotePath(wavPath)))
        return {};

    std::ifstream file(base + ".json");
    std::ostringstream content;
    content << file.rdbuf();
    const auto json = nlohmann::json::parse(content.str(), nullptr, false);
    fs::remove(base + ".json");  // the transcript is not kept here
    if (!json.is_object() || !json.contains("transcription")) return {};

    // Confidence: mean probability of the word tokens (markers like [_BEG_] left out).
    Transcript result;
    float sum = 0.0f;
    int count = 0;
    for (const auto& segment : json["transcription"]) {
        const std::string text = segment.value("text", "");
        if (text.find('[') != std::string::npos || text.find('(') != std::string::npos) continue;  // [Musica]
        result.text += text;
        for (const auto& token : segment.value("tokens", nlohmann::json::array())) {
            if (token.value("text", "").rfind("[_", 0) == 0) continue;
            sum += token.value("p", 0.0f);
            ++count;
        }
    }
    const size_t first = result.text.find_first_not_of(' ');
    result.text = first == std::string::npos ? "" : result.text.substr(first);
    result.confidence = count ? sum / count : 0.0f;
    return result;
}

Speech PiperTts::synthesize(const std::string& text) {
    fs::create_directories(paths_.work);
    const std::string input = (fs::path(paths_.work) / "say.txt").string();
    const std::string output = (fs::path(paths_.work) / "say.wav").string();
    {
        std::ofstream file(input);
        file << text << '\n';
    }
    fs::remove(output);
    const bool ok = runTool(quotePath(paths_.piper) + " -m " + quotePath(paths_.piperVoice) + " -f " + quotePath(output) +
                            " -i " + quotePath(input));
    fs::remove(input);
    if (!ok) return {};
    return {output, wavSeconds(output)};
}
