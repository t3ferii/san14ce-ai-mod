"""배포물에 토큰·비밀번호 같은 비밀 값이 들어가는 것을 막는다 (사용자 2026-12-19 「배포할때 내 깃헙 토큰이 올라가면 안돼」).

  python -X utf8 tools/check_secrets.py                  저장소가 추적하는 파일 + 아직 추적하지 않는 새 파일
  python -X utf8 tools/check_secrets.py <파일·폴더·ZIP>…   그 안의 모든 파일(ZIP 속과 EXE 안의 UTF-16 글자 포함)
찾으면 파일과 종류만 말하고(값은 찍지 않는다) 1로 끝난다. 같은 무늬를 ~/.claude/hooks/san14_guard.py가 커밋·푸시 전에 본다.
"""
import base64, io, pathlib, re, subprocess, sys, zipfile

P = pathlib.Path(__file__).resolve().parents[1]
KINDS = {
    'GitHub 토큰': rb'github_pat_[A-Za-z0-9_]{20,}|gh[pousr]_[A-Za-z0-9]{30,}',
    'API 키': rb'sk-ant-[A-Za-z0-9_\-]{20,}|AIza[A-Za-z0-9_\-]{35}|AKIA[A-Z0-9]{16}',
    '디스코드 웹훅': rb'discord(?:app)?\.com/api/webhooks/\d+/[A-Za-z0-9_\-]{20,}',
    '개인 키': rb'-----BEGIN (?:[A-Z]+ )*PRIVATE KEY-----\s+[A-Za-z0-9+/=]{40}',
    '서버 비밀 값': rb'(?:GITHUB_TOKEN|CLOUDFLARE_API_TOKEN|CF_API_TOKEN)["\']?\s*[=:]\s*["\']?[A-Za-z0-9_\-]{30,}',
}
RX = {k: re.compile(v) for k, v in KINDS.items()}
NAMES = re.compile(r'(?:^|/)(?:\.dev\.vars[^/]*|\.env(?:\.[^/]*)?|fable_key\.txt|\.git-credentials|wrangler-account\.json|credentials\.json)$', re.I)


def scan(name, data, depth=0):
    hits = []
    if NAMES.search(name.replace('\\', '/')):
        hits.append((name, '비밀 값을 두는 파일'))
    views = [data]
    if b'\0' in data:   # EXE·ini 안의 UTF-16 글자
        views += [data[0::2], data[1::2]]
    for kind, rx in RX.items():
        if any(rx.search(v) for v in views):
            hits.append((name, kind))
    if name.lower().endswith('.s14scn'):   # map1225-14: what the long base64 lines hold (map cells, pictures) is looked at too
        for m in re.finditer(rb'[A-Za-z0-9+/]{200,}', data):
            inside = base64.b64decode(m[0][:len(m[0]) // 4 * 4])
            hits += [(name + '!풀어 낸 자료', kind) for kind, rx in RX.items() if rx.search(inside)]
    if depth < 3 and data[:4] == b'PK\x03\x04':
        with zipfile.ZipFile(io.BytesIO(data)) as z:
            for i in z.infolist():
                if not i.is_dir():
                    hits += scan(name + '!' + i.filename, z.read(i), depth + 1)
    return hits


def files(args):
    if not args:
        out = subprocess.run(['git', '-C', str(P), 'ls-files', '-z', '--cached', '--others', '--exclude-standard'], capture_output=True, check=True).stdout
        return [P / n for n in out.decode('utf-8').split('\0') if n and (P / n).is_file()]
    found = []
    for a in map(pathlib.Path, args):
        if not a.exists():
            raise SystemExit('없는 경로: %s' % a)
        found += [a] if a.is_file() else [f for f in a.rglob('*') if f.is_file()]
    return found


def check(args=()):
    every = files(list(args))
    hits = [h for f in every for h in scan(str(f), f.read_bytes())]
    for name, kind in hits:
        print('비밀 값 발견: %s (%s)' % (name, kind))
    if hits:
        raise SystemExit('배포를 멈춥니다. 위 파일에서 값을 지우고, 이미 밖에 나간 값이면 새로 발급하세요.')
    print('비밀 값 없음: 파일 %d개' % len(every))


if __name__ == '__main__':
    check(sys.argv[1:])
