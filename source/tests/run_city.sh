#!/bin/sh

H=$1; D=$2; S=$(dirname "$0")/city; bad=0
for t in $S/*.txt; do n=$(basename $t .txt); c=${n%%-*}      
    [ -f $D/$c.city ] || { echo "missing: $D/$c.city (see test/city/make_scenes.sh)"; bad=1; continue; }
    W=$S/$n.water; [ -f $W ] && export HOST_WATER=$(cat $W) || unset HOST_WATER      
    $H $D/$c.city -city $t | tail -1 | grep -q " city ok" || { echo "FAILED: $n"; $H $D/$c.city -city $t | grep -a "FAIL\|CITY" | head -8; bad=1; }
done
[ $bad = 0 ] && echo "scenes of the real map: all ok"
exit $bad
