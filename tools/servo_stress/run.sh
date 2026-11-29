#!/bin/sh
# Build and run the servo stress replay on the laptop (no robot needed).
cd "$(dirname "$0")/../.." || exit 1
mkdir -p .pio/servo_stress
clang++ -std=c++17 -O1 -w -Itools/servo_stress/shim -Iinclude -Iinclude/movements \
  tools/servo_stress/stress.cpp -o .pio/servo_stress/stress && .pio/servo_stress/stress "$@"
