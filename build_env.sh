#!/usr/bin/env bash
set -euo pipefail

BASE="$(cd "$(dirname "$0")" && pwd)"
command -v docker >/dev/null 2>&1 || { echo "Error: docker is required"; exit 1; }

docker build -t diyos_dev:latest "$BASE"
