#include "OrbitalMath.h"
#include <cmath>
#include <numbers>

HohmannManeuver calculate_hohmann(double r1, double r2, double mu) {
    // given the radius of the initial orbit, the radius of the target orbit, and mu
    // return departure burn(first burn, enters the transfer ellipse from the initial orbit), arrival burn(2nd burn, circularizes the orbit upon reaching the target radius)
    // and total deltav and transfer time
    double semi_major_axis = (r1 + r2) / 2.0; 

    double current_velocity = std::sqrt(mu / r1); // how fast the object is currently moving
    double needed_velocity = std::sqrt(mu / r2); // how fast the object must be moving when reaching the final destination

    double departure_velocity = std::sqrt(mu * ((2.0/r1) - (1.0/semi_major_axis))); // required speed to enter the transfer ellipse from r1
    double arrival_velocity = std::sqrt(mu * ((2.0/r2) - (1.0/semi_major_axis))); // arrival speed on the transfer ellipse before circularization

    double departure_burn = departure_velocity - current_velocity; // this change in velocity allows the object to enter the transfer ellipse from the initial orbit
    double arrival_burn = needed_velocity - arrival_velocity; // this change in velocity circularizes the obrit upon reaching the target radius

    double delta_v_total = std::abs(departure_burn) + abs(arrival_burn); // total change in velocity

    double time_of_flight = std::numbers::pi * std::sqrt(std::pow(semi_major_axis, 3) / mu);

    return {departure_burn, arrival_burn, delta_v_total, time_of_flight};
}

double calculate_phase_angle(double r2, double mu, double time_of_flight) {
    // angular velocity of target planet
    double omega_mars = std::sqrt(mu / std::pow(r2, 3));

    // required relative angle between Earth and Mars at launch
    return std::numbers::pi - (omega_mars * time_of_flight);
}

