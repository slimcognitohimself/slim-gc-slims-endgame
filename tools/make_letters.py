# Builds assets/platinum_letters.glb: glawks' PLATINUM lettering (MIT, from Transmog's
# prepare_platinum_logo.py: his glyph mask and glyph-run method) on a 12-sided cylinder the size of
# the vendor logo's lettering ring. No game data: the cylinder is plain numbers (radius, height,
# 12 sides, the ring's UV layout). Vertices in the logo's model units, game axes (z up), as the
# logo's joint 2 holds them; the mod scales by the logo's own scale when it attaches the prop.
import base64, json, math, struct, zlib, sys
MASK = zlib.decompress(base64.b64decode("eNrt2EsSgyAURNHb+990BqlKxKgQ5QFK35EfrDPBUgDnnHPOOdcnvfuc/d5ejPoO/lwmeXJ5vh6RHHfwdeSrt6+TvuxnfN3D16z+8t56RPrMxutWyafQp4OvsX1V8RnVp5avnC/7sT4BPlmf7r7sn/RV4ivSJ+cT72tqn1o+U/ua1ifa1+i+buFzzifOVztfY/rpqu+5vg58gv399X9VnzhfeV9Zn7v6jO7T3VfeZ25/a/9djXw2d9ia+eR9ZXwF+XT2tTs7E258f2d32/4UPlP6NPQV4P9+lUb1CfdV7KuiT7mvJ/vcxmfb37RCfdlv6KP1v+pt/e8X56yvnV/mP31d8NXNRwcLygu+JvS54vMkn3KfLj5rnwifhU96IZ2sf/gBqZHjnHPOOeeccwW9APj9C8c="))
H, SCALE = 0.032229, 88.7509  # the ring's half height (glTF units), model units per glTF unit
# the ring: 13 columns (12 sides, the seam repeated), u from 1.04272 down by 1/11.04, v 0.84082 bottom / 0.05493 top
pos, uv = [], []
pts = [(-0.15562,0.22239),(-0.24597,0.11479),(-0.27041,-0.02358),(-0.22239,-0.15562),(-0.11479,-0.24597),(0.02358,-0.27042),
       (0.15562,-0.22239),(0.24597,-0.11479),(0.27042,0.02358),(0.22239,0.15562),(0.11479,0.24597),(-0.02358,0.27041),(-0.15562,0.22239)]
us = [1.04272,0.95215,0.86182,0.77124,0.68091,0.59033,0.50000,0.40967,0.31909,0.22876,0.13818,0.04785,-0.04248]
for (x, z), u in zip(pts, us):
    pos += [(x, -H, z), (x, H, z)]
    uv += [(u, 0.84082), (u, 0.05493)]
verts, norms, idx = [], [], []
for seg in range(12):
    i = 2 * seg; a, b, c, d = pos[i:i + 4]
    u0, v0 = uv[i]; u1, v1 = uv[i + 3]
    nx, nz = (a[0] + c[0]) * .5, (a[2] + c[2]) * .5; nl = math.hypot(nx, nz); nrm = (nx / nl, 0, nz / nl)
    def point(u, v):
        t = (u - u0) / (u1 - u0); h = (v - v0) / (v1 - v0)
        return tuple((1 - t) * ((1 - h) * a[k] + h * b[k]) + t * ((1 - h) * c[k] + h * d[k]) for k in range(3))
    # each row's runs of glyph pixels, merged with the same run in the rows below into one rectangle
    rects, open_ = [], {}
    for y in range(129):
        runs = set()
        if y < 128:
            x = 0
            while x < 128:
                if not MASK[y * 128 + x]: x += 1; continue
                s0 = x
                while x < 128 and MASK[y * 128 + x]: x += 1
                runs.add((s0, x))
        for r in list(open_):
            if r not in runs: rects.append((r[0], r[1], open_.pop(r), y))
        for r in runs:
            if r not in open_: open_[r] = y
    for x0, x1, y0, y1 in rects:
        lo_v = max(v1, y0 / 128); hi_v = min(v0, y1 / 128)
        if lo_v >= hi_v: continue
        for rep in (-1, 0, 1):
            lo_u = max(u1, x0 / 128 + rep); hi_u = min(u0, x1 / 128 + rep)
            if lo_u >= hi_u: continue
            n = len(verts)
            for u, v in ((hi_u, hi_v), (hi_u, lo_v), (lo_u, hi_v), (lo_u, lo_v)):
                verts.append(point(u, v)); norms.append(nrm)
            idx += [n, n + 1, n + 2, n + 3, n + 2, n + 1]
# glTF (y up) -> game axes (z up): (x, y, z) -> (x, -z, y), a proper turn; then model units
G = lambda p, s: (p[0] * s, -p[2] * s, p[1] * s)
verts = [G(p, SCALE) for p in verts]; norms = [G(p, 1.0) for p in norms]
data = bytearray(); views = []; accs = []
def add(vals, fmt, kind, ctype, target, mm=False):
    data.extend(b'\0' * (-len(data) % 4)); off = len(data)
    for v in vals: data.extend(struct.pack(fmt, *v))
    views.append({'buffer': 0, 'byteOffset': off, 'byteLength': len(data) - off, 'target': target})
    a = {'bufferView': len(views) - 1, 'componentType': ctype, 'count': len(vals), 'type': kind}
    if mm: a['min'] = [min(v[k] for v in vals) for k in range(3)]; a['max'] = [max(v[k] for v in vals) for k in range(3)]
    accs.append(a); return len(accs) - 1
p = add(verts, '<fff', 'VEC3', 5126, 34962, True); nn = add(norms, '<fff', 'VEC3', 5126, 34962)
ix = add([(i,) for i in idx], '<H', 'SCALAR', 5123, 34963)
data.extend(b'\0' * (-len(data) % 4))
g = {'asset': {'version': '2.0'}, 'scene': 0, 'scenes': [{'nodes': [0]}], 'nodes': [{'mesh': 0}],
     'meshes': [{'primitives': [{'attributes': {'POSITION': p, 'NORMAL': nn}, 'indices': ix, 'material': 0}]}],
     'materials': [{'doubleSided': True, 'pbrMetallicRoughness': {'baseColorFactor': [.88, 1., 1., 1.], 'metallicFactor': 0, 'roughnessFactor': 1}}],
     'buffers': [{'byteLength': len(data)}], 'bufferViews': views, 'accessors': accs}
js = json.dumps(g, separators=(',', ':')).encode(); js += b' ' * (-len(js) % 4)
out = struct.pack('<III', 0x46546c67, 2, 28 + len(js) + len(data)) + struct.pack('<II', len(js), 0x4e4f534a) + js + struct.pack('<II', len(data), 0x004e4942) + data
open(sys.argv[1], 'wb').write(out)
print(len(verts), 'vertices', len(idx) // 3, 'triangles', len(out), 'bytes')
