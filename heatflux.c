#include <math.h>

#include "heatflux.h"
#include "config.h"

double convective_heat_flux(double rho, double V, double Rn)
{
    if (rho <= 0.0 || V <= 0.0 || Rn <= 0.0) {
        return 0.0;
    }

    return g_config.heat_calibration * g_config.sutton_graves_k
        * sqrt(rho / Rn) * V * V * V;
}

double shock_layer_radiation_flux(double rho, double V)
{
    if (rho <= 0.0 || V <= 0.0 || g_config.shock_layer_rad_coeff <= 0.0) {
        return 0.0;
    }

    return g_config.shock_layer_rad_coeff * pow(rho, g_config.shock_layer_rad_rho_exp) *
           pow(V, g_config.shock_layer_rad_v_exp);
}

double reradiation_heat_flux(double Ts, double epsilon)
{
    if (Ts <= 0.0 || epsilon <= 0.0) {
        return 0.0;
    }

    return epsilon * g_config.sigma * pow(Ts, 4.0);
}

double ablation_heat_flux(double q_available, double Ts)
{
    double temperature_factor;

    if (q_available <= 0.0 || Ts <= g_config.ablation_onset_t) {
        return 0.0;
    }

    temperature_factor = (Ts - g_config.ablation_onset_t) /
                         (g_config.ablation_full_rate_t - g_config.ablation_onset_t);
    if (temperature_factor > 1.0) {
        temperature_factor = 1.0;
    }

    return g_config.ablation_efficiency * temperature_factor * q_available;
}

double ablation_mass_rate(double q_ablation)
{
    if (q_ablation <= 0.0 || g_config.ablation_heat_of_ablation <= 0.0) {
        return 0.0;
    }

    return q_ablation / g_config.ablation_heat_of_ablation;
}

double net_heat_flux(double qconv, double qrad_in, double q_rerad,
                     double q_ablation, double alpha_abs)
{
    if (alpha_abs < 0.0) {
        alpha_abs = 0.0;
    }

    return alpha_abs * qconv + qrad_in - q_rerad - q_ablation;
}