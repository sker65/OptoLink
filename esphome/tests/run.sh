#!/bin/sh
# Host tests for the vitoconnect protocol layer (no hardware needed).
# Usage: esphome/tests/run.sh [component_dir]   (default: ../components/vitoconnect)
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
COMP=${1:-$HERE/../components/vitoconnect}
OUT=${TMPDIR:-/tmp}/vitoconnect_tests
${CXX:-c++} -std=c++17 -Wall -Wno-unused-variable -g -fsanitize=address,undefined \
  ${VERBOSE:+-DVITO_TEST_VERBOSE} \
  -I "$HERE/stubs" -I "$COMP" \
  "$HERE/test_p300.cpp" \
  "$COMP/vitoconnect_optolink.cpp" "$COMP/vitoconnect_optolinkDP.cpp" "$COMP/vitoconnect_optolinkP300.cpp" \
  -o "$OUT"
"$OUT"
