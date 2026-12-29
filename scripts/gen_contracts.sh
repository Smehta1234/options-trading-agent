#!/usr/bin/env bash
# Generate C++ and Python contract bindings from the canonical .proto files
# (docs/DEVELOPMENT.md, "Protobuf contracts"). Safe to re-run; generation is
# incremental. C++ bindings land per build tree; Python bindings land in the
# preset-independent path build/generated-python.
set -euo pipefail
cd "$(dirname "$0")/.."

cmake --preset codegen
# Parallelism capped for memory-bound protobuf/abseil compilation (override
# locally with AGOTA_BUILD_PARALLEL when the machine has RAM to spare).
cmake --build --preset codegen --target agota_contracts_python --parallel "${AGOTA_BUILD_PARALLEL:-2}"

echo "Python bindings ready: build/generated-python"
echo "C++ bindings: build/<preset>/generated/contracts/cpp (generated with each preset build)"
