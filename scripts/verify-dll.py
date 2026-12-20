#!/usr/bin/env python3
"""Fails unless the given file is a 32-bit x86 DLL with both FOSE plugin exports."""
import struct
import sys

REQUIRED_EXPORTS = {"FOSEPlugin_Query", "FOSEPlugin_Load"}


def check(path):
    data = open(path, "rb").read()
    u16 = lambda off: struct.unpack_from("<H", data, off)[0]
    u32 = lambda off: struct.unpack_from("<I", data, off)[0]

    pe = u32(0x3C)
    if data[:2] != b"MZ" or data[pe:pe + 4] != b"PE\0\0":
        return "not a PE file"
    machine, sections = u16(pe + 4), u16(pe + 6)
    optional_size, characteristics = u16(pe + 20), u16(pe + 22)
    optional = pe + 24
    if machine != 0x014C:
        return f"machine is 0x{machine:04X}, expected 0x014C (i386): NOT 32-BIT x86"
    if u16(optional) != 0x010B:
        return "optional header is not PE32: NOT 32-BIT"
    if not characteristics & 0x2000:
        return "not a DLL"

    def offset(rva):
        for i in range(sections):
            s = optional + optional_size + 40 * i
            start, raw_size, raw = u32(s + 12), u32(s + 16), u32(s + 20)
            if start <= rva < start + raw_size:
                return raw + rva - start
        raise ValueError(f"RVA 0x{rva:X} is in no section")

    exports = set()
    export_rva = u32(optional + 96)
    if export_rva:
        table = offset(export_rva)
        names = offset(u32(table + 32))
        for i in range(u32(table + 24)):
            name = offset(u32(names + 4 * i))
            exports.add(data[name:data.index(b"\0", name)].decode("ascii"))
    missing = REQUIRED_EXPORTS - exports
    return f"missing exports: {', '.join(sorted(missing))}" if missing else None


if len(sys.argv) != 2:
    sys.exit(f"usage: {sys.argv[0]} <dll>")
try:
    error = check(sys.argv[1])
except (OSError, ValueError, struct.error) as e:
    error = str(e)
if error:
    sys.exit(f"VERIFY FAILED: {sys.argv[1]}: {error}")
print(f"verified: {sys.argv[1]} is a 32-bit x86 DLL with the FOSE exports")
