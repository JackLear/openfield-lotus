#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
cd "${ROOT_DIR}"

echo "[1/4] Validating harmonic sets..."
python3 scripts/gen_sets.py --check

echo "[2/4] Checking src/ for Blackfin-unsafe runtime division or modulo..."
python3 - <<'PY'
import pathlib, re, sys
bad = []
# Strip // and /* */ comments and string literals, then check for '/' or '%' not preceded/followed safely.
for p in sorted(pathlib.Path("src").glob("*")):
    if p.suffix not in (".h", ".cpp"):
        continue
    text = p.read_text(encoding="utf-8")
    # Remove block and line comments and string literals
    text = re.sub(r'/\*.*?\*/', '', text, flags=re.S)
    text = re.sub(r'//.*', '', text)
    text = re.sub(r'"(?:\\.|[^"\\])*"', '""', text)
    for idx, line in enumerate(text.splitlines(), 1):
        if re.search(r'(?<![</*])/(?![/>*])', line) or '%' in line:
            bad.append(f"{p}:{idx}: {line.strip()}")
if bad:
    print("ERROR: Potential '/' or '%' found in Blackfin source:", file=sys.stderr)
    for b in bad:
        print("  ", b, file=sys.stderr)
    sys.exit(1)
print("OK: zero '/' or '%' operators in src/ headers/cpp.")
PY

echo "[3/4] Compiling host unit tests..."
mkdir -p build
clang++ -std=c++17 -Wall -Wextra -Werror -Isrc tests/lotus_test.cpp -o build/lotus_test

echo "[4/4] Running unit tests..."
./build/lotus_test

if command -v node >/dev/null 2>&1; then
  echo "[5/5] Validating simulator JS syntax & chord table..."
  node --check sim/lotus_sets.js
  node --check sim/lotus_sim.js
  node -e '
    const { LOTUS_HARMONIC_SETS } = require("./sim/lotus_sets.js");
    const json = require("./sets/harmonic_sets.json");
    if (LOTUS_HARMONIC_SETS.length !== 12 || json.sets.length !== 12) process.exit(1);
    for (let i = 0; i < 12; i++) {
      if (LOTUS_HARMONIC_SETS[i].chords.length !== 24) process.exit(1);
    }
    console.log("OK: JS simulator tables match 12 sets x 24 chords.");
  '
fi
