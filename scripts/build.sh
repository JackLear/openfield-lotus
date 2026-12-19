#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
OPEN_FIELD_DIR="${1:-${ROOT_DIR}/open-field}"

if [[ ! -f "${OPEN_FIELD_DIR}/tools/pack_build.py" ]]; then
  echo "ERROR: OpenField repository not found at '${OPEN_FIELD_DIR}'."
  echo "Clone https://github.com/LaP0573/open-field into ./open-field (with open-xy toolchain) or pass its path as argument 1."
  exit 1
fi

python3 "${ROOT_DIR}/scripts/gen_sets.py" --check

DST="${OPEN_FIELD_DIR}/examples/lotus"
mkdir -p "${DST}"
cp "${ROOT_DIR}/recipe.json" "${DST}/recipe.json"
cp "${ROOT_DIR}/src/lotus.cpp" "${ROOT_DIR}/src/lotus_sets.h" "${ROOT_DIR}/src/lotus_theory.h" "${ROOT_DIR}/src/lotus_engine.h" "${ROOT_DIR}/src/lotus_ui.h" "${DST}/"

pushd "${OPEN_FIELD_DIR}" >/dev/null
rm -f examples/lotus/lotus_card.s
python3 -I tools/pack_build.py card --recipe examples/lotus/recipe.json --out examples/lotus/lotus_card.s

mkdir -p "${ROOT_DIR}/out"
OUT_PACK="${ROOT_DIR}/out/lotus.pack"
rm -f "${OUT_PACK}"
python3 -I tools/pack_build.py build3 --recipe examples/lotus/recipe.json --profile profiles/op1f-1.7.3.json --out "${OUT_PACK}"

CHECK_OUT="$(python3 -I tools/pack_build.py check --pack "${OUT_PACK}")"
echo "${CHECK_OUT}"

if echo "${CHECK_OUT}" | grep -Eq 'wants:.*__(u?div|u?mod|u?divmod)'; then
  echo "ERROR: Forbidden libgcc division/modulo helper symbol detected in lotus.pack!"
  exit 1
fi

popd >/dev/null
echo "Built and verified: ${OUT_PACK}"
