#include "ai/Commands.h"

#include <cstdio>
#include <memory>
#include <optional>
#include <sstream>

#include "ai/Places.h"
#include "navigation/Route.h"
#include "simulation/States.h"

namespace {

bool says(const Intent& intent, const char* words) {
    return (" " + intent.clause + " ").find(std::string(" ") + words + " ") != std::string::npos;
}

std::string metres(float value) {
    char text[32];
    std::snprintf(text, sizeof(text), "%.0f m", value);
    return text;
}

bool meansFarthest(const Intent& intent) {
    return says(intent, "alejado") || says(intent, "lejano") || says(intent, "lejos");
}

Agent& avatarOf(CommandContext& c) { return c.simulation.world().agents.at(static_cast<size_t>(c.avatar)); }

Place place(CommandContext& c, const Intent& intent) {
    return findPlace(c.floor, intent.clause, avatarOf(c).position);
}

std::string which(const Place& p) { return p.ambiguous ? " (la mas cercana de varias opciones: " + p.name + ")" : ""; }

// Where a position is, in words.
std::string whereabouts(const CommandContext& c, const glm::vec3& position) {
    std::string name = "el pasillo";
    float best = 4.0f;
    for (const auto& room : c.floor.rooms) {
        const float d = glm::distance(c.floor.graph.nodes[room.node], position);
        if (d < best) {
            best = d;
            name = room.name;
        }
    }
    for (const auto& exit : c.floor.exits)
        if (glm::distance(c.floor.graph.nodes[exit.node], position) < 3.0f) name = exit.name;
    return name + " (x " + metres(position.x) + ", z " + metres(position.z) + ")";
}

std::vector<int> route(const CommandContext& c, int from, int to) {
    const World& world = c.simulation.world();
    return world.planner->plan(world.graph, from, to);
}

std::vector<int> wayOut(const CommandContext& c, const NavGraph& graph, int from) {
    return planToExit(*c.simulation.world().planner, graph, from, exitNodes(c.floor));
}

std::vector<int> wayOut(const CommandContext& c, int from) { return wayOut(c, c.simulation.world().graph, from); }

bool isExit(const CommandContext& c, int node) {
    for (const auto& exit : c.floor.exits)
        if (exit.node == node) return true;
    return false;
}

// People still inside who have no open way to any stairs right now.
int trapped(const CommandContext& c) {
    int n = 0;
    for (const auto& agent : c.simulation.world().agents)
        n += !agent.evacuated && wayOut(c, agent.node).empty();
    return n;
}

// "agente 5", or "el mas alejado" of any stairs. -1 if the clause names nobody.
int namedAgent(const CommandContext& c, const Intent& intent) {
    const auto& agents = c.simulation.world().agents;
    std::istringstream words(intent.clause);
    std::string word;
    while (words >> word) {
        if (word != "agente" || !(words >> word)) continue;
        if (word.size() > 4 || word.find_first_not_of("0123456789") != std::string::npos) return -1;
        const int index = std::stoi(word) - 1;
        return index >= 0 && index < static_cast<int>(agents.size()) ? index : -1;
    }
    if (!meansFarthest(intent)) return -1;
    int farthest = -1;
    float longest = -1.0f;
    for (int i = 0; i < static_cast<int>(agents.size()); ++i) {
        if (i == c.avatar || agents[i].evacuated) continue;
        const auto path = wayOut(c, agents[i].node);
        // Whoever has no way out counts as farther than anyone who has one.
        const float length = path.empty() ? 1000.0f + glm::distance(agents[i].position, c.floor.centre)
                                          : routeLength(c.simulation.world().graph, path);
        if (length > longest) {
            longest = length;
            farthest = i;
        }
    }
    return farthest;
}

std::string explainRoute(const CommandContext& c, const std::vector<int>& path) {
    int blocked = 0;
    for (const auto& edge : c.simulation.world().graph.edges) blocked += edge.blocked;
    return "Es la ruta mas corta calculada con A*: " + metres(routeLength(c.simulation.world().graph, path)) +
           " por " + std::to_string(path.size()) + " puntos, evitando " + std::to_string(blocked) +
           " pasos bloqueados.";
}

class Command : public ICommand {
public:
    using Run = CommandResult (*)(CommandContext&, const Intent&);
    Command(const char* intent, Run run) : intent_(intent), run_(run) {}
    std::string intent() const override { return intent_; }
    CommandResult execute(CommandContext& context, const Intent& intent) override { return run_(context, intent); }

private:
    const char* intent_;
    Run run_;
};

std::optional<CommandResult> gone(CommandContext& c) {
    if (!avatarOf(c).evacuated) return std::nullopt;
    return CommandResult{false, "No puedo: ya sali del piso."};
}

CommandResult move(CommandContext& c, const Intent& intent) {
    if (auto no = gone(c)) return *no;
    const Place target = place(c, intent);
    if (target.node < 0) return {false, "No se a donde ir: no reconozco el lugar."};
    const auto path = route(c, avatarOf(c).node, target.node);
    if (path.empty()) return {false, "No hay ruta abierta hacia " + target.name + "."};
    if (glm::distance(avatarOf(c).position, c.simulation.world().graph.nodes[target.node]) < 2.0f)
        return {true, "Ya estoy en " + target.name + which(target) + "."};
    giveState(c.simulation.world(), c.avatar, std::make_unique<OrderState>(target.node));
    c.explanation = explainRoute(c, path);
    return {true, "Voy a " + target.name + ", a " + metres(routeLength(c.simulation.world().graph, path)) +
                      which(target) + "."};
}

CommandResult stop(CommandContext& c, const Intent&) {
    if (auto no = gone(c)) return *no;
    giveState(c.simulation.world(), c.avatar, std::make_unique<HaltState>());
    return {true, "Me detengo en " + whereabouts(c, avatarOf(c).position) + "."};
}

CommandResult follow(CommandContext& c, const Intent& intent) {
    if (auto no = gone(c)) return *no;
    const int target = namedAgent(c, intent);
    if (target < 0 || target == c.avatar) return {false, "No se a quien seguir: di 'agente N' o 'el mas alejado'."};
    const Agent& other = c.simulation.world().agents[target];
    if (other.evacuated) return {false, other.name + " ya salio del piso."};
    const auto path = route(c, avatarOf(c).node, other.node);
    if (path.empty()) return {false, "No hay ruta abierta hacia " + other.name + "."};
    giveState(c.simulation.world(), c.avatar, std::make_unique<OrderState>(other.node, target));
    c.explanation = explainRoute(c, path);
    if (meansFarthest(intent)) {
        const auto theirs = wayOut(c, other.node);
        const std::string why = theirs.empty() ? "no tiene ruta a ninguna escalera"
                                               : "tiene el recorrido mas largo a una salida, " +
                                                     metres(routeLength(c.simulation.world().graph, theirs));
        c.explanation = "Elegi a " + other.name + " porque " + why + ". " + c.explanation;
        return {true, "Acompano a " + other.name + ", que " + why + "."};
    }
    return {true, "Acompano a " + other.name + ", que esta en " + whereabouts(c, other.position) + "."};
}

CommandResult inspect(CommandContext& c, const Intent& intent) {
    Place target = place(c, intent);
    if (target.node < 0) target = findPlace(c.floor, "salida", avatarOf(c).position);
    const auto path = route(c, avatarOf(c).node, target.node);
    if (path.empty())
        return {true, "Revisado: la via a " + target.name + " esta bloqueada desde mi posicion."};
    return {true, "Revisado: la via a " + target.name + " esta despejada, a " +
                      metres(routeLength(c.simulation.world().graph, path)) + which(target) + "."};
}

CommandResult locate(CommandContext& c, const Intent& intent) {
    const int other = namedAgent(c, intent);
    if (other >= 0) {
        const Agent& a = c.simulation.world().agents[other];
        if (a.evacuated) return {true, a.name + " ya salio del piso."};
        return {true, a.name + " esta en " + whereabouts(c, a.position) + "."};
    }
    const Place target = place(c, intent);
    if (target.node >= 0) {
        const auto path = route(c, avatarOf(c).node, target.node);
        if (path.empty()) return {true, target.name + " no es alcanzable ahora."};
        return {true, target.name + " esta a " + metres(routeLength(c.simulation.world().graph, path)) + which(target) + "."};
    }
    if (says(intent, "posicion") || says(intent, "estas")) {
        if (avatarOf(c).evacuated) return {true, "Ya sali del piso."};
        return {true, "Estoy en " + whereabouts(c, avatarOf(c).position) + "."};
    }
    return {false, "No se que localizar."};
}

CommandResult evacuate(CommandContext& c, const Intent&) {
    World& world = c.simulation.world();
    if (!world.alarm) {
        world.alarm = true;
        world.log("alarma por orden");
    }
    if (!avatarOf(c).evacuated) giveState(world, c.avatar, std::make_unique<EvacuateState>());
    return {true, "Evacuacion iniciada. Sin ruta ahora: " + std::to_string(trapped(c)) + "."};
}

CommandResult blockRoute(CommandContext& c, const Intent& intent) {
    const Place target = place(c, intent);
    if (target.node < 0) return {false, "No se que bloquear: nombra la salida o un ambiente."};
    const bool block = !says(intent, "desbloquea") && !says(intent, "libera");
    World& world = c.simulation.world();
    // The passage that leads into the place: its edge with the lowest-numbered neighbour (the door).
    for (int i = 0; i < static_cast<int>(world.graph.edges.size()); ++i) {
        const NavEdge& edge = world.graph.edges[i];
        if (edge.from != target.node && edge.to != target.node) continue;
        world.setBlocked(i, block);
        return {true, std::string(block ? "Bloqueado" : "Liberado") + " el acceso a " + target.name + which(target) +
                          ". Sin ruta ahora: " + std::to_string(trapped(c)) + "."};
    }
    return {false, "Ese lugar no tiene un acceso que bloquear."};
}

CommandResult toggleLights(CommandContext& c, const Intent& intent) {
    const bool off = says(intent, "apaga") || says(intent, "apagar");
    const bool emergency = says(intent, "emergencia");
    const bool on = says(intent, "enciende") || says(intent, "prende") || says(intent, "prender") || says(intent, "activa") || says(intent, "encender");
    if (!off && !on) return {false, "No se si encender o apagar."};
    setGroup(c.simulation.world().lights, emergency ? Light::Group::Emergency : Light::Group::Main, !off);
    return {true, std::string("Luces ") + (emergency ? "de emergencia" : "principales") + (off ? " apagadas." : " encendidas.")};
}

CommandResult status(CommandContext& c, const Intent& intent) {
    const World& world = c.simulation.world();
    if (says(intent, "visibilidad")) {
        int sun = 0, main = 0, emergency = 0;
        for (const auto& light : world.lights) {
            if (!light.enabled) continue;
            if (light.group == Light::Group::Sun) ++sun;
            else if (light.group == Light::Group::Main) ++main;
            else ++emergency;
        }
        return {true, "Luces encendidas: " + std::to_string(main) + " principales, " + std::to_string(emergency) +
                          " de emergencia, " + (sun ? "con" : "sin") + " luz de dia. Humo: " +
                          (world.smoke.empty() ? "no hay" : "radio de " + metres(world.smoke[0].radius)) +
                          ". Es un recuento de luces, no una medicion de iluminancia."};
    }
    return {true, std::string("Escenario ") + c.simulation.scenarioName() + ". Agentes: " +
                      std::to_string(world.agents.size()) + ", evacuados: " + std::to_string(c.simulation.evacuated()) +
                      ", sin ruta: " + std::to_string(trapped(c)) + " (por ahora)."};
}

CommandResult compareRoutes(CommandContext& c, const Intent& intent) {
    Place from = place(c, intent);
    const int start = from.node >= 0 && !isExit(c, from.node) ? from.node : avatarOf(c).node;
    const World& world = c.simulation.world();
    const auto best = wayOut(c, start);
    if (best.empty()) return {true, "No hay ruta abierta a ninguna escalera."};

    // Next best: the shortest route that avoids at least one passage of the best one.
    NavGraph graph = world.graph;
    float second = -1.0f;
    for (size_t i = 0; i + 1 < best.size(); ++i) {
        for (auto& edge : graph.edges) {
            const bool same = (edge.from == best[i] && edge.to == best[i + 1]) ||
                              (edge.to == best[i] && edge.from == best[i + 1]);
            if (!same) continue;
            edge.blocked = true;
            const auto other = wayOut(c, graph, start);
            if (!other.empty() && (second < 0 || routeLength(graph, other) < second)) second = routeLength(graph, other);
            edge.blocked = false;
        }
    }
    c.explanation = explainRoute(c, best);
    const std::string first = "Ruta principal: " + metres(routeLength(world.graph, best));
    if (second < 0) return {true, first + "; no hay ruta alternativa."};
    return {true, first + "; alternativa: " + metres(second) + "."};
}

CommandResult startScenario(CommandContext& c, const Intent& intent) {
    const ScenarioKind kind = says(intent, "incendio") || says(intent, "fuego") ? ScenarioKind::Fire
                              : says(intent, "sismo") || says(intent, "terremoto") ? ScenarioKind::Earthquake
                              : says(intent, "congestion") ? ScenarioKind::Crowd
                              : says(intent, "emergencia") || says(intent, "alarma") || says(intent, "evacuacion")
                                  ? ScenarioKind::Alarm
                                  : ScenarioKind::None;
    if (kind == ScenarioKind::None) return {false, "No se que simular: incendio, sismo, congestion o alarma."};
    Params params = c.simulation.params();
    const Place target = place(c, intent);
    if (kind == ScenarioKind::Fire) {
        if (target.node < 0) return {false, "No se donde es el incendio: nombra un lugar."};
        params.origin = c.floor.graph.nodes[target.node];
    }
    c.simulation.start(kind, params);
    return {true, std::string("Inicio el escenario de ") + c.simulation.scenarioName() +
                      (kind == ScenarioKind::Fire ? " cerca de " + target.name + which(target) : "") + "."};
}

CommandResult explain(CommandContext& c, const Intent&) {
    if (c.explanation.empty()) return {false, "Todavia no he elegido ninguna ruta."};
    return {true, c.explanation};
}

}  // namespace

void registerCommands(CommandRegistry& registry) {
    const std::pair<const char*, Command::Run> list[] = {
        {"move", move},           {"stop", stop},
        {"follow", follow},       {"inspect", inspect},
        {"locate", locate},       {"evacuate", evacuate},
        {"block_route", blockRoute}, {"toggle_lights", toggleLights},
        {"status", status},       {"compare_routes", compareRoutes},
        {"start_scenario", startScenario}, {"explain", explain},
    };
    for (const auto& [intent, run] : list) registry.add(std::make_unique<Command>(intent, run));
}
