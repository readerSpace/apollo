#include <stddef.h>

#include "heatflux.h"
#include "thermal_1d.h"

static double harmonic_mean(double left, double right)
{
    if (left <= 0.0 || right <= 0.0) {
        return 0.0;
    }

    return 2.0 * left * right / (left + right);
}

static double thermal_total_thickness(const ThermalProfile *profile,
                                      const ThermalParams *params)
{
    return profile->ablator_thickness + params->insulation_thickness;
}

static double thermal_node_spacing(const ThermalProfile *profile,
                                   const ThermalParams *params)
{
    return thermal_total_thickness(profile, params) / (double)(THERMAL_NODE_COUNT - 1);
}

static void thermal_material_properties(const ThermalProfile *profile,
                                        const ThermalParams *params,
                                        double depth,
                                        double *conductivity,
                                        double *density,
                                        double *specific_heat)
{
    if (depth <= profile->ablator_thickness) {
        *conductivity = params->conductivity;
        *density = params->density;
        *specific_heat = params->specific_heat;
        return;
    }

    *conductivity = params->insulation_conductivity;
    *density = params->insulation_density;
    *specific_heat = params->insulation_specific_heat;
}

static double thermal_sample_temperature(const double *temperature,
                                         double total_thickness,
                                         double depth)
{
    double dx;
    double scaled_index;
    size_t left_index;
    double fraction;

    if (THERMAL_NODE_COUNT < 2 || total_thickness <= 0.0) {
        return temperature[0];
    }

    if (depth <= 0.0) {
        return temperature[0];
    }
    if (depth >= total_thickness) {
        return temperature[THERMAL_NODE_COUNT - 1];
    }

    dx = total_thickness / (double)(THERMAL_NODE_COUNT - 1);
    scaled_index = depth / dx;
    left_index = (size_t)scaled_index;
    if (left_index >= THERMAL_NODE_COUNT - 1) {
        return temperature[THERMAL_NODE_COUNT - 1];
    }

    fraction = scaled_index - (double)left_index;
    return temperature[left_index] * (1.0 - fraction)
        + temperature[left_index + 1] * fraction;
}

void thermal_1d_initialize(ThermalProfile *profile, const ThermalParams *params,
                           double initial_temperature)
{
    size_t node;

    profile->ablator_thickness = params->thickness;
    profile->ablated_mass = 0.0;

    for (node = 0; node < THERMAL_NODE_COUNT; ++node) {
        profile->temperature[node] = initial_temperature;
    }
}

double thermal_1d_explicit_stability_limit(const ThermalParams *params)
{
    double alpha_ablator;
    double alpha_insulation;
    double alpha_max;
    double min_dx;

    if (THERMAL_NODE_COUNT < 2) {
        return 0.0;
    }

    alpha_ablator = params->conductivity / (params->density * params->specific_heat);
    alpha_insulation = params->insulation_conductivity /
        (params->insulation_density * params->insulation_specific_heat);
    alpha_max = alpha_ablator > alpha_insulation ? alpha_ablator : alpha_insulation;
    min_dx = params->insulation_thickness / (double)(THERMAL_NODE_COUNT - 1);

    if (alpha_max <= 0.0 || min_dx <= 0.0) {
        return 0.0;
    }

    return (min_dx * min_dx) / (2.0 * alpha_max);
}

void thermal_1d_step(ThermalProfile *profile, ThermalState *thermal_state,
                     const ThermalParams *params, double dt)
{
    double next_temperature[THERMAL_NODE_COUNT];
    double shifted_temperature[THERMAL_NODE_COUNT];
    double old_total_thickness = thermal_total_thickness(profile, params);
    double dx = thermal_node_spacing(profile, params);
    double recession = 0.0;
    size_t node;

    if (dx <= 0.0) {
        thermal_state->Ts = profile->temperature[0];
        thermal_state->T_back = profile->temperature[THERMAL_NODE_COUNT - 1];
        thermal_state->ablator_thickness = profile->ablator_thickness;
        thermal_state->ablated_mass = profile->ablated_mass;
        return;
    }

    {
        double conductivity_surface;
        double density_surface;
        double specific_heat_surface;
        double conductivity_next;
        double density_next;
        double specific_heat_next;
        double interface_k;
        double rho_cp_surface;

        thermal_material_properties(profile, params, 0.0,
                                    &conductivity_surface, &density_surface,
                                    &specific_heat_surface);
        thermal_material_properties(profile, params, dx,
                                    &conductivity_next, &density_next,
                                    &specific_heat_next);
        interface_k = harmonic_mean(conductivity_surface, conductivity_next);
        rho_cp_surface = density_surface * specific_heat_surface;
        next_temperature[0] = profile->temperature[0]
            + 2.0 * dt / (rho_cp_surface * dx)
            * (thermal_state->q_net
               + interface_k * (profile->temperature[1] - profile->temperature[0]) / dx);
    }

    for (node = 1; node < THERMAL_NODE_COUNT - 1; ++node) {
        double depth = (double)node * dx;
        double conductivity_left;
        double density_left;
        double specific_heat_left;
        double conductivity_center;
        double density_center;
        double specific_heat_center;
        double conductivity_right;
        double density_right;
        double specific_heat_right;
        double k_minus;
        double k_plus;
        double rho_cp;

        thermal_material_properties(profile, params, depth - dx,
                                    &conductivity_left, &density_left,
                                    &specific_heat_left);
        thermal_material_properties(profile, params, depth,
                                    &conductivity_center, &density_center,
                                    &specific_heat_center);
        thermal_material_properties(profile, params, depth + dx,
                                    &conductivity_right, &density_right,
                                    &specific_heat_right);

        k_minus = harmonic_mean(conductivity_left, conductivity_center);
        k_plus = harmonic_mean(conductivity_center, conductivity_right);
        rho_cp = density_center * specific_heat_center;

        next_temperature[node] = profile->temperature[node]
            + dt / (rho_cp * dx * dx)
            * (k_plus * (profile->temperature[node + 1] - profile->temperature[node])
               - k_minus * (profile->temperature[node] - profile->temperature[node - 1]));
    }

    {
        double conductivity_prev;
        double density_prev;
        double specific_heat_prev;
        double conductivity_back;
        double density_back;
        double specific_heat_back;
        double interface_k;
        double rho_cp_back;
        double total_thickness = old_total_thickness;
        double back_depth = total_thickness;

        thermal_material_properties(profile, params, back_depth - dx,
                                    &conductivity_prev, &density_prev,
                                    &specific_heat_prev);
        thermal_material_properties(profile, params, back_depth,
                                    &conductivity_back, &density_back,
                                    &specific_heat_back);
        interface_k = harmonic_mean(conductivity_prev, conductivity_back);
        rho_cp_back = density_back * specific_heat_back;
        next_temperature[THERMAL_NODE_COUNT - 1] = profile->temperature[THERMAL_NODE_COUNT - 1]
            + 2.0 * dt / (rho_cp_back * dx)
            * (interface_k * (profile->temperature[THERMAL_NODE_COUNT - 2]
                              - profile->temperature[THERMAL_NODE_COUNT - 1]) / dx);
    }

    if (thermal_state->q_ablation > 0.0 && params->density > 0.0) {
        recession = ablation_mass_rate(thermal_state->q_ablation) * dt / params->density;
        if (recession > profile->ablator_thickness) {
            recession = profile->ablator_thickness;
        }
    }

    profile->ablator_thickness -= recession;
    if (profile->ablator_thickness < 0.0) {
        profile->ablator_thickness = 0.0;
    }
    profile->ablated_mass += recession * params->density;

    for (node = 0; node < THERMAL_NODE_COUNT; ++node) {
        double updated_temperature = next_temperature[node];

        if (recession > 0.0) {
            double new_depth = (double)node * thermal_total_thickness(profile, params)
                / (double)(THERMAL_NODE_COUNT - 1);
            updated_temperature = thermal_sample_temperature(next_temperature,
                                                             old_total_thickness,
                                                             new_depth + recession);
        }

        if (updated_temperature < 0.0) {
            updated_temperature = 0.0;
        }
        shifted_temperature[node] = updated_temperature;
        profile->temperature[node] = shifted_temperature[node];
    }

    thermal_state->Ts = profile->temperature[0];
    thermal_state->T_back = profile->temperature[THERMAL_NODE_COUNT - 1];
    thermal_state->ablator_thickness = profile->ablator_thickness;
    thermal_state->ablated_mass = profile->ablated_mass;
}