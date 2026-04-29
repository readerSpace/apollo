#ifndef HEATFLUX_H
#define HEATFLUX_H

double convective_heat_flux(double rho, double V, double Rn);
double shock_layer_radiation_flux(double rho, double V);
double reradiation_heat_flux(double Ts, double epsilon);
double ablation_heat_flux(double q_available, double Ts);
double ablation_mass_rate(double q_ablation);
double net_heat_flux(double qconv, double qrad_in, double q_rerad,
					 double q_ablation, double alpha_abs);

#endif