#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The three files of JieLi's AC79 SDK (Apache-2.0) that a package holds, taken back out of a SLOOP package, so that a
build needs no SDK checkout. Each is checked against the SHA-256 of the SDK's own file (tools/build.py SDK_SHA256).

  tools/sdk_from_package.py PACKAGE.fwsc SDK_DIR
"""
import hashlib
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import build  # noqa: E402
import fm1pkg_make as m  # noqa: E402


def entry(area, off, base):
    e = area[off:off + 32]
    _, _, o, n, _, _, _, name = struct.unpack("<HHIIBBH16s", e)
    return name.split(b"\0")[0].decode("latin-1"), bytes(area[base + o:base + o + n])


def main(pkg, sdk):
    raw = Path(pkg).read_bytes()
    img = b"".join(raw[i * 0x30:i * 0x30 + 0x2F] for i in range(20)) + raw[20 * 0x30:]
    e = bytearray(img[0x40:0x90])
    m.enc(e, 0, 0x50)
    off, n = struct.unpack_from("<II", e, 8)
    flash = bytearray(img[off:off + n])
    head = bytearray(flash[:0x100])
    for o in range(0, 0x100, 32):
        m.enc(head, o, 32)
    _, _, o, n = struct.unpack_from("<HHII", head, 32)
    files = {"uboot.boot": bytes(flash[o:o + n])}
    area = bytearray(flash[0x4000:])
    m.sfc(area, 0, len(area), 0, m.KEY)
    files["cfg_tool.bin"] = entry(area, 64, 0)[1]
    blk = struct.unpack_from("<HHII", area, 0)[3]
    files["cfg/eq_cfg_hw.bin"] = entry(area, blk + 32, blk)[1]
    for name, sha in build.SDK_SHA256.items():
        if hashlib.sha256(files[name]).hexdigest() != sha:
            raise SystemExit(f"sdk_from_package: {name} ({len(files[name])} B) is not the SDK's")
        path = Path(sdk) / "cpu" / "wl82" / "tools" / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(files[name])
        print(f"{path}: {len(files[name])} B, checked")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(*sys.argv[1:])
