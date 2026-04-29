#include "aero.h"

typedef struct {
    double mach;
    double cl;
    double cd;
    double ld;
} AeroTableEntry;

static const AeroTableEntry APOLLO11_AERO_TABLE[] = {
    {0.4,  0.24465, 0.85300, 0.28682},
    {0.7,  0.26325, 0.98542, 0.26714},
    {0.9,  0.32074, 1.10652, 0.30110},
    {1.1,  0.49373, 1.16970, 0.42208},
    {1.2,  0.47853, 1.15600, 0.41395},
    {1.35, 0.56282, 1.27880, 0.44013},
    {1.65, 0.55002, 1.26570, 0.43455},
    {2.0,  0.53247, 1.27210, 0.41858},
    {2.4,  0.50740, 1.24120, 0.40881},
    {3.0,  0.47883, 1.21670, 0.39353},
    {4.0,  0.44147, 1.21480, 0.36340},
    {10.0, 0.42856, 1.22460, 0.34996},
    {30.0, 0.38773, 1.28910, 0.30076}
};

static double interpolate(double lower_x, double upper_x, double lower_y,
                          double upper_y, double x)
{
    double fraction;

    if (upper_x == lower_x) {
        return lower_y;
    }

    fraction = (x - lower_x) / (upper_x - lower_x);
    return lower_y + fraction * (upper_y - lower_y);
}

AeroCoefficients aero_interpolate_coefficients(double mach)
{
    int index;
    AeroCoefficients coefficients;

    if (mach <= APOLLO11_AERO_TABLE[0].mach) {
        coefficients.mach = APOLLO11_AERO_TABLE[0].mach;
        coefficients.cl = APOLLO11_AERO_TABLE[0].cl;
        coefficients.cd = APOLLO11_AERO_TABLE[0].cd;
        coefficients.ld = APOLLO11_AERO_TABLE[0].ld;
        return coefficients;
    }

    for (index = 1; index < (int)(sizeof(APOLLO11_AERO_TABLE) / sizeof(APOLLO11_AERO_TABLE[0])); ++index) {
        const AeroTableEntry *lower = &APOLLO11_AERO_TABLE[index - 1];
        const AeroTableEntry *upper = &APOLLO11_AERO_TABLE[index];

        if (mach <= upper->mach) {
            coefficients.mach = mach;
            coefficients.cl = interpolate(lower->mach, upper->mach, lower->cl, upper->cl, mach);
            coefficients.cd = interpolate(lower->mach, upper->mach, lower->cd, upper->cd, mach);
            coefficients.ld = interpolate(lower->mach, upper->mach, lower->ld, upper->ld, mach);
            return coefficients;
        }
    }

    coefficients.mach = APOLLO11_AERO_TABLE[
        (sizeof(APOLLO11_AERO_TABLE) / sizeof(APOLLO11_AERO_TABLE[0])) - 1
    ].mach;
    coefficients.cl = APOLLO11_AERO_TABLE[
        (sizeof(APOLLO11_AERO_TABLE) / sizeof(APOLLO11_AERO_TABLE[0])) - 1
    ].cl;
    coefficients.cd = APOLLO11_AERO_TABLE[
        (sizeof(APOLLO11_AERO_TABLE) / sizeof(APOLLO11_AERO_TABLE[0])) - 1
    ].cd;
    coefficients.ld = APOLLO11_AERO_TABLE[
        (sizeof(APOLLO11_AERO_TABLE) / sizeof(APOLLO11_AERO_TABLE[0])) - 1
    ].ld;
    return coefficients;
}

double aero_dynamic_pressure(double rho, double velocity)
{
    if (rho <= 0.0 || velocity <= 0.0) {
        return 0.0;
    }

    return 0.5 * rho * velocity * velocity;
}