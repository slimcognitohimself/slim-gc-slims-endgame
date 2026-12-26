"""Makes assets/gold_glow.glb: the Gold Bolts' faint light, three crossed quads (2 units across) with a soft
white disc that fades to nothing at its edge. The mod draws it added to the frame (OPENRAC_PROP_ADD) and tints it
gold. No game data. Run from the repository: python3 tools/make_glow.py"""
import json, struct, zlib

N = 64  # the texture's size


def png(w, h, rows):
    def chunk(t, d):
        return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)
    raw = b"".join(b"\0" + r for r in rows)
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


rows = []
for y in range(N):
    r = bytearray()
    for x in range(N):
        d = (((x + 0.5) / N * 2 - 1) ** 2 + ((y + 0.5) / N * 2 - 1) ** 2) ** 0.5
        a = max(0.0, 1.0 - d) ** 2
        r += bytes((255, 255, 255, int(a * 255 + 0.5)))
    rows.append(bytes(r))
image = png(N, N, rows)

pos, uv = [], []
for axis in range(3):  # a quad facing each axis
    for u, v in ((0, 0), (1, 0), (1, 1), (0, 1)):
        p = [0.0, 0.0, 0.0]
        a, b = [k for k in range(3) if k != axis]
        p[a], p[b] = u * 2 - 1, v * 2 - 1
        pos += p
        uv += [u, v]
idx = []
for q in range(3):
    o = q * 4
    idx += [o, o + 1, o + 2, o, o + 2, o + 3]

bpos = struct.pack("<%df" % len(pos), *pos)
buv = struct.pack("<%df" % len(uv), *uv)
bidx = struct.pack("<%dH" % len(idx), *idx)
bidx += b"\0" * (-len(bidx) % 4)
blob = bpos + buv + bidx + image
blob += b"\0" * (-len(blob) % 4)
o1, o2, o3 = len(bpos), len(bpos) + len(buv), len(bpos) + len(buv) + len(bidx)
gltf = {
    "asset": {"version": "2.0"},
    "scene": 0, "scenes": [{"nodes": [0]}], "nodes": [{"mesh": 0}],
    "meshes": [{"primitives": [{"attributes": {"POSITION": 0, "TEXCOORD_0": 1}, "indices": 2, "material": 0}]}],
    "materials": [{"pbrMetallicRoughness": {"baseColorTexture": {"index": 0}, "metallicFactor": 0.0},
                   "alphaMode": "BLEND", "doubleSided": True, "extensions": {"KHR_materials_unlit": {}}}],
    "extensionsUsed": ["KHR_materials_unlit"],
    "textures": [{"source": 0}], "images": [{"bufferView": 3, "mimeType": "image/png"}],
    "buffers": [{"byteLength": len(blob)}],
    "bufferViews": [{"buffer": 0, "byteOffset": 0, "byteLength": len(bpos)},
                    {"buffer": 0, "byteOffset": o1, "byteLength": len(buv)},
                    {"buffer": 0, "byteOffset": o2, "byteLength": len(idx) * 2},
                    {"buffer": 0, "byteOffset": o3, "byteLength": len(image)}],
    "accessors": [{"bufferView": 0, "componentType": 5126, "count": 12, "type": "VEC3",
                   "min": [-1, -1, -1], "max": [1, 1, 1]},
                  {"bufferView": 1, "componentType": 5126, "count": 12, "type": "VEC2"},
                  {"bufferView": 2, "componentType": 5123, "count": len(idx), "type": "SCALAR"}],
}
js = json.dumps(gltf, separators=(",", ":")).encode()
js += b" " * (-len(js) % 4)
out = struct.pack("<III", 0x46546C67, 2, 12 + 8 + len(js) + 8 + len(blob))
out += struct.pack("<II", len(js), 0x4E4F534A) + js + struct.pack("<II", len(blob), 0x004E4942) + blob
open("assets/gold_glow.glb", "wb").write(out)
print("assets/gold_glow.glb", len(out), "bytes")
