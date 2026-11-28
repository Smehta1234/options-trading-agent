"""Foundation tests: package boundaries, imports and version consistency."""

import subprocess
from pathlib import Path

import intel
import learning
import research

ROOT = Path(__file__).resolve().parents[2]


def test_packages_import() -> None:
    assert intel.__version__ == "0.1.0"
    assert research.__version__ == "0.1.0"
    assert learning.__version__ == "0.1.0"


def test_package_docstrings_declare_boundaries() -> None:
    # Each package documents its architectural role (see docs/ARCHITECTURE.md).
    assert intel.__doc__ is not None and "Advisory only" in intel.__doc__
    assert research.__doc__ is not None and "Offline only" in research.__doc__
    assert learning.__doc__ is not None and "No online learning" in learning.__doc__


def test_python_and_cpp_versions_stay_in_sync() -> None:
    """Python package version must match the C++ engine version (single release line)."""
    header = ROOT / "engine" / "core" / "include" / "engine_core" / "version.hpp"
    text = header.read_text()
    assert "kVersionMajor = 0" in text
    assert "kVersionMinor = 1" in text
    assert "kVersionPatch = 0" in text
    assert intel.__version__ == "0.1.0"


def test_engine_app_smoke_if_built() -> None:
    """Smoke the C++ demo binary when a local build exists (skipped otherwise)."""
    binary = ROOT / "build" / "release" / "engine" / "engine_app"
    if not binary.exists():
        __import__("pytest").skip("engine_app not built; run cmake presets first")
    result = subprocess.run(  # noqa: S603 - fixed binary path, no user input
        [str(binary)],
        capture_output=True,
        text=True,
        timeout=10,
        check=False,
    )
    assert result.returncode == 0
    assert "agota engine 0.1.0" in result.stdout
