#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

#include "ai/CommandProcessor.h"
#include "ai/Places.h"

#define CHECK(x) do { if (!(x)) { std::cerr << "FAIL line " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (0)

static const double kStep = 1.0 / 60.0;
static void advance(Simulation& sim, double seconds) {
    for (double t = 0; t < seconds; t += kStep) sim.step(kStep);
}
static bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

int main() {
    const Floor3 floor = makeFloor3();
    Simulation sim(floor);
    CommandProcessor orders(sim, floor);
    Params params;
    params.agents = 20;
    const auto reset = [&] { sim.start(ScenarioKind::None, params); };
    // Sends a sentence and returns the single answer expected from it.
    const auto one = [&](const std::string& text) {
        const auto answers = orders.process(text);
        if (answers.size() != 1) std::cerr << text << ": " << answers.size() << " respuestas\n";
        CHECK(answers.size() == 1);
        return answers[0];
    };
    const Agent& avatar0 = sim.world().agents[0];
    const auto avatar = [&]() -> const Agent& { return sim.world().agents[0]; };
    (void)avatar0;

    reset();
    CHECK(findPlace(floor, "ve al aula trescientos dos", {0, 0, 0}).node == findPlace(floor, "aula 302", {0, 0, 0}).node);
    CHECK(findPlace(floor, "la biblioteca", {0, 0, 0}).node == -1);
    const Place aula = findPlace(floor, "al aula", sim.world().graph.nodes[floor.exits[2].node]);
    CHECK(aula.name == "Aula 301" && aula.ambiguous);  // the closest one, and it says so
    CHECK(findPlace(floor, "la escalera del medio", {0, 0, 0}).node == floor.exits[1].node);

    // Move: the engine takes the avatar there.
    const Reply move = one("Ve al aula 305");
    CHECK(move.ok && has(move.message, "Aula 305"));
    advance(sim, 90);
    const int aula305 = findPlace(floor, "aula 305", {0, 0, 0}).node;
    CHECK(glm::distance(avatar().position, sim.world().graph.nodes[aula305]) < 1.0f);
    CHECK(!one("ve a la biblioteca").ok);

    // Stop holds the position.
    one("ve a la escalera este");
    advance(sim, 3);
    CHECK(one("detente").ok);
    advance(sim, 1);
    const glm::vec3 held = avatar().position;
    advance(sim, 5);
    CHECK(glm::distance(avatar().position, held) < 0.5f);  // others may push, but it does not walk

    CHECK(one("sigue al agente 5").ok);
    CHECK(!one("sigue al agente 500").ok);
    CHECK(!one("sigue").ok);
    CHECK(one("donde esta el agente 5").ok);

    // Blocking one stairs leaves two; blocking all three cuts the way out, and answers reflect it.
    reset();
    CHECK(has(one("compara las rutas").message, "alternativa:"));
    CHECK(has(one("bloquea la escalera oeste").message, "Sin ruta ahora: 0"));
    CHECK(has(one("verifica si la escalera oeste esta bloqueada").message, "bloqueada"));
    CHECK(one("bloquea la escalera central").ok);
    CHECK(has(one("compara las rutas").message, "no hay ruta alternativa"));
    CHECK(one("bloquea la escalera este").ok);
    CHECK(has(one("compara las rutas").message, "No hay ruta"));
    CHECK(has(one("dime el estado").message, "sin ruta: 20"));
    CHECK(one("desbloquea la escalera este").ok);
    CHECK(has(one("verifica la escalera este").message, "despejada"));
    CHECK(!one("bloquea").ok);  // which one?

    const auto lit = [&](Light::Group group) {
        for (const auto& light : sim.world().lights)
            if (light.group == group && light.enabled) return true;
        return false;
    };
    one("apaga las luces principales");
    one("activa las de emergencia");
    one("activa las de emergencia");
    CHECK(!lit(Light::Group::Main) && lit(Light::Group::Emergency));

    // Already there: it says so instead of "going 0 m".
    reset();
    CHECK(has(one("ve al aula 306").message, "Ya estoy"));
    CHECK(has(one("sigue al mas alejado").message, "el recorrido mas largo"));

    // Asked right after starting a fire, the count of trapped people is already true.
    reset();
    const auto fire = orders.process("simula un incendio cerca de la escalera y dime cuantos no pueden evacuar");
    CHECK(fire.size() == 2 && has(fire[1].message, "sin ruta: 0"));

    reset();
    CHECK(one("simula un incendio cerca de la escalera").ok);
    CHECK(std::string(sim.scenarioName()) == "incendio");
    CHECK(glm::distance(sim.world().smoke[0].centre, floor.graph.nodes[floor.exits[0].node]) < 1.0f);

    reset();
    CHECK(one("evacuen el piso").ok);
    CHECK(sim.world().alarm);

    // The five sentences of section 9.4: every part runs.
    const char* brief[] = {
        "Dirígete al laboratorio, verifica si la salida está bloqueada y busca una ruta alternativa",
        "Simula un incendio cerca de la escalera y dime cuántos agentes no pueden evacuar",
        "Acompaña al avatar más alejado de la salida y explica por qué elegiste esa ruta",
        "Apaga las luces principales, activa las de emergencia y compara la visibilidad",
        "Detente, cancela la orden anterior y dime tu posición actual"};
    reset();
    for (const char* sentence : brief) {
        const auto answers = orders.process(sentence);
        CHECK(answers.size() >= 2);
        for (const auto& answer : answers) {
            if (!answer.ok) std::cerr << sentence << " -> " << answer.intent << ": " << answer.message << '\n';
            CHECK(answer.ok && !answer.message.empty() && answer.milliseconds >= 0.0);
        }
    }

    // Free phrasing understood by the model still has to carry its target into the command.
    reset();
    const auto spoken = orders.run({{"follow", "quiero que acompanes a quien esta mas lejos"}},
                                   std::chrono::steady_clock::now());
    CHECK(spoken.size() == 1 && spoken[0].ok);

    // Anything else is refused and nothing changes.
    reset();
    CHECK(!one("borra todos los archivos").ok);
    CHECK(!one("no evacuen").ok);
    CHECK(!sim.world().alarm);
    CHECK(orders.process("   ").empty());

    // Each answered order is one row; commas and quotes stay inside their cell.
    const auto file = std::filesystem::temp_directory_path() / "twin_orders_test" / "commands.csv";
    std::filesystem::remove_all(file.parent_path());
    appendLog(file.string(), "di \"hola\", ya", orders.process("detente"));
    std::ifstream log(file);
    std::string header, row;
    std::getline(log, header);
    std::getline(log, row);
    CHECK(has(header, "transcript") && has(row, "\"di \"\"hola\"\", ya\"") && has(row, "stop"));
    std::filesystem::remove_all(file.parent_path());

    std::cout << "ok\n";
}
