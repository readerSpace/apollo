#ifndef OUTPUT_H
#define OUTPUT_H

#include <stdio.h>

#include "state.h"

FILE *open_output_file(const char *filename);
void write_header(FILE *fp);
OutputState build_output_state(const FlightState *flight, const ThermalState *thermal,
                               double rho, double mach, double drag, double lift,
                               double q_dyn, double cl, double cd, double ld,
                               double bank_angle, double g_load);
void write_state(FILE *fp, OutputState state);

#endif