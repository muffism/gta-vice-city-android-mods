"""Print texture names in a RenderWare .txd (GTA III/VC)."""
import struct, sys
def names(path):
    d = open(path, 'rb').read(); out = []; i = 12 + 12 + 4  # TXD header, struct header, count
    def walk(off, end):
        while off + 12 <= end:
            t, size, ver = struct.unpack_from('<III', d, off)
            if t == 0x15:  # texture native
                s = off + 12 + 12  # struct header inside
                out.append(d[s+8:s+40].split(b'\0')[0].decode('latin-1').lower())
            off += 12 + size
    walk(12, len(d))
    return out
a, b = set(names(sys.argv[1])), set(names(sys.argv[2]))
print(len(a), 'in A,', len(b), 'in B; only in B:', sorted(b - a))
