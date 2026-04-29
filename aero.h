#ifndef AERO_H
#define AERO_H

typedef struct {
    double mach;
    double cl;
    double cd;
    double ld;
} AeroCoefficients;

AeroCoefficients aero_interpolate_coefficients(double mach);
double aero_dynamic_pressure(double rho, double velocity);

#endif