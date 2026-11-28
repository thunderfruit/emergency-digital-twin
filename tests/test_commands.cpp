#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#include "ai/CommandRegistry.h"
#include "ai/KeywordModel.h"
#include "ai/Commands.h"

// Not assert(): it disappears in Release builds.
#define CHECK(x) do { if (!(x)) { std::cerr << "FAIL line " << __LINE__ << ": " #x "\n"; std::exit(1); } } while (0)

static std::vector<std::string> names(const std::string& text) {
    std::vector<std::string> out;
    for (const auto& intent : KeywordModel().interpret(text)) out.push_back(intent.name);
    return out;
}

using V = std::vector<std::string>;

int main() {
    // Alternative phrasings for the ten required intents.
    CHECK(names("Ve a la biblioteca") == V{"move"});
    CHECK(names("camina hasta la puerta") == V{"move"});
    CHECK(names("¡Detente!") == V{"stop"});
    CHECK(names("Sígueme") == V{"follow"});
    CHECK(names("revisa la escalera") == V{"inspect"});
    CHECK(names("¿Dónde está Ana?") == V{"locate"});
    CHECK(names("Evacúen el piso") == V{"evacuate"});
    CHECK(names("Bloquea la salida norte") == V{"block_route"});
    CHECK(names("Enciende las luces") == V{"toggle_lights"});
    CHECK(names("Dame el estado") == V{"status"});
    CHECK(names("compara las dos rutas") == V{"compare_routes"});

    CHECK(names("para") == V{"stop"});
    CHECK(names("camina para la puerta") == V{"move"});
    CHECK(names("camina hasta la salida") == V{"move"});

    // Test commands from section 9.4 of the brief.
    CHECK(names("Dirígete al laboratorio, verifica si la salida está bloqueada y busca una ruta alternativa")
          == (V{"move", "inspect", "compare_routes"}));
    CHECK(names("Simula un incendio cerca de la escalera y dime cuántos agentes no pueden evacuar")
          == (V{"start_scenario", "status"}));
    CHECK(names("Acompaña al avatar más alejado de la salida y explica por qué elegiste esa ruta")
          == (V{"follow", "explain"}));
    CHECK(names("Apaga las luces principales, activa las de emergencia y compara la visibilidad")
          == (V{"toggle_lights", "toggle_lights", "status"}));
    CHECK(names("Detente, cancela la orden anterior y dime tu posición actual")
          == (V{"stop", "locate"}));

    // Must not act on what it does not understand, nor on negations.
    CHECK(names("borra todos los archivos") == V{"unknown"});
    CHECK(names("no evacuen") == V{"unknown"});
    CHECK(names("   ").empty());

    // The registry is the validation boundary.
    const Floor3 floor = makeFloor3();
    Simulation simulation(floor);
    CommandContext context{simulation, floor};
    CommandRegistry registry;
    registerCommands(registry);
    const CommandResult ok = registry.dispatch(context, {"status", ""});
    CHECK(ok.ok);
    CHECK(ok.message.find("40") != std::string::npos);
    CHECK(!registry.dispatch(context, {"unknown", "x"}).ok);
    CHECK(!registry.dispatch(context, {"format_disk", ""}).ok);

    std::cout << "ok\n";
}
