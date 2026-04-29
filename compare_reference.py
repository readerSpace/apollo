from __future__ import annotations

import argparse
import csv
from bisect import bisect_left
from dataclasses import dataclass
from pathlib import Path
from typing import Iterable


@dataclass
class ComparisonRecord:
    group: str
    metric: str
    reference_value: float
    simulation_value: float
    unit: str
    context: str
    source: str

    @property
    def absolute_error(self) -> float:
        return self.simulation_value - self.reference_value

    @property
    def relative_error_pct(self) -> float | None:
        if self.reference_value == 0.0:
            return None
        return (self.absolute_error / self.reference_value) * 100.0


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Compare Apollo reference_data against the current simulation output."
    )
    parser.add_argument(
        "--simulation",
        default="apollo_heat.csv",
        help="Simulation CSV path (default: apollo_heat.csv)",
    )
    parser.add_argument(
        "--reference",
        default="reference_data/apollo11_reference_data.csv",
        help="Reference CSV path (default: reference_data/apollo11_reference_data.csv)",
    )
    parser.add_argument(
        "--output-dir",
        default="comparison",
        help="Directory for generated comparison artifacts (default: comparison)",
    )
    return parser.parse_args()


def safe_float(value: str | None) -> float | None:
    if value is None:
        return None
    stripped = value.strip()
    if not stripped:
        return None
    try:
        return float(stripped)
    except ValueError:
        return None


def load_csv(path: Path) -> list[dict[str, str]]:
    with path.open("r", encoding="utf-8-sig", newline="") as handle:
        return list(csv.DictReader(handle))


def interpolate_simulation(sim_rows: list[dict[str, str]], time_s: float) -> dict[str, float]:
    time_series = [float(row["time_s"]) for row in sim_rows]
    position = bisect_left(time_series, time_s)

    if position <= 0:
        return {key: safe_float(value) or 0.0 for key, value in sim_rows[0].items()}
    if position >= len(sim_rows):
        return {key: safe_float(value) or 0.0 for key, value in sim_rows[-1].items()}

    lower = sim_rows[position - 1]
    upper = sim_rows[position]
    t0 = float(lower["time_s"])
    t1 = float(upper["time_s"])
    if t1 == t0:
        return {key: safe_float(value) or 0.0 for key, value in lower.items()}

    fraction = (time_s - t0) / (t1 - t0)
    result: dict[str, float] = {}
    for key in lower:
        v0 = safe_float(lower[key])
        v1 = safe_float(upper[key])
        if v0 is None or v1 is None:
            continue
        result[key] = v0 + fraction * (v1 - v0)
    return result


def select_row(rows: Iterable[dict[str, str]], **conditions: str) -> dict[str, str] | None:
    for row in rows:
        if all((row.get(field, "") or "") == value for field, value in conditions.items()):
            return row
    return None


def add_record(records: list[ComparisonRecord], group: str, metric: str,
               reference_value: float | None, simulation_value: float | None,
               unit: str, context: str, source: str) -> None:
    if reference_value is None or simulation_value is None:
        return
    records.append(
        ComparisonRecord(
            group=group,
            metric=metric,
            reference_value=reference_value,
            simulation_value=simulation_value,
            unit=unit,
            context=context,
            source=source,
        )
    )


def build_summary_records(reference_rows: list[dict[str, str]],
                          sim_rows: list[dict[str, str]]) -> list[ComparisonRecord]:
    records: list[ComparisonRecord] = []
    first_sim = {key: safe_float(value) for key, value in sim_rows[0].items()}
    last_sim = {key: safe_float(value) for key, value in sim_rows[-1].items()}
    peak_qconv = max(sim_rows, key=lambda row: float(row["q_conv_W_m2"]))
    peak_qconv_value = safe_float(peak_qconv["q_conv_W_m2"])

    apollo11_rows = [row for row in reference_rows if row.get("mission") == "Apollo 11"]
    entry_interface = select_row(
        apollo11_rows,
        dataset="Apollo 11 entry trajectory parameters",
        event_or_condition="Entry interface",
    )
    operational_summary = select_row(
        apollo11_rows,
        dataset="Operational lunar mission entry summary",
        event_or_condition="Operational lunar mission entry",
    )

    if entry_interface is not None:
        context = f"{entry_interface['dataset']} / {entry_interface['event_or_condition']}"
        source = f"{entry_interface['source_document']} {entry_interface['source_table_or_section']}"
        add_record(records, "entry_interface", "altitude_km",
                   safe_float(entry_interface.get("altitude_km")),
                   first_sim.get("altitude_km"), "km", context, source)
        add_record(records, "entry_interface", "velocity_m_s",
                   safe_float(entry_interface.get("velocity_inertial_m_s")),
                   first_sim.get("velocity_m_s"), "m/s", context, source)
        add_record(records, "entry_interface", "gamma_deg",
                   safe_float(entry_interface.get("flight_path_angle_deg")),
                   first_sim.get("gamma_deg"), "deg", context, source)

    if operational_summary is not None:
        context = f"{operational_summary['dataset']} / {operational_summary['event_or_condition']}"
        source = f"{operational_summary['source_document']} {operational_summary['source_table_or_section']}"
        add_record(records, "operational_summary", "velocity_relative_m_s",
                   safe_float(operational_summary.get("velocity_relative_m_s")),
                   first_sim.get("velocity_m_s"), "m/s", context, source)
        add_record(records, "operational_summary", "mach",
                   safe_float(operational_summary.get("mach")),
                   first_sim.get("mach"), "-", context, source)
        add_record(records, "operational_summary", "L_over_D",
                   safe_float(operational_summary.get("L_over_D")),
                   ((first_sim.get("lift_N") or 0.0) / (first_sim.get("drag_N") or 1.0)),
                   "-", context, source)
        add_record(records, "operational_summary", "reference_heating_rate_W_m2",
                   safe_float(operational_summary.get("reference_heating_rate_W_m2")),
                   peak_qconv_value, "W/m^2", context, source)
        add_record(records, "operational_summary", "range_km",
                   safe_float(operational_summary.get("range_km")),
                   last_sim.get("downrange_km"), "km", context, source)
        add_record(records, "operational_summary", "entry_time_s",
                   safe_float(operational_summary.get("entry_time_s")),
                   last_sim.get("time_s"), "s", context, source)

    return records


def build_time_series_records(reference_rows: list[dict[str, str]],
                              sim_rows: list[dict[str, str]]) -> tuple[list[ComparisonRecord], list[dict[str, float]]]:
    records: list[ComparisonRecord] = []
    plot_rows: list[dict[str, float]] = []

    for row in reference_rows:
        if row.get("mission") != "Apollo 11":
            continue
        time_from_entry = safe_float(row.get("time_from_entry_s"))
        if time_from_entry is None:
            continue

        sim_at_time = interpolate_simulation(sim_rows, time_from_entry)
        context = f"{row['dataset']} / {row['event_or_condition']}"
        source = f"{row['source_document']} {row['source_table_or_section']}"

        reference_altitude = safe_float(row.get("altitude_km"))
        reference_velocity = safe_float(row.get("velocity_relative_m_s"))
        if reference_velocity is None:
            reference_velocity = safe_float(row.get("velocity_inertial_m_s"))
        reference_gamma = safe_float(row.get("flight_path_angle_deg"))
        reference_mach = safe_float(row.get("mach"))
        reference_heating = safe_float(row.get("reference_heating_rate_W_m2"))

        add_record(records, "time_series", "altitude_km", reference_altitude,
                   sim_at_time.get("altitude_km"), "km", context, source)
        add_record(records, "time_series", "velocity_m_s", reference_velocity,
                   sim_at_time.get("velocity_m_s"), "m/s", context, source)
        add_record(records, "time_series", "gamma_deg", reference_gamma,
                   sim_at_time.get("gamma_deg"), "deg", context, source)
        add_record(records, "time_series", "mach", reference_mach,
                   sim_at_time.get("mach"), "-", context, source)
        add_record(records, "time_series", "reference_heating_rate_W_m2", reference_heating,
                   sim_at_time.get("q_conv_W_m2"), "W/m^2", context, source)

        if any(value is not None for value in [reference_altitude, reference_velocity, reference_gamma, reference_mach, reference_heating]):
            plot_rows.append(
                {
                    "time_s": time_from_entry,
                    "reference_altitude_km": reference_altitude or 0.0,
                    "simulation_altitude_km": sim_at_time.get("altitude_km", 0.0),
                    "reference_velocity_m_s": reference_velocity or 0.0,
                    "simulation_velocity_m_s": sim_at_time.get("velocity_m_s", 0.0),
                    "reference_gamma_deg": reference_gamma or 0.0,
                    "simulation_gamma_deg": sim_at_time.get("gamma_deg", 0.0),
                    "reference_heating_W_m2": reference_heating or 0.0,
                    "simulation_heating_W_m2": sim_at_time.get("q_conv_W_m2", 0.0),
                }
            )

    return records, plot_rows


def write_summary_csv(path: Path, records: list[ComparisonRecord]) -> None:
    with path.open("w", encoding="utf-8", newline="") as handle:
        writer = csv.writer(handle)
        writer.writerow(
            [
                "group",
                "metric",
                "reference_value",
                "simulation_value",
                "absolute_error",
                "relative_error_pct",
                "unit",
                "context",
                "source",
            ]
        )
        for record in records:
            writer.writerow(
                [
                    record.group,
                    record.metric,
                    f"{record.reference_value:.9g}",
                    f"{record.simulation_value:.9g}",
                    f"{record.absolute_error:.9g}",
                    "" if record.relative_error_pct is None else f"{record.relative_error_pct:.6g}",
                    record.unit,
                    record.context,
                    record.source,
                ]
            )


def write_time_series_csv(path: Path, plot_rows: list[dict[str, float]]) -> None:
    fieldnames = [
        "time_s",
        "reference_altitude_km",
        "simulation_altitude_km",
        "reference_velocity_m_s",
        "simulation_velocity_m_s",
        "reference_gamma_deg",
        "simulation_gamma_deg",
        "reference_heating_W_m2",
        "simulation_heating_W_m2",
    ]
    with path.open("w", encoding="utf-8", newline="") as handle:
        writer = csv.DictWriter(handle, fieldnames=fieldnames)
        writer.writeheader()
        for row in plot_rows:
            writer.writerow({key: f"{row[key]:.9g}" for key in fieldnames})


def write_markdown(path: Path, records: list[ComparisonRecord], time_series_rows: int) -> None:
    grouped: dict[str, list[ComparisonRecord]] = {}
    for record in records:
        grouped.setdefault(record.group, []).append(record)

    with path.open("w", encoding="utf-8") as handle:
        handle.write("# Apollo 11 Reference Comparison\n\n")
        handle.write("This report compares `apollo_heat.csv` against `reference_data/apollo11_reference_data.csv`.\n\n")
        handle.write(f"Time-aligned reference rows found: {time_series_rows}\n\n")
        for group in sorted(grouped):
            handle.write(f"## {group}\n\n")
            handle.write("| Metric | Reference | Simulation | Abs Error | Rel Error [%] | Context |\n")
            handle.write("| --- | ---: | ---: | ---: | ---: | --- |\n")
            for record in grouped[group]:
                rel = "-" if record.relative_error_pct is None else f"{record.relative_error_pct:.2f}"
                handle.write(
                    f"| {record.metric} [{record.unit}] | {record.reference_value:.6g} | "
                    f"{record.simulation_value:.6g} | {record.absolute_error:.6g} | {rel} | "
                    f"{record.context} |\n"
                )
            handle.write("\n")


def write_gnuplot_script(path: Path, has_time_series: bool) -> None:
    if has_time_series:
        content = """set datafile separator comma
set terminal windows size 1600,1200
set grid
set key left top
set tics out
set border linewidth 1.2

set multiplot layout 2,2 rowsfirst title \"Apollo 11 Reference vs Simulation\"

set xlabel \"Time [s]\"
set ylabel \"Altitude [km]\"
plot \"apollo_heat.csv\" using 1:2 with lines linewidth 2 lc rgb \"#1f78b4\" title \"Simulation altitude\", \\
     \"comparison/reference_time_series.csv\" using 1:2 with points pointtype 7 pointsize 1.5 lc rgb \"#d95f02\" title \"Reference altitude\"

set xlabel \"Time [s]\"
set ylabel \"Velocity [m/s]\"
plot \"apollo_heat.csv\" using 1:4 with lines linewidth 2 lc rgb \"#66a61e\" title \"Simulation velocity\", \\
     \"comparison/reference_time_series.csv\" using 1:4 with points pointtype 7 pointsize 1.5 lc rgb \"#d95f02\" title \"Reference velocity\"

set xlabel \"Time [s]\"
set ylabel \"Gamma [deg]\"
plot \"apollo_heat.csv\" using 1:5 with lines linewidth 2 lc rgb \"#1b9e77\" title \"Simulation gamma\", \\
     \"comparison/reference_time_series.csv\" using 1:6 with points pointtype 7 pointsize 1.5 lc rgb \"#d95f02\" title \"Reference gamma\"

set format y \"%.1te\"
set xlabel \"Time [s]\"
set ylabel \"Heating rate [W/m^2]\"
plot \"apollo_heat.csv\" using 1:10 with lines linewidth 2 lc rgb \"#7570b3\" title \"Simulation q_conv\", \\
     \"comparison/reference_time_series.csv\" using 1:8 with points pointtype 7 pointsize 1.5 lc rgb \"#d95f02\" title \"Reference heating\"

unset multiplot
"""
    else:
        content = """set datafile separator comma
set terminal windows size 1600,1200
set grid
set key left top
set tics out
set border linewidth 1.2
set label 1 \"No Apollo 11 time-aligned reference rows were found in reference_data/apollo11_reference_data.csv\" at screen 0.5,0.97 center

set multiplot layout 2,2 rowsfirst title \"Apollo 11 Reference vs Simulation\"

set xlabel \"Time [s]\"
set ylabel \"Altitude [km]\"
plot \"apollo_heat.csv\" using 1:2 with lines linewidth 2 lc rgb \"#1f78b4\" title \"Simulation altitude\"

set xlabel \"Time [s]\"
set ylabel \"Velocity [m/s]\"
plot \"apollo_heat.csv\" using 1:4 with lines linewidth 2 lc rgb \"#66a61e\" title \"Simulation velocity\"

set xlabel \"Time [s]\"
set ylabel \"Gamma [deg]\"
plot \"apollo_heat.csv\" using 1:5 with lines linewidth 2 lc rgb \"#1b9e77\" title \"Simulation gamma\"

set format y \"%.1te\"
set xlabel \"Time [s]\"
set ylabel \"Heating rate [W/m^2]\"
plot \"apollo_heat.csv\" using 1:10 with lines linewidth 2 lc rgb \"#7570b3\" title \"Simulation q_conv\"

unset multiplot
"""
    path.write_text(content, encoding="utf-8")


def main() -> None:
    args = parse_args()
    simulation_path = Path(args.simulation)
    reference_path = Path(args.reference)
    output_dir = Path(args.output_dir)
    output_dir.mkdir(parents=True, exist_ok=True)

    sim_rows = load_csv(simulation_path)
    reference_rows = load_csv(reference_path)

    summary_records = build_summary_records(reference_rows, sim_rows)
    time_series_records, plot_rows = build_time_series_records(reference_rows, sim_rows)
    all_records = summary_records + time_series_records

    write_summary_csv(output_dir / "reference_summary.csv", all_records)
    write_time_series_csv(output_dir / "reference_time_series.csv", plot_rows)
    write_markdown(output_dir / "reference_comparison.md", all_records, len(plot_rows))
    write_gnuplot_script(output_dir / "compare_reference.gp", bool(plot_rows))

    print(f"Wrote {output_dir / 'reference_summary.csv'}")
    print(f"Wrote {output_dir / 'reference_time_series.csv'}")
    print(f"Wrote {output_dir / 'reference_comparison.md'}")
    print(f"Wrote {output_dir / 'compare_reference.gp'}")


if __name__ == "__main__":
    main()