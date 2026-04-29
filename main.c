#include <stdio.h>
#include <stdlib.h>

#include "aero.h"
#include "atmosphere.h"
#include "config.h"
#include "dynamics.h"
#include "guidance.h"
#include "heatflux.h"
#include "output.h"
#include "state.h"
#include "thermal_1d.h"

static void update_derived_state(const FlightState *flight, ThermalState *thermal_state,
                                 const VehicleParams *vehicle,
                                 const ThermalParams *thermal_params,
                                 double *rho, double *mach,
                                 AeroCoefficients *coefficients, double *q_dyn,
                                 double *drag, double *lift, double *g_load)
{
    double q_available;
    double max_q_ablation = 0.0;
    double cd_scale = g_config.vehicle_cd / APOLLO_CD;
    double ld_scale = g_config.vehicle_ld_ratio / APOLLO_LD_RATIO;

    *rho = atmosphere_density(flight->h);
    *mach = mach_number(flight->V);
    *coefficients = aero_interpolate_coefficients(*mach);
    coefficients->cd *= cd_scale;
    coefficients->ld *= ld_scale;
    coefficients->cl = coefficients->cd * coefficients->ld;
    *q_dyn = aero_dynamic_pressure(*rho, flight->V);
    *drag = drag_force(*rho, flight->V, coefficients->cd, vehicle->A);
    *lift = lift_force(*rho, flight->V, coefficients->cl, vehicle->A);
    *g_load = compute_g_load(*drag, *lift, flight->mass);
    thermal_state->q_conv = convective_heat_flux(*rho, flight->V, vehicle->Rn);
    thermal_state->q_rad_in = shock_layer_radiation_flux(*rho, flight->V);
    if (thermal_state->q_rad_in > g_config.shock_layer_rad_max_ratio * thermal_state->q_conv) {
        thermal_state->q_rad_in = g_config.shock_layer_rad_max_ratio * thermal_state->q_conv;
    }
    thermal_state->q_rerad = reradiation_heat_flux(thermal_state->Ts,
                                                   thermal_params->epsilon);
    q_available = thermal_params->alpha_abs * thermal_state->q_conv
        + thermal_state->q_rad_in - thermal_state->q_rerad;
    if (thermal_state->ablator_thickness > 0.0) {
        thermal_state->q_ablation = ablation_heat_flux(q_available, thermal_state->Ts);
        max_q_ablation = thermal_state->ablator_thickness * thermal_params->density
            * g_config.ablation_heat_of_ablation / g_config.time_step;
        if (thermal_state->q_ablation > max_q_ablation) {
            thermal_state->q_ablation = max_q_ablation;
        }
    } else {
        thermal_state->q_ablation = 0.0;
    }
    thermal_state->q_net = net_heat_flux(thermal_state->q_conv,
                                         thermal_state->q_rad_in,
                                         thermal_state->q_rerad,
                                         thermal_state->q_ablation,
                                         thermal_params->alpha_abs);
}

int main(int argc, char *argv[])
{
    const char *config_path = argc > 1 ? argv[1] : DEFAULT_CONFIG_FILENAME;
    VehicleParams vehicle = {0.0, 0.0, 0.0, 0.0, 0.0};
    ThermalParams thermal = {0};
    FlightState flight = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
    ThermalState thermal_state = {0};
    ThermalProfile thermal_profile;
    double sigma_command = 0.0;
    FILE *output;

    config_set_defaults(&g_config);
    if (config_load_from_file(&g_config, config_path) != 0) {
        return EXIT_FAILURE;
    }

    vehicle.mass = g_config.vehicle_mass;
    vehicle.Cd = g_config.vehicle_cd;
    vehicle.Cl = g_config.vehicle_ld_ratio * g_config.vehicle_cd;
    vehicle.A = g_config.vehicle_area;
    vehicle.Rn = g_config.vehicle_rn;

    thermal.epsilon = g_config.surface_emissivity;
    thermal.alpha_abs = g_config.heat_absorptivity;
    thermal.thickness = g_config.tps_thickness;
    thermal.conductivity = g_config.tps_conductivity;
    thermal.density = g_config.tps_density;
    thermal.specific_heat = g_config.tps_specific_heat;
    thermal.insulation_thickness = g_config.insulation_thickness;
    thermal.insulation_conductivity = g_config.insulation_conductivity;
    thermal.insulation_density = g_config.insulation_density;
    thermal.insulation_specific_heat = g_config.insulation_specific_heat;

    flight.r = g_config.re + g_config.initial_altitude_ft * FEET_TO_METERS;
    flight.h = g_config.initial_altitude_ft * FEET_TO_METERS;
    flight.V = g_config.initial_velocity_ftps * FEET_TO_METERS;
    flight.gamma = g_config.initial_gamma_deg * DEG_TO_RAD;
    flight.mass = g_config.vehicle_mass;

    thermal_state.Ts = g_config.initial_surface_t;
    thermal_state.T_back = g_config.initial_surface_t;
    thermal_state.ablator_thickness = thermal.thickness;

    output = open_output_file(g_config.output_filename);
    thermal_1d_initialize(&thermal_profile, &thermal, g_config.initial_surface_t);

    if (output == NULL) {
        perror("Failed to open output file");
        return EXIT_FAILURE;
    }

    if (thermal_1d_explicit_stability_limit(&thermal) <= g_config.time_step) {
        fprintf(stderr, "Thermal model unstable for the configured time step.\n");
        fclose(output);
        return EXIT_FAILURE;
    }

    write_header(output);

    while (flight.h > 0.0 && flight.t <= g_config.max_time && flight.V > 0.0) {
        AeroCoefficients coefficients;
        double g;
        double sigma;
        double rho;
        double mach;
        double q_dyn;
        double drag;
        double lift;
        double g_load;
        double dVdt;
        double drdt;
        double dthetadt;
        double dgammadt;
        double dmassdt;
        OutputState output_state;

        update_derived_state(&flight, &thermal_state, &vehicle, &thermal,
                             &rho, &mach, &coefficients, &q_dyn, &drag, &lift,
                             &g_load);

        g = gravity(flight.r);
        sigma_command = guidance_bank_angle(&flight, q_dyn, g_load, sigma_command);
        sigma = sigma_command;
        output_state = build_output_state(&flight, &thermal_state, rho, mach, drag, lift,
                                          q_dyn, coefficients.cl, coefficients.cd,
                                          coefficients.ld, sigma, g_load);
        write_state(output, output_state);
        dVdt = velocity_derivative(drag, flight.mass, g, flight.gamma);
        drdt = radial_derivative(flight.V, flight.gamma);
        dthetadt = downrange_derivative(flight.V, flight.gamma, flight.r);
        dgammadt = gamma_derivative(lift, sigma, flight.mass, flight.V, g,
                                    flight.gamma, flight.r);
        dmassdt = -ablation_mass_rate(thermal_state.q_ablation) * vehicle.A;

        flight.V += dVdt * g_config.time_step;
        if (flight.V < 0.0) {
            flight.V = 0.0;
        }

        flight.r += drdt * g_config.time_step;
        if (flight.r < g_config.re) {
            flight.r = g_config.re;
        }
        flight.h = flight.r - g_config.re;

        flight.theta += dthetadt * g_config.time_step;

        flight.gamma += dgammadt * g_config.time_step;
        if (flight.gamma > 89.0 * DEG_TO_RAD) {
            flight.gamma = 89.0 * DEG_TO_RAD;
        }
        if (flight.gamma < -89.0 * DEG_TO_RAD) {
            flight.gamma = -89.0 * DEG_TO_RAD;
        }

        flight.mass += dmassdt * g_config.time_step;
        if (flight.mass < g_config.min_mass_ratio * g_config.vehicle_mass) {
            flight.mass = g_config.min_mass_ratio * g_config.vehicle_mass;
        }

        thermal_1d_step(&thermal_profile, &thermal_state, &thermal, g_config.time_step);

        flight.t += g_config.time_step;
    }

    {
        AeroCoefficients coefficients;
        double q_dyn;
        double g_load;
        double sigma;
        double rho;
        double mach;
        double drag;
        double lift;
        OutputState output_state;

        update_derived_state(&flight, &thermal_state, &vehicle, &thermal,
                             &rho, &mach, &coefficients, &q_dyn, &drag, &lift,
                             &g_load);
        sigma = guidance_bank_angle(&flight, q_dyn, g_load, sigma_command);
        output_state = build_output_state(&flight, &thermal_state, rho, mach, drag, lift,
                                          q_dyn, coefficients.cl, coefficients.cd,
                                          coefficients.ld, sigma, g_load);
        write_state(output, output_state);
    }
    fclose(output);

    return EXIT_SUCCESS;
}