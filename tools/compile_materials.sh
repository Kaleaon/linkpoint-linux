#!/usr/bin/env bash
set -euo pipefail
# Mirror cycle 466 (PR #120): compiles every canonical .mat in
# materials/ into DESKTOP Vulkan .filamat bundles under
# materials/compiled/. Linux translation of the Android script:
# Android uses --platform=mobile --api=opengl --api=vulkan into
# app assets; this shell is desktop Filament on Vulkan, so
# --platform=desktop --api=vulkan. Never copy Android mobile
# .filamat here. --optimize-size matches Android.
#
# Required binary: Filament matc matching the pinned runtime
# version below (1.81.0 -> matc material version 81). CI
# analogue (no .github workflows in this repo yet): download
# filament-v1.81.0-linux.tgz, sha256
# ce4ee046c9ed7254448bca2a08fd25afce5481ec48d8c457391d19bfddda3a1f,
# cache key filament-matc-linux-1.81.0-ce4ee046, then gate on
#   git diff --exit-code -- materials/compiled
#   test -z "$(git status --porcelain -- materials/compiled)"
#
# Usage: MATC=/path/to/filament/bin/matc ./tools/compile_materials.sh
FILAMENT_VERSION="1.81.0"
ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
MATC_BIN="${MATC:-$(command -v matc || true)}"
SRC_DIR="${ROOT_DIR}/materials"
INCLUDE_DIR="${SRC_DIR}/include"
OUT_DIR="${SRC_DIR}/compiled"

if [[ -z "${MATC_BIN}" || ! -x "${MATC_BIN}" ]]; then
    echo "ERROR: Filament 'matc' binary not found." >&2
    echo "Download Filament v${FILAMENT_VERSION} from https://github.com/google/filament/releases/tag/v${FILAMENT_VERSION}" >&2
    echo "Then run: MATC=/path/to/filament/bin/matc ./tools/compile_materials.sh" >&2
    exit 1
fi

# Verify matc material format version == minor of pinned version.
EXPECTED_MATC_VERSION="$(echo "${FILAMENT_VERSION}" | cut -d. -f2)"
ACTUAL_MATC_VERSION="$("${MATC_BIN}" --version 2>/dev/null | tr -d '[:space:]' || true)"
if [[ "${ACTUAL_MATC_VERSION}" != "${EXPECTED_MATC_VERSION}" ]]; then
    echo "ERROR: matc version mismatch." >&2
    echo "  Expected matc material version: ${EXPECTED_MATC_VERSION} (for Filament ${FILAMENT_VERSION})" >&2
    echo "  Actual matc --version output:   ${ACTUAL_MATC_VERSION:-<empty>}" >&2
    exit 1
fi

mkdir -p "${OUT_DIR}"
TMP_DIR="$(mktemp -d)"
cleanup() { rm -rf "${TMP_DIR}"; }
trap cleanup EXIT

# Expand `//!include <file>` directives from materials/include/.
expand_includes() {
    local src_file="$1" dst_file="$2"
    : > "${dst_file}"
    while IFS= read -r line || [[ -n "${line}" ]]; do
        if [[ "${line}" =~ ^[[:space:]]*//!include[[:space:]]+([^[:space:]]+)[[:space:]]*$ ]]; then
            local inc_path="${INCLUDE_DIR}/${BASH_REMATCH[1]}"
            if [[ ! -f "${inc_path}" ]]; then
                echo "ERROR: Include file '${inc_path}' referenced by '${src_file}' not found." >&2
                exit 1
            fi
            cat "${inc_path}" >> "${dst_file}"
            printf '\n' >> "${dst_file}"
        else
            printf '%s\n' "${line}" >> "${dst_file}"
        fi
    done < "${src_file}"
}

echo "Using matc: ${MATC_BIN} (material version ${ACTUAL_MATC_VERSION}, Filament ${FILAMENT_VERSION})"
shopt -s nullglob
mat_files=("${SRC_DIR}"/*.mat)
if [[ ${#mat_files[@]} -eq 0 ]]; then
    echo "ERROR: No .mat files found in ${SRC_DIR}" >&2
    exit 1
fi
for mat in "${mat_files[@]}"; do
    base="$(basename "${mat}" .mat)"
    expanded="${TMP_DIR}/${base}.mat"
    out="${OUT_DIR}/${base}.filamat"
    expand_includes "${mat}" "${expanded}"
    echo "Compiling ${base}.mat -> ${out}"
    "${MATC_BIN}" \
        --platform=desktop \
        --api=vulkan \
        --optimize-size \
        --output="${out}" \
        "${expanded}"
done
echo "Done. Compiled ${#mat_files[@]} material bundles into ${OUT_DIR}."
