#pragma once
// struct for the Hohmann calculation
struct HohmannManuever {
    double departure_burn;
    double arrival_burn;
    double delta_v_total;
    double time_of_flight;
};

HohmannManuever calculate_hohmann(double r1, double r2, double mu);