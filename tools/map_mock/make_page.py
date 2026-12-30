# -*- coding: utf-8 -*-
"""시안 화면 만들기: python -X utf8 tools/map_mock/make_page.py <world.json> <출력.html>
결과에는 원작 지도 자료가 들어 있다. 저장소에 넣거나 외부에 올리지 않는다."""
import sys
from pathlib import Path
H=Path(__file__).parent;r=lambda p:Path(p).read_text(encoding='utf-8')
Path(sys.argv[2]).write_text(r(H/'page.html').replace('/*ALGO*/',r(H/'algo.js')).replace('/*DATA*/',r(sys.argv[1]).replace('</','<\\/')),encoding='utf-8')
