#!/usr/bin/env bash
set -euo pipefail

if [[ $# -ne 1 ]]; then
    echo "Usage: bash scripts/dev/run-switch.sh <switch-ip>" >&2
    exit 2
fi

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
NRO="${ROOT}/out/switch/switch/open-death-rally/open-death-rally.nro"
IMAGE="$(tr -d '[:space:]' < "${ROOT}/docker/switch-image.txt")"

if ! command -v docker >/dev/null 2>&1; then
    echo "Docker is required to run nxlink." >&2
    exit 1
fi

if [[ ! -s "${NRO}" ]]; then
    echo "Switch build missing (${NRO}). Run bash scripts/dev/build-switch.sh first." >&2
    exit 1
fi

echo "Sending open-death-rally.nro to Switch at $1 and streaming logs (Ctrl+C stops)..."
exec docker run --rm --platform linux/amd64 \
    -u "$(id -u):$(id -g)" \
    --publish 28771:28771/tcp \
    -v "${ROOT}/out/switch:/switch:ro" \
    -w /switch \
    "${IMAGE}" \
    stdbuf -o0 -e0 nxlink \
        --address "$1" \
        --path open-death-rally/open-death-rally.nro \
        --server switch/open-death-rally/open-death-rally.nro
