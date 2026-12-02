#!/usr/bin/env bash
set -euo pipefail

DIAGNOSTICS=OFF
if [[ $# -eq 1 && "$1" == "--diagnostics" ]]; then
    DIAGNOSTICS=ON
elif [[ $# -ne 0 ]]; then
    echo "Usage: bash scripts/dev/build-vita.sh [--diagnostics]" >&2
    exit 2
fi

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
IMAGE="$(tr -d '[:space:]' < "${ROOT}/docker/vita-image.txt")"
sha256_short() {
    if command -v sha256sum >/dev/null 2>&1; then
        sha256sum "$@" | cut -c1-12
    else
        shasum -a 256 "$@" | cut -c1-12
    fi
}
DEV_IMAGE="open-death-rally-vita-sdk:$(printf '%s' "${IMAGE}" | sha256_short)-$(sha256_short "${ROOT}/docker/Dockerfile.vita")"

if ! command -v docker >/dev/null 2>&1; then
    echo "Docker is required to build the PS Vita port." >&2
    exit 1
fi

mkdir -p "${ROOT}/build_logs"
LOG="${ROOT}/build_logs/vita-build-$(date +%Y%m%d-%H%M%S).log"

{
    if ! docker image inspect "${DEV_IMAGE}" >/dev/null 2>&1; then
        docker build \
            --platform linux/amd64 \
            --build-arg "VITA_SDK_IMAGE=${IMAGE}" \
            -f "${ROOT}/docker/Dockerfile.vita" \
            -t "${DEV_IMAGE}" \
            "${ROOT}/docker"
    fi

    docker run --rm --platform linux/amd64 \
        -u "$(id -u):$(id -g)" \
        -e "DRALLY_VITA_DIAGNOSTICS=${DIAGNOSTICS}" \
        -v "${ROOT}:/src" \
        -w /src \
        "${DEV_IMAGE}" \
        bash -euo pipefail -c '
            cmake -S /src -B /src/out/build/vita \
                -DCMAKE_TOOLCHAIN_FILE="${VITASDK}/share/vita.toolchain.cmake" \
                -DCMAKE_BUILD_TYPE=Release \
                -DDRALLY_VITA_DIAGNOSTICS="${DRALLY_VITA_DIAGNOSTICS}"
            cmake --build /src/out/build/vita --parallel

            rm -rf /src/out/vita
            mkdir -p /src/out/vita/debug
            cp /src/out/build/vita/open-death-rally.vpk /src/out/vita/open-death-rally.vpk
            cp /src/out/build/vita/eboot.bin /src/out/vita/eboot.bin
            cp /src/out/build/vita/open-death-rally /src/out/vita/debug/open-death-rally.elf
            printf "%s\n" "ODRL00001" > /src/out/vita/title-id.txt
        '
} 2>&1 | tee "${LOG}"

echo "Vita build ready: ${ROOT}/out/vita/open-death-rally.vpk"
echo "Vita eboot ready: ${ROOT}/out/vita/eboot.bin"
echo "Build log: ${LOG}"
