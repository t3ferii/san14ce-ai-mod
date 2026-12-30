#!/usr/bin/env python
"""훅 답 폭 관문 (사용자 2026-12-25 hookret1225-5 「난 단순히 진단함수만 빼고 싶은건데 이게 여러번 문제를 일으키네」).

원작이 부르는 우리 함수(훅)가 bool·char·short로 답하면 컴파일러는 AL/AX만 채운다. 원작 호출자가 `test eax,eax`로 읽으면 윗자리에 남은
값 때문에 「거절」이 「허용」이 된다. 진단판은 끝에 movzx가 붙어 가려지고 공개판에서만 샌다(공개판 v19.1 건설 규칙, MOD_DEV_LESSONS G19-1).
그래서 모든 훅은 4바이트 이상(int·unsigned·포인터 …)이나 void로 답한다. 원작이 AL만 읽어도 int 0/1은 맞는 답이라 예외가 없다.

  W1  src의 `__fastcall` 함수(정의·선언)는 1·2바이트 형으로 답하지 않는다. auto도 거절한다(폭이 보이지 않는다).
  W2  훅을 거는 호출에 넘기는 같은 파일의 함수는 `__fastcall` 표기가 없어도 같은 규칙을 따른다(x64에서는 같은 호출 규약).

원작을 부르는 형(`using X=bool(__fastcall *)(...)`)은 보지 않는다. 원작이 AL만 채우면 그 형은 1바이트가 맞고, int로 넓히면 반대로 쓰레기를 읽는다.
예외 목록은 두지 않는다. 걸리면 훅의 답을 int로 바꾼다.
    python -B -X utf8 tools/check_hook_returns.py            검사(어기면 1)
    python -B -X utf8 tools/check_hook_returns.py --selftest 가짜 위반을 잡는지 확인
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
NARROW = {'bool', 'char', 'signed char', 'unsigned char', 'char8_t', 'char16_t', 'wchar_t', 'int8_t', 'uint8_t', 'std::int8_t', 'std::uint8_t', 'std::byte',
          'BYTE', 'UCHAR', 'CHAR', 'BOOLEAN', 'INT8', 'UINT8', 'short', 'short int', 'signed short', 'unsigned short', 'unsigned short int', 'int16_t',
          'uint16_t', 'std::int16_t', 'std::uint16_t', 'WORD', 'USHORT', 'SHORT', 'INT16', 'UINT16', 'WCHAR'}
QUALIFIER = r'(?:static|inline|constexpr|const|volatile|extern|friend|virtual|typename|__forceinline|__declspec\([^)]*\)|\[\[[^\]]*\]\])'
TYPE = r'((?:std::)?\w+(?:\s+(?:char|short|int|long))*)'
FASTCALL = re.compile(r'\s__fastcall\s+((?:\w+::)*[\w#]+)\s*\(')
BEFORE = re.compile(TYPE + r'$')
HEAD = re.compile(r'(?:%s\s+)*%s\s+(\w+)\s*$' % (QUALIFIER, TYPE))   # the text of a line before its first parenthesis
BODY = re.compile(r'\([^;{}]*\)\s*(?:noexcept\s*)?\{')
PLACES = re.compile(r'absolute_jump|hook_call|hook_jump|hook_block|add_hook|ROUTE_\w+|replace_pointer|swap_pointer|InterlockedExchangePointer|prepare_\w+|\.u64\(')
TAKEN = re.compile(r'(?:&|<(?:const )?void ?\*>\()\s*(?:\w+::)*(\w+)\s*\)')


def blank_comments(text):
    """// and /* */ comments become spaces (line numbers stay), string and character literals stay."""
    return re.sub(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|//[^\n]*|/\*.*?\*/',
                  lambda m: m.group(0) if m.group(0)[0] in '"\'' else re.sub(r'[^\n]', ' ', m.group(0)), text, flags=re.S)


def narrow_names(files):
    names = set(NARROW)
    for _ in range(3):   # an alias of an alias
        for t in files.values():
            for m in re.finditer(r'\busing\s+(\w+)\s*=\s*([\w: ]+?)\s*;|\btypedef\s+([\w: ]+?)\s+(\w+)\s*;', t):
                name, kind = (m.group(1), m.group(2)) if m.group(1) else (m.group(4), m.group(3))
                if kind in names:
                    names.add(name)
    return names


def plain_definitions(text):
    """{function name: [answer types]} of the definitions that start a line (one walk over the file)."""
    out, at = {}, 0
    for line in text.split('\n'):
        paren = line.find('(')
        if paren > 0 and '__fastcall' not in line[:paren]:
            head = HEAD.match(line[:paren].strip())
            if head and BODY.match(text, at + paren):
                out.setdefault(head.group(2), []).append(re.sub(r'\s+', ' ', head.group(1)))
        at += len(line) + 1
    return out


def answers(text):
    """(place, answer type, name) of every `__fastcall` function. The keyword is found first and the type read just before it: a search
    that starts at every word took 48 s over the long blanks the comments leave."""
    for m in FASTCALL.finditer(text):
        end = m.start()
        while end > 0 and text[end - 1].isspace():
            end -= 1
        head = BEFORE.search(text[max(0, end - 160):end])
        if head:
            yield end - len(head.group(1)), re.sub(r'\s+', ' ', head.group(1)), m.group(1)


def check(sources):
    files = {n: blank_comments(t.replace('\r\n', '\n')) for n, t in sources.items()}
    names, found, seen = narrow_names(files), [], 0
    for n, t in files.items():
        for place, kind, name in answers(t):
            seen += 1
            kind = re.sub(r'^(?:(?:static|inline|const|constexpr|extern|volatile)\s+)+', '', kind)
            if kind in names or kind == 'auto':
                found.append(('W1', n, t.count('\n', 0, place) + 1, '%s %s' % (kind, name)))
        plain = plain_definitions(t)
        for k, line in enumerate(t.split('\n'), 1):
            if not PLACES.search(line):
                continue
            for name in TAKEN.findall(line):
                for kind in plain.get(name, ()):
                    if kind in names or kind == 'auto':
                        found.append(('W2', n, k, '%s %s' % (kind, name)))
    return found, seen


def load():
    return {p.relative_to(ROOT).as_posix(): p.read_text(encoding='utf-8', errors='replace')
            for p in sorted((ROOT / 'src').rglob('*')) if p.suffix in ('.inl', '.h', '.cpp', '.c')}


def selftest():
    def case(code, text, want=1):
        got = [x for x in check({'src/fake.inl': text})[0] if x[0] == code]
        assert len(got) == want, '%s: %d건이어야 하는데 %d건: %s' % (code, want, len(got), text)
    case('W1', 'static bool __fastcall build_permission(Obj force, Obj tile, Obj definition, int policy) { return false; }')   # v19.1
    case('W1', 'static bool __fastcall hook_capture(Obj person,Obj captor) {return false;}')
    case('W1', '[[maybe_unused]] static unsigned char __fastcall merit_file_write(\r\n    Obj remote,int n) {return 0;}')
    case('W1', 'template<unsigned N> static uint16_t __fastcall slot(Obj a) {return 0;}')
    case('W1', 'bool __fastcall forward(Obj);')
    case('W1', '#define HOOK(n) static bool __fastcall hook_##n(Obj a)')
    case('W1', 'using Answer=bool;using Reply=Answer;static Reply __fastcall f(Obj a) {return true;}')
    case('W1', 'typedef unsigned char Answer;static Answer __fastcall f(Obj a) {return 1;}')
    case('W1', 'static auto __fastcall f(Obj a) {return a!=nullptr;}')
    case('W1', 'using Create=bool(__fastcall *)(Obj);static int __fastcall create(Obj a) {return 0;}', 0)   # the original's own type stays
    case('W1', 'static bool *__fastcall f(Obj a) {return nullptr;}static const char *__fastcall g(Obj a) {return "";}', 0)
    case('W1', '// static bool __fastcall old(Obj a)\n/* bool __fastcall older(Obj a) */ static unsigned __fastcall f(Obj a) {return 1;}', 0)
    case('W2', 'static bool plain(Obj a) {return true;}\nvoid go() {absolute_jump(relay,reinterpret_cast<void *>(&plain));}')
    case('W2', 'static bool plain(Obj a);\nstatic void __fastcall go() {absolute_jump(relay,reinterpret_cast<void *>(&other::plain));}', 0)   # a prototype of another one
    case('W2', 'static int plain(Obj a) {return 1;}\nvoid go() {hook_call(1,2,3,reinterpret_cast<void *>(&plain));}', 0)
    print('check_hook_returns selftest passed: 15 cases')


if __name__ == '__main__':
    if '--selftest' in sys.argv:
        selftest()
        sys.exit(0)
    found, seen = check(load())
    for code, name, line, what in found:
        print('%s %s:%d %s: 훅은 int(0/1)로 답합니다. 1·2바이트 답은 공개판에서 윗자리 쓰레기가 남습니다.' % (code, name, line, what))
    if seen < 200:
        print('check_hook_returns: __fastcall 함수를 %d개만 읽었습니다. 표기가 바뀌었는지 보세요.' % seen)
        sys.exit(1)
    if found:
        print('check_hook_returns FAILED: %d건 (docs/MOD_DEV_LESSONS.md G19-1)' % len(found))
        sys.exit(1)
    print('check_hook_returns passed: __fastcall 함수 %d개' % seen)
