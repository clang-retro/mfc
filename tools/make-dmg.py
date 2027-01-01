#!/usr/bin/env python3
"""Make a Mac disk image (.dmg) from a folder, on any system.

Usage: make-dmg.py [--name NAME] [--raw] FOLDER OUT.dmg

The script writes an HFS+ volume that holds the files and folders of
FOLDER, and puts it in a UDIF disk image (the .dmg format of Mac OS X and
macOS). It does not need hdiutil, a kernel driver or root access.

- --name NAME: the name of the volume (default: the name of FOLDER).
- --raw: keep the blocks of the volume without compression, and write the
  image as Mac OS X 10.0 does (UDRO). Use this for Mac OS X 10.0, which
  can not read zlib-compressed images. The default is zlib compression
  (UDZO).

The block table is in an XML property list. A raw image also has it in a
resource fork after the data, because Mac OS X 10.0 reads it there.

The volume has a block size of 4096 bytes. Each file has one data fork
in one extent. The script does not copy resource forks, extended
attributes or symbolic links. A file that its owner can execute gets mode
755, and other files get mode 644. The owner is root and the group is
admin; Mac OS X ignores the owners of a disk image by default.
"""
import argparse
import base64
import binascii
import os
import plistlib
import struct
import sys
import time
import uuid
import zlib

BLOCK = 4096
CATALOG_NODE = 8192
EXTENTS_NODE = 4096
# Seconds from 1 January 1904 (the HFS+ epoch) to 1 January 1970.
EPOCH_1904 = 2082844800
SECTOR = 512
CHUNK_SECTORS = 0x800


# Returns the time NOW as seconds since 1904, the format of HFS+ dates.
def hfs_time(now):
    return (int(now) + EPOCH_1904) & 0xFFFFFFFF


# Returns the number of blocks that hold N bytes.
def blocks_for(n):
    return (n + BLOCK - 1) // BLOCK


# One file or folder of the volume.
class Node:
    # Makes a node with the catalog node ID cnid, the parent ID parent and
    # the name name. path is the file on disk (None for a folder).
    def __init__(self, cnid, parent, name, path, is_dir):
        self.cnid = cnid
        self.parent = parent
        self.name = name
        self.path = path
        self.is_dir = is_dir
        self.children = []
        self.size = 0 if is_dir else os.path.getsize(path)
        self.start = 0
        self.executable = (not is_dir) and os.access(path, os.X_OK)


# Returns the key that orders the name NAME in the catalog. HFS+ compares
# names without case; for the ASCII names here, lower case is the same.
def name_order(name):
    return name.lower().encode("utf-16-be")


# Reads FOLDER and returns the list of nodes. The root folder (ID 2) is
# first. IDs 3 to 15 are kept for the system, so the others start at 16.
def scan(folder, volname):
    root = Node(2, 1, volname, None, True)
    nodes = [root]
    next_id = [16]

    # Adds the contents of the folder PATH under the node PARENT.
    def walk(path, parent):
        for entry in sorted(os.listdir(path), key=name_order):
            full = os.path.join(path, entry)
            if os.path.islink(full):
                sys.exit("make-dmg: symbolic links are not supported: " + full)
            node = Node(next_id[0], parent.cnid, entry, None if os.path.isdir(full) else full,
                        os.path.isdir(full))
            next_id[0] += 1
            parent.children.append(node)
            nodes.append(node)
            if node.is_dir:
                walk(full, node)

    walk(folder, root)
    return nodes, next_id[0]


# Packs an HFS+ catalog key: parent ID and name in UTF-16.
def catalog_key(parent, name):
    u = name.encode("utf-16-be")
    return struct.pack(">HIH", 6 + len(u), parent, len(u) // 2) + u


# Packs the BSD information (owner, group, mode) of a catalog record.
def bsd_info(mode):
    return struct.pack(">IIBBHI", 0, 80, 0, 0, mode, 0)


# Packs fork data: logical size, clump size, total blocks and the extents
# (only the first extent is used).
def fork_data(size, start, count):
    ext = struct.pack(">II", start, count) + b"\0" * 56
    return struct.pack(">QII", size, 0, count) + ext


# Packs the catalog record of the folder NODE (88 bytes).
def folder_record(node, now):
    return (struct.pack(">hHII", 1, 0, len(node.children), node.cnid)
            + struct.pack(">5I", now, now, now, now, 0)
            + bsd_info(0o040755) + b"\0" * 16 + b"\0" * 16 + struct.pack(">II", 0, 0))


# Packs the catalog record of the file NODE (248 bytes).
def file_record(node, now):
    mode = 0o100755 if node.executable else 0o100644
    count = blocks_for(node.size)
    return (struct.pack(">hHII", 2, 0x0002, 0, node.cnid)
            + struct.pack(">5I", now, now, now, now, 0)
            + bsd_info(mode) + b"\0" * 16 + b"\0" * 16 + struct.pack(">II", 0, 0)
            + fork_data(node.size, node.start if count else 0, count)
            + fork_data(0, 0, 0))


# Packs a thread record. A thread gives the parent and name of a node.
def thread_record(node):
    u = node.name.encode("utf-16-be")
    return struct.pack(">hhIH", 3 if node.is_dir else 4, 0, node.parent, len(u) // 2) + u


# Returns the catalog records (key, data) of all nodes, in key order.
def catalog_records(nodes, now):
    recs = []
    for n in nodes:
        recs.append(((n.parent, name_order(n.name)), catalog_key(n.parent, n.name),
                     folder_record(n, now) if n.is_dir else file_record(n, now)))
        recs.append(((n.cnid, b""), catalog_key(n.cnid, ""), thread_record(n)))
    recs.sort(key=lambda r: r[0])
    return [(k, d) for _, k, d in recs]


# Packs one B-tree node: a descriptor, the records and the offsets of the
# records at the end of the node.
def pack_node(size, kind, height, records, flink=0, blink=0):
    body = bytearray(struct.pack(">IIbBHH", flink, blink, kind, height, len(records), 0))
    offsets = []
    for r in records:
        offsets.append(len(body))
        body += r
    offsets.append(len(body))
    tail = b"".join(struct.pack(">H", o) for o in reversed(offsets))
    if len(body) + len(tail) > size:
        raise ValueError("B-tree node is full")
    return bytes(body) + b"\0" * (size - len(body) - len(tail)) + tail


# Returns the space that RECORDS take in a node, with their offsets.
def node_space(records):
    return 14 + sum(len(r) for r in records) + 2 * (len(records) + 1)


# Packs the header node (node 0) of a B-tree.
def header_node(size, depth, root, leaf_records, first_leaf, last_leaf, total, used,
                max_key, key_compare, attributes, clump):
    hdr = struct.pack(">HIIIIHHIIHIBBI", depth, root, leaf_records, first_leaf, last_leaf,
                      size, max_key, total, total - used, 0, clump, 0, key_compare,
                      attributes) + b"\0" * 64
    map_len = size - 14 - len(hdr) - 128 - 8
    bitmap = bytearray(map_len)
    for i in range(used):
        bitmap[i // 8] |= 0x80 >> (i % 8)
    return pack_node(size, 1, 0, [hdr, b"\0" * 128, bytes(bitmap)])


# Builds the catalog B-tree from RECORDS and returns its bytes. The tree has
# one level of leaves and, if needed, levels of index nodes above them.
def build_catalog(records, total_nodes):
    size = CATALOG_NODE
    leaves, cur = [], []
    for key, data in records:
        rec = key + data
        if cur and node_space(cur + [rec]) > size:
            leaves.append(cur)
            cur = []
        cur.append(rec)
    leaves.append(cur)
    nodes = {}
    next_node = 1
    level = []
    for recs in leaves:
        level.append((next_node, recs[0][:2 + struct.unpack(">H", recs[0][:2])[0]]))
        next_node += 1
    for i, recs in enumerate(leaves):
        num = level[i][0]
        nodes[num] = pack_node(size, -1, 1, recs,
                               level[i + 1][0] if i + 1 < len(level) else 0,
                               level[i - 1][0] if i > 0 else 0)
    first_leaf, last_leaf = level[0][0], level[-1][0]
    height = 1
    while len(level) > 1:
        height += 1
        groups, cur = [], []
        for num, key in level:
            rec = key + struct.pack(">I", num)
            if cur and node_space([r for r, _ in cur] + [rec]) > size:
                groups.append(cur)
                cur = []
            cur.append((rec, key))
        groups.append(cur)
        new_level = []
        for g in groups:
            new_level.append((next_node, g[0][1]))
            next_node += 1
        for i, g in enumerate(groups):
            nodes[new_level[i][0]] = pack_node(
                size, 0, height, [r for r, _ in g],
                new_level[i + 1][0] if i + 1 < len(new_level) else 0,
                new_level[i - 1][0] if i > 0 else 0)
        level = new_level
    if next_node > total_nodes:
        raise ValueError("catalog file is too small")
    out = bytearray(header_node(size, height, level[0][0], len(records), first_leaf, last_leaf,
                                total_nodes, next_node, 516, 0xCF, 6, size))
    for i in range(1, total_nodes):
        out += nodes.get(i, b"\0" * size)
    return bytes(out)


# Writes the HFS+ volume of FOLDER, named VOLNAME, and returns its bytes.
def build_volume(folder, volname):
    now = hfs_time(time.time())
    nodes, next_cnid = scan(folder, volname)
    files = [n for n in nodes if not n.is_dir]
    # The sizes of the records do not depend on where the files go.
    rec_bytes = sum(len(k) + len(d) + 2 for k, d in catalog_records(nodes, now))
    cat_nodes = max(8, 2 * (rec_bytes // (CATALOG_NODE - 64) + 2) + 2)
    cat_blocks = blocks_for(cat_nodes * CATALOG_NODE)
    ext_blocks = 1
    data_blocks = sum(blocks_for(n.size) for n in files)
    # Block 0 holds the volume header; the last block holds its copy.
    used = 1 + ext_blocks + cat_blocks + data_blocks
    total = used + 1
    total += total // 8 + 256  # free space, and room for the bitmap
    alloc_blocks = blocks_for((total + 7) // 8)
    total += alloc_blocks
    alloc_start = 1
    ext_start = alloc_start + alloc_blocks
    cat_start = ext_start + ext_blocks
    pos = cat_start + cat_blocks
    for n in files:
        n.start = pos
        pos += blocks_for(n.size)
    used_blocks = pos + 1
    img = bytearray(total * BLOCK)
    # Allocation bitmap: blocks 0 to pos-1 and the last block are in use.
    bitmap = bytearray(alloc_blocks * BLOCK)
    for b in list(range(pos)) + [total - 1]:
        bitmap[b // 8] |= 0x80 >> (b % 8)
    img[alloc_start * BLOCK:(alloc_start + alloc_blocks) * BLOCK] = bitmap
    ext_total = ext_blocks * BLOCK // EXTENTS_NODE
    ext = header_node(EXTENTS_NODE, 0, 0, 0, 0, 0, ext_total, 1, 10, 0, 2, BLOCK)
    img[ext_start * BLOCK:ext_start * BLOCK + len(ext)] = ext
    records = catalog_records(nodes, now)
    cat = build_catalog(records, cat_blocks * BLOCK // CATALOG_NODE)
    img[cat_start * BLOCK:cat_start * BLOCK + len(cat)] = cat
    for n in files:
        with open(n.path, "rb") as f:
            data = f.read()
        img[n.start * BLOCK:n.start * BLOCK + len(data)] = data
    folders = sum(1 for n in nodes if n.is_dir) - 1
    vh = (struct.pack(">2sHII", b"H+", 4, 1 << 8, struct.unpack(">I", b"10.0")[0])
          + struct.pack(">I", 0)
          + struct.pack(">4I", now, now, 0, now)
          + struct.pack(">II", len(files), folders)
          + struct.pack(">IIII", BLOCK, total, total - used_blocks, pos)
          + struct.pack(">II", 65536, 65536)
          + struct.pack(">II", next_cnid, 1)
          + struct.pack(">Q", 1)
          + b"\0" * 32
          + fork_data(alloc_blocks * BLOCK, alloc_start, alloc_blocks)
          + fork_data(ext_blocks * BLOCK, ext_start, ext_blocks)
          + fork_data(cat_blocks * BLOCK, cat_start, cat_blocks)
          + fork_data(0, 0, 0) + fork_data(0, 0, 0))
    assert len(vh) == 512
    img[1024:1536] = vh
    img[len(img) - 1024:len(img) - 512] = vh
    return bytes(img)


# Packs a UDIF checksum field: type 2 (CRC-32), 32 bits, and the value.
def checksum_field(crc):
    return struct.pack(">II", 2, 32) + struct.pack(">I", crc) + b"\0" * 124


# Returns the partition list ('plst' resource) that Mac OS X 10.0 writes
# for an image without a partition map: one entry for the whole volume of
# SECTORS sectors.
def plst_resource(sectors):
    d = bytearray(1544)
    struct.pack_into(">II", d, 0, 0x200, sectors)
    struct.pack_into(">II2s", d, 512, 0x02010200, 1, b"PM")
    struct.pack_into(">I", d, 532, sectors)
    d[536:536 + 12] = b"Whole Device"
    d[568:568 + 9] = b"Apple_HFS"
    struct.pack_into(">II", d, 604, sectors, 0x00200010)
    struct.pack_into(">I", d, 988, 0xFFFFFFFF)
    return bytes(d)


# Packs a classic Mac resource fork with the resources RES, a list of
# (type, id, name or None, data). Mac OS X 10.0 reads the block table of
# a flat image from this fork; later systems read the XML property list.
def resource_fork(res):
    data = bytearray()
    offsets = []
    for _, _, _, d in res:
        offsets.append(len(data))
        data += struct.pack(">I", len(d)) + d
    types = []
    for t, _, _, _ in res:
        if t not in types:
            types.append(t)
    type_list = bytearray(struct.pack(">H", len(types) - 1))
    refs = bytearray()
    names = bytearray()
    ref_base = 2 + 8 * len(types)
    for t in types:
        items = [(i, r) for i, r in enumerate(res) if r[0] == t]
        type_list += struct.pack(">4sHH", t, len(items) - 1, ref_base + len(refs))
        for i, (_, rid, name, _) in items:
            noff = -1
            if name is not None:
                noff = len(names)
                names += bytes([len(name)]) + name
            refs += struct.pack(">hhI", rid, noff, offsets[i]) + b"\0" * 4
    tl_off = 28
    map_body = type_list + refs
    name_off = tl_off + len(map_body)
    map_len = name_off + len(names)
    head = struct.pack(">IIII", 256, 256 + len(data), len(data), map_len)
    rmap = head + struct.pack(">IHHHH", 0, 0, 0, tl_off, name_off) + map_body + names
    return head + b"\0" * 240 + bytes(data) + rmap


# Puts the volume VOL in a UDIF image and returns its bytes. With RAW, the
# chunks are not compressed.
def build_udif(vol, raw):
    sectors = len(vol) // SECTOR
    data = bytearray()
    chunks = []
    for s in range(0, sectors, CHUNK_SECTORS):
        n = min(CHUNK_SECTORS, sectors - s)
        part = vol[s * SECTOR:(s + n) * SECTOR]
        # Mac OS X 10.0 leaves empty chunks out of its checksum, so a raw
        # image stores every chunk. macOS 26 refuses "ignore" chunks
        # (type 2), so an empty chunk is a "zero fill" chunk (type 0).
        if not raw and not part.strip(b"\0"):
            chunks.append((0, s, n, len(data), 0))
            continue
        blob = part if raw else zlib.compress(part, 9)
        chunks.append((1 if raw else 0x80000005, s, n, len(data), len(blob)))
        data += blob
    chunks.append((0xFFFFFFFF, sectors, 0, len(data), 0))
    vol_crc = binascii.crc32(vol) & 0xFFFFFFFF
    mish = (struct.pack(">4sIQQQII", b"mish", 1, 0, sectors, 0, CHUNK_SECTORS + 8, 0)
            + b"\0" * 24 + checksum_field(vol_crc) + struct.pack(">I", len(chunks))
            + b"".join(struct.pack(">IIQQQQ", t, 0, s, n, o, ln) for t, s, n, o, ln in chunks))
    # Only Mac OS X 10.0 needs the resource fork. macOS 26 does not open a
    # compressed image that has one, and wants a "plst" entry in the list.
    rsrc = b""
    if raw:
        rsrc = resource_fork([(b"blkx", 0, b"Whole Device (Apple_HFS : 0)", mish),
                              (b"plst", 0, None, plst_resource(sectors))])
    forks = {"blkx": [{
        "Attributes": "0x0050",
        "CFName": "whole disk (Apple_HFS : 0)",
        "Data": mish,
        "ID": "0",
        "Name": "whole disk (Apple_HFS : 0)",
    }]}
    if not raw:
        forks["plst"] = [{"Attributes": "0x0050", "Data": bytes(1032), "ID": "0", "Name": ""}]
    plist = plistlib.dumps({"resource-fork": forks})
    data_crc = binascii.crc32(bytes(data)) & 0xFFFFFFFF
    master = binascii.crc32(struct.pack(">I", vol_crc)) & 0xFFFFFFFF
    # Mac OS X 10.0 reads only an image with flags 3, as its own hdiutil
    # writes them. macOS 26 reads only variant 2.
    flags, variant = (3 if raw else 1), 2
    koly = (struct.pack(">4sIII", b"koly", 4, 512, flags)
            + struct.pack(">QQQQQ", 0, 0, len(data), len(data), len(rsrc))
            + struct.pack(">II", 1, 1) + uuid.uuid4().bytes
            + checksum_field(data_crc)
            + struct.pack(">QQ", len(data) + len(rsrc), len(plist)) + b"\0" * 120
            + checksum_field(master)
            + struct.pack(">IQ", variant, sectors) + b"\0" * 12)
    assert len(koly) == 512
    return bytes(data) + rsrc + plist + koly


# Parses the arguments and writes the image.
def main():
    p = argparse.ArgumentParser(description="Make a .dmg (HFS+ in UDIF) from a folder.")
    p.add_argument("folder")
    p.add_argument("out")
    p.add_argument("--name", help="the volume name (default: the folder name)")
    p.add_argument("--raw", action="store_true", help="no compression (for Mac OS X 10.0)")
    p.add_argument("--hfs", action="store_true", help="write only the HFS+ volume, not a .dmg")
    a = p.parse_args()
    name = a.name or os.path.basename(os.path.abspath(a.folder))
    vol = build_volume(a.folder, name)
    with open(a.out, "wb") as f:
        f.write(vol if a.hfs else build_udif(vol, a.raw))
    print("wrote %s (%d KB)" % (a.out, os.path.getsize(a.out) // 1024))


if __name__ == "__main__":
    main()
