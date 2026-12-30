# 동작에서 고른 장만 그려 한 장으로 모은다: bash acts.sh <그림 폴더> <부대...>
OUT=$1; shift; M="C:/SAN14Dev/육지부대_모델/모델2"; B="/c/Program Files/Blender Foundation/Blender 5.3/blender.exe"
one(){ mkdir -p $OUT/a_$1; rm -f $OUT/a_$1/*; "$B" -b --factory-startup -t 2 --python-exit-code 1 --python play.py -- "$M/$1.npz" $1 $OUT/a_$1 ${K:-3,9,13,18} 0 2>&1 | grep -E "Error|line [0-9]" | cut -c1-200; }
n=0; for u in "$@"; do one $u & n=$((n+1)); [ $((n%4)) = 0 ] && wait; done; wait
