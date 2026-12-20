"""Check the copied Keil paths, model constants, and every numeric window offline."""
from pathlib import Path
from collections import Counter, defaultdict
import csv
import hashlib
import math
import re
import xml.etree.ElementTree as ET

root = Path(__file__).resolve().parents[1]
fw = root / "firmware"
project = next((fw / "MDK-ARM").glob("*.uvprojx"))
tree = ET.parse(project)
for item in tree.iter("FilePath"):
    path = project.parent / item.text.replace("\\", "/")
    if not path.is_file():
        raise FileNotFoundError(path)
if not (project.parent / "libneai.a").read_bytes().startswith(b"!<arch>"):
    raise ValueError("Missing NanoEdge library")
header = (fw / "Nano/NanoEdgeAI.h").read_text("utf8")
for macro, value in [("AXIS_NUMBER", 6), ("DATA_INPUT_USER", 128), ("CLASS_NUMBER", 4)]:
    if not re.search(rf"^#define\s+{macro}\s+{value}\s*$", header, re.M):
        raise ValueError(macro)
counts = Counter()
windows = defaultdict(set)
manifest = root / "data/manifest.csv"
with manifest.open(encoding="utf-8-sig") as stream:
    rows = list(csv.DictReader(stream))
expected = {root / row["file"] for row in rows}
if expected != set((root / "data").rglob("*.csv")) - {manifest} or len(rows) != len(expected):
    raise ValueError("CSV inventory mismatch")
for row in rows:
    path = root / row["file"]
    raw = path.read_bytes()
    if hashlib.sha256(raw).hexdigest() != row["sha256"]:
        raise ValueError(path)
    lines = raw.splitlines()
    if len(lines) != int(row["windows"]):
        raise ValueError(path)
    for i, line in enumerate(lines, 1):
        values = line.split()
        if len(values) != 768 or not all(math.isfinite(float(v)) for v in values):
            raise ValueError((path, i))
        counts[path.parent.name] += 1
        windows[b" ".join(values)].add(path.parent.name)
print("Keil references and model dimensions OK")
print(len(rows), "files,", sum(counts.values()), "windows,", dict(counts))
print(len(windows), "distinct text windows,", sum(len(x) > 1 for x in windows.values()), "with multiple labels")
