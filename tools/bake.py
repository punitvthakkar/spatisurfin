#!/usr/bin/env python3
import json, math, struct, os, re, zlib
from collections import defaultdict, Counter
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# data/osm/*.json are Overpass extracts ("out geom"), not kept in the repo: linden = 52.5105,13.3735,52.5235,13.3935 and insel = 52.5100,13.4010,52.5165,13.4125 (Dec 2026, first so newer buildings win)
WEST = (52.5115, 13.3750, 52.5228, 13.3915)   # map 0 only: the strip Brandenburger Tor - Unter den Linden
MAPS = [(52.5290, 13.4050, (52.5085, 13.3915, 52.5430, 13.4180), ['insel', 'linden', 'museum', 'alex_eberswalder']),
        (52.4995, 13.4205, (52.4955, 13.4120, 52.5035, 13.4290), ['kreuzberg']),
        (52.4750, 13.4020, (52.4645, 13.3800, 52.4855, 13.4245), ['tempelhof']),
        (52.5140, 13.3555, (52.5068, 13.3300, 52.5212, 13.3810), ['tiergarten'])]
LM = ['Brandenburger Tor', 'Reichstag', 'Bundeskanzleramt', 'Haus der Kulturen', 'Siegess', 'Schloss Bellevue', 'Philharmonie', 'Flughafen Tempelhof', 'Fernsehturm', 'Berliner Dom', 'Altes Museum', 'Alte Nationalgalerie', 'Neues Museum', 'James-Simon', 'Bode-Museum', 'Bodemuseum', 'Pergamon', 'Humboldt Forum',
      'Park Inn', '030', 'Berlinian', 'Nikolaikirche', 'Marienkirche', 'Rotes Rathaus', 'Haus des Lehrers', 'Weltzeituhr', 'Volksbühne', 'Märkisches Museum', 'Neues Kreuzberger Zentrum',
      'Alexanderhaus', 'Berolinahaus', 'Staatsratsgebäude', 'Marstall', 'Ribbeck', 'Zentrum Kreuzberg', 'Humboldt-Forum', 'Berliner Schloss', 'Volksb', 'NKZ']
PAL = [0xf0dfbd, 0xe8d3a6, 0xefe6d4, 0xdcc9ae, 0xe9c9a4, 0xd9d6c8, 0xc9d2c4, 0xe6c2b0, 0xd4c3c0, 0xf2e8c8, 0xc8d3d8, 0xe0b98f, 0xdedad0, 0xead9c9, 0xcfc5b2]
NAMED = dict(white=0xf2f0ea, black=0x333333, grey=0xa8a8a6, gray=0xa8a8a6, lightgrey=0xcfcfcc, lightgray=0xcfcfcc, darkgrey=0x707070, darkgray=0x707070, silver=0xc0c4c6, red=0xb5523f, brown=0x8a6248,
  yellow=0xe8cf7a, beige=0xe8dcc0, orange=0xd99a5b, green=0x8ba888, blue=0x7d9ab5, lightblue=0xb8ccd8, lightyellow=0xf3eabf, lightgreen=0xbfd3b4, pink=0xe4b8b4, cream=0xf2e8c8, tan=0xd2b48c, maroon=0x7a3b34, darkred=0x8a3a30, sandstone=0xd6c09a, ivory=0xf3efdf, wheat=0xeed9b0, ochre=0xcc9a4c)
MATC = dict(brick=0xa8604a, sandstone=0xd6c09a, stone=0xcfc6b4, limestone=0xd9d0bc, concrete=0xb8b6b0, glass=0x9fb4c0, metal=0xaab0b4, wood=0x9a7650, copper=0x7fb09a, granite=0xa9a39c, marble=0xe6e2da)

def num(s, d=None):
    m = re.match(r'\s*(-?\d+(?:[.,]\d+)?)', s or '')
    return float(m.group(1).replace(',', '.')) if m else d
def col(s):
    if not s: return None
    s = s.strip().lower().split(';')[0]
    m = re.match(r'#?([0-9a-f]{6})$', s)
    if m: return int(m.group(1), 16)
    m = re.match(r'#([0-9a-f]{3})$', s)
    if m: return int(''.join(c * 2 for c in m.group(1)), 16)
    return NAMED.get(s.replace('_', '').replace(' ', ''))
def area2(p):  # sum(x_i*z_i+1 - x_i+1*z_i); buildings and areas: < 0
    return sum(p[i - 1][0] * p[i][1] - p[i][0] * p[i - 1][1] for i in range(len(p)))
def orient(p): return p if area2(p) < 0 else p[::-1]
def inside(p, x, z):
    c = False; j = len(p) - 1
    for i in range(len(p)):
        a, b = p[i], p[j]
        if (a[1] > z) != (b[1] > z) and x < (b[0] - a[0]) * (z - a[1]) / (b[1] - a[1]) + a[0]: c = not c
        j = i
    return c
def simplify(p, closed, eps):
    q = []
    for a in p:
        if not q or math.dist(a, q[-1]) > .15: q.append(a)
    if closed:
        while len(q) > 1 and math.dist(q[0], q[-1]) <= .15: q.pop()
    ch = True
    while ch and len(q) > (3 if closed else 2):
        ch = False; i = 0 if closed else 1
        while i < (len(q) if closed else len(q) - 1) and len(q) > (3 if closed else 2):
            a, b, c = q[i - 1], q[i], q[(i + 1) % len(q)]
            L = math.dist(a, c)
            d = abs((c[0] - a[0]) * (b[1] - a[1]) - (c[1] - a[1]) * (b[0] - a[0])) / L if L > .01 else 0
            if d < eps: q.pop(i); ch = True
            i += 1   # skip the neighbour so error cannot accumulate in one pass
        eps *= .5
    return q
def clip(p, lo, hi):
    for ax, v, s in ((0, lo[0], 1), (0, hi[0], -1), (1, lo[1], 1), (1, hi[1], -1)):
        o = []
        for i in range(len(p)):
            a, b = p[i - 1], p[i]; da, db = (a[ax] - v) * s, (b[ax] - v) * s
            if (da < 0) != (db < 0):
                t = da / (da - db); o.append((a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t))
            if db >= 0: o.append(b)
        p = o
        if not p: break
    return p
def rings(segs):
    segs = [list(s) for s in segs if len(s) > 1]; out = []
    while segs:
        r = segs.pop()
        while r[0] != r[-1]:
            for i, s in enumerate(segs):
                if s[0] == r[-1]: r += s[1:]
                elif s[-1] == r[-1]: r += s[::-1][1:]
                elif s[-1] == r[0]: r = s[:-1] + r
                elif s[0] == r[0]: r = s[::-1][:-1] + r
                else: continue
                segs.pop(i); break
            else: break
        if r[0] == r[-1]: r = r[:-1]
        if len(r) > 2: out.append(r)
    return out
def keyhole(outer, holes):
    outer = orient(outer); holes = [orient(h)[::-1] for h in holes]
    while holes:
        best = min((((a[0] - b[0]) ** 2 + (a[1] - b[1]) ** 2, k, i, j) for k, h in enumerate(holes) for j, b in enumerate(h) for i, a in enumerate(outer)))
        _, k, i, j = best; h = holes.pop(k)
        outer = outer[:i + 1] + h[j:] + h[:j + 1] + outer[i:]
    return outer

def bake(mid):
    lat0, lon0, (S, W, N, E), files = MAPS[mid]
    kx = 111320 * math.cos(math.radians(lat0))
    P = lambda la, lo: ((lo - lon0) * kx, -(la - lat0) * 110574)
    lo = P(N, W); hi = P(S, E)
    zones = [(lo, hi)]
    if mid == 0: zones.append((P(WEST[2], WEST[1]), P(WEST[0], WEST[3]))); lo = (zones[1][0][0], lo[1])
    els = {}
    for f in files:
        for e in json.load(open(f'{ROOT}/data/osm/{f}.json'))['elements']: els.setdefault((e['type'], e['id']), e)
    pts, strs, sidx = [], bytearray(b'\0'), {}
    def S_(s):
        if not s: return -1
        if s not in sidx: sidx[s] = len(strs); strs.extend(s.encode() + b'\0')
        return sidx[s]
    def put(p): k = len(pts); pts.extend(p); return k, len(p)
    pad = [((a[0] - 60, a[1] - 60), (b[0] + 60, b[1] + 60)) for a, b in zones]
    near = lambda p: any(a[0] <= q[0] <= b[0] and a[1] <= q[1] <= b[1] for q in p for a, b in pad)
    B, PT, R, A, ND = [], [], [], [], []
    usedpoly = set()
    def polys(e):   # -> [(outer, [inner...])]
        if e['type'] == 'way':
            g = [P(q['lat'], q['lon']) for q in e.get('geometry', []) if q]
            if len(g) > 3 and g[0] == g[-1]: return [(g[:-1], [])]
            return []
        o, inn = [], []
        for m in e.get('members', []):
            if m['type'] != 'way' or not m.get('geometry'): continue
            seg = []; run = []
            for q in m['geometry']:
                if q: run.append(P(q['lat'], q['lon']))
                else:
                    if len(run) > 1: seg.append(run)
                    run = []
            if len(run) > 1: seg.append(run)
            (inn if m.get('role') == 'inner' else o).extend(seg)
        O = rings(o); I = rings(inn)
        return [(r, [h for h in I if inside(r, *h[0]) or inside(r, *h[len(h) // 2])]) for r in O]
    def node(p, k, name=None):
        if any(a[0] <= p[0] <= b[0] and a[1] <= p[1] <= b[1] for a, b in zones): ND.append((p[0], p[1], k, S_(name)))
    HW = dict(motorway=(0, 10), trunk=(0, 11), primary=(0, 11), secondary=(0, 10), tertiary=(0, 8.5), residential=(1, 7), unclassified=(1, 7), living_street=(1, 6), road=(1, 7), busway=(1, 6),
              service=(2, 4), track=(2, 3), pedestrian=(4, 6), cycleway=(3, 2), footway=(4, 2.2), path=(4, 2), bridleway=(4, 2), corridor=None, steps=(5, 3))
    SURF = dict(asphalt=0, concrete=0, paved=0, sett=1, cobblestone=1, unhewn_cobblestone=1, paving_stones=2, gravel=3, compacted=3, fine_gravel=3, unpaved=3, dirt=3, ground=3, pebblestone=3, sand=3, earth=3)
    for (ty, i), e in els.items():
        t = e.get('tags') or {}
        if not t: continue
        name = t.get('name')
        kind = None
        if 'shop' in t and t['shop'] in ('kiosk', 'convenience', 'newsagent') and (t['shop'] != 'newsagent'): kind = 3
        elif t.get('amenity') in ('cafe', 'restaurant', 'bar', 'pub', 'fast_food', 'biergarten', 'ice_cream'): kind = 5
        elif 'shop' in t and t['shop'] not in ('no', 'vacant'): kind = 4
        elif t.get('railway') in ('station', 'halt', 'subway_entrance') : kind = 6
        elif t.get('natural') == 'tree': kind = 0
        elif t.get('highway') == 'street_lamp': kind = 1
        elif t.get('highway') == 'traffic_signals': kind = 2
        elif t.get('amenity') == 'bench': kind = 7
        if ty == 'node':
            if kind is not None: node(P(e['lat'], e['lon']), kind, name or (t.get('brand') if kind > 2 else None))
            continue
        g = [P(q['lat'], q['lon']) for q in e.get('geometry', []) if q] if ty == 'way' else []
        if kind is not None and kind > 2 and (g or ty == 'relation'):
            q = g or [p for r, _ in polys(e) for p in r]
            if q: node((sum(p[0] for p in q) / len(q), sum(p[1] for p in q) / len(q)), kind, name)
        if t.get('natural') == 'tree_row' and len(g) > 1:
            for a, b in zip(g, g[1:]):
                L = math.dist(a, b); n = max(1, int(L / 8))
                for k in range(n): node((a[0] + (b[0] - a[0]) * (k + .5) / n, a[1] + (b[1] - a[1]) * (k + .5) / n), 0)
        under = t.get('location') == 'underground' or (num(t.get('layer'), 0) < 0)
        bt = t.get('building'); bp = t.get('building:part')
        lmpoly = name and t.get('man_made') != 'bridge' and ('historic' in t or t.get('man_made') in ('tower', 'chimney', 'clock') or t.get('tourism') in ('attraction', 'artwork', 'museum')) and 'highway' not in t and 'railway' not in t and t.get('landuse') is None and t.get('leisure') is None and t.get('place') is None
        if (bt and bt != 'no' or bp and bp != 'no' or lmpoly) and not (under and not lmpoly) and t.get('natural') != 'water':
            for r, inn in polys(e):
                if not near(r): continue
                r = simplify(r, True, .3)
                if len(r) < 3: continue
                r = orient(r); ar = -area2(r) / 2
                if ar < 2 or (lmpoly and not bt and not bp and ar > 9000): continue
                k = bt if bt and bt != 'no' else bp or 'yes'
                lv = num(t.get('building:levels')); yr = num((t.get('start_date') or t.get('year_of_construction') or '').lstrip('~cC. '), 0)
                if yr and yr < 30: yr = yr * 100 - 50
                am = t.get('amenity', '')
                if k in ('church', 'cathedral', 'chapel', 'synagogue', 'mosque') or am == 'place_of_worship': use = 5
                elif k in ('garage', 'garages', 'shed', 'carport', 'roof', 'kiosk', 'hut', 'service', 'transformer_tower', 'toilets', 'container', 'ruins', 'bunker', 'greenhouse') or t.get('man_made') == 'bridge': use = 6
                elif k in ('museum', 'school', 'public', 'civic', 'government', 'university', 'hospital', 'kindergarten', 'train_station', 'college', 'library', 'theatre', 'sports_hall', 'fire_station') or am in ('school', 'theatre', 'university', 'townhall', 'library', 'courthouse', 'police', 'embassy') or t.get('tourism') == 'museum': use = 4
                elif k in ('office', 'commercial', 'hotel', 'retail', 'supermarket', 'industrial', 'warehouse', 'mall') or 'office' in t or t.get('tourism') == 'hotel': use = 3
                elif 1950 <= yr < 1991 or (not yr and lv and lv >= 8): use = 2
                elif yr >= 1991: use = 1
                elif ar < 45 and not lv and 'height' not in t: use = 6
                else: use = 0
                if lmpoly and not bt and not bp: use = 7
                if name and any(s in name for s in LM) and (bt and bt != 'no' or not bp): use = 7
                mh = num(t.get('min_height')); mh = mh if mh is not None else (num(t.get('building:min_level'), 0)) * 3.4
                h = num(t.get('height')) or num(t.get('building:height'))
                tag = h is not None
                if h is None: h = lv * 3.4 + (2 if lv > 1 else 1) if lv else {0: 22, 1: 20, 2: 32, 3: 20, 4: 17, 5: 18, 6: 3.6, 7: 12}[use]
                if k == 'roof': h = h if tag or lv else 5; mh = max(mh, h - .6)
                if h <= mh: h = mh + .6
                rs = t.get('roof:shape'); rf = {None: 1 if use in (0, 5) else 0, 'flat': 0, 'dome': 2, 'pyramidal': 2, 'onion': 2, 'cone': 2, 'round': 1}.get(rs, 1)
                c = col(t.get('building:colour') or t.get('building:color'))
                if c is None: c = MATC.get(t.get('building:material') or t.get('building:facade:material'))
                hsh = zlib.crc32(str(i).encode())
                if c is None: c = PAL[hsh % len(PAL)] if use in (0, 1) else [0xcfcac0, 0xd8d4ca, 0xc4c2ba, 0xe0d8c8, 0xbfc4c4][hsh % 5]
                d = dict(known=tag or lv is not None, p=r, h=h, mh=mh, lv=int(min(255, max(1, lv or round((h - mh - 2) / 3.6) or 1))), use=use, rf=rf, c=c, n=name, a=ar, tag=tag, lm=bool(name and any(s in name for s in LM)), inn=len(inn),
                         bb=(min(q[0] for q in r), min(q[1] for q in r), max(q[0] for q in r), max(q[1] for q in r)))
                (PT if bp and bp != 'no' and not (bt and bt != 'no') else B).append(d)
            if not lmpoly: continue
            continue
        hw = t.get('highway'); rw = t.get('railway')
        tun = 1 if t.get('tunnel') not in (None, 'no') else 0; br = 1 if t.get('bridge') not in (None, 'no') else 0
        lanes = int(num(t.get('lanes'), 0))
        if hw and t.get('area') == 'yes' or (ty == 'relation' and hw):
            for r, inn in polys(e):
                if hw in ('pedestrian', 'footway') and near(r): A.append((2, r, inn))
        elif hw and HW.get(hw) and len(g) > 1 and near(g):
            k, w = HW[hw]
            if hw != 'steps' and tun and num(t.get('layer'), 0) < 0 and k > 2: continue
            w = num(t.get('width')) or (lanes * 3.2 + (1.5 if k == 1 else 0) if lanes else w)
            w = min(max(w, 1.5), 45)
            if t.get('oneway') == 'yes' and not lanes and k < 2 and not t.get('width'): w = min(w, 7)
            one = 1 if t.get('oneway') == 'yes' or t.get('junction') == 'roundabout' else 2 if t.get('oneway') == '-1' else 0
            R.append((simplify(g, False, .2), w, k, min(lanes or (1 if one else 2), 8) if k < 3 else 1, one, SURF.get((t.get('surface') or '').split(':')[0], 0 if k < 4 else 2), br, tun, name))
        elif rw in ('tram', 'subway', 'light_rail', 'rail') and len(g) > 1 and near(g):
            k = {'tram': 6, 'subway': 7}.get(rw, 8)
            R.append((simplify(g, False, .15), 2.6 if k < 8 else 3.2, k, 1, 1 if t.get('oneway') == 'yes' else 0, 0, br, tun, name or t.get('ref')))
        else:
            le, lu, na = t.get('leisure'), t.get('landuse'), t.get('natural')
            if (na == 'water' or t.get('waterway') in ('riverbank', 'dock') or lu == 'basin') and not (t.get('water') in ('fountain', 'pool', 'reflecting_pool', 'wastewater') or t.get('amenity') == 'fountain' or under or tun): k = 0
            elif le == 'playground': k = 4
            elif le == 'pitch': k = 3
            elif le in ('park', 'garden') or lu in ('grass', 'village_green', 'recreation_ground', 'cemetery', 'flowerbed', 'meadow', 'forest', 'allotments') or na in ('grassland', 'scrub', 'wood', 'shrubbery', 'heath'): k = 1
            elif t.get('place') == 'square' : k = 2
            else: continue
            for r, inn in polys(e):
                if near(r) or k == 0: A.append((k, r, inn))
    if mid > 1:
        for d in B:
            if d['use'] or d['known'] or d['a'] > 220: continue
            x0, z0, x1, z1 = d['bb']
            if not any(o is not d and o['a'] > 40 and o['bb'][0] < x1 + 1 and o['bb'][2] > x0 - 1 and o['bb'][1] < z1 + 1 and o['bb'][3] > z0 - 1 for o in B):
                d['h'], d['lv'] = 6.2, 2
    grid = defaultdict(list)
    for d in B:
        d['kids'] = []
        for gx in range(int(d['bb'][0] // 64), int(d['bb'][2] // 64) + 1):
            for gz in range(int(d['bb'][1] // 64), int(d['bb'][3] // 64) + 1): grid[gx, gz].append(d)
    keepP = []
    for q in PT:
        cx = sum(v[0] for v in q['p']) / len(q['p']); cz = sum(v[1] for v in q['p']) / len(q['p']); own = None
        for d in sorted(grid[int(cx // 64), int(cz // 64)], key=lambda d: d['a']):
            if d['a'] >= q['a'] * .9 and (inside(d['p'], cx, cz) or inside(d['p'], *q['p'][0]) and inside(d['p'], *q['p'][len(q['p']) // 2])): own = d; break
        if own: own['kids'].append(q)
        else: keepP.append(q)
    out = []; dropped = 0
    for d in B:
        ks = d['kids']; cov = sum(k['a'] for k in ks if k['mh'] < 3)
        if d['lm'] and ks:
            if not d['tag']: d['h'] = max(k['h'] for k in ks)
            out.append(d)
        elif ks and cov > .7 * d['a']:
            dropped += 1
            for k in sorted(ks, key=lambda k: -k['a']):
                k['n'] = k['n'] or d['n']; k['c'] = k['c'] if k['use'] != d['use'] else d['c']; k['use'] = d['use'] if d['use'] != 6 else k['use']; out.append(k)
        else:
            out.append(d); out += [k for k in ks if k['h'] > d['h'] + .3]
    out += keepP
    for d in out:
        if d['n'] == 'Berliner Schloss': d['n'] = 'Humboldt Forum (Berliner Schloss)'
    for (ty, i), e in els.items():   # named theatres etc. mapped only as a point: name the building around it
        n = (e.get('tags') or {}).get('name')
        if ty == 'node' and n and any(q in n for q in ('Volksbühne am', 'Kreuzberger Zentrum', 'Zentrum Kreuzberg', 'Kesselhaus Kultur', 'Maschinenhaus Kultur')):
            x, z = P(e['lat'], e['lon'])
            for d in sorted(out, key=lambda d: d['a']):
                if d['a'] > 150 and not d['n'] and inside(d['p'], x, z): d['n'] = n; d['use'] = 7 if 'Volks' in n or 'Zentrum' in n else d['use']; break
    rec = [bytearray() for _ in range(4)]
    out = [d for d in out if near(d['p'])]
    for d in out:
        s, n = put(d['p']); c = d['c']; c = (c >> 16 & 255) | (c & 0xff00) | (c & 255) << 16 | 0xff000000
        rec[0] += struct.pack('<IIffBBBBIi', s, n, d['h'], d['mh'], d['lv'], d['use'], d['rf'], 0, c, S_(d['n']))
    for p, w, k, ln, one, sf, br, tn, name in R:
        s, n = put(p); rec[1] += struct.pack('<IIfBBBBBBxxi', s, n, w, k, ln, one, sf, br, tn, S_(name))
    AO = []
    for k, r, inn in A:
        whole = [z for z in pad if all(z[0][0] <= q[0] <= z[1][0] and z[0][1] <= q[1] <= z[1][1] for q in r)][:1]
        for clo, chi in whole or pad:
            q = clip(r, clo, chi)
            if len(q) < 3: continue
            q = simplify(q, True, .3)
            if len(q) < 3 or abs(area2(q)) / 2 < (60 if k == 0 else 8): continue
            hs = []
            for h in inn:
                h = clip(h, (clo[0] + .5, clo[1] + .5), (chi[0] - .5, chi[1] - .5)); h = simplify(h, True, .3) if len(h) > 2 else h
                if len(h) > 2 and abs(area2(h)) / 2 > (20 if k == 0 else 40): hs.append(h)
            AO.append((k, keyhole(q, hs), len(hs), abs(area2(q)) / 2))
    for k, r, _, _ in AO:
        s, n = put(r); rec[2] += struct.pack('<IIBxxx', s, n, k)
    for x, z, k, nm in ND: rec[3] += struct.pack('<ffBxxxi', x, z, k, nm)
    while len(strs) % 4: strs.append(0)
    with open(f'{ROOT}/assets/map{mid}.bin', 'wb') as f:
        f.write(struct.pack('<I6I4f', 0x504d5053, len(out), len(R), len(AO), len(ND), len(pts), len(strs), *lo, *hi))
        f.write(b''.join(struct.pack('<ff', *p) for p in pts)); [f.write(x) for x in rec]; f.write(strs)
    print(f'map{mid}: bld {len(out)} (outlines replaced by parts {dropped}, with unfilled holes {sum(1 for d in out if d.get("inn"))}) use', dict(Counter(d['use'] for d in out)), 'roads', dict(Counter(r[2] for r in R)), 'areas', dict(Counter(a[0] for a in AO)), 'nodes', dict(Counter(n[2] for n in ND)), 'pts', len(pts), 'str', len(strs))
    print('  water:', [(round(a[3]), a[2], len(a[1])) for a in sorted(AO, key=lambda a: -a[3]) if a[0] == 0][:12])
    wet = lambda la, lo_: any(a[0] == 0 and inside(a[1], *P(la, lo_)) for a in AO)
    if mid == 0:
        for nm, la, l in (('Lustgarten dry', 52.5186, 13.3995), ('Spree WET', 52.5190, 13.4024), ('Fischerinsel dry', 52.5128, 13.4060), ('Kupfergraben WET', 52.5195, 13.3973), ('Alex dry', 52.5219, 13.4132)): print('  ', nm, wet(la, l))
        for y in range(0, 60): print(''.join('#' if wet(52.5235 - y * .00025, 13.3915 + x * .0002) else '.' for x in range(0, 125)))
    for s in LM:
        m = [(d['n'], d['use'], round(d['h']), round(d['a'])) for d in out if d['n'] and s in d['n']]
        print('  ', s, m[:4])
import sys
for m in map(int, sys.argv[1:] or range(4)): bake(m)
