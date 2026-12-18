#!/usr/bin/env bash
set -euo pipefail

command -v docker >/dev/null 2>&1 || { echo "Error: docker is required"; exit 1; }
docker rm -f diyos_dev 2>/dev/null || true
