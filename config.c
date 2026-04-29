#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"

SimulationConfig g_config;

static char *trim_left(char *text)
{
    while (*text != '\0' && isspace((unsigned char)*text)) {
        ++text;
    }

    return text;
}

static void trim_right(char *text)
{
    size_t length = strlen(text);

    while (length > 0 && isspace((unsigned char)text[length - 1])) {
        text[length - 1] = '\0';
        --length;
    }
}

static char *trim(char *text)
{
    char *start = trim_left(text);

    trim_right(start);
    return start;
}

static void strip_optional_quotes(char *text)
{
    size_t length = strlen(text);

    if (length >= 2 && ((text[0] == '"' && text[length - 1] == '"')
        || (text[0] == '\'' && text[length - 1] == '\''))) {
        memmove(text, text + 1, length - 2);
        text[length - 2] = '\0';
    }
}

static int parse_double(const char *value, double *target, const char *key)
{
    char *end = NULL;
    double parsed_value;

    errno = 0;
    parsed_value = strtod(value, &end);
    if (errno != 0 || end == value) {
        fprintf(stderr, "Invalid numeric value for %s: %s\n", key, value);
        return -1;
    }

    end = trim_left(end);
    if (*end != '\0') {
        fprintf(stderr, "Unexpected trailing text for %s: %s\n", key, value);
        return -1;
    }

    *target = parsed_value;
    return 0;
}

static int parse_string(const char *value, char *target, size_t target_size, const char *key)
{
    if (snprintf(target, target_size, "%s", value) >= (int)target_size) {
        fprintf(stderr, "String value too long for %s: %s\n", key, value);
        return -1;
    }

    return 0;
}

static int set_config_value(SimulationConfig *config, const char *section,
                            const char *key, const char *value)
{
    char full_key[128];

    if (section[0] != '\0') {
        snprintf(full_key, sizeof(full_key), "%s.%s", section, key);
    } else {
        snprintf(full_key, sizeof(full_key), "%s", key);
    }

#define MATCH_DOUBLE(NAME, FIELD) \
    if (strcmp(full_key, (NAME)) == 0) { \
        return parse_double(value, &(FIELD), full_key); \
    }

#define MATCH_STRING(NAME, FIELD) \
    if (strcmp(full_key, (NAME)) == 0) { \
        return parse_string(value, (FIELD), sizeof(FIELD), full_key); \
    }

    MATCH_DOUBLE("simulation.time_step", config->time_step);
    MATCH_DOUBLE("simulation.max_time", config->max_time);
    MATCH_STRING("simulation.output_filename", config->output_filename);

    MATCH_DOUBLE("environment.g0", config->g0);
    MATCH_DOUBLE("environment.re", config->re);
    MATCH_DOUBLE("environment.rho0", config->rho0);
    MATCH_DOUBLE("environment.h_scale", config->h_scale);
    MATCH_DOUBLE("environment.sigma", config->sigma);
    MATCH_DOUBLE("environment.reference_sound_speed", config->reference_sound_speed);

    MATCH_DOUBLE("initial.altitude_ft", config->initial_altitude_ft);
    MATCH_DOUBLE("initial.velocity_ftps", config->initial_velocity_ftps);
    MATCH_DOUBLE("initial.gamma_deg", config->initial_gamma_deg);
    MATCH_DOUBLE("initial.surface_temperature_k", config->initial_surface_t);

    MATCH_DOUBLE("vehicle.mass_kg", config->vehicle_mass);
    MATCH_DOUBLE("vehicle.cd", config->vehicle_cd);
    MATCH_DOUBLE("vehicle.ld_ratio", config->vehicle_ld_ratio);
    MATCH_DOUBLE("vehicle.area_m2", config->vehicle_area);
    MATCH_DOUBLE("vehicle.nose_radius_m", config->vehicle_rn);

    MATCH_DOUBLE("heating.sutton_graves_k", config->sutton_graves_k);
    MATCH_DOUBLE("heating.heat_calibration", config->heat_calibration);
    MATCH_DOUBLE("heating.shock_layer_rad_coeff", config->shock_layer_rad_coeff);
    MATCH_DOUBLE("heating.shock_layer_rad_rho_exp", config->shock_layer_rad_rho_exp);
    MATCH_DOUBLE("heating.shock_layer_rad_v_exp", config->shock_layer_rad_v_exp);
    MATCH_DOUBLE("heating.shock_layer_rad_max_ratio", config->shock_layer_rad_max_ratio);
    MATCH_DOUBLE("heating.surface_emissivity", config->surface_emissivity);
    MATCH_DOUBLE("heating.heat_absorptivity", config->heat_absorptivity);

    MATCH_DOUBLE("tps.thickness_m", config->tps_thickness);
    MATCH_DOUBLE("tps.conductivity_w_m_k", config->tps_conductivity);
    MATCH_DOUBLE("tps.density_kg_m3", config->tps_density);
    MATCH_DOUBLE("tps.specific_heat_j_kg_k", config->tps_specific_heat);
    MATCH_DOUBLE("tps.ablator_thickness_m", config->tps_thickness);
    MATCH_DOUBLE("tps.ablator_conductivity_w_m_k", config->tps_conductivity);
    MATCH_DOUBLE("tps.ablator_density_kg_m3", config->tps_density);
    MATCH_DOUBLE("tps.ablator_specific_heat_j_kg_k", config->tps_specific_heat);
    MATCH_DOUBLE("tps.insulation_thickness_m", config->insulation_thickness);
    MATCH_DOUBLE("tps.insulation_conductivity_w_m_k", config->insulation_conductivity);
    MATCH_DOUBLE("tps.insulation_density_kg_m3", config->insulation_density);
    MATCH_DOUBLE("tps.insulation_specific_heat_j_kg_k", config->insulation_specific_heat);

    MATCH_DOUBLE("ablation.onset_temperature_k", config->ablation_onset_t);
    MATCH_DOUBLE("ablation.full_rate_temperature_k", config->ablation_full_rate_t);
    MATCH_DOUBLE("ablation.efficiency", config->ablation_efficiency);
    MATCH_DOUBLE("ablation.heat_of_ablation_j_kg", config->ablation_heat_of_ablation);
    MATCH_DOUBLE("ablation.min_mass_ratio", config->min_mass_ratio);

    MATCH_DOUBLE("guidance.pullup_start_alt_m", config->guidance_pullup_start_alt);
    MATCH_DOUBLE("guidance.reentry_start_alt_m", config->guidance_reentry_start_alt);
    MATCH_DOUBLE("guidance.final_descent_alt_m", config->guidance_final_descent_alt);
    MATCH_DOUBLE("guidance.entry_gamma_target_deg", config->guidance_entry_gamma_target_deg);
    MATCH_DOUBLE("guidance.skip_gamma_target_deg", config->guidance_skip_gamma_target_deg);
    MATCH_DOUBLE("guidance.reentry_gamma_target_deg", config->guidance_reentry_gamma_target_deg);
    MATCH_DOUBLE("guidance.final_gamma_target_deg", config->guidance_final_gamma_target_deg);
    MATCH_DOUBLE("guidance.bank_deadband_deg", config->guidance_bank_deadband_deg);
    MATCH_DOUBLE("guidance.capture_alt_m", config->guidance_capture_alt);
    MATCH_DOUBLE("guidance.capture_q_dyn_pa", config->guidance_capture_q_dyn);
    MATCH_DOUBLE("guidance.lift_up_g_load", config->guidance_lift_up_g_load);
    MATCH_DOUBLE("guidance.target_downrange_m", config->guidance_target_downrange);
    MATCH_DOUBLE("guidance.range_deadband_m", config->guidance_range_deadband);

#undef MATCH_DOUBLE
#undef MATCH_STRING

    fprintf(stderr, "Unknown config key: %s\n", full_key);
    return -1;
}

static int validate_config(const SimulationConfig *config)
{
    if (config->time_step <= 0.0 || config->max_time <= 0.0) {
        fprintf(stderr, "Simulation time_step and max_time must be positive.\n");
        return -1;
    }
    if (config->g0 <= 0.0 || config->re <= 0.0 || config->rho0 < 0.0 || config->h_scale <= 0.0
        || config->sigma <= 0.0 || config->reference_sound_speed <= 0.0) {
        fprintf(stderr, "Environment constants must be physically valid.\n");
        return -1;
    }
    if (config->vehicle_mass <= 0.0 || config->vehicle_cd <= 0.0 || config->vehicle_area <= 0.0
        || config->vehicle_rn <= 0.0) {
        fprintf(stderr, "Vehicle parameters must be positive.\n");
        return -1;
    }
    if (config->tps_thickness <= 0.0 || config->tps_conductivity <= 0.0
        || config->tps_density <= 0.0 || config->tps_specific_heat <= 0.0
        || config->insulation_thickness <= 0.0 || config->insulation_conductivity <= 0.0
        || config->insulation_density <= 0.0 || config->insulation_specific_heat <= 0.0) {
        fprintf(stderr, "TPS properties must be positive.\n");
        return -1;
    }
    if (config->ablation_full_rate_t <= config->ablation_onset_t
        || config->ablation_heat_of_ablation <= 0.0 || config->min_mass_ratio <= 0.0
        || config->min_mass_ratio > 1.0) {
        fprintf(stderr, "Ablation configuration is invalid.\n");
        return -1;
    }
    if (config->shock_layer_rad_max_ratio < 0.0) {
        fprintf(stderr, "Shock-layer radiation max ratio must be non-negative.\n");
        return -1;
    }
    if (config->guidance_capture_alt <= 0.0 || config->guidance_capture_q_dyn < 0.0
        || config->guidance_lift_up_g_load < 0.0 || config->guidance_target_downrange <= 0.0
        || config->guidance_range_deadband < 0.0) {
        fprintf(stderr, "Guidance configuration is invalid.\n");
        return -1;
    }
    if (config->output_filename[0] == '\0') {
        fprintf(stderr, "Output filename must not be empty.\n");
        return -1;
    }

    return 0;
}

void config_set_defaults(SimulationConfig *config)
{
    config->g0 = G0;
    config->re = RE;
    config->rho0 = RHO0;
    config->h_scale = H_SCALE;
    config->sigma = SIGMA;
    config->reference_sound_speed = REFERENCE_SOUND_SPEED;
    config->time_step = TIME_STEP;
    config->max_time = MAX_TIME;
    config->initial_altitude_ft = INITIAL_ALTITUDE_FT;
    config->initial_velocity_ftps = INITIAL_VELOCITY_FTPS;
    config->initial_gamma_deg = INITIAL_GAMMA_DEG;
    config->initial_surface_t = INITIAL_SURFACE_T;
    config->vehicle_mass = APOLLO_MASS;
    config->vehicle_cd = APOLLO_CD;
    config->vehicle_ld_ratio = APOLLO_LD_RATIO;
    config->vehicle_area = APOLLO_A;
    config->vehicle_rn = APOLLO_RN;
    config->sutton_graves_k = SUTTON_GRAVES_K;
    config->heat_calibration = HEAT_CALIBRATION;
    config->shock_layer_rad_coeff = SHOCK_LAYER_RAD_COEFF;
    config->shock_layer_rad_rho_exp = SHOCK_LAYER_RAD_RHO_EXP;
    config->shock_layer_rad_v_exp = SHOCK_LAYER_RAD_V_EXP;
    config->shock_layer_rad_max_ratio = SHOCK_LAYER_RAD_MAX_RATIO;
    config->surface_emissivity = SURFACE_EMISSIVITY;
    config->heat_absorptivity = HEAT_ABSORPTIVITY;
    config->tps_thickness = ABLATOR_THICKNESS0;
    config->tps_conductivity = ABLATOR_CONDUCTIVITY;
    config->tps_density = ABLATOR_DENSITY;
    config->tps_specific_heat = ABLATOR_SPECIFIC_HEAT;
    config->insulation_thickness = INSULATION_THICKNESS;
    config->insulation_conductivity = INSULATION_CONDUCTIVITY;
    config->insulation_density = INSULATION_DENSITY;
    config->insulation_specific_heat = INSULATION_SPECIFIC_HEAT;
    config->ablation_onset_t = ABLATION_ONSET_T;
    config->ablation_full_rate_t = ABLATION_FULL_RATE_T;
    config->ablation_efficiency = ABLATION_EFFICIENCY;
    config->ablation_heat_of_ablation = ABLATION_HEAT_OF_ABLATION;
    config->min_mass_ratio = MIN_MASS_RATIO;
    config->guidance_pullup_start_alt = GUIDANCE_PULLUP_START_ALT;
    config->guidance_reentry_start_alt = GUIDANCE_REENTRY_START_ALT;
    config->guidance_final_descent_alt = GUIDANCE_FINAL_DESCENT_ALT;
    config->guidance_entry_gamma_target_deg = GUIDANCE_ENTRY_GAMMA_TARGET_DEG;
    config->guidance_skip_gamma_target_deg = GUIDANCE_SKIP_GAMMA_TARGET_DEG;
    config->guidance_reentry_gamma_target_deg = GUIDANCE_REENTRY_GAMMA_TARGET_DEG;
    config->guidance_final_gamma_target_deg = GUIDANCE_FINAL_GAMMA_TARGET_DEG;
    config->guidance_bank_deadband_deg = GUIDANCE_BANK_DEADBAND_DEG;
    config->guidance_capture_alt = GUIDANCE_CAPTURE_ALT;
    config->guidance_capture_q_dyn = GUIDANCE_CAPTURE_Q_DYN;
    config->guidance_lift_up_g_load = GUIDANCE_LIFT_UP_G_LOAD;
    config->guidance_target_downrange = GUIDANCE_TARGET_DOWNRANGE;
    config->guidance_range_deadband = GUIDANCE_RANGE_DEADBAND;
    snprintf(config->output_filename, sizeof(config->output_filename), "%s", OUTPUT_FILENAME);
}

int config_load_from_file(SimulationConfig *config, const char *filename)
{
    FILE *input = fopen(filename, "r");
    char line[512];
    char section[64] = "";
    int line_number = 0;

    if (input == NULL) {
        perror(filename);
        return -1;
    }

    while (fgets(line, sizeof(line), input) != NULL) {
        char *text;
        char *equals;
        char *key;
        char *value;

        ++line_number;
        text = trim(line);
        if (*text == '\0' || *text == '#' || *text == ';') {
            continue;
        }

        if (*text == '[') {
            char *end = strchr(text, ']');
            if (end == NULL) {
                fprintf(stderr, "%s:%d: missing closing ]\n", filename, line_number);
                fclose(input);
                return -1;
            }

            *end = '\0';
            snprintf(section, sizeof(section), "%s", trim(text + 1));
            continue;
        }

        equals = strchr(text, '=');
        if (equals == NULL) {
            fprintf(stderr, "%s:%d: expected key = value\n", filename, line_number);
            fclose(input);
            return -1;
        }

        *equals = '\0';
        key = trim(text);
        value = trim(equals + 1);
        strip_optional_quotes(value);
        if (set_config_value(config, section, key, value) != 0) {
            fprintf(stderr, "%s:%d: invalid config entry for %s\n", filename, line_number, key);
            fclose(input);
            return -1;
        }
    }

    fclose(input);
    return validate_config(config);
}