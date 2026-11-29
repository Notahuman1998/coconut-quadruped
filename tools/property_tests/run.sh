#!/bin/sh
# Run every property test on your laptop (no robot needed):
#
#   tools/property_tests/run.sh                    everything
#   tools/property_tests/run.sh wake               only C++ tests whose name contains "wake"
#   tools/property_tests/run.sh --cases 2000       more random cases per test (default 300)
#   .pio/property_tests/props NAME --seed S --size Z   replay one failing case (printed on failure)
#
# Part 1: C++ tests of the real servo / move / Studio code against a fake servo chip (props.cpp)
# Part 2: JavaScript tests of the Studio's kinematics maths (kinematics.test.js, needs node)
# Part 3: tests that read the source code for broken wiring (wiring.py, needs python3)
cd "$(dirname "$0")/../.." || exit 1
mkdir -p .pio/property_tests
clang++ -std=c++17 -O1 -w -Itools/property_tests/shim -Itools/servo_stress/shim -Iinclude -Iinclude/movements \
  tools/property_tests/props.cpp -o .pio/property_tests/props || exit 1

status=0
.pio/property_tests/props "$@" || status=1

case "$1" in
  ""|--cases)   # only the full run also does parts 2 and 3
    echo
    if command -v node >/dev/null 2>&1; then node tools/property_tests/kinematics.test.js || status=1; else echo "(skipped the kinematics tests: node is not installed)"; fi
    echo
    if command -v python3 >/dev/null 2>&1; then python3 -I tools/property_tests/wiring.py || status=1; else echo "(skipped the wiring test: python3 is not installed)"; fi
    ;;
esac
exit $status
