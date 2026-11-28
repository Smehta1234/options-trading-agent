# Known Issues

> Open, known limitations. Fix-or-accept decisions recorded in
> [DECISIONS.md](DECISIONS.md).

| ID | Issue | Impact | Status / plan |
|---|---|---|---|
| K-01 | Required CI check is `governance` only until M1.T1.S4 adds real build/test/lint jobs | limited pre-merge assurance | M1.T1.S4; owner then updates both rulesets with new check names |
| K-02 | Environment protection rules depend on the repo staying **public** (free plan) | private flip without paid plan removes deployment branch policies | documented trade-off in CD_PROCESS.md; owner decision |
| K-04 | Original charter prompt preserved locally only (not committed — prompt-format document) | historical record outside repo | superseded by docs/PROJECT_SPEC.md; owner may archive at will |
| K-05 | All numeric risk limits are DRAFT and unapproved | simulation-only defaults | owner approval gate before M4.T1.S4 |
| K-06 | Owner decision backlog (data/fees/news/LLM/VPS/visibility) | gates M2.T4.S3 onward | tracked in DECISIONS.md (unresolved) |
| K-07 | The original charter blob was published in public PR-branch history (commit `b6ba98d`, PR #5) before exclusion from the net diff | project-planning content only; private assessment found no credentials or personal data; squash merge keeps it out of `np`/`main` | leave as-is, or owner may authorize feature-branch history rewrite |
| K-08 | AddressSanitizer fails on Ubuntu 24.04 runners with default ASLR entropy | CI ASan job unusable without workaround | CI sets `vm.mmap_rnd_bits=28`; revisit if runner image changes |
| K-09 | Machine-level uv config routes Python package resolution to employer artifactory with an embedded credential; that credential was printed once in a local session transcript | boundary + credential-hygiene risk (local machine only, never in repo) | project pins public PyPI locally (A-28); owner should rotate the artifactory token and consider scoping the global uv config to employer projects |
