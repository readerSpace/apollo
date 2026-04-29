#ifndef CONFIG_H
#define CONFIG_H

#define DEFAULT_CONFIG_FILENAME "apollo_input.cfg"
#define OUTPUT_FILENAME_MAX 256

#define G0 9.80665
#define RE 6371000.0
#define RHO0 1.225
#define H_SCALE 7200.0
#define SIGMA 5.670374419e-8
#define PI 3.14159265358979323846

#define TIME_STEP 0.05
#define MAX_TIME 2000.0

#define INITIAL_ALTITUDE_FT 400000.0
#define INITIAL_VELOCITY_FTPS 36195.0
#define INITIAL_GAMMA_DEG -6.488
#define INITIAL_SURFACE_T 300.0

#define FEET_TO_METERS 0.3048
#define DEG_TO_RAD (PI / 180.0)
#define RAD_TO_DEG (180.0 / PI)

#define APOLLO_MASS 5500.0
#define APOLLO_CD 1.35
#define APOLLO_LD_RATIO 0.30
#define APOLLO_A 12.0
#define APOLLO_RN 3.9

#define SUTTON_GRAVES_K 1.83e-4
#define HEAT_CALIBRATION 0.30
#define SHOCK_LAYER_RAD_COEFF 3.0e-8
#define SHOCK_LAYER_RAD_RHO_EXP 1.0
#define SHOCK_LAYER_RAD_V_EXP 4.0
#define SHOCK_LAYER_RAD_MAX_RATIO 0.20
#define REFERENCE_SOUND_SPEED 305.0

#define SURFACE_EMISSIVITY 0.60
#define HEAT_ABSORPTIVITY 0.96
#define ABLATOR_THICKNESS0 0.06858
#define ABLATOR_CONDUCTIVITY 0.055
#define ABLATOR_DENSITY 496.6
#define ABLATOR_SPECIFIC_HEAT 1450.0
#define INSULATION_THICKNESS 0.018
#define INSULATION_CONDUCTIVITY 0.026
#define INSULATION_DENSITY 96.0
#define INSULATION_SPECIFIC_HEAT 1000.0
#define THERMAL_NODE_COUNT 31

#define ABLATION_ONSET_T 900.0
#define ABLATION_FULL_RATE_T 2300.0
#define ABLATION_EFFICIENCY 1.0
#define ABLATION_HEAT_OF_ABLATION 1.5e7
#define MIN_MASS_RATIO 0.80

#define GUIDANCE_PULLUP_START_ALT 70000.0
#define GUIDANCE_REENTRY_START_ALT 45000.0
#define GUIDANCE_FINAL_DESCENT_ALT 32000.0
#define GUIDANCE_ENTRY_GAMMA_TARGET_DEG -6.0
#define GUIDANCE_SKIP_GAMMA_TARGET_DEG 5.0
#define GUIDANCE_REENTRY_GAMMA_TARGET_DEG -7.0
#define GUIDANCE_FINAL_GAMMA_TARGET_DEG -14.0
#define GUIDANCE_BANK_DEADBAND_DEG 0.75
#define GUIDANCE_CAPTURE_ALT 85000.0
#define GUIDANCE_CAPTURE_Q_DYN 200.0
#define GUIDANCE_LIFT_UP_G_LOAD 5.0
#define GUIDANCE_TARGET_DOWNRANGE 2500000.0
#define GUIDANCE_RANGE_DEADBAND 50000.0

#define OUTPUT_FILENAME "apollo_heat.csv"

typedef struct {
    double mass;
    double Cd;
    double Cl;
    double A;
    double Rn;
} VehicleParams;

typedef struct {
    double epsilon;
    double alpha_abs;
    double thickness;
    double conductivity;
    double density;
    double specific_heat;
    double insulation_thickness;
    double insulation_conductivity;
    double insulation_density;
    double insulation_specific_heat;
} ThermalParams;

typedef struct {
    double g0;
    double re;
    double rho0;
    double h_scale;
    double sigma;
    double reference_sound_speed;
    double time_step;
    double max_time;
    double initial_altitude_ft;
    double initial_velocity_ftps;
    double initial_gamma_deg;
    double initial_surface_t;
    double vehicle_mass;
    double vehicle_cd;
    double vehicle_ld_ratio;
    double vehicle_area;
    double vehicle_rn;
    double sutton_graves_k;
    double heat_calibration;
    double shock_layer_rad_coeff;
    double shock_layer_rad_rho_exp;
    double shock_layer_rad_v_exp;
    double shock_layer_rad_max_ratio;
    double surface_emissivity;
    double heat_absorptivity;
    double tps_thickness;
    double tps_conductivity;
    double tps_density;
    double tps_specific_heat;
    double insulation_thickness;
    double insulation_conductivity;
    double insulation_density;
    double insulation_specific_heat;
    double ablation_onset_t;
    double ablation_full_rate_t;
    double ablation_efficiency;
    double ablation_heat_of_ablation;
    double min_mass_ratio;
    double guidance_pullup_start_alt;
    double guidance_reentry_start_alt;
    double guidance_final_descent_alt;
    double guidance_entry_gamma_target_deg;
    double guidance_skip_gamma_target_deg;
    double guidance_reentry_gamma_target_deg;
    double guidance_final_gamma_target_deg;
    double guidance_bank_deadband_deg;
    double guidance_capture_alt;
    double guidance_capture_q_dyn;
    double guidance_lift_up_g_load;
    double guidance_target_downrange;
    double guidance_range_deadband;
    char output_filename[OUTPUT_FILENAME_MAX];
} SimulationConfig;

extern SimulationConfig g_config;

void config_set_defaults(SimulationConfig *config);
int config_load_from_file(SimulationConfig *config, const char *filename);

#endif