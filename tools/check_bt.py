"""Reader / checker of the decision record bt_<time>.bin (local339, src/native_ai_trace.inl `bt_fmt`; ai_trace_original=1).

  python -X utf8 tools/check_bt.py <bt_....bin> [--nodes] [--keys] [--edges]

Header "S14BTRC1", u32 version, u32 image TimeDateStamp, u64 image base; then 24-byte records <cBHIQQ (tag b w x y z); B K L V carry
`w` payload bytes padded to 8. Checks: every record whole and of a known tag, node enter/exit balanced per thread (an exit marked 0x80
was left by an exception), G/g balanced per thread, each entry-hook edge (H: phase, caller, function) reported once. Prints one JSON
line (counts, threads, node classes, blackboard keys, entry-hook edges / functions / hot cuts and the install meta).
Exit code 0 only when the file passes."""
import collections, json, struct, sys

TAGS = set('TEXBRWKVLGgHhCZM')
PAYLOAD = set('BKLV')
REC = struct.Struct('<cBHIQQ')


def records(data):
    if len(data) < 24 or data[:8] != b'S14BTRC1':
        raise ValueError('bad header')
    at = 24
    while at < len(data):
        if at + 24 > len(data):
            raise ValueError('cut record at %d' % at)
        tag, b, w, x, y, z = REC.unpack_from(data, at)
        at += 24
        tag = tag.decode('latin1')
        payload = b''
        if tag in PAYLOAD:
            pad = (8 - w % 8) % 8
            if at + w + pad > len(data):
                raise ValueError('cut payload at %d' % at)
            payload = data[at:at + w]
            at += w + pad
        yield tag, b, w, x, y, z, payload


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        return 2
    data = open(sys.argv[1], 'rb').read()
    version, stamp, base = struct.unpack_from('<IIQ', data, 8)
    counts = collections.Counter()
    stack = collections.defaultdict(list)
    trees = collections.defaultdict(list)
    classes = collections.Counter()
    keys = collections.Counter()
    names = {}
    vclasses = {}
    thread = 0
    errors = []
    days = set()
    unwound = 0
    edges = set()
    fn_calls = collections.Counter()
    cuts = set()
    meta = {}
    try:
        for tag, b, w, x, y, z, payload in records(data):
            if tag not in TAGS:
                errors.append('unknown tag %r' % tag)
                break
            counts[tag] += 1
            if tag == 'T':
                thread = x
                days.add(y)
            elif tag == 'E':
                stack[thread].append((w, y))
                classes[w] += 1
            elif tag == 'X':
                if not stack[thread] or stack[thread][-1] != (w, y):
                    errors.append('exit without its enter (thread %d class %d)' % (thread, w))
                    break
                stack[thread].pop()
                unwound += 1 if b & 0x80 else 0
            elif tag in 'RW':
                keys[x] += 1
            elif tag == 'K':
                names[x] = payload.decode('latin1')
            elif tag == 'V':
                vclasses[x] = payload.decode('latin1')
            elif tag == 'H':
                if (b, x, y) in edges:
                    errors.append('edge reported twice (phase %d caller %X function %X)' % (b, x, y))
                    break
                edges.add((b, x, y))
            elif tag == 'C':
                fn_calls[x] += y
            elif tag == 'Z' and b == 0:
                cuts.add(x)
            elif tag == 'M':
                meta[x] = (y, z)
            elif tag == 'G':
                trees[thread].append(b)
            elif tag == 'g':
                if not trees[thread] or trees[thread][-1] != b:
                    errors.append('tree exit without entry (thread %d kind %d)' % (thread, b))
                    break
                trees[thread].pop()
    except ValueError as e:
        errors.append(str(e))
    open_nodes = sum(len(s) for s in stack.values())
    out = {'status': 'bt_ok' if not errors else 'bt_bad', 'version': version, 'stamp': '%08X' % stamp, 'base': '%X' % base,
           'records': dict(sorted(counts.items())), 'threads': len(stack) or len({thread}), 'days': len(days),
           'node_classes': len(classes), 'unwound': unwound, 'open_at_end': open_nodes, 'keys': len(keys),
           'named_keys': len(names), 'object_classes': len(vclasses),
           'edges': len(edges), 'edge_functions': len({e[2] for e in edges}), 'hot_cut_functions': len(cuts),
           'turn_hooks': {'hooked': meta.get(3, (0, 0))[0], 'listed': meta.get(3, (0, 0))[1], 'bytes_differ': meta.get(4, (0, 0))[0],
                          'thread_inside': meta.get(4, (0, 0))[1], 'unresolved': meta.get(5, (0, 0))[0], 'bad_shape': meta.get(5, (0, 0))[1],
                          'edges_lost': meta.get(6, (0, 0))[1]} if 3 in meta or 6 in meta else None,
           'errors': errors[:5]}
    if '--nodes' in sys.argv:
        out['top_classes'] = classes.most_common(20)
    if '--edges' in sys.argv:
        out['top_functions'] = [('%X' % f, n) for f, n in fn_calls.most_common(30)]
    if '--keys' in sys.argv:
        out['top_keys'] = [(names.get(k, '%08X' % k), n) for k, n in keys.most_common(30)]
    print(json.dumps(out, ensure_ascii=False))
    return 0 if not errors else 1


if __name__ == '__main__':
    sys.exit(main())
