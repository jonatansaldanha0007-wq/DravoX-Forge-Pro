#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cmake -S "$ROOT" -B "$ROOT/build-dsp-portable" \
  -DDRAVOX_BUILD_PLUGIN=OFF \
  -DDRAVOX_BUILD_DSP_TESTS=ON \
  -DCMAKE_BUILD_TYPE=Release
cmake --build "$ROOT/build-dsp-portable" --parallel 2
ctest --test-dir "$ROOT/build-dsp-portable" --output-on-failure
python3 "$ROOT/tests/MixAura/validate_dravox_presets.py"
