"""Prepare private Mission 01 variants from the exact Phase 6 archive. Never install."""
import argparse
import hashlib
import struct
from pathlib import Path

# size in bytes, offset and length of the active definition, SHA-256
VERSIONS = {
    4: (55783721, 15670322, 234309, "f4a93d3227807df5d9a6b5dfc832c85b6da50e98aae414071b8071cfe9441f7c"),
    5: (56018817, 55783721, 235096, "88e96d7769b96f66756e24263a0a625d6adcd1cd26066d0f5aa333879c91e126"),
    6: (56254700, 56018817, 235883, "6d9c274ecd3ef03923244c2e37b3afbb232284500f8ff29168a15b0b3cd2af28"),
}
ENTRY = 518 * 12


def check(data, count):
    length, pos, size, digest = VERSIONS[count]
    if len(data) != length or hashlib.sha256(data).hexdigest() != digest:
        raise ValueError(f"Not the reference {count}-soldier archive")
    if struct.unpack_from("<III", data, ENTRY) != (1514887051, pos, size):
        raise ValueError("Unexpected directory")
    definition = data[pos:pos + size]
    if not definition.startswith(b"Version 209\r\n"):
        raise ValueError("Unknown mission format")
    for i, unit in enumerate((b"Sherman", b"Conners", b"Jones", b"Bradley", b"Bradley", b"Bradley")):
        uid = (0, 1, 2, 3, 364, 365)[i]
        if definition.count(b'"%s" 1 %d "' % (unit, uid)) != int(i < count):
            raise ValueError(f"Unexpected roster at ID {uid}")


def prepare(source, output):
    data = source.read_bytes()
    check(data, 6)
    # Phase 6 appended each revision and changed just one directory pair.
    # Reconstruct complete earlier snapshots in memory, without editing the source.
    files = {}
    for count in (4, 5, 6):
        length, pos, size, _ = VERSIONS[count]
        result = bytearray(data[:length])
        struct.pack_into("<II", result, ENTRY + 4, pos, size)
        check(result, count)
        dest = output / str(count) / "mission01.dat"
        if dest.exists():
            check(dest.read_bytes(), count)
        files[dest] = (result, count)
    for dest, (result, count) in files.items():
        if not dest.exists():
            dest.parent.mkdir(exist_ok=True, parents=True)
            with dest.open("xb") as stream:
                stream.write(result)
        check(dest.read_bytes(), count)
        print(f"Verified {count} soldiers, {len(result)} bytes, {VERSIONS[count][3]}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("--output", type=Path, default=Path(__file__).resolve().parents[2]
                        / "staging" / "Phase10B" / "CGSSquadSize")
    args = parser.parse_args()
    prepare(args.source, args.output)
