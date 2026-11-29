"""Adds Vice City Deluxe's extra map files (from its modloader Loader.txt) to data\\gta_vc.dat.
IDE/MODELFILE/COLFILE lines go after the generic COLFILE line (before any IPL), IPL lines after stadint.IPL."""
import sys

p = sys.argv[1]
lines = open(p, encoding="latin-1").read().replace("\r\n", "\n").split("\n")
ide = [r"IDE DATA\MAPS\mxtrk\mxtrk.IDE", r"IDE DATA\MAPS\opark\opark.IDE", r"IDE DATA\MAPS\wfeditor\wfeditor.IDE",
       r"IDE DATA\MAPS\rally.IDE", r"MODELFILE MODELS\GENERIC\NOWHEEL.DFF", r"COLFILE 0 MODELS\COLL\MXTRK.COL",
       r"COLFILE 0 MODELS\COLL\OPARK.COL", r"COLFILE 0 MODELS\COLL\RALLY.COL", r"COLFILE 0 MODELS\COLL\WFEDITOR.COL"]
ipl = [r"IPL DATA\MAPS\mxtrk\mxtrk.IPL", r"IPL DATA\MAPS\opark\opark.IPL", r"IPL DATA\MAPS\wfeditor\wfeditor.IPL",
       r"IPL DATA\MAPS\rally.IPL", r"IPL DATA\MAPS\trialbike.IPL"]
if any("rally.IDE" in l for l in lines):
    print("already patched")
    sys.exit()
i = max(n for n, l in enumerate(lines) if l.upper().startswith(r"COLFILE 0 MODELS\COLL\GENERIC.COL"))
lines[i + 1:i + 1] = ide
j = max(n for n, l in enumerate(lines) if "stadint.IPL" in l)
lines[j + 1:j + 1] = ipl
open(p, "w", encoding="latin-1", newline="\r\n").write("\n".join(lines))
print("gta_vc.dat patched")
