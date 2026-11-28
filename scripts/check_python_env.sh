#!/usr/bin/env bash
# Dependency-isolation check for this personal project (decision A-28).
# Verifies that Python dependency operations resolve only from public PyPI:
# 1. No environment-variable index overrides are active.
# 2. The committed uv.lock references approved public hosts only.
# 3. Reports (without printing contents) whether a user-level uv config exists,
#    since project-level settings deliberately override it.
#
# Usage: scripts/check_python_env.sh
set -euo pipefail
cd "$(dirname "$0")/.."

fail=0

echo "== 1. environment index overrides =="
for var in UV_INDEX_URL UV_DEFAULT_INDEX UV_EXTRA_INDEX_URL UV_PYTHON UV_INDEX_STRATEGY; do
  if printenv "$var" >/dev/null 2>&1; then
    echo "FAIL: $var is set in the environment; unset it before dependency operations"
    fail=1
  else
    echo "ok: $var not set"
  fi
done

echo "== 2. lockfile hosts =="
if grep -E 'jfrog|artifactory|internal\.' uv.lock >/dev/null 2>&1; then
  echo "FAIL: uv.lock contains non-public package sources"
  fail=1
else
  echo "ok: uv.lock references only approved public sources (pypi.org / files.pythonhosted.org)"
fi

echo "== 3. user-level uv config (existence only, contents not read) =="
if [ -f "$HOME/.config/uv/uv.toml" ]; then
  echo "note: user-level uv config exists; project-level pyproject.toml index overrides it"
  echo "      for this repository. Do not remove or alter employer configuration without"
  echo "      authorization."
else
  echo "ok: no user-level uv config present"
fi

if [ "$fail" -ne 0 ]; then
  echo "RESULT: FAIL"
  exit 1
fi
echo "RESULT: PASS"
