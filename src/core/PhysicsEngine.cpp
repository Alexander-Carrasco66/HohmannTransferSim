#include "PhysicsEngine.h"
#include <cmath>
// physics engine implementation
PhysicsEngine::PhysicsEngine(double mu) : mu(mu) {}

void PhysicsEngine::addEntity(StateVector* entity){
    entities.push_back(entity);
}

void PhysicsEngine::step(double dt){
    for (StateVector* entity : entities){
        // Calculate distance from center (0,0)
        double r = std::sqrt(entity->x * entity->x + entity->y * entity->y);

        // Prevent division by zero if an object hits the center
        if (r == 0.0){
            continue;
        }

        // Calculate acceleration due to gravity
        double a = mu / (r*r);
        
        // Map to X and Y vectors(negative because gravity pulls inward)
        double ax = -a * (entity->x / r);
        double ay = -a * (entity->y / r);

        // Semi-Implicit Euler integration(calculates new velocities and positions and assigns it to vectors)
        entity->vx += ax * dt;
        entity->vy += ay * dt;

        entity->x += entity->vx * dt;
        entity->y += entity->vy * dt;
    }
}
