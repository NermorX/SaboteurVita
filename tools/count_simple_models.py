#!/usr/bin/env python3
# Author: Nermor - counts how many models in a Saboteur archive carry a simple version (LOD) inside.
# Usage: python3 count_simple_models.py "<game folder>/France/Mega1.megapack"
# Reads only. Works on the .megapack and .kiloPack files of the retail PC game.
# File formats: github.com/Mercenaries-Fan-Build/notes-on-reversing-the-saboteur (MIT).
import struct
import sys
import zlib

MESH = b'AHSM'
MESH_HEADER = 276
MAX_BODY = 20 << 20


def blobs(pack):
    """The blobs of one ALBS sub-pack. The size of its table is found by adding up until the pack is full."""
    table = 8 + struct.unpack_from('<I', pack, 4)[0]
    count = total = 0
    while table + 24 * (count + 1) <= len(pack):
        total += struct.unpack_from('<I', pack, table + 24 * count + 8)[0]
        count += 1
        end = table + 24 * count + total
        if end == len(pack):
            break
        if end > len(pack):
            return None
    else:
        return None
    result, at = [], table + 24 * count
    for i in range(count):
        stored, size = struct.unpack_from('<II', pack, table + 24 * i + 8)
        result.append((at, stored, size))
        at += stored
    return result


def mesh_record(data, at):
    """(name, body) of a mesh record, or None."""
    if data[at:at + 4] != MESH or at + MESH_HEADER > len(data):
        return None
    size, _, stored = struct.unpack_from('<3I', data, at + 4)
    if size > MAX_BODY or stored > MAX_BODY:
        return None
    name = data[at + 20:at + MESH_HEADER].split(b'\0')[0].decode('latin1')
    body = data[at + MESH_HEADER:at + MESH_HEADER + stored]
    if stored != size:
        try:
            body = zlib.decompress(body)
        except zlib.error:
            return None
    return name, body


def triangles(body):
    """{level: triangles}, level 0 is the full model. None when the body is not understood."""
    if len(body) < 244:
        return None
    primitives, = struct.unpack_from('<H', body, 218)
    draws, = struct.unpack_from('<I', body, 232)
    if not 0 < primitives <= 5000 or not 0 < draws <= 5000:
        return None
    draw_at = len(body) - 16 * draws
    primitive_at = draw_at - 100 * primitives
    if primitive_at < 244 or struct.unpack_from('<i', body, primitive_at + 4)[0] != -1:
        return None
    levels = {}
    for i in range(draws):
        primitive, flags = struct.unpack_from('<I10xH', body, draw_at + 16 * i)
        if primitive >= primitives:
            return None
        if flags & 0x10:        # a damaged part
            continue
        indices, = struct.unpack_from('<I', body, primitive_at + 100 * primitive + 96)
        levels[flags & 7] = levels.get(flags & 7, 0) + indices // 3
    return levels


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__ or 'usage: count_simple_models.py <archive>')
    models = {}
    with open(sys.argv[1], 'rb') as f:
        magic, count = struct.unpack('<4sI', f.read(8))
        if magic != b'00PM':
            sys.exit('not a Saboteur megapack or kiloPack')
        index = f.read(20 * count)
        for i in range(count):
            _, _, size, offset = struct.unpack_from('<IIIQ', index, 20 * i)
            f.seek(offset)
            pack = f.read(size)
            for at, stored, full in (blobs(pack) or []) if pack[:4] == b'ALBS' else []:
                record = mesh_record(pack, at)
                if not record and pack[at:at + 1] == b'\x78' and full > MESH_HEADER:
                    try:
                        record = mesh_record(zlib.decompress(pack[at:at + stored]), 0)
                    except zlib.error:
                        continue
                if record and record[0] not in models:
                    models[record[0]] = triangles(record[1])
    read = {name: levels for name, levels in models.items() if levels}
    both = {name: levels for name, levels in read.items() if levels.get(0) and max(levels) > 0}
    only = sum(1 for levels in read.values() if not levels.get(0))
    print('%d models, %d understood' % (len(models), len(read)))
    print('%d have a full and a simple version, %d are simple only (merged city blocks)' % (len(both), only))
    for name, levels in sorted(both.items(), key=lambda m: -m[1][0])[:15]:
        print('  %-40s %6d -> %d triangles' % (name, levels[0], levels[max(levels)]))


main()
