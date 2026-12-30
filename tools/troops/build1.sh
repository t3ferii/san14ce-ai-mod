# 부대를 깎고 네 방향 그림을 그린다(셋씩 함께): bash build1.sh <그림 폴더> <부대...>
OUT=$1; shift; M="C:/SAN14Dev/육지부대_모델/모델2"; B="/c/Program Files/Blender Foundation/Blender 5.3/blender.exe"
one(){ uv run --no-project --with numpy --with pillow python -X utf8 carve.py $1 2>&1 | tail -4 && "$B" -b --factory-startup -t 2 --python-exit-code 1 --python show.py -- "$M/$1.npz" "$OUT/u_$1.png" 2>&1 | grep -E "Error|line [0-9]" | cut -c1-200; }
n=0; for u in "$@"; do one $u & n=$((n+1)); [ $((n%3)) = 0 ] && wait; done; wait
