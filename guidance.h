#ifndef GUIDANCE_H
#define GUIDANCE_H

#include "state.h"

double guidance_target_gamma(double velocity, double altitude);
double guidance_bank_angle(const FlightState *flight, double q_dyn, double g_load,
						   double previous_sigma);

#endif