# Development governance

`main` is PROD; `np` is non-production. Create feature branches from `np`, open PRs into `np`, and promote validated changes via release PR from `np` to `main`. No direct implementation pushes to either long-lived branch. Claude implements and addresses review findings; ChatGPT reviews; the owner merges. If both tools use the owner's identity, reviews are not independent GitHub approvals. Never bypass required checks. Prefer squash for feature PRs and merge commits for release PRs to preserve ancestry. P0/P1 findings block merging. CI initially checks repository governance only; M1 must add actual C++/Python builds, tests, lint and safety checks. No deployment or real-money trading in Phase 1. Deployment credentials and VPS provisioning are deferred. NP and PROD must use separate credentials and state. Production deployment and live activation are separate explicit owner decisions.

## Development environment

Authoritative command reference. CI runs the same checks (see `.github/workflows/ci.yml`).

### Prerequisites

- C++: CMake ≥ 3.25, a C++20 compiler (Apple Clang or GCC ≥ 13), Make.
- Python: [uv](https://docs.astral.sh/uv/) — Python 3.12 is pinned via `.python-version` (uv fetches it on demand).

### C++ (presets in `CMakePresets.json`; build dirs under `build/<preset>`)

```bash
cmake --preset debug    && cmake --build --preset debug    && ctest --preset debug
cmake --preset release  && cmake --build --preset release  && ctest --preset release
cmake --preset sanitize && cmake --build --preset sanitize && ctest --preset sanitize   # ASan + UBSan
cmake --preset tsan     && cmake --build --preset tsan     && ctest --preset tsan       # TSan (separate profile)
./build/release/engine/engine_app        # smoke run
```

- ASan and TSan are mutually exclusive — separate presets/directories by design.
- Ubuntu 24.04 runners: ASan needs `sudo sysctl -w vm.mmap_rnd_bits=28` (handled in CI).
- `compile_commands.json` lands in `build/<preset>/` (for clangd/clang-tidy).

### Python (uv-managed; resolves from public PyPI only — pinned in `pyproject.toml`)

```bash
uv sync                                   # create .venv from uv.lock
uv run pytest --cov                       # tests + coverage
uv run ruff check .                       # lint
uv run ruff format --check .              # format check
uv run mypy intel research learning tests/py   # strict type checking
```

### Local security and workflow validation

```bash
actionlint                                # workflow validation (pinned v1.7.12 in CI)
git ls-files '*.sh' | xargs -r shellcheck
gitleaks dir . --redact --no-banner       # secret scan (pinned v8.30.1 in CI; tree only)
```

### Conventions

- C++: `.clang-format` (run `clang-format -i <file>`); `.clang-tidy` optional, not a CI gate.
- Python: ruff format is the formatter; mypy strict on `intel/`, `research/`, `learning/`, `tests/py`.
- Warnings-as-errors apply to first-party targets only; third-party deps keep their own settings.
