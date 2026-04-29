from __future__ import annotations

import csv
import math
import os
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
DEFAULT_CONFIG = ROOT / "apollo_input.cfg"
WINDOWS_GCC_HINTS = (
    Path.home() / "mingw64" / "bin" / "gcc.exe",
    Path(os.environ.get("SystemDrive", "C:")) / "msys64" / "ucrt64" / "bin" / "gcc.exe",
    Path(os.environ.get("SystemDrive", "C:")) / "msys64" / "mingw64" / "bin" / "gcc.exe",
    Path(os.environ.get("SystemDrive", "C:")) / "mingw64" / "bin" / "gcc.exe",
)
SIMULATION_SOURCES = [
    "main.c",
    "aero.c",
    "config.c",
    "atmosphere.c",
    "heatflux.c",
    "dynamics.c",
    "guidance.c",
    "output.c",
    "thermal_1d.c",
]


def run_checked(command: list[str], cwd: Path = ROOT) -> subprocess.CompletedProcess[str]:
    completed = subprocess.run(
        command,
        cwd=cwd,
        capture_output=True,
        text=True,
        check=False,
    )
    if completed.returncode != 0:
        raise AssertionError(
            "Command failed:\n"
            f"cwd: {cwd}\n"
            f"command: {' '.join(command)}\n"
            f"stdout:\n{completed.stdout}\n"
            f"stderr:\n{completed.stderr}"
        )
    return completed


def resolve_compiler(candidate: str | None) -> str | None:
    if not candidate:
        return None

    path_candidate = Path(candidate).expanduser()
    if path_candidate.is_file():
        return str(path_candidate)

    resolved = shutil.which(candidate)
    if resolved is not None:
        return resolved

    return None


def find_gcc() -> str:
    for env_name in ("CC", "GCC"):
        resolved = resolve_compiler(os.environ.get(env_name))
        if resolved is not None:
            return resolved

    for executable_name in ("gcc", "cc"):
        resolved = shutil.which(executable_name)
        if resolved is not None:
            return resolved

    msystem_prefix = os.environ.get("MSYSTEM_PREFIX")
    resolved = resolve_compiler(
        str(Path(msystem_prefix) / "bin" / "gcc.exe") if msystem_prefix else None
    )
    if resolved is not None:
        return resolved

    for candidate in WINDOWS_GCC_HINTS:
        if candidate.is_file():
            return str(candidate)

    raise AssertionError(
        "gcc was not found. Set CC/GCC, add gcc to PATH, or install it in a common MinGW/MSYS2 location."
    )


def load_numeric_csv(path: Path) -> list[dict[str, float]]:
    with path.open("r", encoding="utf-8", newline="") as handle:
        reader = csv.DictReader(handle)
        return [
            {key: float(value) for key, value in row.items()}
            for row in reader
        ]


def write_config(base_path: Path, output_path: Path, overrides: dict[str, str]) -> None:
    current_section = ""
    remaining = dict(overrides)
    rendered_lines: list[str] = []

    for raw_line in base_path.read_text(encoding="utf-8").splitlines():
        stripped = raw_line.strip()

        if stripped.startswith("[") and stripped.endswith("]"):
            current_section = stripped[1:-1].strip()
            rendered_lines.append(raw_line)
            continue

        if not stripped or stripped.startswith("#") or stripped.startswith(";") or "=" not in raw_line:
            rendered_lines.append(raw_line)
            continue

        key, _, _ = raw_line.partition("=")
        key_name = key.strip()
        full_key = f"{current_section}.{key_name}" if current_section else key_name
        if full_key in remaining:
            rendered_lines.append(f"{key_name} = {remaining.pop(full_key)}")
        else:
            rendered_lines.append(raw_line)

    if remaining:
        missing = ", ".join(sorted(remaining))
        raise AssertionError(f"Unknown config override keys: {missing}")

    output_path.write_text("\n".join(rendered_lines) + "\n", encoding="utf-8")


class ValidationTests(unittest.TestCase):
    """Regression tests derived from the design document validation items.

    The original monotonic-altitude check is intentionally excluded because the
    current guided entry model includes a skip phase by design.
    """

    @classmethod
    def setUpClass(cls) -> None:
        cls._build_dir = tempfile.TemporaryDirectory()
        cls.build_dir = Path(cls._build_dir.name)
        cls.gcc = find_gcc()
        cls.simulation_exe = cls.build_dir / "apollo_heat_test.exe"
        cls.physics_exe = cls.build_dir / "physics_checks.exe"

        run_checked(
            [
                cls.gcc,
                *SIMULATION_SOURCES,
                "-lm",
                "-o",
                str(cls.simulation_exe),
            ]
        )
        run_checked(
            [
                cls.gcc,
                "-I.",
                "tests/physics_checks.c",
                "config.c",
                "atmosphere.c",
                "heatflux.c",
                "-lm",
                "-o",
                str(cls.physics_exe),
            ]
        )

    @classmethod
    def tearDownClass(cls) -> None:
        cls._build_dir.cleanup()

    @classmethod
    def run_simulation(cls, overrides: dict[str, str] | None = None) -> list[dict[str, float]]:
        with tempfile.TemporaryDirectory() as temp_dir_name:
            temp_dir = Path(temp_dir_name)
            output_path = temp_dir / "simulation.csv"
            config_path = temp_dir / "simulation.cfg"
            merged_overrides = dict(overrides or {})
            merged_overrides["simulation.output_filename"] = f'"{output_path.as_posix()}"'
            write_config(DEFAULT_CONFIG, config_path, merged_overrides)
            run_checked([str(cls.simulation_exe), str(config_path)])
            return load_numeric_csv(output_path)

    def summary_metrics(self, rows: list[dict[str, float]]) -> dict[str, float]:
        return {
            "peak_q_conv": max(row["q_conv_W_m2"] for row in rows),
            "peak_surface_t": max(row["surface_T_K"] for row in rows),
            "final_mass": rows[-1]["mass_kg"],
        }

    def assert_all_finite(self, rows: list[dict[str, float]]) -> None:
        for row_index, row in enumerate(rows):
            for key, value in row.items():
                self.assertTrue(math.isfinite(value), f"{key} at row {row_index} is not finite")

    def test_module_level_physics_checks(self) -> None:
        run_checked([str(self.physics_exe)])

    def test_output_contains_only_finite_values(self) -> None:
        rows = self.run_simulation()
        self.assertGreater(len(rows), 10)
        self.assert_all_finite(rows)

    def test_density_increases_when_altitude_drops(self) -> None:
        rows = self.run_simulation()
        altitude_density_pairs = sorted((row["altitude_km"], row["rho"]) for row in rows)

        for (altitude_a, rho_a), (altitude_b, rho_b) in zip(altitude_density_pairs, altitude_density_pairs[1:]):
            if math.isclose(altitude_a, altitude_b, rel_tol=0.0, abs_tol=1.0e-9):
                continue
            self.assertLessEqual(
                rho_b,
                rho_a + 1.0e-12,
                "Density should not increase as altitude rises",
            )

    def test_peak_heat_flux_occurs_in_mid_high_altitudes(self) -> None:
        rows = self.run_simulation()
        peak_row = max(rows, key=lambda row: row["q_conv_W_m2"])

        self.assertGreaterEqual(peak_row["altitude_km"], 20.0)
        self.assertLessEqual(peak_row["altitude_km"], 90.0)

    def test_surface_temperature_and_velocity_remain_physical(self) -> None:
        rows = self.run_simulation()

        for row in rows:
            self.assertGreaterEqual(row["surface_T_K"], 0.0)
            self.assertGreaterEqual(row["back_T_K"], 0.0)
            self.assertGreaterEqual(row["velocity_m_s"], 0.0)

    def test_phase1_outputs_are_physical(self) -> None:
        rows = self.run_simulation()

        for row in rows:
            self.assertGreaterEqual(row["q_dyn_Pa"], 0.0)
            self.assertGreater(row["CL"], 0.0)
            self.assertGreater(row["CD"], 0.0)
            self.assertGreater(row["LD"], 0.0)
            self.assertGreaterEqual(row["bank_angle_deg"], 0.0)
            self.assertLessEqual(row["bank_angle_deg"], 180.0)
            self.assertGreaterEqual(row["g_load"], 0.0)

    def test_phase2_radiation_terms_are_separated_and_limited(self) -> None:
        rows = self.run_simulation()

        for row in rows:
            self.assertGreaterEqual(row["q_rad_in_W_m2"], 0.0)
            self.assertGreaterEqual(row["q_rerad_W_m2"], 0.0)
            self.assertLessEqual(
                row["q_rad_in_W_m2"],
                row["q_conv_W_m2"] * 0.20 + 1.0e-3,
            )

    def test_phase3_tps_recedes_and_backface_lags(self) -> None:
        rows = self.run_simulation()
        initial_thickness = rows[0]["ablator_thickness_m"]
        initial_back_temperature = rows[0]["back_T_K"]
        previous_thickness = initial_thickness
        previous_ablated_mass = rows[0]["ablated_mass_kg_m2"]
        peak_surface_time = max(rows, key=lambda row: row["surface_T_K"])["time_s"]
        peak_back_temperature = max(row["back_T_K"] for row in rows)
        peak_back_time = max(rows, key=lambda row: row["back_T_K"])["time_s"]

        self.assertGreater(initial_thickness, 0.0)
        self.assertGreater(rows[-1]["ablated_mass_kg_m2"], 0.0)
        self.assertLess(rows[-1]["ablator_thickness_m"], initial_thickness)
        if peak_back_temperature > initial_back_temperature + 1.0:
            self.assertGreaterEqual(peak_back_time, peak_surface_time)
        else:
            self.assertGreaterEqual(rows[-1]["back_T_K"], initial_back_temperature - 1.0e-9)

        for row in rows:
            self.assertGreaterEqual(row["ablator_thickness_m"], 0.0)
            self.assertLessEqual(row["ablator_thickness_m"], initial_thickness + 1.0e-9)
            self.assertGreaterEqual(row["ablated_mass_kg_m2"], previous_ablated_mass - 1.0e-9)
            self.assertLessEqual(row["ablator_thickness_m"], previous_thickness + 1.0e-9)
            previous_thickness = row["ablator_thickness_m"]
            previous_ablated_mass = row["ablated_mass_kg_m2"]

    def test_termination_condition_is_reached(self) -> None:
        rows = self.run_simulation()
        final_row = rows[-1]

        self.assertTrue(
            final_row["altitude_km"] <= 0.0
            or final_row["time_s"] >= 2000.0
            or final_row["velocity_m_s"] <= 0.0,
            "Simulation ended without hitting a configured stop condition",
        )

    def test_half_timestep_preserves_summary_metrics(self) -> None:
        baseline_rows = self.run_simulation()
        refined_rows = self.run_simulation({"simulation.time_step": "0.025"})
        baseline = self.summary_metrics(baseline_rows)
        refined = self.summary_metrics(refined_rows)

        self.assertLess(
            abs(refined["peak_q_conv"] - baseline["peak_q_conv"]) / baseline["peak_q_conv"],
            0.10,
        )
        self.assertLess(
            abs(refined["peak_surface_t"] - baseline["peak_surface_t"]) / baseline["peak_surface_t"],
            0.10,
        )
        self.assertLess(
            abs(refined["final_mass"] - baseline["final_mass"]) / baseline["final_mass"],
            0.01,
        )


if __name__ == "__main__":
    unittest.main()