# Security Policy

## Reporting

This is a personal repository. If you find a security issue, open a GitHub issue
**without sensitive details**, or contact the owner via their GitHub profile
(@Smehta1234). Do not post credentials or exploit details publicly.

## Posture

- **Public repository:** treat everything here as published. The design goal is that
  no secret is ever required in-repo: configuration is templated, secrets are local
  git-ignored files or GitHub environment secrets, and CI runs without credentials.
- Never commit: company code/URLs/credentials, broker credentials, personal API keys,
  SSH private keys, tokens, or sensitive financial data. This applies to code,
  issues, PRs, commit messages, logs and docs alike.
- CI: least-privilege workflow permissions, no `pull_request_target`, third-party
  actions pinned to commit SHAs, secret scanning planned in M1.T1.S4.
- Workflow confirmations (e.g. `CONFIRM-DISPATCH`) are accidental-operation guards,
  **not** authentication or authorization.
- Untrusted input (news, LLM output) is isolated from system instructions; the LLM has
  no access to orders or credentials by design.

## If a secret is exposed

Revoke/rotate immediately (broker API credentials, personal API keys, GitHub tokens),
remove from history if feasible, and record the incident in
[docs/KNOWN_ISSUES.md](docs/KNOWN_ISSUES.md).
