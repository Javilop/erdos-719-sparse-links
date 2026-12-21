#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../formal"
lean --version | grep -F 'version 4.33.1'
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cp Discharge.lean signatures.txt lean-toolchain "$work/"
(
  cd "$work"
  export LEAN_PATH="$work" LEAN_NUM_THREADS=1
  lean -j1 -o Discharge.olean Discharge.lean | tee axioms.txt
  diff -u signatures.txt axioms.txt
  leanchecker --fresh -v Discharge | tee replay.txt
  grep -Fqx 'replaying Discharge with --fresh' replay.txt
  python3 -B - <<'PY'
from pathlib import Path
import subprocess
source = Path('Discharge.lean').read_text(encoding="utf-8")
for old, new in [
    ('then 165 else 220', 'then 164 else 220'),
    ('0 < p.s₂ → 2 ≤ p.h', '0 < p.s₂ → 0 ≤ p.h'),
    ('p.h + 3 ≤ p.k', 'p.h + 2 ≤ p.k'),
    ('p.f₁ = 3 ∧ p.h = 3', 'p.f₁ = 2 ∧ p.h = 3'),
    ('36*L.length ≤ 5*total Entry.degree L', '36*L.length < 5*total Entry.degree L'),
]:
    if source.count(old) != 1:
        raise ValueError(old)
    Path('Changed.lean').write_text(source.replace(old, new), encoding="utf-8")
    trial = subprocess.run(['lean', '-j1', 'Changed.lean'], capture_output=True,
                           text=True, timeout=120)
    if (trial.returncode != 1 or 'Changed.lean:' not in trial.stdout
        or not any(msg in trial.stdout for msg in ("omega could not prove", "Tactic `decide` proved"))
        or 'unexpected token' in trial.stdout):
        raise SystemExit((trial.returncode, trial.stdout, trial.stderr))
    print("Rejected altered statement", new)
PY
)
