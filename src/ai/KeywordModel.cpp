#include "ai/KeywordModel.h"

#include <cctype>
#include <sstream>
#include <utility>

std::string normalizeOrder(const std::string& text) {
    static const std::pair<const char*, const char*> accents[] = {
        {"á", "a"}, {"é", "e"}, {"í", "i"}, {"ó", "o"}, {"ú", "u"}, {"ü", "u"}, {"ñ", "n"},
        {"Á", "a"}, {"É", "e"}, {"Í", "i"}, {"Ó", "o"}, {"Ú", "u"}, {"Ñ", "n"},
        {"¿", " "}, {"¡", " "}};
    std::string s = text;
    for (const auto& [from, to] : accents) {
        const std::string f = from;
        for (size_t p = s.find(f); p != std::string::npos; p = s.find(f, p)) s.replace(p, f.size(), to);
    }
    std::string out = " ";
    for (unsigned char c : s) {
        if (c == ',' || c == '.' || c == ';') out += " | ";
        else if (std::isalnum(c)) out += static_cast<char>(std::tolower(c));
        else out += ' ';
    }
    out += ' ';
    for (size_t p = out.find(" y "); p != std::string::npos; p = out.find(" y ", p)) out.replace(p, 3, " | ");
    return out;
}

namespace {

struct Rule {
    const char* intent;
    std::vector<const char*> phrases;  // whole words only
};

// Order is priority: the first rule that matches a clause wins.
const std::vector<Rule>& rules() {
    static const std::vector<Rule> r = {
        {"start_scenario", {"simula", "simular", "inicia el escenario"}},
        {"explain", {"explica", "explicame", "por que"}},
        {"status", {"estado", "cuantos", "visibilidad", "informe"}},
        {"stop", {"detente", "alto", "cancela", "deten"}},
        {"compare_routes", {"compara", "ruta alternativa", "otra ruta"}},
        {"block_route", {"bloquea", "desbloquea", "cierra", "obstruye", "libera"}},
        {"toggle_lights", {"luces", "luz", "emergencia", "apaga", "enciende", "prende"}},
        {"follow", {"sigue", "sigueme", "acompana", "acompaname"}},
        {"inspect", {"inspecciona", "revisa", "verifica", "examina"}},
        {"locate", {"donde esta", "localiza", "ubica", "encuentra", "busca", "posicion"}},
        {"evacuate", {"evacua", "evacuar", "evacuen", "desaloja", "salgan"}},
        {"move", {"ve a", "ve al", "ve hacia", "dirigete", "camina", "muevete", "anda a", "anda al"}},
    };
    return r;
}

}  // namespace

std::vector<Intent> KeywordModel::interpret(const std::string& text) {
    std::vector<Intent> intents;
    std::istringstream clauses(normalizeOrder(text));
    std::string clause;
    while (std::getline(clauses, clause, '|')) {
        std::istringstream words(clause);
        std::string word, clean;
        while (words >> word) clean += (clean.empty() ? "" : " ") + word;
        if (clean.empty()) continue;

        const std::string padded = " " + clean + " ";
        std::string name = "unknown";
        // A negated order is ambiguous: reject it instead of doing the opposite.
        if (clean == "para") {
            name = "stop";  // anywhere else "para" is the preposition
        } else if (padded.rfind(" no ", 0) != 0) {
            for (const auto& rule : rules()) {
                for (const char* phrase : rule.phrases) {
                    if (padded.find(" " + std::string(phrase) + " ") != std::string::npos) {
                        name = rule.intent;
                        break;
                    }
                }
                if (name != "unknown") break;
            }
        }
        // "detente, cancela la orden" is one stop, not two.
        if (name == "stop" && !intents.empty() && intents.back().name == "stop") continue;
        intents.push_back({name, clean});
    }
    return intents;
}
