#!/usr/bin/env python3
from pathlib import Path
files = [
    "build/scripts/build-media.sh",
    "build/hooks/run-all.sh",
    "scripts/run-thinos-kvm.sh",
    "rootfs-overlay/usr/share/initramfs-tools/hooks/thinos-live",
    "rootfs-overlay/usr/share/initramfs-tools/scripts/local-top/thinos-ram",
]
for f in files:
    p = Path(f)
    data = p.read_bytes().replace(b"\r\n", b"\n").replace(b"\r", b"\n")
    p.write_bytes(data)
    print("fixed", f)
