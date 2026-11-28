#pragma once
#include <string>
#include "scene/Floor3.h"

struct Place {
    int node = -1;           // -1: the clause names no known place
    std::string name;
    bool ambiguous = false;  // several matched; this is the closest
};

// Finds a room or the stairs named in a normalized clause. `from` settles "el aula".
Place findPlace(const Floor3& floor, const std::string& clause, const glm::vec3& from);
