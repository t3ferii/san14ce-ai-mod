"""Replace entries of a 0002/<name>.rdb archive without touching the original bank files.

Modified entries go into a new bank file <name>.rdb.bin<bank> (bank number unused by the archive) and their
index entries are repointed there (same scheme as distribution/SplitManage.ps1 New-LayoutEntry and
research/speed_buttons/build_patch.py idrk_entry). Output: <out>/<name>.rdb + <out>/<name>.rdb.bin<bank>.
Read-only on the game folder.
"""
from __future__ import annotations

import re
import struct
import zlib
from pathlib import Path

_LOC = re.compile(rb'([0-9a-f]+)@([0-9a-f]+)(?:#([0-9a-f]+))?(?:&([0-9a-f]+))?$')


def bank_filename(name, bank, sub=None):
    return f'{name}.rdb.bin' + (str(bank) if bank else '') + (f'_{sub}' if sub is not None else '')


class Index:
    def __init__(self, path: Path):
        self.path = Path(path)
        self.name = self.path.name[:-4]
        d = self.path.read_bytes()
        if d[:8] != b'_DRK0000':
            raise ValueError('not a _DRK0000 index')
        hs = struct.unpack_from('<I', d, 8)[0]
        self.header = bytearray(d[:hs])
        self.entries: list[bytes] = []
        p = hs
        while p < len(d):
            if d[p:p + 8] != b'IDRK0000':
                raise ValueError('bad entry at %#x' % p)
            size = struct.unpack_from('<I', d, p + 8)[0]
            self.entries.append(bytes(d[p:p + size]))
            p += (size + 3) & ~3
        if struct.unpack_from('<I', d, 16)[0] != len(self.entries):
            raise ValueError('entry count mismatch')
        self.by_ktid = {}
        for i, e in enumerate(self.entries):
            self.by_ktid.setdefault(struct.unpack_from('<I', e, 0x24)[0], []).append(i)

    @staticmethod
    def locator(e: bytes):
        ln = struct.unpack_from('<Q', e, 0x10)[0]
        if not ln or ln > len(e) - 40:
            return None
        m = _LOC.match(e[len(e) - ln:].rstrip(b'\0'))
        if not m:
            return None
        return (int(m[1], 16), int(m[2], 16), int(m[3], 16) if m[3] else 0, int(m[4], 16) if m[4] else None)

    def entry_index(self, ktid: int) -> int:
        lst = self.by_ktid.get(ktid)
        if not lst:
            raise KeyError('ktid %08x not in %s' % (ktid, self.name))
        if len(lst) != 1:
            raise KeyError('ktid %08x appears %d times' % (ktid, len(lst)))
        return lst[0]

    def used_banks(self):
        return {loc[2] for e in self.entries if (loc := self.locator(e))}

    def raw(self, ktid: int, root: Path | None = None) -> bytes:
        e = self.entries[self.entry_index(ktid)]
        off, size, bank, sub = self.locator(e)
        with open(Path(root or self.path.parent) / bank_filename(self.name, bank, sub), 'rb') as f:
            f.seek(off)
            return f.read(size)

    def build(self) -> bytes:
        h = bytearray(self.header)
        struct.pack_into('<I', h, 16, len(self.entries))
        out = bytearray(h)
        for e in self.entries:
            out += e + bytes((-len(e)) % 4)
        return bytes(out)


def decompress(raw: bytes) -> bytes:
    total, csz, dsz = struct.unpack_from('<QQQ', raw, 8)
    q = len(raw) - csz
    out = bytearray()
    while q < len(raw):
        n = struct.unpack_from('<I', raw, q)[0]
        q += 4
        if not n:
            break
        out += zlib.decompress(raw[q:q + n])
        q += n
    if len(out) != dsz:
        raise ValueError('size mismatch')
    return bytes(out)


def idrk_entry(original_raw: bytes, body: bytes) -> bytes:
    csz_old = struct.unpack_from('<Q', original_raw, 0x10)[0]
    head = bytearray(original_raw[:len(original_raw) - csz_old])
    comp = bytearray()
    for i in range(0, len(body), 16384):
        z = zlib.compress(body[i:i + 16384], 6)
        comp += struct.pack('<I', len(z)) + z
    comp += struct.pack('<I', 0)          # originals end with a zero-length chunk
    struct.pack_into('<QQQ', head, 0x08, len(head) + len(comp), len(comp), len(body))
    struct.pack_into('<I', head, 0x30, zlib.crc32(bytes(comp)) & 0xffffffff)
    out = bytes(head) + bytes(comp)
    assert decompress(out) == body
    return out


def repoint(e: bytes, off: int, size: int, bank: int, dsize: int) -> bytes:
    old = struct.unpack_from('<Q', e, 0x10)[0]
    loc = ('%x@%x#%x' % (off, size, bank)).encode() + b'\0'
    keep = len(e) - old
    n = bytearray(e[:keep] + loc)
    struct.pack_into('<I', n, 8, len(n))
    struct.pack_into('<Q', n, 0x10, len(loc))
    struct.pack_into('<Q', n, 0x18, dsize)
    return bytes(n)


def patch(index_path, replacements: dict[int, bytes], out_dir, bank: int | None = None,
          aliases: dict[int, int] | None = None):
    """replacements: ktid -> new body bytes. aliases: ktid -> other ktid whose stored data it should use
    (a swap that needs no new data). Returns a summary dict."""
    idx = Index(index_path)
    used = idx.used_banks()
    if bank is None:
        bank = 30
        while bank in used or (idx.path.parent / bank_filename(idx.name, bank)).exists():
            bank += 1
    elif bank in used:
        raise ValueError('bank %d is already used by the archive' % bank)
    out_dir = Path(out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)
    blob = bytearray()
    done = []
    for ktid, body in replacements.items():
        i = idx.entry_index(ktid)
        raw = idx.raw(ktid)
        ent = idrk_entry(raw, body)
        off = len(blob)
        blob += ent
        idx.entries[i] = repoint(idx.entries[i], off, len(ent), bank, len(body))
        done.append(dict(ktid='%08x' % ktid, bank=bank, offset=off, size=len(ent), body=len(body)))
    for ktid, src in (aliases or {}).items():
        i, j = idx.entry_index(ktid), idx.entry_index(src)
        if src in replacements:
            raise ValueError('alias source %08x is itself replaced' % src)
        off, size, b, sub = idx.locator(idx.entries[j])
        if sub is not None:
            raise ValueError('sub-bank locators are not supported for aliases')
        dsz = struct.unpack_from('<Q', idx.entries[j], 0x18)[0]
        idx.entries[i] = repoint(idx.entries[i], off, size, b, dsz)
        done.append(dict(ktid='%08x' % ktid, alias_of='%08x' % src))
    (out_dir / idx.path.name).write_bytes(idx.build())
    bank_file = None
    if blob:
        bank_file = out_dir / bank_filename(idx.name, bank)
        bank_file.write_bytes(bytes(blob))
    return dict(index=str(out_dir / idx.path.name), bank_file=str(bank_file) if bank_file else None, records=done)


def verify(game_dir, out_dir, name: str, expect: dict[int, bytes]):
    """Re-read the patched index; every entry must decompress, and replaced ones must equal `expect`."""
    game_dir, out_dir = Path(game_dir), Path(out_dir)
    new = Index(out_dir / f'{name}.rdb')
    orig = Index(game_dir / f'{name}.rdb')
    if len(new.entries) != len(orig.entries):
        raise AssertionError('entry count changed')
    checked = 0
    for ktid, lst in new.by_ktid.items():
        e = new.entries[lst[0]]
        loc = new.locator(e)
        if not loc:
            continue
        root = out_dir if (out_dir / bank_filename(name, loc[2], loc[3])).exists() and loc[2] not in orig.used_banks() else game_dir
        body = decompress(new.raw(ktid, root))
        if ktid in expect:
            assert body == expect[ktid], '%08x body differs' % ktid
            checked += 1
    return dict(entries=len(new.entries), replaced_checked=checked)
