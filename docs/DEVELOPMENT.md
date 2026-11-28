# Development governance

`main` is PROD; `np` is non-production. Create feature branches from `np`, open PRs into `np`, and promote validated changes via release PR from `np` to `main`. No direct implementation pushes to either long-lived branch. Claude implements and addresses review findings; ChatGPT reviews; the owner merges. If both tools use the owner's identity, reviews are not independent GitHub approvals. Never bypass required checks. Prefer squash for feature PRs and merge commits for release PRs to preserve ancestry. P0/P1 findings block merging. CI runs governance plus application validation (C++ builds/tests/sanitizers, Python
quality/tests, workflow validation, secret scanning) since M1.T1.S4. No deployment or
real-money trading in Phase 1. Deployment credentials and VPS provisioning are
deferred. NP and PROD must use separate credentials and state. Production deployment
and live activation are separate explicit owner decisions.

## Development environment

Authoritative command reference. CI runs the same checks (see `.github/workflows/ci.yml`).

### Prerequisites

- C++: CMake ≥ 3.25, a C++20 compiler, Make.
  - Verified locally: Apple Clang 21.0.0 (macOS 15, arm64), CMake 4.5.1.
  - CI: ubuntu-latest (GCC/Clang as provided by the runner image; runner compiler
    versions are not pinned and are not claimed as tested).
- Python: [uv](https://docs.astral.sh/uv/) — verified version **0.11.28** (CI installs
  exactly this via `pipx install uv==0.11.28`); Python 3.12 is pinned via
  `.python-version` (uv fetches it on demand).
- Security/workflow tools: actionlint 1.7.12 and gitleaks 8.30.1 (CI installs pinned,
  checksum-verified copies); shellcheck (runner-provided).

### C++ (presets in `CMakePresets.json`; build dirs under `build/<preset>`)

```bash
cmake --preset debug    && cmake --build --preset debug    && ctest --preset debug
cmake --preset release  && cmake --build --preset release  && ctest --preset release
cmake --preset sanitize && cmake --build --preset sanitize && ctest --preset sanitize   # ASan + UBSan
cmake --preset tsan     && cmake --build --preset tsan     && ctest --preset tsan       # TSan (separate profile)
./build/release/engine/engine_app        # smoke run
```

- **Local vs CI:** the local quick loop is the `debug` preset; CI additionally
  validates the `release` build, both sanitizer profiles and the mandatory
  cross-language smoke test.
- ASan and TSan are mutually exclusive — separate presets/directories by design.
- Ubuntu 24.04 runners: ASan needs `sudo sysctl -w vm.mmap_rnd_bits=28` (handled in CI).
- `compile_commands.json` lands in `build/<preset>/` (for clangd/clang-tidy).
- C++ version constants are generated from the root `CMakeLists.txt` `project(VERSION)`
  (single source; see `engine/core/include/engine_core/version.hpp.in`).

### Python (uv-managed; resolves from public PyPI only — pinned in `pyproject.toml`)

```bash
uv sync --locked                          # create .venv from the committed lockfile (no resolution)
uv run pytest --cov                       # tests + coverage
uv run ruff check .                       # lint
uv run ruff format --check .              # format check
uv run mypy intel research learning tests/py   # strict type checking
```

- **Version policy:** Python version comes from `project.version` in
  `pyproject.toml` (packages read it via `importlib.metadata`); the test suite
  cross-checks it against the C++ `project(VERSION)`.
- **Build backend:** `hatchling` is pinned exactly in `[build-system]` — the lockfile
  does not cover build-isolation dependencies, so reproducibility requires the exact
  constraint there.
- **Isolation:** dependency operations resolve only from public PyPI. Verify with
  `bash scripts/check_python_env.sh` (environment overrides, lockfile hosts,
  user-level config presence — never prints configuration contents).

### Local security and workflow validation

```bash
actionlint                                # workflow validation (pinned v1.7.12 in CI)
git ls-files '*.sh' | while read -r f; do shellcheck "$f"; done
gitleaks dir . --redact --no-banner       # current-tree scan (pinned v8.30.1 in CI)
```

CI additionally scans **commit ranges**: PR events scan `merge-base(base, head)..head`;
push events scan full history. A secret committed and then removed is caught by the
history scan even though the tree scan is clean (demonstrated in the PR #7 review
response). Findings always fail CI; output is redacted; no baseline/allowlist
suppression is used.

### Conventions

- C++: `.clang-format` (run `clang-format -i <file>`); `.clang-tidy` exists but is
  optional and not a CI gate (tool behaviour not yet validated as required).
- Python: ruff format is the formatter; mypy strict on `intel/`, `research/`,
  `learning/`, `tests/py`.
- Warnings-as-errors apply to first-party targets only; third-party deps keep their
  own settings.
