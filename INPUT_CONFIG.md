# Input Configuration

The simulation now reads initial conditions and major model constants from `apollo_input.cfg` by default.

## Build

```powershell
gcc main.c aero.c config.c atmosphere.c heatflux.c dynamics.c guidance.c output.c thermal_1d.c -lm -o apollo_heat.exe
```

## Run

Use the default config file in the workspace root:

```powershell
.\apollo_heat.exe
```

Use a custom config file path:

```powershell
.\apollo_heat.exe my_case.cfg
```

## File format

- The file format is `key = value` grouped by `[section]`.
- Blank lines and lines starting with `#` or `;` are ignored.
- Unknown keys and invalid numeric values stop the program with an error.

## Supported sections

- `[simulation]`: `time_step`, `max_time`, `output_filename`
- `[environment]`: `g0`, `re`, `rho0`, `h_scale`, `sigma`, `reference_sound_speed`
- `[initial]`: `altitude_ft`, `velocity_ftps`, `gamma_deg`, `surface_temperature_k`
- `[vehicle]`: `mass_kg`, `cd`, `ld_ratio`, `area_m2`, `nose_radius_m`
- `[heating]`: `sutton_graves_k`, `heat_calibration`, `shock_layer_rad_coeff`, `shock_layer_rad_rho_exp`, `shock_layer_rad_v_exp`, `shock_layer_rad_max_ratio`, `surface_emissivity`, `heat_absorptivity`
- `[tps]`: `ablator_thickness_m`, `ablator_conductivity_w_m_k`, `ablator_density_kg_m3`, `ablator_specific_heat_j_kg_k`, `insulation_thickness_m`, `insulation_conductivity_w_m_k`, `insulation_density_kg_m3`, `insulation_specific_heat_j_kg_k`
- `[ablation]`: `onset_temperature_k`, `full_rate_temperature_k`, `efficiency`, `heat_of_ablation_j_kg`, `min_mass_ratio`
- `[guidance]`: `pullup_start_alt_m`, `reentry_start_alt_m`, `final_descent_alt_m`, `entry_gamma_target_deg`, `skip_gamma_target_deg`, `reentry_gamma_target_deg`, `final_gamma_target_deg`, `bank_deadband_deg`, `capture_alt_m`, `capture_q_dyn_pa`, `lift_up_g_load`, `target_downrange_m`, `range_deadband_m`

## Notes

- `THERMAL_NODE_COUNT` remains a compile-time constant in `config.h` because it defines fixed array sizes.
- `apollo_input.cfg` is a complete example you can copy and modify.
- Legacy `[tps]` keys `thickness_m`, `conductivity_w_m_k`, `density_kg_m3`, and `specific_heat_j_kg_k` are still accepted and map to the ablator layer for backward compatibility.
- Phase 2 weakens the default shock-layer radiation model to a lower-velocity-exponent form and keeps `q_rad_in` capped by `shock_layer_rad_max_ratio * q_conv`.
- Phase 3 adds a two-layer TPS model and tracks `ablator_thickness_m` plus cumulative `ablated_mass_kg_m2` in the output CSV.