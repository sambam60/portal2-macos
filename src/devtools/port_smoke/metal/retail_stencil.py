"""Extract the two retail bytecode variants used by the Metal stencil smoke test."""
import lzma
import struct
import sys
from pathlib import Path


def shader(path, static_id):
    data = path.read_bytes()
    version, _, dynamic_count, _, _, count, _ = struct.unpack_from("<7I", data)
    if version != 6 or dynamic_count != 1:
        raise ValueError(f"Unexpected stencil shader layout in {path}")
    records = dict(struct.iter_unpack("<II", data[28:28 + 8 * count]))
    start = records[static_id]
    tag, = struct.unpack_from("<I", data, start)
    payload = data[start + 4:start + 4 + (tag & 0x3fffffff)]
    if tag >> 30 == 1 and payload.startswith(b"LZMA"):
        size, compressed_size = struct.unpack_from("<II", payload, 4)
        if len(payload) != 17 + compressed_size or size > 1 << 17:
            raise ValueError(f"Invalid LZMA block in {path}")
        # Valve stores the five LZMA properties after its two sizes.
        stream = payload[12:17] + struct.pack("<Q", size) + payload[17:]
        payload = lzma.decompress(stream, format=lzma.FORMAT_ALONE)
    elif tag >> 30 != 2:
        raise ValueError(f"Unsupported stencil shader block in {path}")
    combo, size = struct.unpack_from("<II", payload)
    if combo != 0 or len(payload) != 8 + size:
        raise ValueError(f"Unexpected stencil shader combo in {path}")
    return payload[8:]


if __name__ == "__main__":
    shader_root, output = map(Path, sys.argv[1:])
    for stage, combo in (("vs20", 1), ("ps20b", 0)):
        (output / stage).write_bytes(shader(shader_root / f"bufferclearobeystencil_{stage}.vcs", combo))
