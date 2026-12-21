#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Pure-Python LZ4 raw block compressor & decompressor for FM-1 ota.bin loader blocks."""


def compress(src: bytes) -> bytes:
    """Compress raw bytes into a standard LZ4 block (matches JieLi SPL LZ4 decompressor)."""
    n = len(src)
    if n == 0:
        return b""
    out = bytearray()
    anchor = 0
    pos = 0
    ht = {}
    limit = n - 12  # Last 5 bytes must be literals; matches need >= 4 bytes

    def emit_len(length: int):
        while length >= 255:
            out.append(255)
            length -= 255
        out.append(length)

    while pos < limit:
        seq = src[pos:pos + 4]
        ref = ht.get(seq, -1)
        ht[seq] = pos
        if ref >= 0 and (pos - ref) <= 65535 and src[ref:ref + 4] == seq:
            # Extend match length
            ml = 4
            max_ml = (n - 5) - pos
            while ml < max_ml and src[ref + ml] == src[pos + ml]:
                ml += 1

            lit_len = pos - anchor
            tok_lit = min(lit_len, 15)
            tok_mat = min(ml - 4, 15)
            out.append((tok_lit << 4) | tok_mat)
            if lit_len >= 15:
                emit_len(lit_len - 15)
            out.extend(src[anchor:pos])
            offset = pos - ref
            out.append(offset & 0xFF)
            out.append((offset >> 8) & 0xFF)
            if (ml - 4) >= 15:
                emit_len((ml - 4) - 15)

            pos += ml
            anchor = pos
            if pos >= limit:
                break
            # Seed hash table with last position before anchor
            if pos >= 2:
                ht[src[pos - 2:pos + 2]] = pos - 2
        else:
            pos += 1

    # Emit final literals
    lit_len = n - anchor
    tok_lit = min(lit_len, 15)
    out.append(tok_lit << 4)
    if lit_len >= 15:
        emit_len(lit_len - 15)
    out.extend(src[anchor:n])
    return bytes(out)


def decompress(src: bytes) -> bytes:
    """Decompress a standard LZ4 raw block (used to round-trip verify every block)."""
    n = len(src)
    pos = 0
    out = bytearray()
    while pos < n:
        tok = src[pos]
        pos += 1
        lit_len = tok >> 4
        if lit_len == 15:
            while True:
                b = src[pos]
                pos += 1
                lit_len += b
                if b != 255:
                    break
        out.extend(src[pos:pos + lit_len])
        pos += lit_len
        if pos >= n:
            break
        offset = src[pos] | (src[pos + 1] << 8)
        pos += 2
        if offset == 0 or offset > len(out):
            raise ValueError(f"invalid LZ4 offset {offset}")
        mat_len = (tok & 0x0F) + 4
        if (tok & 0x0F) == 15:
            while True:
                b = src[pos]
                pos += 1
                mat_len += b
                if b != 255:
                    break
        start = len(out) - offset
        for i in range(mat_len):
            out.append(out[start + i])
    return bytes(out)
