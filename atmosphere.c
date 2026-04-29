#include <math.h>

#include "atmosphere.h"
#include "config.h"

double atmosphere_density(double h)
{
    double altitude = h;

    if (altitude < 0.0) {
        altitude = 0.0;
    }

    return g_config.rho0 * exp(-altitude / g_config.h_scale);
}