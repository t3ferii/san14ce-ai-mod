"""기능 설명 사진·영상 넣기 (사용자 2026-12-19 「내가 근데 어떻게 사진이나 그거 넣지?」).

사용자는 <개발 루트>/설치기_사진/ 에 「기능 이름.확장자」로 파일을 넣는다(png jpg bmp gif webp webm mp4 mov mkv avi).
이 도구가 이름을 기능 Id로 바꾸고 installer/media/<Id>.jpg(사진·영상 첫 장면)와 <Id>.mp4(움직이는 것)를 만든다.
다음 build_installer.ps1이 EXE 안에 넣는다. 폴더에서 뺀 파일은 installer/media에서도 빠진다.
한 기능에 여러 장: 「기능 이름.png」「기능 이름 2.png」「기능 이름 3.webm」 → <Id>, <Id>.2, <Id>.3. 하위 폴더는 보지 않는다.

  %LOCALAPPDATA%/san14-media/venv/Scripts/python.exe -X utf8 tools/installer_media.py [--folder <폴더>] [--names]
--names: 기능 이름 목록 파일만 새로 쓴다.

폴더 동기화 (사용자 2026-12-20 「mp4로 변환한거랑 사진 넣었으면 설치기 사진에서 제거해줄래? … 설치기 사진mp4랑 동기화해주던지」): 변환이 끝나면
큰 원본은 휴지통으로 보내고, 폴더에는 설치기에 들어간 것과 똑같은 작은 파일(영상 mp4, 사진 jpg)을 같은 이름으로 둔다. 이미 설치기 자료와
똑같은 파일은 다시 변환하지 않고 그대로 쓴다(되풀이해도 화질이 떨어지지 않는다). 못 넣은 파일은 건드리지 않는다.
"""
import argparse, ctypes, hashlib, json, pathlib, re, subprocess, sys, tempfile, unicodedata

P = pathlib.Path(__file__).resolve().parents[1]
OUT = P / 'installer/media'
STILL = {'.png', '.jpg', '.jpeg', '.bmp'}
MOVING = {'.gif', '.webp', '.webm', '.mp4', '.mov', '.mkv', '.avi'}
LIST = '기능 이름 목록.txt'
LIMIT = 40 * 1024 * 1024


def key(text):
    return re.sub(r'[\W_]+', '', unicodedata.normalize('NFC', text)).lower()


def items():
    rows = json.loads((P / 'development/installer_map.json').read_text(encoding='utf-8'))['items']
    return [r for r in rows if not r['retired'] and r['section'] != 'compat']


def safe(label):   # 파일 이름에 쓸 수 없는 글자를 뺀다
    return re.sub(r'\s+', ' ', re.sub(r'[\\/:*?"<>|]', ' ', label)).strip()


def write_names(folder):
    tabs = {}
    for r in items():
        tabs.setdefault(r['tab'], []).append(safe(r['label']))
    text = ['이 폴더에 사진이나 영상을 넣으세요. 파일 이름은 아래 기능 이름과 같게 쓰세요.',
            '예: 시나리오 편집기.webm', '여러 장이면 이름 뒤에 번호를 쓰세요. 예: 시나리오 편집기 2.png', '형식: png jpg gif webp webm mp4', '넣지 않은 기능은 설치기에 아무것도 나오지 않습니다.', '']
    for tab, labels in tabs.items():
        text += ['[' + tab + ']', *labels, '']
    (folder / LIST).write_text('\r\n'.join(text), encoding='utf-8-sig', newline='')


def find(stem, rows):
    k = key(stem)
    exact = [r for r in rows if k in (key(r['label']), key(r['section'] + '.' + r['key']))]
    if exact:
        return exact
    return [r for r in rows if len(k) >= 3 and k in key(r['label'])]   # 이름 일부만 적었으면 하나뿐일 때만 쓴다


def match(stem, rows):   # (기능 줄들, 몇 번째 장). 번호까지 이름인 기능을 먼저 본다
    hit, tail = find(stem, rows), re.fullmatch(r'(.+?)[ _(]+([2-9]|1[0-9]|20)\)?', stem)
    if hit or not tail:
        return hit, 1
    return find(tail.group(1), rows), int(tail.group(2))


def recycle(path):   # 휴지통으로 (되살릴 수 있다). 실패하면 예외
    class Op(ctypes.Structure):
        _fields_ = [('hwnd', ctypes.c_void_p), ('func', ctypes.c_uint), ('source', ctypes.c_wchar_p), ('target', ctypes.c_wchar_p),
                    ('flags', ctypes.c_ushort), ('aborted', ctypes.c_int), ('maps', ctypes.c_void_p), ('title', ctypes.c_wchar_p)]
    op = Op(None, 3, str(path.resolve()) + '\0', None, 0x40 | 0x10 | 0x4 | 0x400, 0, None, None)   # FO_DELETE, ALLOWUNDO, 묻지 않음
    code = ctypes.windll.shell32.SHFileOperationW(ctypes.byref(op))
    if code or op.aborted or path.exists():
        raise OSError('휴지통으로 보내지 못함 (%d)' % code)


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    a = argparse.ArgumentParser()
    a.add_argument('--folder', type=pathlib.Path, default=P.parent / '설치기_사진')
    a.add_argument('--names', action='store_true')
    a = a.parse_args()
    a.folder.mkdir(exist_ok=True)
    write_names(a.folder)
    if a.names:
        return 0
    import imageio_ffmpeg
    from PIL import Image
    ffmpeg = imageio_ffmpeg.get_ffmpeg_exe()

    def run(*args):
        r = subprocess.run([ffmpeg, '-v', 'error', '-y', *map(str, args)], capture_output=True, text=True, encoding='utf-8', errors='replace')
        if r.returncode:
            raise RuntimeError(r.stderr.strip()[-300:])

    def still(image, path):
        image = image.convert('RGBA')
        page = Image.new('RGB', image.size, (29, 25, 23))
        page.paste(image, mask=image.getchannel('A'))
        page.thumbnail((1280, 1280), Image.LANCZOS)
        page.save(path, quality=86, optimize=True)

    x264 = ['-an', '-vf', "scale='trunc(min(960,iw)/2)*2':-2:flags=lanczos,format=yuv420p", '-r', '30', '-c:v', 'libx264', '-preset', 'slow', '-crf', '26', '-movflags', '+faststart']
    rows, made, bad, sources = items(), {}, [], {}
    OUT.mkdir(parents=True, exist_ok=True)
    ready = {digest(f): f for f in OUT.iterdir() if f.suffix == '.mp4' or f.suffix == '.jpg' and not f.with_suffix('.mp4').exists()}
    with tempfile.TemporaryDirectory() as temp:
        temp = pathlib.Path(temp)
        for src in sorted(a.folder.iterdir()):
            ext = src.suffix.lower()
            if src.name == LIST or not src.is_file():
                continue
            if ext not in STILL | MOVING:
                bad.append(src.name + ': 쓸 수 없는 형식'); continue
            hit, number = match(src.stem, rows)
            if len(hit) != 1:
                bad.append(src.name + (': 맞는 기능 이름 없음' if not hit else ': 여러 기능과 맞음 - ' + ', '.join(r['label'] for r in hit[:4]))); continue
            ident = hit[0]['section'] + '.' + hit[0]['key'] + ('' if number == 1 else '.%d' % number)
            if ident in made:
                bad.append(src.name + ': 같은 기능에 파일이 둘 - ' + made[ident]); continue
            jpg, mp4 = temp / (ident + '.jpg'), temp / (ident + '.mp4')
            done = ready.get(digest(src)) if ext in ('.jpg', '.mp4') else None
            if done and done.with_suffix('.jpg').exists():   # 이미 변환된 파일
                jpg.write_bytes(done.with_suffix('.jpg').read_bytes())
                if ext == '.mp4':
                    mp4.write_bytes(done.read_bytes())
                made[ident], sources[ident] = src.name, src
                continue
            try:
                animated = ext in MOVING
                if ext in STILL | {'.gif', '.webp'}:
                    with Image.open(src) as im:
                        count = getattr(im, 'n_frames', 1)
                        animated = count > 1
                        still(im, jpg)
                        if animated:   # gif·webp: 장면마다 시간이 달라서 목록으로 넘긴다
                            lines = []
                            for i in range(count):
                                im.seek(i)
                                name = temp / ('f%05d.png' % i)
                                frame = im.convert('RGBA'); page = Image.new('RGB', frame.size, (29, 25, 23))
                                page.paste(frame, mask=frame.getchannel('A')); page.save(name, compress_level=1)
                                lines += ["file '%s'" % name.as_posix(), 'duration %.3f' % (max(20, im.info.get('duration', 100) or 100) / 1000)]
                            lines.append(lines[-2])
                            (temp / 'frames.txt').write_text('\n'.join(lines), encoding='utf-8')
                            run('-f', 'concat', '-safe', '0', '-i', temp / 'frames.txt', *x264, mp4)
                            for f in temp.glob('f*.png'):
                                f.unlink()
                else:
                    run('-i', src, *x264, mp4)
                    run('-i', mp4, '-frames:v', '1', temp / 'first.png')
                    with Image.open(temp / 'first.png') as im:
                        still(im, jpg)
            except Exception as e:
                bad.append('%s: 바꾸지 못함 - %s' % (src.name, e)); jpg.unlink(missing_ok=True); mp4.unlink(missing_ok=True); continue
            made[ident], sources[ident] = src.name, src
        for old in OUT.iterdir():
            if old.suffix in ('.jpg', '.mp4'):
                old.unlink()
        for ident in made:
            for ext in ('.jpg', '.mp4'):
                f = temp / (ident + ext)
                if f.exists():
                    (OUT / f.name).write_bytes(f.read_bytes())
    freed = 0
    for ident, src in sources.items():   # 폴더를 설치기 자료와 같게
        out = OUT / (ident + '.mp4')
        out = out if out.exists() else OUT / (ident + '.jpg')
        keep = src.with_suffix(out.suffix)
        if src.suffix.lower() == out.suffix and digest(src) == digest(out):
            continue
        if keep != src and keep.exists():
            bad.append(src.name + ': 같은 이름의 %s가 이미 있어 정리하지 않음' % keep.name); continue
        size = src.stat().st_size
        try:
            recycle(src)
        except OSError as e:
            bad.append('%s: %s' % (src.name, e)); continue
        keep.write_bytes(out.read_bytes()); freed += size - keep.stat().st_size
        print('정리 %s → %s' % (src.name, keep.name))
    if freed:
        print('원본은 휴지통으로 보냄, %.0f MB 줄어듦' % (freed / 1e6))
    total = sum(f.stat().st_size for f in OUT.iterdir())
    for ident, name in made.items():
        print('넣음 %s → %s' % (name, ident))
    for line in bad:
        print('못 넣음 ' + line)
    print('기능 %d개, 자료 %d개, %.1f MB' % (len({'.'.join(i.split('.')[:2]) for i in made}), len(made), total / 1e6))
    if total > LIMIT:
        print('설치기가 너무 커집니다(40 MB 넘음). 영상을 줄이세요.')
        return 1
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
