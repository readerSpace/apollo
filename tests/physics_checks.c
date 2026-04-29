#include <stdio.h>

#include "config.h"
#include "atmosphere.h"
#include "heatflux.h"

static int expect_true(const char *name, int condition)
{
    if (!condition) {
        fprintf(stderr, "FAILED: %s\n", name);
        return 1;
    }

    return 0;
}

int main(void)
{
    double rho_sea_level;
    double rho_10km;
    double rho_50km;
    double q_conv_8000;
    double q_conv_9000;
    double q_ablating;
    int failures = 0;

    config_set_defaults(&g_config);

    rho_sea_level = atmosphere_density(0.0);
    rho_10km = atmosphere_density(10000.0);
    rho_50km = atmosphere_density(50000.0);
    failures += expect_true("density decreases with altitude",
                            rho_sea_level > rho_10km && rho_10km > rho_50km);

    q_conv_8000 = convective_heat_flux(1.0e-4, 8000.0, g_config.vehicle_rn);
    q_conv_9000 = convective_heat_flux(1.0e-4, 9000.0, g_config.vehicle_rn);
    failures += expect_true("convective heating increases with velocity",
                            q_conv_9000 > q_conv_8000);

    failures += expect_true("surface cooling stays non-negative",
                            reradiation_heat_flux(600.0, g_config.surface_emissivity) > 0.0);

    q_ablating = ablation_heat_flux(2.0e6, 1800.0);
    failures += expect_true("ablation sink activates above onset temperature",
                            q_ablating > 0.0 && ablation_mass_rate(q_ablating) > 0.0);

    if (failures != 0) {
        return 1;
    }

    return 0;
}