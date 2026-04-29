# Reference Comparison

This workspace already includes Apollo 11 reference data at `reference_data/apollo11_reference_data.csv`.
Use the comparison script below to generate machine-readable and human-readable comparisons against `apollo_heat.csv`.

## Generated files

- `comparison/reference_summary.csv`
- `comparison/reference_time_series.csv`
- `comparison/reference_comparison.md`
- `comparison/compare_reference.gp`

## Run steps

1. Rebuild and rerun the simulation.

```powershell
gcc main.c aero.c config.c atmosphere.c heatflux.c dynamics.c guidance.c output.c thermal_1d.c -lm -o apollo_heat.exe
.\apollo_heat.exe apollo_input.cfg
```

2. Generate the comparison artifacts.

```powershell
.\.venv\Scripts\python.exe compare_reference.py --simulation apollo_heat.csv
```

3. Read the summary report.

```powershell
Get-Content comparison/reference_comparison.md
```

4. Open the comparison plots.

```powershell
gnuplot -persist comparison/compare_reference.gp
```

## Comparison method

- `Entry interface` rows are compared against the first simulation row.
- `Operational lunar mission entry summary` rows are compared against simulation summary values such as peak convective heating, total downrange, and total entry time.
- Reference rows with `time_from_entry_s` are linearly aligned against the simulation time history and emitted into `comparison/reference_time_series.csv`.

## Notes

- The current reference file is sparse in Apollo 11 time-tagged heating points, so the strongest comparison is the event and summary comparison in `comparison/reference_summary.csv` and `comparison/reference_comparison.md`.
- If you add more Apollo 11 time-tagged rows to `reference_data/apollo11_reference_data.csv`, the same script will automatically include them in the time-aligned plots.
- If you change `output_filename` in `apollo_input.cfg`, pass the same path via `--simulation` when running `compare_reference.py`.