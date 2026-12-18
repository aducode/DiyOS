#!/usr/bin/env bash
set -euo pipefail

BASE="$(cd "$(dirname "$0")" && pwd)"
command -v docker >/dev/null 2>&1 || { echo "Error: docker is required"; exit 1; }

echo "Starting interactive DiyOS dev container (mounted at /workspace)..."
echo "  Inside container: 'make build' | 'make test' | 'make debug-qemu'"
docker run --rm -it \
    -v "$BASE:/workspace" \
    -w /workspace \
    --name diyos_dev \
    diyos_dev:latest
