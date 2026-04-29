#ifndef THERMAL_1D_H
#define THERMAL_1D_H

#include "config.h"
#include "state.h"

typedef struct {
    double temperature[THERMAL_NODE_COUNT];
    double ablator_thickness;
    double ablated_mass;
} ThermalProfile;

void thermal_1d_initialize(ThermalProfile *profile, const ThermalParams *params,
                           double initial_temperature);
double thermal_1d_explicit_stability_limit(const ThermalParams *params);
void thermal_1d_step(ThermalProfile *profile, ThermalState *thermal_state,
                     const ThermalParams *params, double dt);

#endif