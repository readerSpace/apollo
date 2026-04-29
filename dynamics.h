#ifndef DYNAMICS_H
#define DYNAMICS_H

double gravity(double r);
double drag_force(double rho, double V, double Cd, double A);
double lift_force(double rho, double V, double Cl, double A);
double velocity_derivative(double D, double mass, double g, double gamma);
double radial_derivative(double V, double gamma);
double downrange_derivative(double V, double gamma, double r);
double gamma_derivative(double L, double sigma, double mass, double V, double g,
						double gamma, double r);
double mach_number(double V);
double compute_g_load(double D, double L, double mass);

#endif