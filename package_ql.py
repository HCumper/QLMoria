"""Package a built QLMoria job for QPC2 and Q-emuLator."""

import argparse
import hashlib
from pathlib import Path
import struct
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

from build_ql import FILES, ROOT


def package(game, output):
    job = (game / "moria_exe").read_bytes()
    magic = b"]!QDOS File Header"
    header_end = len(magic) + struct.calcsize(">HBBII")
    if len(job) < header_end + 8 or not job.startswith(magic):
        raise ValueError("moria_exe needs a QDOS host-file header")
    header = struct.unpack_from(">HBBII", job, len(magic))
    if header[:3] != (15, 0, 1) or header[3] == 0 or job[header_end + 6:header_end + 8] != b"\x4a\xfb":
        raise ValueError("moria_exe has invalid QDOS executable metadata")

    files = {"moria_exe": job, "moria_scores": b""}
    for source, name in FILES.items():
        contents = (game / name).read_bytes()
        if contents != (ROOT / "files" / source).read_bytes():
            raise ValueError(f"{name} differs from files/{source}. Rebuild before packaging.")
        files[name] = contents

    files["README.md"] = (ROOT / "README-QL.md").read_bytes()
    files["LICENSE"] = (ROOT / "LICENSE").read_bytes()
    output.parent.mkdir(parents=True, exist_ok=True)
    with ZipFile(output, "w") as archive:
        for name, contents in sorted(files.items()):
            archive.writestr(ZipInfo(name), contents, compress_type=ZIP_DEFLATED, compresslevel=9)

    digest = hashlib.sha256(output.read_bytes()).hexdigest()
    checksum = output.with_suffix(output.suffix + ".sha256")
    checksum.write_bytes(f"{digest}  {output.name}\n".encode("ascii"))
    print(f"{output} ({output.stat().st_size:,} bytes)")
    print(f"{checksum} ({digest})")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("--game", type=Path, default=ROOT / "play")
    args = parser.parse_args()
    try:
        package(args.game, args.output)
    except (OSError, ValueError) as error:
        parser.exit(1, f"{error}\n")
