"""What the two outline tests share (move1229-1): a troop is put on a cell, B7D0 counts its outline, and the answer is held against a count of its own: every
walk of the daily move 2DB9A0, none left out, with the points 26AB00 gives on each cell (asked of the program itself), the terrain costs of BF1B0 and the
cells the original's own flood can enter when mobility is no limit."""
import struct
BASE, CELLS, WORK, NONE, SEEN = 0x140000000, 48400, 0x1B658F0, 0xFFFFFFFF, 20
LAND, WATER, RAPIDS = 1, 14, 0x18


AROUND = [[], []]                                                                               # (dx, dy) of the six neighbours, by the column's last bit: the table 2B6C20 reads


def table(w):
    signed = lambda a: struct.unpack('<i', w.read(BASE + a, 4))[0]
    for bit in (0, 1):
        AROUND[bit][:] = [(signed(0x13AFD88 + 8 * k), signed(0x13AFD8C + 8 * k)) for d in range(6) for k in [signed(0x13AFDF0 + 4 * d) + 6 * bit]]


def near(h):
    x, y = h % 220, h // 220
    return [(y + dy) * 220 + x + dx for dx, dy in AROUND[x & 1] if 0 <= x + dx < 220 and 0 <= y + dy < 220]


def ball(h, r):
    seen, edge = {h: 0}, [h]
    for k in range(1, r + 1):
        edge = [m for m in {m for c in edge for m in near(c)} if m not in seen]
        seen.update((m, k) for m in edge)
    return seen


class Ground:
    def __init__(self, b):
        w = self.w = b.world
        table(w)
        self.kind = {i: w.q(w.root + 0x73860 + 8 * i) for i in range(31)}
        self.terrain = [w.b(w.cell(h) + 0x10) for h in range(CELLS)]
        self.water = {i for i, k in self.kind.items() if k and w.b(k + 0x2C) & 2}
        said = [(n, x) for n, x in w.armies() if w.b(x + 0x10) == 1 and w.b(x + 0x1B) in range(1, 15) and w.w(x + 0x2A) < CELLS]
        self.army, self.x, self.force = next((n, x, f.eax) for (n, x), f in zip(said, b.ask([(0x22E690, x) for _, x in said])) if f.eax)
        self.taken = {w.w(x + 0x2A) for _, x in w.armies()}
        kinds = [i for i in self.kind if self.kind[i]]
        self.cost = dict(zip(kinds, (a.eax for a in b.ask([(0xBF1B0, self.kind[i]) for i in kinds]))))

    def shore(self, b, start, wide, hold):
        """The cell of terrain `start` at a shore where 2B7BC0 (foreign land, enemies) is nearest to `hold`, then the one with the most of `wide` around it."""
        found = [h for h in range(CELLS) if self.terrain[h] == start and h not in self.taken and wide in (t := [self.terrain[m] for m in near(h)]) and t.count(start) >= 2]
        asked = {h: a.eax for h, a in zip(found, b.ask([(0x2B7BC0, self.x, self.w.cell(h)) for h in found]))}
        return min(found, key=lambda h: (abs(asked[h] - hold), -sum(self.terrain[m] == wide for m in ball(h, 5))))

    def beside(self):
        """A free level cell with other troops close by."""
        return max((h for a in self.taken if a < CELLS for h in near(a) if self.terrain[h] == LAND and h not in self.taken and sum(self.terrain[m] == LAND and m not in self.taken for m in near(h)) > 3), key=lambda h: sum(m in self.taken for m in ball(h, 4)))

    def rapids(self):
        return next((m for h in range(CELLS) if self.terrain[h] == RAPIDS for m in near(h) if self.terrain[m] == WATER and m not in self.taken), None)

    def stand(self, b, h, points=0):
        b.put16(self.x + 0x2A, h)
        b.put16(self.x + 0x14, points)
        b.put16(self.x + 0x2C, h)                                                               # a target, or 26AB00 answers 0
        b.put8(self.x + 0x3C, 0xFF)
        b.put(BASE + WORK + 4 * 0xBD12, struct.pack('<QIi', self.x, h, 0))

    def open_cells(self, b, h):
        """Where the original's own flood gets from here with a mobility of 300, more than twice what a troop has: the cells that may be entered."""
        import original_bench as ob
        c = ob.Bench(self.w, b.lab)
        before = dict(self.w.new)
        c.lines = list(b.lines)
        self.stand(c, h)
        c.put(BASE + 0x2B2550, b'\xB8' + struct.pack('<f', 300.0) + b'\x66\x0F\x6E\xC0\xC3')
        c.ready()
        c.call('open', 0xB7D0, BASE + WORK, stays=True)
        c.get('cells', BASE + WORK + 4, 4 * CELLS)
        r = b.lab.run(c, b.lab.ini((), False), False)
        self.w.new = before
        assert r.get('status') == 'ok', r
        return set(cells(next(bytes.fromhex(x['bytes']) for x in r['rows'] if x.get('get') == 'cells')))

    def ask_points(self, b, name, h):
        for c in ball(h, SEEN):
            b.put16(self.x + 0x2A, c)
            b.call(f'{name}_{c}', 0x26AB00, self.x)

    def flood(self, b, name, h, points=0, stop=0):
        self.stand(b, h, points)
        b.put32(BASE + WORK + 4 * 0xBD32, stop)
        b.ready()
        b.call(name, 0xB7D0, BASE + WORK, stays=True)
        b.get(name + '_cells', BASE + WORK + 4, 4 * CELLS)
        b.get(name + '_flags', BASE + WORK, 4)
        b.get(name + '_stop', BASE + WORK + 4 * 0xBD32, 4)

    def walks(self, run, name, h, points, entered):
        """cell -> the first tick of the 120 a walk stands on it."""
        gain, first, days = {c: run[f'{name}_{c}'].eax for c in ball(h, SEEN)}, {}, [set() for _ in range(121)]
        days[0].add((h, min(points, 1000)))
        for t in range(121):
            for c, have in days[t]:
                first.setdefault(c, t)
                if c not in gain:
                    raise AssertionError(f'a walk leaves the {SEEN} cells that were asked')
                for m in near(c):
                    if m not in entered:
                        continue
                    price, acc = self.cost[self.terrain[m]], have
                    for u in range(t + 1, 121):
                        if acc < price:
                            acc = min(1000, acc + gain[c])
                        if acc >= price:
                            days[u].add((m, acc - price))
                            break
                        if not gain[c]:
                            break
        return first


def cells(raw): return {i: c for i, c in enumerate(struct.unpack(f'<{CELLS}I', raw)) if c != NONE}


def compare(ground, run, name, asked, h, points, entered):
    if run[name].fault:
        return f'{name}: falls'
    true, now = ground.walks(run, asked, h, points, entered), cells(run[name + '_cells'].bytes)
    if run[name + '_flags'].bytes != bytes(4) or run[name + '_stop'].bytes != bytes(4):
        return f'{name}: the work is not given back'
    if true != now:
        return f'{name}: {len(now)} cells, a walk of ten days reaches {len(true)}; too many {sorted(set(now) - set(true))[:4]}, missing {sorted(set(true) - set(now))[:4]}, another tick {sum(true[c] != now[c] for c in set(true) & set(now))}'


def told(ground, original, ours, name, h):
    a, b = cells(original[name + '_cells'].bytes), cells(ours[name + '_cells'].bytes)
    land = lambda s: sum(ground.terrain[c] not in ground.water for c in s)
    return f'({h % 220},{h // 220}) reaches {len(b)} (land {land(b)}); the original drew {len(a)} (land {land(a)})'
