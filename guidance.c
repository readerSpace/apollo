#include <math.h>

#include "config.h"
#include "guidance.h"

double guidance_target_gamma(double velocity, double altitude)
{
    (void)altitude;

    if (velocity > 10000.0) {
        return -3.8 * DEG_TO_RAD;
    }
    if (velocity > 8000.0) {
        return -0.5 * DEG_TO_RAD;
    }
    if (velocity > 5000.0) {
        return -2.0 * DEG_TO_RAD;
    }

    return -6.0 * DEG_TO_RAD;
}

double guidance_bank_angle(const FlightState *flight, double q_dyn, double g_load,
                           double previous_sigma)
{
    double dhdt = flight->V * sin(flight->gamma);
    double gamma_ref = guidance_target_gamma(flight->V, flight->h);

    (void)q_dyn;
    (void)previous_sigma;

    if (dhdt > 0.0) {
        return PI;
    }

    if (g_load > 7.0) {
        return 0.0;
    }

    if (flight->gamma > gamma_ref) {
        return PI;
    }

    return 0.0;
}