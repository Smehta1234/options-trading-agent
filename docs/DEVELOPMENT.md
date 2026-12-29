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
- **TSan instruments the whole build** (including protobuf/abseil, via global
  `CMAKE_CXX_FLAGS` in the `tsan` preset): generated protobuf code carries
  protobuf's own TSan annotations, so an uninstrumented runtime produces false
  use-after-free reports. ASan/UBSan keep mixed instrumentation (third-party
  uninstrumented) — race detection is the only sanitizer that needs whole-program
  coverage for soundness; the ASan/UBSan run is green with mixed instrumentation.
- Ubuntu 24.04 runners: ASan needs `sudo sysctl -w vm.mmap_rnd_bits=28` (handled in CI).
- `compile_commands.json` lands in `build/<preset>/` (for clangd/clang-tidy).
- C++ version constants are generated from the root `CMakeLists.txt` `project(VERSION)`
  (single source; see `engine/core/include/engine_core/version.hpp.in`).

### Python (uv-managed; isolated dependency operations — see below)

```bash
bash scripts/uv-isolated.sh sync --locked                  # create .venv from the committed lockfile
bash scripts/gen_contracts.sh                              # generate contract bindings (P03; needed before pytest/mypy)
bash scripts/uv-isolated.sh run pytest --cov               # tests + coverage
bash scripts/uv-isolated.sh run ruff check .               # lint
bash scripts/uv-isolated.sh run ruff format --check .      # format check
bash scripts/uv-isolated.sh run mypy agota_contracts intel research learning tests/py scripts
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

### Domain value types (P02, `engine/core/include/engine_core/domain/`)

- **Money:** signed int64 minor units + explicit `CurrencyCode`; per-currency scales
  (INR/USD: 2 decimals) defined centrally in `currency.hpp` — adding a currency is a
  table change, never new arithmetic. No floating-point construction (deleted
  constrained-template overloads reject it at compile time); mixed-currency
  arithmetic and ordering throw `std::invalid_argument`; equality compares currency
  identity (USD 5 != INR 5).
- **FinancialInteger (input-type contract):** every public numeric construction and
  checked-arithmetic entry point accepts only signed integers no wider than int64.
  Unsigned (uint64 wrap-around), bool, floating-point and 128-bit arguments are
  rejected at compile time; smaller signed types widen exactly. Invalid enum values
  (`CurrencyCode`, `RoundingMode`) are rejected at runtime on every path, including
  exact-value early returns, and scale lookup is safe for any enum value.
- **Price / Quantity:** non-negative int64 fixed point at 10^-6; Quantity supports
  fractional amounts for accounting only (never fractional-share *trading*) and its
  subtraction can never go negative. The two are not constructible from Money or
  each other.
- **Notional:** pure `notional(Price, Quantity, RoundingMode)` — exact product on a
  128-bit wide intermediate, rounded exactly once at the Money boundary, overflow
  detected throughout (representable results are returned even when a plain int64
  intermediate would have wrapped; unrepresentable results throw).
- **Rounding:** one shared policy (`RoundingMode`: toward-zero / floor / ceiling /
  nearest-ties-even); every precision-losing operation takes the mode explicitly;
  accounting examples use nearest-ties-even; behaviour is verified symmetric for
  positive and negative values, and the wide divide is overflow-safe across the full
  128-bit domain (the ties-even comparison never doubles the remainder).
- **FX rates:** `ExchangeRate` is a validated, currency-pair-aware positive rational
  (numerator/denominator = target units per source unit, terms ≤ 10^15). Conversions
  require the Money currency to match the rate's source currency and produce the
  rate's target currency — reversed or mismatched pairs are rejected. Records
  (`CurrencyConversion`) preserve all reproduction inputs; production conversions go
  through records (journaled from P05).
- **Errors:** `std::invalid_argument` (malformed input, mixed currency, invalid
  pair/metadata), `std::domain_error` (negative Price/Quantity, quantity underflow,
  invalid divisor, unknown currency or rounding-mode enum), `std::overflow_error`
  (unrepresentable results). Failures throw — never a misleading zero or partial
  financial result.
- **Id / record semantics:** identifiers and conversion records are copy-only
  (moves fall back to copies) so no moved-from state can violate the
  every-Id-validated / audited-record invariants.
- **Portability:** the wide intermediate is 128-bit `__int128`, isolated in
  `agota::detail` in `checked_arithmetic.hpp` (the only file that names it); verified
  on Apple Clang (macOS arm64) and expected on GCC/Clang Linux CI runners; not
  portable to MSVC. Overflow builtins (`__builtin_*_overflow`) are GNU/Clang-only.
- **Timestamp:** int64 UTC epoch nanoseconds, pure value type — no clock reads
  (clocks belong to P04). **IDs:** validated opaque strings (non-empty, ≤ 64
  printable ASCII), tag-typed so unrelated ID types cannot be interchanged.
- Formatting is locale-independent everywhere (`"INR -5.00"`, `"USD 150.125000"`,
  `"2.000000"`); digits are emitted manually, never via stream/locale facets.

### Protobuf contracts (P03, `contracts/`)

- **Canonical schemas:** `contracts/proto/agota/contracts/v1/*.proto` (package
  `agota.contracts.v1`); field inventory, delivery-class metadata matrix and
  validation rules are registered in [DATA_CONTRACTS.md](DATA_CONTRACTS.md).
- **Pinned dependency:** protobuf **v37.1** — `protoc` and the C++ runtime are
  built from the official repository at that exact tag
  (`contracts/CMakeLists.txt`, FetchContent, no submodules needed since v37
  vendors abseil/utf8_range in-tree); the Python runtime is pinned to the same
  release line, **protobuf==7.37.1** in `pyproject.toml`. The two pins must be
  upgraded together (generated code checks the runtime version at import).
- **Generation (never committed):**

  ```bash
  bash scripts/gen_contracts.sh                                  # Python bindings -> build/generated-python
  cmake --preset release && cmake --build --preset release       # C++ bindings per build tree
  python3 -I contracts/testing/gen_goldens.py --check            # golden fixture determinism
  ```

  Python bindings land in the preset-independent path `build/generated-python`
  (on `pytest`/`mypy` paths via `pyproject.toml`); C++ bindings land in
  `build/<preset>/generated/contracts/cpp`. The `codegen` CMake preset
  (Release, tests off) exists for generation without a test build.
- **First-party policy:** the handwritten validator
  (`contracts/cpp/{include,src}`, `agota_contracts/`, test suites) is held to
  the full warning-as-error and sanitizer policy; the generated bindings and
  protobuf itself are excluded as third-party code (headers marked SYSTEM),
  never suppressing warnings for handwritten code.
- **Golden fixtures:** `contracts/testing/goldens/` (committed) are authored by
  `contracts/testing/gen_goldens.py`, which hand-encodes the protobuf wire
  format with no protobuf dependency — independent of both language runtimes.
  Both languages must parse, validate and re-serialize each fixture
  byte-identically and agree on every rejection rule.
- **Cross-language round trips:** `tests/py/test_cross_language.py` drives the
  C++ tool (`build/release/contracts/agota_contracts_xlang`) in both
  directions; CI sets `AGOTA_REQUIRE_XLANG=1` so a missing tool or bindings
  fails the `integration-smoke` job instead of skipping.
- **Known limitation:** the Python side currently consumes the generated
  `agota.*` namespace from the git-ignored generation path; production
  packaging of generated Python code lands with the first part that needs it at
  runtime (P05/P47).

### Review policy (recorded per P03 directive)

Claude owns implementation and its tests. ChatGPT independently reviews the
code and executes additional scenario-specific, adversarial and integration
tests before recommending merge; the owner merges. Reviews are not GitHub
approvals from the implementation tool's identity (see Governance above).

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
