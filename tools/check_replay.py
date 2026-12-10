"""Offline check of one replay record (ai_trace_original=1, development/REPLAY_TRACE_PROPOSAL.md).

Reads replay_<time>.bin (replay_fmt stream from src/native_ai_trace.inl) and the matching .csv, rebuilds every block chunk by
chunk, checks each touched block against its CRC at END, and summarises the rows. Read-only; prints one JSON object.

usage: python -X utf8 tools/check_replay.py <replay_....bin|.csv> [--frames 12]
"""
import argparse, collections, csv, json, os, struct, sys, zlib

REC = struct.Struct('<4sIQIIII')   # tag slot address offset length crc day (replay_fmt::Rec, pack 1)


def read_bin(path, show):
    out = {'file': os.path.basename(path), 'bytes': os.path.getsize(path)}
    blocks = {}   # slot -> [address, bytearray, crc, touched, name]
    frames, bad_crc, problems = [], [], []
    cur = None
    with open(path, 'rb') as f:
        head = f.read(24)
        if len(head) < 24 or head[:8] != b'S14RPLY1':
            return dict(out, error='bad header')
        out['version'], out['image_stamp'] = struct.unpack_from('<II', head, 8)
        out['image_base'] = '0x%X' % struct.unpack_from('<Q', head, 16)
        while True:
            raw = f.read(REC.size)
            if not raw:
                break
            if len(raw) < REC.size:
                problems.append('truncated record header'); break
            tag, slot, addr, off, length, crc, day = REC.unpack(raw)
            body = f.read(length)
            if len(body) < length:
                problems.append('truncated record body'); break
            tag = tag.decode('ascii', 'replace')
            if tag == 'BEGN':
                cur = {'point': slot, 'day': day, 'key': off == 1, 'chunks': 0, 'names': 0, 'lists': {}, 'bytes': 0}
                for b in blocks.values():
                    b[3] = False
            elif cur is None:
                problems.append('record outside a frame'); continue
            elif tag == 'NAME':
                blocks[slot] = [addr, bytearray(off), 0, False, body.decode('utf-8', 'replace')]
                cur['names'] += 1
            elif tag == 'BLK ':
                b = blocks.get(slot)
                if not b or b[0] != addr or off + length > len(b[1]):
                    problems.append('chunk outside its block slot %d day %d' % (slot, day)); continue
                b[1][off:off + length] = body; b[2] = crc; b[3] = True
                cur['chunks'] += 1; cur['bytes'] += length
            elif tag == 'LIST':
                cur['lists']['%X' % slot] = length // 8
            elif tag == 'END ':
                for s, b in blocks.items():
                    if b[3] and (zlib.crc32(b[1]) & 0xFFFFFFFF) != b[2]:
                        bad_crc.append((cur['day'], s, b[4]))
                frames.append(cur); cur = None
            else:
                problems.append('unknown tag %r' % tag)
    if cur is not None:
        problems.append('last frame has no END (game closed during a dump?)')
    days = [fr['day'] for fr in frames]
    out.update(frames=len(frames), keyframes=sum(fr['key'] for fr in frames), blocks=len(blocks),
               day_first=min(days) if days else None, day_last=max(days) if days else None,
               crc_failures=len(bad_crc), crc_failure_samples=bad_crc[:5], problems=problems[:10],
               points=dict(collections.Counter(fr['point'] for fr in frames)))
    sel = frames[:show] + (frames[-3:] if len(frames) > show else [])
    out['frame_samples'] = [{k: fr[k] for k in ('point', 'day', 'key', 'chunks', 'bytes', 'lists')} for fr in sel]
    names = collections.Counter(b[4].split(':')[0] for b in blocks.values())
    out['block_names'] = dict(names)
    return out


def read_csv(path):
    out = {'file': os.path.basename(path), 'bytes': os.path.getsize(path)}
    kinds, rng, sites_over, overflow, hooks, days = collections.Counter(), collections.Counter(), 0, 0, [], set()
    seq_gap, last_seq, disk_stop, loads, dumps = 0, 0, False, [], collections.Counter()
    with open(path, encoding='utf-8', errors='replace', newline='') as f:
        for row in csv.DictReader(f):
            kind = row.get('kind', '')
            kinds[kind] += 1
            try:
                seq = int(row['seq'])
            except (KeyError, ValueError):
                seq = 0
            if seq and last_seq and seq != last_seq + 1:
                seq_gap += 1
            if seq:
                last_seq = seq
            if row.get('day', '').isdigit():
                days.add(int(row['day']))
            name = row.get('name', '')
            if kind == 'rng':
                rng[name] += 1
            elif kind == 'site' and row.get('a0', '').isdigit() and int(row['a0']) > int(row.get('a1') or 0):
                sites_over += 1
            elif kind == 'day':
                ex = row.get('extra', '')
                if 'overflow ' in ex:
                    try:
                        overflow = max(overflow, int(ex.rsplit('overflow ', 1)[1].split()[0]))
                    except ValueError:
                        pass
            elif kind == 'hooks':
                hooks.append({'status': name, 'hooked': row.get('a0'), 'listed': row.get('a1'), 'missing': row.get('extra')})
            elif kind == 'load':
                loads.append(row.get('extra'))
            elif kind == 'dump':
                dumps[name] += 1
            elif name == 'disk_low_stop':
                disk_stop = True
    span = (max(days) - min(days) + 1) if days else 0
    out.update(rows=sum(kinds.values()), kinds=dict(kinds), rng_by_function=dict(rng.most_common()), hooks=hooks,
               loads=loads[:5], dumps=dict(dumps), sites_over_cap=sites_over, site_overflow_max=overflow,
               seq_gaps=seq_gap, disk_low_stop=disk_stop, day_first=min(days) if days else None,
               day_last=max(days) if days else None, days=span)
    return out


def main():
    a = argparse.ArgumentParser()
    a.add_argument('path')
    a.add_argument('--frames', type=int, default=12)
    o = a.parse_args()
    stem = os.path.splitext(o.path)[0]
    res = {'status': 'replay_checked'}
    if os.path.exists(stem + '.bin'):
        res['bin'] = read_bin(stem + '.bin', o.frames)
    if os.path.exists(stem + '.csv'):
        res['csv'] = read_csv(stem + '.csv')
    days = (res.get('csv') or {}).get('days') or 0
    total = sum((res.get(k) or {}).get('bytes', 0) for k in ('bin', 'csv'))
    if days:
        res['bytes_per_day'] = total // days
        res['year_estimate_mb'] = round(total / days * 360 / 2**20)
    ok = 'bin' in res and not res['bin'].get('error') and res['bin'].get('crc_failures') == 0 and not res['bin'].get('problems') \
        and 'csv' in res and all(h['status'] == 'all' for h in res['csv']['hooks']) and res['csv']['hooks']
    res['status'] = 'replay_ok' if ok else 'replay_check_findings'
    print(json.dumps(res, ensure_ascii=False, indent=1))
    return 0 if ok else 1


if __name__ == '__main__':
    sys.exit(main())
