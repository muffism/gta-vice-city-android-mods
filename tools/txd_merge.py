"""Copy textures that exist only in SRC.txd into DST.txd (RenderWare TXD, GTA III/VC). Writes OUT."""
import struct, sys
def parse(path):
    d = open(path, 'rb').read()
    t, size, ver = struct.unpack_from('<III', d, 0); assert t == 0x16
    st, ssz, sver = struct.unpack_from('<III', d, 12); assert st == 1
    count, dev = struct.unpack_from('<HH', d, 24)
    off, end, tex, ext = 12 + 12 + ssz, 12 + size, [], b''
    while off + 12 <= end:
        ct, csz, cver = struct.unpack_from('<III', d, off)
        chunk = d[off:off + 12 + csz]
        if ct == 0x15:
            nm = d[off+24+8:off+24+40].split(b'\0')[0].decode('latin-1').lower()
            tex.append((nm, chunk))
        else:
            ext += chunk
        off += 12 + csz
    return ver, dev, sver, tex, ext
dst, src, out = sys.argv[1:4]
ver, dev, sver, tex, ext = parse(dst)
have = {n for n, _ in tex}
extra = [(n, c) for n, c in parse(src)[3] if n not in have]
tex += extra
body = struct.pack('<III', 1, 4, sver) + struct.pack('<HH', len(tex), dev) + b''.join(c for _, c in tex) + ext
open(out, 'wb').write(struct.pack('<III', 0x16, len(body), ver) + body)
print('added', [n for n, _ in extra], '->', len(tex), 'textures')
