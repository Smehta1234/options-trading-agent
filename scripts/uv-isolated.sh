#!/usr/bin/env bash
# Canonical isolated uv invocation for this project (decision A-28; PR #7 review R3).
#
#   scripts/uv-isolated.sh <uv args...>
#   e.g. scripts/uv-isolated.sh sync --locked
#        scripts/uv-isolated.sh run pytest
#
# Isolation properties (per uv 0.11.28 documented semantics):
# - All ambient UV_* environment variables are stripped, so no environment-level
#   index/config override can apply. (Names stripped are reported; values never.)
# - `--config-file configs/uv.isolated.toml` replaces ALL uv configuration for the
#   invocation: user-level and system-level uv.toml are not consulted, and the
#   project [tool.uv] tables are not read as config (the project manifest in
#   pyproject.toml still defines dependencies).
# - The only configured index is public PyPI (first-match strategy).
# - For resolution commands (sync/lock/pip/add/remove/upgrade), uv.lock is
#   structurally validated against the public-source allowlist BEFORE any network
#   access; build-isolation dependencies resolve from the same enforced index
#   (hatchling is additionally pinned exactly in pyproject.toml).
#
# Honest limitation: this enforces configuration isolation. It is not a network
# firewall - a determined local user could bypass the wrapper; CI always uses it.
set -euo pipefail
cd "$(dirname "$0")/.."

# 1. Strip all ambient UV_* variables (names only are reported).
stripped=0
while IFS= read -r name; do
  case "$name" in
    UV_*) unset "$name" && stripped=$((stripped + 1)) ;;
  esac
done < <(env | cut -d= -f1)
if [ "$stripped" -gt 0 ]; then
  echo "uv-isolated: stripped $stripped ambient UV_* variable(s)"
fi
unset PIP_INDEX_URL PIP_EXTRA_INDEX_URL 2>/dev/null || true

CONFIG_FILE="configs/uv.isolated.toml"
if [ ! -f "$CONFIG_FILE" ]; then
  echo "uv-isolated: missing $CONFIG_FILE" >&2
  exit 1
fi

# 2. Structural lockfile validation before resolution commands.
cmd="${1:-}"
if [ $# -gt 0 ]; then shift; fi
case "$cmd" in
  sync|lock|pip|add|remove|upgrade)
    python3 scripts/check_lockfile.py uv.lock
    ;;
esac

# 3. Execute with the repository-owned configuration.
exec uv --config-file "$CONFIG_FILE" "$cmd" "$@"
