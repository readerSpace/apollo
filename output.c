#include <stdio.h>

#include "config.h"
#include "output.h"

FILE *open_output_file(const char *filename)
{
    return fopen(filename, "w");
}

void write_header(FILE *fp)
{
    fprintf(fp,
            "time_s,altitude_km,downrange_km,velocity_m_s,gamma_deg,rho,mach,"
            "drag_N,lift_N,q_conv_W_m2,q_rad_in_W_m2,q_rerad_W_m2,"
            "q_net_W_m2,surface_T_K,back_T_K,q_ablation_W_m2,mass_kg,"
            "q_dyn_Pa,CL,CD,LD,bank_angle_deg,g_load,"
            "ablator_thickness_m,ablated_mass_kg_m2\n");
}

OutputState build_output_state(const FlightState *flight, const ThermalState *thermal,
                               double rho, double mach, double drag, double lift,
                               double q_dyn, double cl, double cd, double ld,
                               double bank_angle, double g_load)
{
    OutputState output = {
        flight->t,
        flight->h / 1000.0,
        g_config.re * flight->theta / 1000.0,
        flight->V,
        flight->gamma * RAD_TO_DEG,
        rho,
        mach,
        drag,
        lift,
        thermal->q_conv,
        thermal->q_rad_in,
        thermal->q_rerad,
        thermal->q_ablation,
        thermal->q_net,
        thermal->Ts,
        thermal->T_back,
        flight->mass,
        q_dyn,
        cl,
        cd,
        ld,
        bank_angle * RAD_TO_DEG,
        g_load,
        thermal->ablator_thickness,
        thermal->ablated_mass
    };

    return output;
}

void write_state(FILE *fp, OutputState state)
{
    fprintf(fp,
            "%.6f,%.6f,%.6f,%.6f,%.6f,%.9e,%.6f,%.9e,%.9e,%.9e,%.9e,%.9e,%.9e,%.6f,%.6f,%.9e,%.6f,%.9e,%.6f,%.6f,%.6f,%.6f,%.6f,%.9e,%.9e\n",
            state.t,
            state.altitude_km,
            state.downrange_km,
            state.velocity_m_s,
            state.gamma_deg,
            state.rho,
            state.mach,
            state.drag_N,
            state.lift_N,
            state.q_conv,
            state.q_rad_in,
            state.q_rerad,
            state.q_net,
            state.surface_T,
            state.back_T,
            state.q_ablation,
            state.mass_kg,
            state.q_dyn,
            state.cl,
            state.cd,
            state.ld,
            state.bank_angle_deg,
            state.g_load,
            state.ablator_thickness_m,
            state.ablated_mass_kg_m2);
}