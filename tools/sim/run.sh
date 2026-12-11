#!/bin/bash
# run.sh [-g] CH...: each chapter three times over, in parallel
cd "$(dirname "$0")"; G=""; [ "$1" = "-g" ] && { G=-g; shift; }
T=$(mktemp -d)
for c in "$@"; do for s in 1 2 3; do (timeout 170 ./sim $c $G -t 1500 -s $s > $T/$(printf %02d $c).$s 2>&1 || true) & done; done 2>/dev/null; wait 2>/dev/null
cat $T/* | grep -v "enemy type"; rm -rf $T
