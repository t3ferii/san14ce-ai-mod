#!/bin/sh
# 시안 규칙 검사를 나눠 동시에 돌린다: sh tools/map_mock/check_all.sh <world.json> <결과 폴더>. 하나라도 틀리면 1로 끝난다
D=$(dirname "$0"); P="전체지도훑기 전체지도 고르기1 고르기2 $(node -e "console.log(require(require(\"path\").resolve(process.argv[1])).BATTLES.map(b=>b.id).join(\" \"))" "$D/algo.js")"
rm -f "$2"/check_*.txt; n=0
for p in $P; do node "$D/check.js" "$1" $p > "$2/check_$p.txt" 2>&1 & n=$((n+1)); [ $((n%6)) = 0 ] && wait; done; wait
bad=0; for p in $P; do tail -1 "$2/check_$p.txt" | grep -q "모두 맞음" || { bad=1; echo "[$p]"; grep -h "틀림\|Error\|^ *at " "$2/check_$p.txt" | head -${MAXL:-12}; }; done
[ $bad = 0 ] && echo "모두 맞음 ($n 묶음)"; exit $bad
