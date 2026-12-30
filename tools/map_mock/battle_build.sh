# bash tools/map_mock/battle_build.sh <전장 id> <base4.json> <작업 폴더> [그림] (ATLAS=화면 그림 묶음 2쪽 파일이면 작은 지도도): 배율맵 시안 -> 게임에 넣을 .s14scn (map1223-61). 저장소 맨 위에서 돌린다
set -e
ID=$1 BASE=$2 OUT=$3 WORLD=${WORLD:-C:/SAN14Dev/지도_시안/자료/world.json} HERE=$(pwd -W 2>/dev/null || pwd)
PERF="$(tr -d '\r\n' < /c/SAN14Dev/game_root.txt)/AI_TacticsMod/data/performance"
V="C:/Program Files/Microsoft Visual Studio/18/Community/VC/Tools/MSVC/14.51.36231" K="C:/Program Files (x86)/Windows Kits/10" N=10.0.26100.0
node tools/map_mock/battle_sheet.js "$WORLD" $ID $OUT/$ID.sheet $OUT/base.bin
( export INCLUDE="$V/include;$K/Include/$N/ucrt;$K/Include/$N/shared;$K/Include/$N/um" LIB="$V/lib/x64;$K/Lib/$N/ucrt/x64;$K/Lib/$N/um/x64" MSYS2_ARG_CONV_EXCL='*'
  "$V/bin/Hostx64/x64/cl.exe" /nologo /W4 /WX /wd4505 /utf-8 /O2 /MT /std:c++17 /EHsc $HERE/tools/map_mock/battle_ground.cpp /Fo$OUT/ /Fe$OUT/battle_ground.exe /link kernel32.lib d3d11.lib ) &
node tools/map_mock/battle_ops.js "$WORLD" "$BASE" $ID $OUT/$ID.sheet $OUT/$ID.s14scn
wait $!
$OUT/battle_ground.exe "$PERF/terrain_ctrl.bin" "$PERF/terrain_height.bin" $OUT/base.bin $OUT/$ID.sheet $OUT/$ID.s14scn ${4:--} ${ATLAS:-}
node tools/map_mock/battle_around.js "$WORLD" $ID $OUT/$ID.s14scn   # 시작 전 화면의 둘레 지도(map1223-73)
