#!/bin/bash
# Runs the gameplay self-tests of build/spati in parallel, each capped at 60 s, and prints their results.
cd "$(dirname "$0")/.."; rm -f build/test_*.log
for t in ${@:-trek,0 trek,1 trek,2 trek,3 crosstest slopetest steertest worldtest selftest vehtest biketest}; do ( perl -e 'alarm 60; exec @ARGV' ./build/spati $t > build/test_$t.log 2>&1; echo "$t exit $?" ) & done; wait
rm -f shots/*test.png shots/trek*.png; grep -hE "test|NOT MOVING|FAIL|fail|shader|gl error" build/test_*.log | cut -c1-240
