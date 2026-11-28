"""Foundation tests: package boundaries, version consistency, C++/Python smoke.

Version policy (single source per language, cross-checked):
- Python: project.version in pyproject.toml (packages read it via importlib.metadata).
- C++: project(VERSION) in the root CMakeLists.txt (generates the C++ header).
The consistency test ensures both stay in lock-step.
"""

import os
import re
import subprocess
import tomllib
from pathlib import Path

import intel
import learning
import research

ROOT = Path(__file__).resolve().parents[2]


def _pyproject_version() -> str:
    with (ROOT / "pyproject.toml").open("rb") as f:
        data = tomllib.load(f)
    version: str = data["project"]["version"]
    return version


def _cmake_project_version() -> str:
    text = (ROOT / "CMakeLists.txt").read_text()
    match = re.search(r"project\(agota\s+VERSION\s+(\d+\.\d+\.\d+)", text)
    assert match is not None, "project(agota VERSION ...) not found in CMakeLists.txt"
    return match.group(1)


def test_packages_report_project_version() -> None:
    expected = _pyproject_version()
    assert intel.__version__ == expected
    assert research.__version__ == expected
    assert learning.__version__ == expected


def test_package_docstrings_declare_boundaries() -> None:
    # Each package documents its architectural role (see docs/ARCHITECTURE.md).
    assert intel.__doc__ is not None and "Advisory only" in intel.__doc__
    assert research.__doc__ is not None and "Offline only" in research.__doc__
    assert learning.__doc__ is not None and "No online learning" in learning.__doc__


def test_python_and_cpp_versions_stay_in_sync() -> None:
    assert _pyproject_version() == _cmake_project_version()


def test_engine_app_smoke() -> None:
    """Cross-language smoke: Python invokes the compiled engine and checks its version.

    Set AGOTA_REQUIRE_ENGINE_SMOKE=1 (CI integration job) to turn a missing binary
    into a hard failure; local Python-only development skips instead.
    """
    binary = Path(os.environ.get("AGOTA_ENGINE_BIN", ROOT / "build/release/engine/engine_app"))
    require = os.environ.get("AGOTA_REQUIRE_ENGINE_SMOKE") == "1"
    if not binary.exists():
        if require:
            __import__("pytest").fail(
                f"AGOTA_REQUIRE_ENGINE_SMOKE=1 but engine binary not found at {binary}; "
                "build it with: cmake --preset release && cmake --build --preset release"
            )
        __import__("pytest").skip(f"engine binary not found at {binary}")
    result = subprocess.run(  # noqa: S603 - fixed binary path, no user input
        [str(binary)],
        capture_output=True,
        text=True,
        timeout=10,
        check=False,
    )
    assert result.returncode == 0
    assert f"agota engine {_pyproject_version()}" in result.stdout
