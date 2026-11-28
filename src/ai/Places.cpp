#include "ai/Places.h"

#include <limits>
#include <vector>

namespace {

struct Alias {
    const char* said;
    std::vector<const char*> rooms;  // empty: whichever stairs are closest
};

// Most specific first.
const std::vector<Alias>& aliases() {
    static const std::vector<Alias> list = {
        {"escalera oeste", {"la escalera oeste"}},
        {"escalera central", {"la escalera central"}},
        {"escalera del medio", {"la escalera central"}},
        {"escalera este", {"la escalera este"}},
        {"escalera", {}},
        {"salida", {}},
        {"aula 301", {"Aula 301"}},
        {"aula trescientos uno", {"Aula 301"}},
        {"301", {"Aula 301"}},
        {"aula 302", {"Aula 302"}},
        {"aula trescientos dos", {"Aula 302"}},
        {"302", {"Aula 302"}},
        {"aula 304", {"Aula 304"}},
        {"aula trescientos cuatro", {"Aula 304"}},
        {"304", {"Aula 304"}},
        {"aula 305", {"Aula 305"}},
        {"aula trescientos cinco", {"Aula 305"}},
        {"305", {"Aula 305"}},
        {"aula 306", {"Aula 306"}},
        {"aula trescientos seis", {"Aula 306"}},
        {"306", {"Aula 306"}},
        // shortcut: the plan shows no laboratory here but the brief's test order names one, so it
        // means the closest classroom (and says which). Name the real pool room once known.
        {"laboratorio", {"Aula 301", "Aula 302", "Aula 304", "Aula 305", "Aula 306"}},
        {"aula", {"Aula 301", "Aula 302", "Aula 304", "Aula 305", "Aula 306"}},
        {"economia", {"Of. de Economia"}},
        {"contabilidad", {"Of. de Contabilidad"}},
        {"administracion", {"Of. de Administracion"}},
        {"infraestructura", {"Of. de Infraestructura"}},
        {"comision", {"Comision de Fiscalizacion"}},
        {"fiscalizacion", {"Comision de Fiscalizacion"}},
        {"oficina", {"Of. de Economia", "Of. de Contabilidad", "Of. de Administracion", "Of. de Infraestructura"}},
    };
    return list;
}

}  // namespace

Place findPlace(const Floor3& floor, const std::string& clause, const glm::vec3& from) {
    const std::string padded = " " + clause + " ";
    for (const auto& alias : aliases()) {
        const std::string said = alias.said;
        if (padded.find(" " + said + " ") == std::string::npos && padded.find(" " + said + "s ") == std::string::npos)
            continue;
        // Stairs by name, or any of them; otherwise the closest of the rooms the word can mean.
        std::vector<const Room*> candidates;
        for (const auto& exit : floor.exits)
            if (alias.rooms.empty() || exit.name == alias.rooms.front()) candidates.push_back(&exit);
        for (const char* name : alias.rooms)
            for (const auto& room : floor.rooms)
                if (room.name == name) candidates.push_back(&room);
        Place best;
        float bestDistance = std::numeric_limits<float>::infinity();
        for (const Room* room : candidates) {
            const float d = glm::distance(floor.graph.nodes[room->node], from);
            if (d < bestDistance) {
                bestDistance = d;
                best = {room->node, room->name, candidates.size() > 1};
            }
        }
        return best;
    }
    return {};
}
