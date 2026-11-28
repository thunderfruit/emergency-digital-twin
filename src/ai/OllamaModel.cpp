#include "ai/OllamaModel.h"

#include <filesystem>
#include <fstream>
#include <sstream>

#include <nlohmann/json.hpp>

#include "ai/KeywordModel.h"
#include "voice/ExternalTools.h"

using nlohmann::json;

namespace {

const std::vector<std::string>& intentNames() {
    static const std::vector<std::string> names = {"move",   "stop",          "follow",         "inspect",
                                                   "locate", "evacuate",      "block_route",    "toggle_lights",
                                                   "status", "compare_routes", "start_scenario", "explain"};
    return names;
}

const char* kInstructions =
    "Clasificas partes de ordenes habladas a un avatar dentro de un edificio. Para cada parte numerada elige una "
    "intencion: move (ir a un lugar), stop (detenerse, quedarse quieto, cancelar), follow (seguir o acompanar a "
    "alguien), inspect (revisar si algo esta bien o bloqueado), locate (donde esta alguien o algo, tu posicion), "
    "evacuate (sacar a la gente), block_route (cerrar o liberar un paso), toggle_lights (encender o apagar luces), "
    "status (cuantos, situacion, visibilidad), compare_routes (otra ruta, comparar caminos), start_scenario "
    "(simular una emergencia), explain (por que decidiste algo), unknown (cualquier otra cosa, o algo que no se "
    "puede hacer en el edificio). Ante la duda, unknown.";

// Examples shown to the model. None is a sentence of tools/voice_check.cpp.
const std::pair<const char*, const char*> kExamples[] = {
    {"1. anda a la direccion", "move"},
    {"1. no te muevas de ese sitio\n2. dime donde estas", "stop,locate"},
    {"1. ve detras del agente 2", "follow"},
    {"1. mira si el pasillo esta libre", "inspect"},
    {"1. saquen a todos del edificio", "evacuate"},
    {"1. cierra el paso al aula 302", "block_route"},
    {"1. deja todo a oscuras", "toggle_lights"},
    {"1. como va la situacion", "status"},
    {"1. hay otro camino para salir", "compare_routes"},
    {"1. haz como si temblara la tierra", "start_scenario"},
    {"1. a que se debe esa decision", "explain"},
    {"1. preparame un cafe", "unknown"},
    {"1. elimina mis documentos", "unknown"},
};

std::string answerFor(const std::string& names) {
    json list = json::array();
    std::istringstream stream(names);
    for (std::string name; std::getline(stream, name, ',');) list.push_back(name);
    return json{{"intents", list}}.dump();
}

}  // namespace

std::vector<std::string> splitClauses(const std::string& text) {
    std::vector<std::string> clauses;
    std::istringstream parts(normalizeOrder(text));
    for (std::string part; std::getline(parts, part, '|');) {
        std::istringstream words(part);
        std::string word, clean;
        while (words >> word) clean += (clean.empty() ? "" : " ") + word;
        if (!clean.empty()) clauses.push_back(clean);
    }
    return clauses;
}

std::vector<Intent> parseIntents(const std::string& answer, const std::vector<std::string>& clauses) {
    const json parsed = json::parse(answer, nullptr, false);
    if (!parsed.is_object() || !parsed.contains("intents") || !parsed["intents"].is_array() ||
        parsed["intents"].size() != clauses.size())
        return {};
    std::vector<Intent> intents;
    for (size_t i = 0; i < clauses.size(); ++i) {
        const json& value = parsed["intents"][i];
        if (!value.is_string()) return {};
        std::string name = "unknown";
        for (const auto& known : intentNames())
            if (known == value.get<std::string>()) name = known;
        // A negated order is ambiguous: never acted on, whatever the model says.
        if (clauses[i].rfind("no ", 0) == 0) name = "unknown";
        intents.push_back({name, clauses[i]});
    }
    return intents;
}

std::vector<Intent> OllamaModel::interpret(const std::string& text) {
    namespace fs = std::filesystem;
    fallback_ = false;
    const std::vector<std::string> clauses = splitClauses(text);
    if (clauses.empty()) return {};
    fs::create_directories(work_);
    const std::string request = (fs::path(work_) / "request.json").string();
    const std::string response = (fs::path(work_) / "response.json").string();

    std::vector<std::string> allowed = intentNames();
    allowed.push_back("unknown");
    const json schema = {{"type", "object"},
                         {"properties",
                          {{"intents",
                            {{"type", "array"},
                             {"items", {{"type", "string"}, {"enum", allowed}}},
                             {"minItems", clauses.size()},
                             {"maxItems", clauses.size()}}}}},
                         {"required", {"intents"}}};
    json messages = json::array();
    messages.push_back({{"role", "system"}, {"content", std::string(kInstructions) + "\nEscena actual: " + scene_}});
    for (const auto& [said, names] : kExamples) {
        messages.push_back({{"role", "user"}, {"content", said}});
        messages.push_back({{"role", "assistant"}, {"content", answerFor(names)}});
    }
    std::string numbered;
    for (size_t i = 0; i < clauses.size(); ++i) numbered += std::to_string(i + 1) + ". " + clauses[i] + "\n";
    messages.push_back({{"role", "user"}, {"content", numbered}});
    const json body = {{"model", model_},
                       {"stream", false},
                       {"format", schema},
                       {"keep_alive", "10m"},
                       // Six threads: with all 16 of a hybrid CPU it dropped from ~30 to under 1 token per second.
                       {"options", {{"temperature", 0}, {"num_thread", 6}, {"num_predict", 200}}},
                       {"messages", messages}};
    {
        std::ofstream file(request);
        file << body.dump(-1, ' ', false, json::error_handler_t::replace);
    }
    fs::remove(response);
    // Only our own paths reach the command line; the user's words are inside the request file.
    const bool ok = runTool("curl -sf --max-time 30 -o " + quotePath(response) + " -d @" + quotePath(request) +
                            " http://127.0.0.1:11434/api/chat");
    std::vector<Intent> intents;
    if (ok) {
        std::ifstream file(response);
        std::ostringstream content;
        content << file.rdbuf();
        const json parsed = json::parse(content.str(), nullptr, false);
        if (parsed.is_object() && parsed.contains("message") && parsed["message"].contains("content") &&
            parsed["message"]["content"].is_string())
            intents = parseIntents(parsed["message"]["content"].get<std::string>(), clauses);
    }
    fs::remove(request);
    fs::remove(response);
    if (!intents.empty()) return intents;
    fallback_ = true;
    return KeywordModel().interpret(text);
}
