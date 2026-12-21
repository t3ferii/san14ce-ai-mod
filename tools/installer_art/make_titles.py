"""설치기 제목 글자 그림(흰 글자, 투명 배경): 나눔명조 ExtraBold(SIL OFL 1.1). 글꼴 파일은 설치기에 넣지 않는다.
  <san14-media venv>/python make_titles.py"""
import os, pathlib
from PIL import Image, ImageDraw, ImageFont

OUT = pathlib.Path(__file__).resolve().parents[2] / 'installer/art'
NAME = 'NanumMyeongjoExtraBold.ttf'
FOLDERS = (pathlib.Path(os.environ['WINDIR'], 'Fonts'), pathlib.Path(os.environ['LOCALAPPDATA'], 'Microsoft/Windows/Fonts'))
font = ImageFont.truetype(str(next(d / NAME for d in FOLDERS if (d / NAME).exists())), 88)
for out, text in (('title', 'AI 모드 설치 관리자'), ('title_report', '버그 제보 · 건의')):
    mask = Image.new('L', (int(font.getlength(text)) + 8, 112), 0)
    ImageDraw.Draw(mask).text((4, 8), text, font=font, fill=255)
    im = Image.new('RGBA', mask.size, (255, 255, 255, 0))
    im.putalpha(mask)
    im.save(OUT / (out + '.png'), optimize=True)
    print(out, im.size)
