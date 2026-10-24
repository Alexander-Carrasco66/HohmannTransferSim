#pragma once
// struct for the Hohmann calculation
struct HohmannManeuver {
    double departure_burn;
    double arrival_burn;
    double delta_v_total;
    double time_of_flight;
};

double calculate_phase_angle(double r2, double mu, double time_of_flight);

HohmannManeuver calculate_hohmann(double r1, double r2, double mu);