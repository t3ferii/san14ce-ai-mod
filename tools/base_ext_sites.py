"""Makes src/base_ext_sites.inl: every place of the original that limits gates to 52..61 (development/archive/docs_20261227/BASE_EXT_CREATE.md 6-6).

Read-only on the game: it greps the Ghidra extract (tools/ghidra_full.py) for the functions, then disassembles them from the unpacked
analysis copy with dumpbin and takes the instructions by shape. Run again after a Steam update:
    python -X utf8 tools/gen_signatures.py addid <new functions> --apply   (the tool prints the missing ids)
    python -X utf8 tools/base_ext_sites.py --apply
Kinds: Read   slot -> gate pointer: cmp slot,0Ah ... mov r,[world+slot*8+DED8] reads the longer table behind the world object (always in)
       Range  a loop over the whole gate table (gate list window, yearly gate step) walks the longer table (always in)
       Class  number-34h < 10, Slot  slot-1 < 10, Limit  number-1 < 3Dh and alike: one more number (only while a new gate exists)
       Clamp  min(number,3Dh): the cmov becomes a nop                                              (only while a new gate exists)
       Count Near Fill  the two arrays of 62 base numbers    Ai  the 62 x 62 table of 32D90 becomes ours, 127 wide   (while a new base exists)
       City   number -> city: cmp number,33h ... mov r,[world+number*8+DD38] reads our own table of 128 cities       (only while a new city exists)
       CityRange  a loop over the whole city table walks that table; Style  the 3D model table by city number        (only while a new city exists)
       Owner  242340 alone writes the city an area is under now (area +35h) and cuts the number to 33h: the cmov becomes a nop   (the same time)
src/base_ext_checks.inl (baseid-42): "is this number a city" (cmp number,33h and alike), "... a base" (number-1 < 3Dh), "... a troop"
(officer place-3Eh < 500). New cities count down from 127 and new gates up from 62, so no constant can say it: the instructions around each
compare move to a relay that asks a table for the numbers above 61 (native_base_checks.inl).
"""
import argparse,collections,glob,pathlib,re,struct,subprocess,sys
from concurrent.futures import ThreadPoolExecutor
ROOT=pathlib.Path(__file__).resolve().parents[1]
EXE=ROOT/'build/ui_native_analysis/editor83_b25953386/game.exe.unpacked.exe'
OUT=ROOT/'src/base_ext_sites.inl';OUT2=ROOT/'src/base_ext_checks.inl'
NEW=40                     # gates this build can add: 62 .. 61+NEW (kNewGates). The list holds the bytes for all of them; the DLL works out the
                           # ones for the gates a game has (native_base_wide.inl wide_bytes)
TABLE=0x87288              # size of the world object = where our longer gate table starts
SLOTS=0x33                 # number = slot + 33h
CITIES=TABLE+(11+NEW)*8    # our city table: 256 pointers behind the longer gate table
LASTCITY=0x7F              # the compares are signed bytes
# Places with their own hook (native_base_ext.inl / native_base_create.inl), and places left as they are.
SKIP_FUNCTIONS={0x233FF0,0x234570,0x333450};SKIP_SITES=set()
# min(x,3Dh) on a base number (officer +E2, corps and force goals) and x-1 < 3Dh on a base number; read one by one 2026-12-18. The other
# functions with 3Ch/3Dh/3Eh are not base numbers (minutes, 62-wide tables, 61x61 pairs).
CLAMP='2196C0 226DB0 242340 261840 26E290 2727F0 273100 283F0 28D20 2DD230 2E3020 2E9980 2FA7C0 2FAFD0 2FC080 2FC980 321990 3A5B70 3B4E40 5B9820 5B9A70 5BD160 60F430 6167E0 631AE0 6458A0 645F80 6C0C20 823E50 85F70'.split()
LIMIT='22B360 235530 231C50 231E70 233A10 233DA0 2340D0 234150 2341C0 234250 2342C0 234AB0 26E290 273100 2E5DA0 310560 335390 3353E0 336C60 4CAE70 554D60 6D310 75BF90 75C5A0 766BD0 90110 C31B0'.split()
RANGE={0x8E9F8A:0,0x8E9F91:1,0x8E9FED:1,0x4C843A:0,0x4C8441:1,0x4C84AF:1}   # the loops' start (+DED8) and end (+DF30)
LIMIT_AT={0x22E232:(0x3E,),0x22E24D:(0x3E,),0x2CC95B:(0x3D,)}   # cmp r,3Eh / cmp r,3Dh: building or cell number is a base
# Arrays of one entry per base number, found by following every read of base +4Eh and officer +E2h (2026-12-18): the list of 62 shuffled numbers
# 412B30 makes for a sort, and the 62 distances u16 at 2781210 (cleared and filled by 6BD530, shown by 1B7130 and 35D700), which the DLL keeps in
# a table of its own then. Near = lea r,[that table]; Fill = the clear writes 8 bytes a step instead of 2, so the same loop reaches number 127.
EXTRA={0x412E3D:('Count',0x412B30,'BA3E000000','BA80000000'),0x6BD578:('Fill',0x6BD530,'6644893408','4C89348190'),
       0x1B72A3:('Near',0x1B7130,'4C8D25669F5C02','4C8D2500000000'),0x35D70A:('Near',0x35D700,'488D0DFF3A4202','488D0D00000000'),
       0x6BD567:('Near',0x6BD530,'488D0DA23C0C02','488D0D00000000'),0x6BD91C:('Near',0x6BD530,'488D15ED380C02','488D1500000000'),0x6BD9C7:('Near',0x6BD530,'488D1542380C02','488D1500000000')}
EXTRA.update({0x33A49:('Ai',0x32D90,'41B8103C0000','41B800000100'),0x33A4F:('Ai',0x32D90,'488D357A53B601','488D3500000000'),0x34564:('Ai',0x32D90,'4C8D056548B601','4C8D0500000000')})
EXTRA.update({a:('Ai',0x32D90,x,x[:-2]+'7F') for a,x in {0x33B21:'486BC23E',0x33B39:'486BC13E',0x3455D:'486BC13E',0x345AA:'486BC23E'}.items()})
EXTRA.update({a:('Style',f,'83F932','83F97E') for a,f in {0x1C57C0:0x1C57B0,0x1C6496:0x1C6460,0x1CEDC7:0x1CECA0}.items()})
EXTRA.update({0x1C57C7:('Style',0x1C57B0,'488D0DD2DD8501','488D0D00000000'),0x1C649D:('Style',0x1C6460,'488D0DFCD08501','488D0D00000000'),0x1CEDCE:('Style',0x1CECA0,'488D0DCB478501','488D0D00000000')})
# 1FC530: the area's owner byte against esi = 33h; two bytes of room, so it never falls back and our table has a row for every byte value.
EXTRA[0x1FC6EA]=('City',0x1FC530,'3BFE770A','85FF720A')
EXTRA[0x24235F]=('Owner',0x242340,'0F4FC1','0F1F00')
# 333450 itself is skipped (own hooks), this read of the area's city in it is not: cmp eax,33h / ja / mov ecx,eax / mov rax,[world] / mov rcx,[rax+rcx*8+DD38h].
EXTRA[0x3336B1]=('City',0x333450,'83F83377138BC8488B05A1D84402488B8CC838DD0000','83F87F77138BC8488B05A1D84402488B8CC820740800')
KINDS=['Read','Range','Class','Slot','Limit','Clamp','Count','Near','Fill','Ai','City','CityRange','Style','Owner']
# Functions that walk the whole city table (+DD38 .. +DED8) and ask each city whether it is alive. Not the lifetime of the world (328390 331710
# 331FE0 333B40 3271F0 32C1F0: the DLL does those steps for its cities itself).
CITY_RANGE='225BB0 225C50 2906E0 291710 305390 3AC480 346BB0 357E00 446940 44D7F0 617370 4C7E20 4EB460 8894B0 8E94B0'.split()
# The end of a walk has functions of its own: 225DA0 for 225BB0, 225E10 for 225C50 (2026-12-18: 225E10 was left out, the cities of a force were
# walked past the end of our table, 22C410 crashed with the first new city).
CITY_RANGE+=['225DA0','225E10']
# number -> city in leaf functions: they have no unwind data, so neither the Ghidra text nor the search below finds them.
CITY_LEAF='40060 22C290 346B30 34BA70 357D60 35DFE0 3E4530 3E4690 4113E0 5716F0'.split()
# Every other place with a +DD38 / +DED8 (and the next entry, +DD40 / +DEE0) in the code, read one by one; collect() stops at one that is neither
# changed nor here. The address is the constant's own.
LEFT={int(a,16):why for why,places in {
    'a pointer minus the table: object -> number; the entries of 22F5B0 22F7D0 and these have their own hook, or read the number elsewhere':
        '224C28 224DC8 225876 2258D6 22F5BA 22F7DA 2349BE 235600 2359D0',
    'a constant number 47..51':
        '230159',
    'the provinces, whose table ends where the cities begin':
        '2ACF43 2ACFC4 2AD159 2AD294 2B71AA 2B728C 34A325 34A353 358278 3582AD 35CAB5 35CAE3 4245AE 4245DE 52273D 522884 8EB63C 8EB673 8F8251 8F8346 91DF07 91DF9A 337917',
    'the life of the world (made, cleared, loaded, saved, deleted): the DLL does those steps for its own bases':
        '3223C4 32241E 323472 323491 327268 32726F 327558 32865A 328AE4 32C26B 32C326 332068 33206F 332369 332657 33265E 33294B 332952 332977 333C02 333C09 33759A 33759F',
    'own hook in 333450 (native_base_ext.inl)':
        '33353E 33357A',
    'screens and the save header with fixed arrays of 51 cities / 10 gates, before a game runs':
        '31D48F 5ADA4A 5ADB01 5ADB14 5ADDDA 5ADE91 5ADEA4 5BD1BC 5BD1C6 5BD28D 5BD47A 5BD674 5BF0FC 5BF13F 60709D 607160 607172 60E238 60E29E 60E30F 60E3B1 60E3F4 60F521 60F5F3 62AFAB 640DEE 640EBE 641064 645B23 645CB8 645CD3 6587F3 65884E',
    'which corps holds each of 0..51, before and after a change of corps (6BAED0, 6BF150 -> 6782C0): a new city is not in the list, so its change alone does not clear the note':
        '6BAEF3 6BAF4F 6BF173 6BF1F5',
}.items() for a in places.split()}
CITY_RANGE_NOT={0x4C843A,0x8E9F8A,0x8EB63A,0x8EB671}      # the gate loop behind it, the provinces' end
# Reads whose bound stands elsewhere: only the table changes, the bound is one of CHECKS.
CITY_FAR={0x2CBC0+0x5F9,0x1FC530+0x1BE,0x2AAC40+0x3D,0x403C40+0xA8,0x4466E0+0x147,0x1B2590+0x118}
# "a city, else a gate" in one compare (baseid-51, 「관문 이름이랑 그게 안뜬다」): widened to 7Fh it took the new gates (62 up) for cities that are not there.
# These ask the table like CHECKS; of the widened compares they are the ones whose other way does not read city 0 (927712 and 2ABC4F only meet cities).
CITY_ASK={0x1A0225,0x1ADF51,0x1F0BC7,0x2ABBCC,0x6D923C,0x6D9382}
CITY_SAME={0x2300E0+0x75}                                  # a constant number 47..51
# Every compare of a city number that decides something else than the table read above, read one by one 2026-12-18 (force numbers have the same
# bound 33h: 22E650 22E690 22E870 22E450 are forces). Four name fallbacks (40AB72 40AF20 40BF39 40CB69) have no room for a jump and stay.
CHECKS="""1FAA0+1B4 2CBC0+76+3D5 2E410+6C 30EF0+4F9+1499+17F4+1815 32D90+3E8+539+D66+11D9+1642+1CD6+23B9 35A70+2BA 362D0+1AE+1CE 3DF60+133 43A50+173+191+22F+24D
54F50+C1 55310+22F+245+574 61D30+D9 61F10+7FC 66AE0+404+41E 69AB0+5BA+609 70FB0+10F 717D0+202+21F+261 8B190+1172 99A40+CE8 9F410+3E+16A+1F3 9F670+79+E2
AAEA0+48 AB8C0+63 B19B0+C+20+47+5D B4A40+196+EB8 C2640+14+28+49+5C C2AB0+16 C2C60+2F+3A+5F+71 CF840+9A+253 16AFE0+CA 16B180+386 16B940+BB 16BB00+C4
16C830+26A 170D80+1A7 170FF0+E8 171820+678+BEB+D51+1184 173200+3D1 173950+74 173DD0+154+221 1754D0+5E+302 176F10+28B 1772D0+1CE 177B30+81+96+263+2A2
1788B0+20B 178DF0+289 179210+155 179420+34B 1798B0+129 179DE0+81+367+748+852 17E690+118 17E9A0+7D 19CFD0+63 1A2650+1F0+368+4C7 1A5040+5A 1A5590+66
1B2590+19E+1A3+F4 1BA7B0+52F 1EA660+192 1F2EF0+1B9 1F3840+1B8 1F60F0+124 1F67B0+1B7 1F77D0+163 1F7AF0+184 1FD930+FE2 201C20+343 2196C0+373
226DB0+79B+7AE+85E+8E6 22BEE0+9B+B5 22C290+6 335230+8 230D60+7A+18A+21D 233600+C3 233BE0+34+48 234950+14 2353B0+F7 2420A0+237+273 242340+137 2436C0+10A
25A880+1065 2607E0+DDA 269760+4F 269930+79+7E 269BC0+2B7+2BC 26E780+D0+133+148+22E+60E+62E
26EEB0+1A3+5B7+5CC+6EA+88B+983+B84+D06+E93+1566+1C1D+1CAF+1D38+2ABB 271E70+169+16E+5B9+5BE 273AC0+B3B 276AD0+24 27BE80+26+2B 27BF90+53
286B00+12F+17A+2A3+2DE+2FD+2B58+2CAD+2EF9+3568 28FD40+27 297070+33 2A0750+455+45A 2A0CF0+32A+6B7 2A2F60+104+218+3A2+3D5 2AAC40+30 2AC0A0+161
2B4460+187 2B94B0+1395 2BE030+39 2C3BD0+BB3 2D53F0+700 2D6460+17B3 2DB9A0+261+801 2DE770+4E+8C+2EA 2DEAC0+1F5 2DEE10+B9 2DF350+1B7B 2E5410+60
2E62E0+5C3+5C8 2FA7C0+3F3+3FC 2FFB00+E1 300970+D8 301110+60 301AF0+AB 301D00+75F+AF2 3030B0+A 303240+2A 304D70+22 304FF0+3C 305390+C8+186 305670+73
306AF0+132+13A+149 330CF0+5C6 343DF0+13E 346AE0+6 349A40+73 349BD0+73 34CFC0+73 34D150+73 357560+C0 357C50+15 357CE0+15 35EF80+21 367F30+40
36C850+176+2E6 36E790+105+2D5 386F40+45 3884B0+5E 38D730+4A 3A0850+5A 3A32E0+51 3A5B70+80 3A6160+79 3A97F0+20 3ADF60+34 3AFD40+34 3B3E80+2E0 3B7870+4D
3B7940+2B 3B9B50+1BE 3E0AD0+D4 403C40+6F 40A280+5B3+65E 40C060+31E+3CF 40CC90+34E+3FF 412430+B0 41BFB0+6E+76+10E+116 4252A0+2CF 429290+3CA+3F4
42A480+212+217 42FFE0+AF 43E660+222 4466E0+68 457C90+D3 459730+2F1 459D30+312 515E90+105 522300+307 5BD160+856+86B+888 5F7800+37
635A90+672+69E 653520+47+52 67F910+98+CC+F4 6DA1B0+144 6DF600+3F 701700+28 70FF80+28 715010+36 73D5A0+1C 772880+B4 7E9900+BB 882820+625 897410+D4
8A0D70+319+3F4 906C70+4A 907990+263 923770+75
16AC00+149 175950+45 186E60+D6+287 233700+F0 285DB0+6A7 2CC790+112 713840+C8 3428C0+73 342AB0+73 364DF0+2E"""
# baseid-45 (2026-12-18), the last line above: "not a city number -> 0" in front of a read that is already ours (the new number never reached our
# table), base +4Eh <= 33h in the reports, and 186E60, the land changes hands: the city that takes it must be 1..51 (r13; r14 is the force). collect() now stops at such a compare that is neither changed nor a force number (+DF30 behind it).
# Left: 3E22C0+6B / +7B, a camera distance by city (1A439A0, 52 floats); a number out of range gets the original's own default there.
# cityedit1226-1 (2026-12-26, 「확대맵에 새로추가된 성들은 편집할수가없는데」): "a tribe's castle" is 47..51, and its upper compare looks like "is it a city" (cmp n,33h / jg).
# 617370+106 was changed as one: the new cities (102..127) then counted as 51 or less and the game's own 도시 편집 left them out with the tribes. Left as it is, the
# original's compare is right for them. collect() stops at a compare with 2Eh / 2Fh in a function that has a changed place and is not read and written down here.
TRIBE={0x617469:'617370 the city list of 도시 편집: 47..51 are left out; its compare with 33h stays the original\'s',
       0x28D250:'28CF60 a 국호 number',0x28D26D:'28CF60 the two cities a 국호 asks for: the data names 1..46 and the editor does not write them',
       0xB1FB6:'B19B0 one pair of original cities by number',0xC2B93:'C2AB0 pairs of original cities by number',0xC2BB9:'C2AB0 the same',0xC32F1:'C31B0 the same',
       0x2349EC:'234950 the home castle of one tribe',0x2349F1:'234950 its force',0x234A16:'234950 the next force',0x32E6D9:'32E6D0 a kind of thing, no base number'}
FORCE={0x1870DA}           # a force number in the register a later read takes a city in
REPORT=0x342720            # the report of one city (income, food ...) goes to a row of 24 bytes by city number, 27841D0; past 33h every city shares row 0
CHECKS={int(x.split('+')[0],16):[int(o,16) for o in x.split('+')[1:]] for x in CHECKS.split()}
data=EXE.read_bytes();pe=struct.unpack_from('<I',data,0x3c)[0];count=struct.unpack_from('<H',data,pe+6)[0]
heads=pe+24+struct.unpack_from('<H',data,pe+20)[0]
sections=[struct.unpack_from('<4I',data,heads+40*i+8) for i in range(count)]
def offset(rva):
    return next(raw+rva-at for size,at,rs,raw in sections if at<=rva<at+max(size,rs))
rva,size=struct.unpack_from('<II',data,pe+24+112+24)
unwind={s:(e,u) for s,e,u in (struct.unpack_from('<III',data,offset(rva)+12*i) for i in range(size//12))};starts=sorted(unwind)
import bisect
def chained(a):return (data[offset(unwind[a][1])]>>3)&4
def chunks(f):
    """The function's own range and the chunks chained right behind it."""
    if f not in unwind:return f,starts[bisect.bisect_right(starts,f)]
    e=unwind[f][0]
    while e in unwind and chained(e):e=unwind[e][0]
    return f,e
def span_of(f):
    """chunks(f), and the leaf functions without unwind data behind it when CHECKS counts their places from f."""
    lo,hi=chunks(f);last=max(CHECKS.get(f,[0]))
    return (lo,hi) if f+last<hi else (lo,starts[bisect.bisect_right(starts,f+last)])
DUMPBIN=sorted(glob.glob(r'C:\Program Files\Microsoft Visual Studio\*\*\VC\Tools\MSVC\*\bin\Hostx64\x64\dumpbin.exe'))[-1]
def disassemble(span):
    text=subprocess.run([DUMPBIN,'/nologo','/disasm','/range:0x%X,0x%X'%(0x140000000+span[0],0x140000000+span[1]-1),str(EXE)],capture_output=True,text=True,errors='replace').stdout
    out=[]
    for line in text.splitlines():
        m=re.match(r'\s*([0-9A-F]{8,16}): ((?:[0-9A-F]{2} ?)+)\s*(\S.*)?$',line)
        if m:out.append([int(m[1],16)&0xFFFFFFF,bytes.fromhex(m[2]),re.sub(r'\s+',' ',(m[3] or '').strip())]);continue
        m=re.match(r'\s{10,}((?:[0-9A-F]{2} ?)+)$',line)
        if m and out:out[-1][1]+=bytes.fromhex(m[1])
    return out
def grep(pattern):
    r=subprocess.run([sys.executable,'-X','utf8',str(ROOT/'tools/ghidra_full.py'),'--limit','9000','grep',pattern],capture_output=True,text=True,encoding='utf-8',errors='replace')
    rows=[l.split('\t') for l in r.stdout.splitlines()]
    return [(int(x[0],16),x[2]) for x in rows if len(x)>2 and int(x[0],16)<0xA00000]
def register(name):
    name=name.lower();m=re.match(r'r(\d+)[dwb]?$',name)
    if m:return 'r'+m[1]
    return name[-2:] if len(name)>2 else name
def setter(text):
    m=re.match(r'(?:mov|movzx|movsx|movsxd|lea|pop|xor|add|sub|inc|dec|cmov\w+) (\w+)',text)
    return register(m[1]) if m else None
def sites(f,code,found,checks):
    def add(kind,at,old,new):
        if f in SKIP_FUNCTIONS or at in SKIP_SITES:return
        assert old!=new and len(old)==len(new)<=32,(hex(at),kind)
        found.setdefault(at,(kind,f,old,new))
    imm=lambda b,v:b[:-1]+bytes([v])
    for i,(at,raw,text) in enumerate(code):
        m=re.search(r'\[(\w+)\+(\w+)\*8\+0*DED8h\]',text)
        if m and text.startswith('mov '):
            names={register(m[2])};k=i-1
            while k>=max(0,i-12) and not (re.match(r'cmp (\w+),0Ah$',code[k][2]) and register(code[k][2][4:].split(',')[0]) in names):
                c=re.match(r'(?:mov|movsxd|movzx) (\w+),(\w+)$',code[k][2])
                if c and register(c[1]) in names:names.add(register(c[2]))
                k-=1
            assert k>=max(0,i-12) and re.match('j(a|g) ',code[k+1][2]),(hex(at),'no bound')
            old=b''.join(x[1] for x in code[k:i+1]);first=len(code[k][1])
            assert raw[-4:]==struct.pack('<I',0xDED8),hex(at)
            add('Read',code[k][0],old,old[:first-1]+bytes([0x0A+NEW])+old[first:-4]+struct.pack('<I',TABLE))
        if at in RANGE:
            assert raw[-4:]==struct.pack('<I',(0xDED8,0xDF30)[RANGE[at]]),hex(at)
            add('Range',at,raw,raw[:-4]+struct.pack('<I',TABLE+(11+NEW)*8*RANGE[at]))
        m=re.search(r'\[(\w+)\+(\w+)\*8\+0*DD38h\]',text)
        if m and text.startswith('mov ') and at not in CITY_SAME:
            assert raw[-4:]==struct.pack('<I',0xDD38),hex(at)
            names={register(m[2])};k=i-1;table=raw[:-4]+struct.pack('<I',CITIES)
            while at not in CITY_FAR and not (re.match(r'cmp (\w+),33h$',code[k][2]) and register(code[k][2][4:].split(',')[0]) in names):
                c=re.match(r'(?:mov|movsxd|movzx) (\w+),(\w+)$',code[k][2])
                if c and register(c[1]) in names:names.add(register(c[2]))
                k-=1;assert k>=max(0,i-14),(hex(at),'no bound')
            if at in CITY_FAR:add('City',at,raw,table)
            else:
                old=b''.join(x[1] for x in code[k:i+1]);first=len(code[k][1])
                assert re.match('j(a|g|be) ',code[k+1][2]),hex(at)
                if code[k][0] in CITY_ASK:add('City',at,raw,table);checks[code[k][0]]=(f,'City',k)
                elif len(old)<=32:add('City',code[k][0],old,imm(code[k][1],LASTCITY)+old[first:-len(raw)]+table)
                else:add('City',code[k][0],code[k][1],imm(code[k][1],LASTCITY));add('City',at,raw,table)
        if '%X'%f in CITY_RANGE and at not in CITY_RANGE_NOT and re.match('lea|add',text) and raw[-4:] in (struct.pack('<I',0xDD38),struct.pack('<I',0xDED8)) and not (f==0x8E94B0 and at-f>0x500) and not (f==0x4C7E20 and at-f>0x60E):
            add('CityRange',at,raw,raw[:-4]+struct.pack('<I',CITIES+(0 if raw[-4:-3]==b'\x38' else 128*8)))
        m=re.match(r'cmp (\w+),9$',text)
        if m:
            r=register(m[1])
            for j in range(i-1,max(-1,i-14),-1):
                u=code[j][2];k=re.match(r'lea (\w+),\[(\w+)-34h\]',u) or re.match(r'(?:add|sub) (\w+),(0FFFFFFCCh|34h)$',u)
                if k and register(k[1])==r:add('Class',at,raw,imm(raw,9+NEW));break
                k=re.match(r'lea (\w+),\[(\w+)-1\]$',u)
                if k and register(k[1])==r:
                    if any('33h' in x[2] for x in code[max(0,i-8):i+9]):add('Slot',at,raw,imm(raw,9+NEW))
                    break
        if raw[-4:]==b'\xF3\x01\0\0' and text.startswith('cmp '):
            for j in range(i-1,max(-1,i-5),-1):
                if re.match(r'lea \w+,\[\w+-3Eh\]',code[j][2]):
                    checks[at]=(f,'Troop',i);break
        if at in LIMIT_AT:
            assert raw[-1] in LIMIT_AT[at]
            if at==0x2CC95B:add('Limit',at,raw,imm(raw,raw[-1]+NEW))   # 34h..3Dh behind "is a gate"
            else:checks[at]=(f,'Base',i)
        if at-f in CHECKS.get(f,()):checks[at]=(f,'City',i)
        if '%X'%f in LIMIT and re.match(r'cmp \w+,3Ch$',text) and (re.match(r'(lea \w+,\[\w+-1\]|dec \w+)$',code[i-1][2]) or f in (0x335390,0x3353E0)):
            checks[at]=(f,'Base',i)
        m=re.match(r'mov (\w+),3Dh$',text)
        if m and '%X'%f in CLAMP:
            r=register(m[1]);hits=0
            for at2,raw2,u in code[i+1:i+260]:
                c=re.match(r'cmov[ag] (\w+),(\w+)$',u)
                if c and register(c[2])==r:add('Clamp',at2,raw2,b'\x0F\x1F\x00' if len(raw2)==3 else b'\x0F\x1F\x40\x00');hits+=1;continue
                if setter(u)==r or (u.startswith('call') and r in ('ax','cx','dx','r8','r9','r10','r11')) or u=='ret':break
            assert hits,(hex(at),'no clamp')
def tribal(f,code):
    """compares of a number with 46 / 47, the lower end of the tribes' castles 47..51 (and of the tribes' forces 46..50)."""
    return {x[0] for x in code if re.match(r'cmp .*,2[EF]h$',x[2])}
def zeroed(code):
    """Compares with 32h..34h of the number a city read takes, within the 20 instructions before it."""
    out=set()
    for i,(at,raw,text) in enumerate(code):
        m=re.search(r'\[(\w+)\+(\w+)\*8\+0*DD38h\]',text)
        if not m or at in CITY_SAME:continue
        names={register(m[2])}
        for k in range(i-1,max(-1,i-21),-1):
            u=code[k][2]
            if u in ('ret','int 3'):break
            c=re.match(r'(?:mov|movsxd|movzx) (\w+),(\w+)$',u)
            if c and register(c[1]) in names:names.add(register(c[2]))
            c=re.match(r'lea (\w+),\[(\w+)-1\]$',u)
            if c and register(c[2]) in names:names.add(register(c[1]))
            c=re.match(r'cmp (\w+),3[234]h$',u)
            if c and register(c[1]) in names and not any('DF30h' in x[2] for x in code[k+1:k+5]):out.add(code[k][0])
    return out
JUMP=re.compile(r'j\w+ ([0-9A-F]{8,16})$')
def load_to_rax(raw,text):
    """mov eax/rax,<first operand of the compare>, as it stands after a push of rax."""
    at=0;pre=b'';rex=0
    if raw[0]==0x66:pre=raw[:1];at=1
    if 0x40<=raw[at]<=0x4F:rex=raw[at];at+=1
    op=raw[at];at+=1
    if op==0x3D:return (b'\x48' if rex&8 else b'')+b'\x8B\xC0'            # cmp eax,imm32
    assert op in (0x83,0x81,0x80,0x3B),text
    tail={0x83:1,0x80:1,0x81:2 if pre else 4,0x3B:0}[op]
    body=bytearray(raw[at:len(raw)-tail]);mod,rm=body[0]>>6,body[0]&7
    if op==0x3B:assert mod==3;return bytes([0x40|(rex>>2&1)|(rex&8)])+b'\x8B'+bytes([0xC0|(body[0]>>3&7)])   # cmp r,r: the first one
    body[0]&=0xC7
    if mod!=3 and rm==4 and body[1]&7==4 and not rex&1:            # [rsp+d]: the push moved rsp
        assert mod==1 and body[-1]<0x78,text;body[-1]+=8
    assert mod==3 or mod in (1,2) or rm!=5,text                     # rip relative
    if mod==3 and op==0x80:assert rex or rm<4,text
    code=b'\x0F\xB6' if op==0x80 else b'\x0F\xB7' if pre else b'\x8B'
    return (bytes([rex]) if rex else b'')+code+bytes(body)
def windows(code,checks,busy,inside):
    """check -> (function, table, first instruction, code bytes before the compare, the compare, behind it, correction)."""
    movable=lambda x:not re.match(r'(j\w+|call|ret|int|cmov|set\w+)',x[2]) and not re.search(r'\[0000000',x[2]) and x[2]
    carried=lambda x:not re.match(r'(j\w+|call|ret|int)',x[2]) and not re.search(r'\[0000000',x[2]) and x[2]
    out={}
    for at,(f,table,i) in sorted(checks.items()):
        lo=hi=i;free=lambda x:not any(b in busy for b in range(x[0],x[0]+len(x[1])))
        assert free(code[i]),(hex(at),'overlaps')
        while sum(len(x[1]) for x in code[lo:hi+1])<5:
            nx,pv=code[hi+1],code[lo-1];ended=code[hi][2].startswith('j')
            if not ended and nx[0] not in inside and free(nx) and (carried(nx) or JUMP.match(nx[2]) and not nx[2].startswith('jmp')):hi+=1
            elif code[lo][0] not in inside and movable(pv) and free(pv):lo-=1
            else:raise AssertionError((hex(at),'no room',code[lo-1][2],code[lo][2],code[hi][2],nx[2]))
        raw,text=code[i][1],code[i][2];k=0;limit=re.search(r',(?:([0-9A-F]+)h?|\w+)$',text)[1]
        if table=='Troop':k=62
        elif table=='Base':k={'3C':1,'3D':0,'3E':0}[limit]
        else:
            assert limit in ('32','33','34') or at==0x2AAC70,(hex(at),text);k=1 if limit=='32' else 0
        busy|=set(range(code[lo][0],code[hi][0]+len(code[hi][1])))
        out[at]=(f,table,code[lo][0],b''.join(x[1] for x in code[lo:i]),raw,b''.join(x[1] for x in code[i+1:hi+1]),k,load_to_rax(raw,text),code[hi][2].startswith('j'))
    return out
def collect():
    functions={f for f,_ in grep('0xded8')}
    gate=re.compile(r'(-\s*0x34U?\)?\s*<\s*10)|(9\s*<\s*[^;&|]*-\s*0x34U?)')
    functions|={f for f,s in grep('0x34') if gate.search(s)}
    functions|={f for f,s in grep('0x33') if re.search(r'\+ 0x33\b',s)}
    functions|={int(x,16) for x in CLAMP+LIMIT+CITY_RANGE+CITY_LEAF}|set(CHECKS)|{0x22E210,0x2CC790,0x233600,0x233700,0x242340,0x285DB0,0x2ABBB0,0x226DB0,0x8E94B0,0x4C7E20}
    size,at,raw,begin=sections[0];at_text=at                               # functions the Ghidra extract has no text for: every read of +DED8 / [+r*8+DD38] in the code
    spots=[m.start() for m in re.finditer(rb'\xD8\xDE\0\0|\x38\xDD\0\0',data[begin:begin+raw])]
    for i in [begin+x for x in spots if data[begin+x]==0xD8 or data[begin+x-2]&7==4 and data[begin+x-1]>>6==3]:
        f=starts[bisect.bisect_right(starts,at+i-begin)-1]
        while chained(f):f=starts[bisect.bisect_left(starts,f)-1]
        if not any(chunks(x)[0]<=at+i-begin<chunks(x)[1] for x in functions):functions.add(f)
    found={};checks={};rows={};zeros=set();tribes=set()
    with ThreadPoolExecutor(8) as pool:
        for f,code in pool.map(lambda f:(f,disassemble(span_of(f))),sorted(functions)):
            mine={};sites(f,code,found,mine)
            if f not in SKIP_FUNCTIONS:zeros|=zeroed(code)
            if mine:rows[f]=(code,mine)
            if mine or any(v[1]==f and v[0] in ('City','CityRange') for v in found.values()):tribes|=tribal(f,code)
    for at,(kind,f,old,new) in EXTRA.items():
        old,new=bytes.fromhex(old),bytes.fromhex(new);assert data[offset(at):offset(at)+len(old)]==old and len(old)==len(new),hex(at)
        found[at]=(kind,f,old,new)
    busy={b for at,v in found.items() for b in range(at,at+len(v[2]))}
    missed=[]
    for m in re.finditer(rb'[\xD8\xE0]\xDE\0\0|[\x38\x40]\xDD\0\0',data[begin:begin+raw]):
        a=at_text+m.start()
        b=data[begin+m.start()-3:begin+m.start()]             # mov r,[r+d]: entry 0, "none", the answer for a number out of range
        none=b[1]==0x8B and b[2]>>6==2 and b[2]&7!=4 or b[0]==0x8B and b[1]>>6==2 and b[1]&7==4 and b[2]==0x24
        if a not in busy and a not in LEFT and not none:missed.append('%X'%a)
    if missed:sys.exit('the city / gate table is read at places that are neither changed nor in LEFT: '+' '.join(missed))
    stale=['%X'%a for a in LEFT if a in busy or data[offset(a)+1:offset(a)+4] not in (b'\xDE\0\0',b'\xDD\0\0')]
    if stale:sys.exit('LEFT names places that are changed or hold something else: '+' '.join(stale))
    for f,(code,mine) in sorted(rows.items()):
        inside={int(m[1],16)&0xFFFFFFF for x in code if (m:=JUMP.match(x[2]))}
        assert not [a for a in CITY_ASK if f<=a<f+0x1000 and any(x[0]==a for x in code) and a not in mine],hex(f)
        assert len([1 for o in CHECKS.get(f,()) if f+o in mine])==len(CHECKS.get(f,())),(hex(f),'a check is not at an instruction')
        checks.update(windows(code,mine,busy,inside))
    missed=['%X'%a for a in sorted(zeros) if a not in busy and a not in FORCE]
    if missed:sys.exit('a city number is compared before the city is read, not changed: '+' '.join(missed))
    missed=['%X'%a for a in sorted(tribes) if a not in TRIBE]
    if missed:sys.exit('a number is compared with 46 / 47 (a tribe\'s castle?) in a function we change, not in TRIBE: '+' '.join(missed))
    old=data[offset(REPORT):offset(REPORT)+5];assert old==bytes.fromhex('488BC45557'),'the report of a city'   # mov rax,rsp / push rbp / push rdi
    checks[REPORT]=(REPORT,'Report',REPORT,old,b'',b'',0,b'',False)
    return found,checks
def main():
    p=argparse.ArgumentParser(description=__doc__.splitlines()[0]);p.add_argument('--apply',action='store_true');p.add_argument('--list',action='store_true');p.add_argument('--check',action='store_true',help='the written list is what the tool finds now');a=p.parse_args()
    found,checks=collect();rows=sorted(found.items(),key=lambda x:(KINDS.index(x[1][0]),x[0]))
    print(dict(collections.Counter(v[0] for v in found.values())),'functions',len({v[1] for v in found.values()}))
    if a.list:
        for at,(kind,f,old,new) in rows:print(kind,'%X+%X'%(f,at-f),old.hex(),'->',new.hex())
        for at,v in sorted(checks.items()):print('Check',v[1],'%X+%X'%(v[0],at-v[0]),v[3].hex(),'|',v[4].hex(),'|',v[5].hex(),v[6],v[7].hex())
    print('checks',dict(collections.Counter(v[1] for v in checks.values())),'functions',len({v[0] for v in checks.values()}),'longest',max(len(v[3]+v[4]+v[5]) for v in checks.values()))
    last=None
    for at,v in sorted(found.items()):
        assert last is None or at>=last,hex(at)
        last=at+len(v[2])
    known=set(re.findall(r'\bGA_([0-9A-F]+)=',(ROOT/'src/game_addresses_data.inl').read_text(encoding='utf-8')))
    missing=sorted({'%X'%v[1] for v in found.values()}|{'%X'%v[0] for v in checks.values()}-known)
    missing=[x for x in missing if x not in known]
    if missing:print('missing ids:',' '.join(missing))
    quote=lambda b:'"'+''.join('\\x%02X'%c for c in b)+'"'
    text='// Made by tools/base_ext_sites.py - do not edit. Places of the original that limit gates to 52..61; development/archive/docs_20261227/BASE_EXT_CREATE.md 6-6.\n'
    text+='// function id, offset, kind, length, original bytes, new bytes\n'
    text+=''.join('    {GA_%X,0x%X,%s,%d,%s,%s},\n'%(f,at-f,kind,len(old),quote(old),quote(new)) for at,(kind,f,old,new) in rows)
    more='// Made by tools/base_ext_sites.py - do not edit. Compares of a city / base / troop number that go through a relay; development/archive/docs_20261227/BASE_EXT_CREATE.md 10-13.\n'
    more+='// function id, offset, table, length, the compare at, its length, number - compared value, last instruction is a jcc, original bytes, operand -> rax, its length\n'
    more+=''.join('    {GA_%X,0x%X,%s,%d,%d,%d,%d,%d,%s,%s,%d},\n'%(v[0],v[2]-v[0],'Ask'+v[1],len(v[3]+v[4]+v[5]),len(v[3]),len(v[4]),v[6],v[8],quote(v[3]+v[4]+v[5]),quote(v[7]),len(v[7])) for at,v in sorted(checks.items()))
    if a.apply and not missing:OUT.write_text(text,encoding='utf-8',newline='\n');OUT2.write_text(more,encoding='utf-8',newline='\n');print('wrote',OUT,OUT2)
    if a.check:
        same=OUT.read_text(encoding='utf-8')==text and OUT2.exists() and OUT2.read_text(encoding='utf-8')==more;print('base_ext_sites','current' if same else 'STALE: run --apply')
        return 0 if same and not missing else 1
    return 1 if missing else 0
if __name__=='__main__':sys.exit(main())
