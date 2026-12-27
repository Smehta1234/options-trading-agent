# Development governance

`main` is PROD; `np` is non-production. Create feature branches from `np`, open PRs into `np`, and promote validated changes via release PR from `np` to `main`. No direct implementation pushes to either long-lived branch. Claude implements and addresses review findings; ChatGPT reviews; the owner merges. If both tools use the owner's identity, reviews are not independent GitHub approvals. Never bypass required checks. Prefer squash for feature PRs and merge commits for release PRs to preserve ancestry. P0/P1 findings block merging. CI runs governance plus application validation (C++ builds/tests/sanitizers, Python
quality/tests, workflow validation, secret scanning) since PR #7 (merged
2026-11-28, NP-validated). No deployment or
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

### Python (uv-managed; isolated dependency operations — see below)

```bash
bash scripts/uv-isolated.sh sync --locked                  # create .venv from the committed lockfile
bash scripts/uv-isolated.sh run pytest --cov               # tests + coverage
bash scripts/uv-isolated.sh run ruff check .               # lint
bash scripts/uv-isolated.sh run ruff format --check .      # format check
bash scripts/uv-isolated.sh run mypy intel research learning tests/py scripts
```

- **Isolation design (canonical):** `scripts/uv-isolated.sh` strips every ambient
  `UV_*` environment variable, forces uv configuration from the repository-owned
  `configs/uv.isolated.toml` (per uv's `--config-file` semantics, user-level and
  system-level uv.toml and the project `[tool.uv]` tables are not consulted as
  configuration), and structurally validates `uv.lock` with
  `scripts/check_lockfile.py` (TOML parse; host allowlist: pypi.org,
  files.pythonhosted.org; local project sources; every other source type rejected)
  before any resolution command touches the network. Rejected URLs are printed by
  host only — never in full. Verified by negative tests: hostile environment index
  overrides and hostile user-level configs cannot influence the isolated command
  (documented in PR #7 review response). Honest limitation: this is configuration
  isolation, not a network firewall.
- **Version policy:** Python version comes from `project.version` in
  `pyproject.toml` (packages read it via `importlib.metadata`); the test suite
  cross-checks it against the C++ `project(VERSION)`.
- **Build backend:** `hatchling` is pinned exactly in `[build-system]`. Note that
  uv.lock does not lock build-isolation dependencies or their transitive
  dependencies; the exact pin plus the enforced public index is the control, and
  build-isolation artifacts are not individually hash-verified (known limitation).
- **Verification:** `bash scripts/check_python_env.sh` runs the environment-override
  and lockfile checks; `pyproject.toml` also pins the public index as
  defence-in-depth for direct (non-wrapper) uv invocations.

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
- Backlog integrity: the [TASK_BACKLOG.md](TASK_BACKLOG.md) dependency graph is
  validated by `scripts/backlog_validator.py` (unique IDs, dependency existence,
  strict sequential ordering, acyclicity, no mandatory→optional dependencies, part
  counts and critical paths — cross-checked against the declared validation block):

  ```bash
  python3 scripts/backlog_validator.py docs/TASK_BACKLOG.md   # exit 0 = consistent
  ```

  It runs in CI inside the required `governance` job (no new required-check name);
  positive and negative unit tests live in `tests/py/test_backlog_validator.py`.
  The canonical approved roadmap is encoded as the `APPROVED_GRAPH` manifest in the
  validator (every part ID, tag, stage and prerequisite edge) with a deterministic
  sha256 fingerprint; the document's declared validation block is mandatory and
  cross-checked (counts, declared path lengths vs declared chains vs computed
  chains). Any roadmap change is a reviewed amendment that updates
  `docs/TASK_BACKLOG.md` and `APPROVED_GRAPH` together — ordinary progress-status
  updates and prose never move the fingerprint.
- Warnings-as-errors apply to first-party targets only; third-party deps keep their
  own settings.
