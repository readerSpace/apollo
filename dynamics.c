#include <math.h>

#include "dynamics.h"
#include "config.h"

double gravity(double r)
{
    double radius = r;

    if (radius < g_config.re) {
        radius = g_config.re;
    }

    return g_config.g0 * g_config.re * g_config.re / (radius * radius);
}

double drag_force(double rho, double V, double Cd, double A)
{
    if (rho <= 0.0 || V <= 0.0 || Cd <= 0.0 || A <= 0.0) {
        return 0.0;
    }

    return 0.5 * rho * V * V * Cd * A;
}

double lift_force(double rho, double V, double Cl, double A)
{
    if (rho <= 0.0 || V <= 0.0 || Cl <= 0.0 || A <= 0.0) {
        return 0.0;
    }

    return 0.5 * rho * V * V * Cl * A;
}

double velocity_derivative(double D, double mass, double g, double gamma)
{
    if (mass <= 0.0) {
        return 0.0;
    }

    return -(D / mass) - g * sin(gamma);
}

double radial_derivative(double V, double gamma)
{
    return V * sin(gamma);
}

double downrange_derivative(double V, double gamma, double r)
{
    if (r <= 0.0) {
        return 0.0;
    }

    return V * cos(gamma) / r;
}

double gamma_derivative(double L, double sigma, double mass, double V, double g,
                        double gamma, double r)
{
    if (mass <= 0.0 || V <= 1.0 || r <= 0.0) {
        return 0.0;
    }

    return (L * cos(sigma) / (mass * V)) + ((V / r) - (g / V)) * cos(gamma);
}

double mach_number(double V)
{
    if (V <= 0.0) {
        return 0.0;
    }

    return V / g_config.reference_sound_speed;
}

double compute_g_load(double D, double L, double mass)
{
    if (mass <= 0.0 || g_config.g0 <= 0.0) {
        return 0.0;
    }

    return sqrt(D * D + L * L) / (mass * g_config.g0);
}