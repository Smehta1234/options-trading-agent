# Known Issues

> Open, known limitations. Fix-or-accept decisions recorded in
> [DECISIONS.md](DECISIONS.md).

| ID | Issue | Impact | Status / plan |
|---|---|---|---|
| K-01 | Required CI check is `governance` only until M1.T1.S4 adds real build/test/lint jobs | limited pre-merge assurance | M1.T1.S4; owner then updates both rulesets with new check names |
| K-02 | Environment protection rules depend on the repo staying **public** (free plan) | private flip without paid plan removes deployment branch policies | documented trade-off in CD_PROCESS.md; owner decision |
| K-03 | `rollback.yml` dynamic environment name (`${{ inputs.environment }}`) unverified at runtime | first dispatch confirms behaviour | verify at first stub dispatch; else split per environment |
| K-04 | Original charter prompt preserved locally only (not committed — prompt-format document) | historical record outside repo | superseded by docs/PROJECT_SPEC.md; owner may archive at will |
| K-05 | All numeric risk limits are DRAFT and unapproved | simulation-only defaults | owner approval gate before M4.T1.S4 |
| K-06 | Owner decision backlog (data/fees/news/LLM/VPS/visibility) | gates M2.T4.S3 onward | tracked in DECISIONS.md (unresolved) |
