#!/usr/bin/env python3
"""Print the ccache Windows zip arch that matches cmake's PE machine.

CMake launches ccache. An x64 cmake cannot start the aarch64 ccache zip.
"""
import os
import shutil
import struct
import sys

MACHINES = {0x8664: "x86_64", 0xAA64: "aarch64"}


def cmake_path():
    path = shutil.which("cmake")
    if not path:
        sys.exit("cmake is not on PATH")
    if path.lower().endswith(".cmd"):
        exe = path[:-4] + ".exe"
        if os.path.isfile(exe):
            path = exe
    return path


def pe_machine(path):
    with open(path, "rb") as f:
        data = f.read()
    if data[:2] != b"MZ":
        sys.exit("cmake is not a PE binary: " + path)
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    return struct.unpack_from("<H", data, pe + 4)[0]


def arch_for_machine(machine):
    if machine not in MACHINES:
        sys.exit("cmake PE machine %#x is not x86_64 or arm64" % machine)
    return MACHINES[machine]


def main():
    print(arch_for_machine(pe_machine(cmake_path())))


if __name__ == "__main__":
    main()
