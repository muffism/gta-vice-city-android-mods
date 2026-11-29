"""Add/replace files in a GTA III/VC IMG v1 archive (gta3.dir + gta3.img).

New data is appended to the end of the .img (2048-byte sectors) and the .dir entry
is pointed at it, so the 2 GB .img is never rewritten. Undo: restore the .dir backup
and truncate the .img to the size recorded in <dir>.undo.txt.

usage: python img_patch.py <path\\gta3.dir> <folder with .dff/.txd/...> [more folders]
"""
import os
import shutil
import struct
import sys

SECTOR = 2048


def main(dir_path, folders):
    img_path = dir_path[:-4] + ".img"
    raw = open(dir_path, "rb").read()
    entries = [list(struct.unpack_from("<II24s", raw, i)) for i in range(0, len(raw), 32)]
    index = {e[2].split(b"\0")[0].decode("latin-1").lower(): n for n, e in enumerate(entries)}

    undo = dir_path + ".undo.txt"
    if not os.path.exists(undo):
        shutil.copy2(dir_path, dir_path + ".before-patch")
        with open(undo, "w") as f:
            f.write(f"img_size={os.path.getsize(img_path)}\n")

    files = []
    for folder in folders:
        for root, _, names in os.walk(folder):
            files += [os.path.join(root, n) for n in names
                      if n.lower().endswith((".dff", ".txd", ".col", ".ifp"))]

    replaced = added = 0
    with open(img_path, "r+b") as img:
        img.seek(0, 2)
        end = img.tell()
        if end % SECTOR:
            img.write(b"\0" * (SECTOR - end % SECTOR))
            end = img.tell()
        for path in sorted(files):
            name = os.path.basename(path)
            if len(name) > 23:
                print("skip (name too long):", name)
                continue
            data = open(path, "rb").read()
            pad = (-len(data)) % SECTOR
            img.write(data + b"\0" * pad)
            off, size = end // SECTOR, (len(data) + pad) // SECTOR
            end += len(data) + pad
            key = name.lower()
            if key in index:
                entries[index[key]][0:2] = [off, size]
                replaced += 1
            else:
                entries.append([off, size, name.encode("latin-1").ljust(24, b"\0")])
                index[key] = len(entries) - 1
                added += 1

    with open(dir_path + ".tmp", "wb") as f:
        for off, size, nm in entries:
            f.write(struct.pack("<II24s", off, size, nm))
    os.replace(dir_path + ".tmp", dir_path)
    print(f"replaced {replaced}, added {added}, img now {end / 2**30:.2f} GB")


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2:])
