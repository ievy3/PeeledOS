"""Restore the v7.9 shader-cache identifier in the verified stripped r14 Mesa library."""
import hashlib
from pathlib import Path
import sys

path = Path(sys.argv[1])
before = path.read_bytes()
pinned = "c6c336f0a7018aed4bcfa45818d910021985accd0003a4f5d8cf7c55da3cd661"
if hashlib.sha256(before).hexdigest() == pinned:
    sys.exit(0)
if hashlib.sha256(before).hexdigest() != "28d68150cf120d905e3912ef91433c749dba4158b0e44460afe86fad3ce7abdb":
    sys.exit("Different build: retain its own build ID.")
marker = bytes.fromhex("040000001400000003000000474e5500")
if before.count(marker) != 1:
    sys.exit("Ambiguous GNU build ID")
start = before.index(marker) + len(marker)
after = before[:start] + bytes.fromhex("ac9a46b1d539dd1fe1e8223bb69cac7f90fde5df") + before[start + 20:]
if hashlib.sha256(after).hexdigest() != pinned:
    sys.exit("Unexpected pinned library digest")
path.write_bytes(after)
