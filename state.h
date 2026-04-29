#ifndef STATE_H
#define STATE_H

typedef struct {
    double t;
    double r;
    double h;
    double theta;
    double V;
    double gamma;
    double mass;
} FlightState;

typedef struct {
    double Ts;
    double T_back;
    double q_conv;
    double q_rad_in;
    double q_rerad;
    double q_ablation;
    double q_net;
    double ablator_thickness;
    double ablated_mass;
} ThermalState;

typedef struct {
    double t;
    double altitude_km;
    double downrange_km;
    double velocity_m_s;
    double gamma_deg;
    double rho;
    double mach;
    double drag_N;
    double lift_N;
    double q_conv;
    double q_rad_in;
    double q_rerad;
    double q_ablation;
    double q_net;
    double surface_T;
    double back_T;
    double mass_kg;
    double q_dyn;
    double cl;
    double cd;
    double ld;
    double bank_angle_deg;
    double g_load;
    double ablator_thickness_m;
    double ablated_mass_kg_m2;
} OutputState;

#endif