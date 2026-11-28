#pragma once
#include "simulation/World.h"

// Fire, Earthquake, Crowd.
class IScenario {
public:
    virtual ~IScenario() = default;
    virtual const char* name() const = 0;
    virtual void start(World& world) = 0;
    virtual void step(World& world, double dt) = 0;
};
