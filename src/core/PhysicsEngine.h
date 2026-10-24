#pragma once
#include "StateVectors.h"
#include <vector>
// class for managing gravity and numerical integration
class PhysicsEngine {
public:
    PhysicsEngine(double mu);

    void addEntity(StateVector* entity);
    void step(double dt); // moves the simulation forward one frame

private:
    double mu;
    std::vector<StateVector*> entities;
};