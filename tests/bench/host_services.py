"""Every table our DLLs offer each other on the Host broker is there (traits1227: the broker had 64 places, extension entries and services in one list, and refused the last
ones without a word on the screen: features.state and combat.reach were missing in local735). A contract added to service_contracts.h is asked for here by itself."""
import glob, os, re
WORLD, SWITCH = 's05', ['scenario_editor.enabled']
BESIDE, OURS = ['scenario_editor.enabled'], True                                 # OURS: what is read is ours with the switch off too
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
WITH_COMBAT = {'combat.links'}                  # offered by the combat DLL's own start, which this run leaves off


def contracts():
    text = ''.join(open(f, encoding='utf-8-sig').read() for f in sorted(glob.glob(os.path.join(ROOT, 'src', '*.h'))))
    for macro, name in re.findall(r'#define (SAN14_SVC_\w+)\s+"([^"]+)"', text):
        number = re.search(r'san14_' + macro[len('SAN14_SVC_'):].lower() + r'_version\s*=\s*(\d+)', text)
        yield name, int(number.group(1)) if number else 0


def steps(b):
    for name, version in contracts():
        b.service(name, version)
        b.get(name, 's+0', 4)
    b.call('nothing', 0x55DD30, 1)              # one answer of the original, so that the three runs have something to compare


def judge(w, original, ours):
    for name, version in contracts():
        if not version:
            yield f'{name}: no version constant san14_.._version in src/*.h'
        elif not ours[name].bytes and name not in WITH_COMBAT:
            yield f'{name} v{version}: nobody offers it, or the Host table is full'


def note(w, original, ours): return {'found': sum(bool(ours[n].bytes) for n, _ in contracts())}
