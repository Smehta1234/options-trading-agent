# Known Issues

> Open, known limitations. Fix-or-accept decisions recorded in
> [DECISIONS.md](DECISIONS.md).

| ID | Issue | Impact | Status / plan |
|---|---|---|---|
| K-01 | ~~Required CI check was `governance` only~~ **RESOLVED (2026-12-27, owner-authorized ruleset update)** | full pre-merge and post-merge enforcement on both long-lived branches | NP Protection (ruleset 28288369, branch `np`) and PROD Protection (ruleset 28288565, branch `main`) both require all eight checks: `governance`, `cpp-build-test`, `cpp-sanitizers`, `integration-smoke`, `python-quality`, `python-tests`, `security-scan`, `workflow-validation` (integration_id 15368). Verified via API read-back after configuration: all-eight present, previously required checks preserved, no bypass actors, nothing else weakened |
| K-02 | Environment protection rules depend on the repo staying **public** (free plan) | private flip without paid plan removes deployment branch policies | documented trade-off in CD_PROCESS.md; owner decision |
| K-04 | Original charter prompt preserved locally only (not committed — prompt-format document) | historical record outside repo | superseded by docs/PROJECT_SPEC.md (now the global-equities spec); owner may archive at will |
| K-05 | All numeric risk limits, overnight-policy parameters and reward coefficients are DRAFT and unapproved | simulation-only defaults | owner approval gate before live stages (S12); DRAFT values never gate sim/paper work |
| K-06 | Owner decision backlog (data/fees/news/LLM/brokers/FX source/universe/VPS/visibility) | gates P21, P30, P32, P43, P68, P69, P76 onward | tracked in DECISIONS.md (unresolved) |
| K-07 | The original charter blob was published in public PR-branch history (commit `b6ba98d`, PR #5) before exclusion from the net diff | project-planning content only; private assessment found no credentials or personal data; squash merge keeps it out of `np`/`main` | leave as-is, or owner may authorize feature-branch history rewrite |
| K-08 | AddressSanitizer fails on Ubuntu 24.04 runners with default ASLR entropy | CI ASan job unusable without workaround | CI sets `vm.mmap_rnd_bits=28`; revisit if runner image changes |
| K-09 | Dependency resolution must stay isolated from unrelated organizational infrastructure; machine-level or environment-level tool configuration can override project settings | environment-dependent; isolation verified per checkout | enforced project-locally (decision A-28); verify with `scripts/check_python_env.sh`; authentication configuration lives outside the repository |
| K-10 | Point-in-time news archives (what was knowable at time T) are scarce/expensive for both markets | news-alpha backtests risk leakage; such claims stay hypothesis-grade | [PROVIDER_ANNEX.md](PROVIDER_ANNEX.md) documents availability; paid PIT data = owner decision; shadow/paper evidence preferred until then |
| K-11 | FX reference-rate source: RBI daily FBIL rate confirmed publishing ([PROVIDER_ANNEX.md](PROVIDER_ANNEX.md), retrieved 2026-12-27) but machine-readable availability + exact timestamp semantics still unverified | marks/attribution depend on it | verify feed before P11/P18 config; owner decision on the pinned source |
| K-12 | US broker eligibility from India (Alpaca candidate) and India broker API/SEBI retail-algo status (Groww candidate) unverified | gates P68/P69 and all of S12 | broker verification gates; no credentials shared until authorized |
| K-13 | ~~Backlog dependency validation was a temporary local procedure~~ **RESOLVED in P01b** | graph drift now fails CI | `scripts/backlog_validator.py` runs in the required `governance` job; the declared validation block is cross-checked against the computed graph on every CI run |
| K-14 | Fee schedules (both markets) and FX conversion costs not yet verified against official sources | cost models in P32 would be guesses | fee verification is the P32 gate; conservative defaults + flags until verified |
