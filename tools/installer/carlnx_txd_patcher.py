#!/usr/bin/env python3
"""
CarlNX RenderWare 3.6 D3D9 TXD Splash Patcher (BYOA-safe)
Mengganti tekstur 'eax' dan 'nvidia' di salinan models/txd/loadscs.txd target
dengan gambar splash CarlNX + QR komunitas yang tajam (1024x1024 BGRA tanpa DXT).
"""

import os
import struct
import sys
from typing import Dict, List, Optional, Tuple

try:
    from PIL import Image
except ImportError:
    Image = None

RW_ID_STRUCT = 0x0001
RW_ID_EXTENSION = 0x0003
RW_ID_TEXTURENATIVE = 0x0015
RW_ID_TEXDICTIONARY = 0x0016

RW_PLATFORM_PCD3D9 = 9
RW_RASTER_FORMAT_8888 = 0x0500
RW_RASTER_TYPE_TEXTURE = 4
D3DFMT_A8R8G8B8 = 21

SPLASH_TEX_SIZE = 1024  # Power-of-two 1024x1024 BGRA

# Matrix 29x29 QR komunitas CarlNX (sama dengan switch_boot.c)
COMMUNITY_QR_ROWS = (
    0x1FD8377F, 0x10406441, 0x1753E15D, 0x175A105D, 0x175E8E5D,
    0x10494C41, 0x1FD5557F, 0x000ACF00, 0x1E50DB9D, 0x0F1836DA,
    0x19C0649A, 0x0C03E022, 0x19FA0D70, 0x009E8F2C, 0x1D455CD4,
    0x0C01A7F3, 0x077A1DD6, 0x0C19A502, 0x10EF0A0D, 0x05B522C6,
    0x0BF797F5, 0x0019E712, 0x1FCB915A, 0x10402B1C, 0x174D6BF7,
    0x17534856, 0x175A8C7D, 0x105E540D, 0x1FD15A6A,
)


def _iter_rw_chunks(buf: bytes, start: int = 0, end: Optional[int] = None) -> List[Tuple[int, int, bytes]]:
    if end is None:
        end = len(buf)
    chunks: List[Tuple[int, int, bytes]] = []
    pos = start
    while pos + 12 <= end:
        ctype, csize, cver = struct.unpack_from("<III", buf, pos)
        data_start = pos + 12
        data_end = data_start + csize
        if data_end > end:
            raise ValueError(f"Corrupt RW chunk 0x{ctype:X} (size={csize} exceeds buffer)")
        chunks.append((ctype, cver, buf[data_start:data_end]))
        pos = data_end
    return chunks


def _pack_rw_chunk(ctype: int, cver: int, payload: bytes) -> bytes:
    return struct.pack("<III", ctype, len(payload), cver) + payload


def _build_qr_image(mod_w: int, mod_h: int, quiet: int = 3) -> "Image.Image":
    dim = 29 + quiet * 2  # 35x35
    img = Image.new("RGBA", (dim, dim), (255, 255, 255, 255))
    px = img.load()
    for r, row_bits in enumerate(COMMUNITY_QR_ROWS):
        for c in range(29):
            if (row_bits >> (28 - c)) & 1:
                px[c + quiet, r + quiet] = (0, 0, 0, 255)
    return img.resize((dim * mod_w, dim * mod_h), Image.Resampling.NEAREST)


def _render_splash_bgra(img_path: str, stamp_qr: bool = False) -> bytes:
    if Image is None:
        raise RuntimeError("Pillow (PIL) is not available")

    resample = getattr(Image, "Resampling", Image).LANCZOS
    with Image.open(img_path) as src:
        img = src.convert("RGBA").resize((SPLASH_TEX_SIZE, SPLASH_TEX_SIZE), resample)

    if stamp_qr:
        # 9x16 texels per modul -> 315x560 di 1024x1024 = tepat 1:1 persegi di layar 16:9
        # Pusat kartu putih splash_nvidia_qr.jpeg (x=907..1813/2720, y=312..1218/1530)
        qr_img = _build_qr_image(mod_w=9, mod_h=16, quiet=3)
        cx = int(round(((907.0 + 1813.0) * 0.5 / 2720.0) * SPLASH_TEX_SIZE))
        cy = int(round(((312.0 + 1218.0) * 0.5 / 1530.0) * SPLASH_TEX_SIZE))
        x0 = cx - qr_img.width // 2
        y0 = cy - qr_img.height // 2
        img.paste(qr_img, (x0, y0))

    r, g, b, a = img.split()
    return Image.merge("RGBA", (b, g, r, a)).tobytes()


def _rebuild_d3d9_texnative_struct(orig_struct: bytes, bgra_bytes: bytes) -> bytes:
    if len(orig_struct) < 88:
        raise ValueError("TextureNative struct too short")
    platform_id, filter_addr = struct.unpack_from("<II", orig_struct, 0)
    if platform_id != RW_PLATFORM_PCD3D9:
        raise ValueError(f"Unsupported TXD platform_id={platform_id} (expected PC D3D9=9)")

    tex_name = orig_struct[8:40]
    tex_mask = b"\x00" * 32
    # Linear filter (0x02) untuk 1 mip level, pertahankan mode address asal
    clean_filter_addr = (filter_addr & 0xFFFFFF00) | 0x02

    header = struct.pack(
        "<II32s32sIIHHBBBB",
        RW_PLATFORM_PCD3D9,
        clean_filter_addr,
        tex_name,
        tex_mask,
        RW_RASTER_FORMAT_8888,
        D3DFMT_A8R8G8B8,
        SPLASH_TEX_SIZE,
        SPLASH_TEX_SIZE,
        32,
        1,
        RW_RASTER_TYPE_TEXTURE,
        1,  # flags: bit 0 = hasAlpha
    )
    return header + struct.pack("<I", len(bgra_bytes)) + bgra_bytes


def patch_loadscs_txd(
    txd_path: str,
    eax_img: Optional[str] = None,
    nvidia_img: Optional[str] = None,
) -> Tuple[bool, List[str], str]:
    """
    Patch tekstur 'eax' dan/atau 'nvidia' di file loadscs.txd (PC D3D9).
    Return: (success, list_nama_terpatch, pesan_status)
    """
    if Image is None:
        return False, [], "Pillow (PIL) tidak tersedia"
    if not txd_path or not os.path.isfile(txd_path):
        return False, [], f"loadscs.txd tidak ditemukan: {txd_path}"

    targets: Dict[str, Tuple[str, bool]] = {}
    if eax_img and os.path.isfile(eax_img):
        targets["eax"] = (eax_img, False)
    if nvidia_img and os.path.isfile(nvidia_img):
        targets["nvidia"] = (nvidia_img, True)
    if not targets:
        return False, [], "Aset gambar splash tidak ditemukan"

    with open(txd_path, "rb") as f:
        raw = f.read()

    top_chunks = _iter_rw_chunks(raw)
    if not top_chunks or top_chunks[0][0] != RW_ID_TEXDICTIONARY:
        return False, [], "Header file bukan RenderWare TXD yang valid"

    txd_type, txd_ver, txd_payload = top_chunks[0]
    children = _iter_rw_chunks(txd_payload)

    patched_names: List[str] = []
    out_children: List[bytes] = []

    for ctype, cver, cdata in children:
        if ctype != RW_ID_TEXTURENATIVE:
            out_children.append(_pack_rw_chunk(ctype, cver, cdata))
            continue

        tex_sub = _iter_rw_chunks(cdata)
        if not tex_sub or tex_sub[0][0] != RW_ID_STRUCT or len(tex_sub[0][2]) < 88:
            out_children.append(_pack_rw_chunk(ctype, cver, cdata))
            continue

        st_type, st_ver, st_data = tex_sub[0]
        raw_name = st_data[8:40].split(b"\x00", 1)[0].decode("ascii", errors="ignore").strip().lower()

        if raw_name not in targets:
            out_children.append(_pack_rw_chunk(ctype, cver, cdata))
            continue

        img_path, stamp_qr = targets[raw_name]
        bgra = _render_splash_bgra(img_path, stamp_qr=stamp_qr)
        new_struct = _rebuild_d3d9_texnative_struct(st_data, bgra)

        rebuilt_sub = [_pack_rw_chunk(st_type, st_ver, new_struct)]
        for extra_type, extra_ver, extra_data in tex_sub[1:]:
            rebuilt_sub.append(_pack_rw_chunk(extra_type, extra_ver, extra_data))
        out_children.append(_pack_rw_chunk(ctype, cver, b"".join(rebuilt_sub)))
        patched_names.append(raw_name)

    if not patched_names:
        return False, [], "Tekstur 'eax'/'nvidia' tidak ditemukan di dalam loadscs.txd"

    rebuilt_txd = _pack_rw_chunk(txd_type, txd_ver, b"".join(out_children))
    for extra_top_type, extra_top_ver, extra_top_data in top_chunks[1:]:
        rebuilt_txd += _pack_rw_chunk(extra_top_type, extra_top_ver, extra_top_data)

    tmp_path = txd_path + ".tmp"
    with open(tmp_path, "wb") as f:
        f.write(rebuilt_txd)
    os.replace(tmp_path, txd_path)

    return True, patched_names, f"Patched {', '.join(patched_names)} (1024x1024 BGRA)"


if __name__ == "__main__":
    if len(sys.argv) < 2:
        print("Usage: python carlnx_txd_patcher.py <path/to/loadscs.txd> [eax.jpg] [nvidia_qr.jpg]")
        sys.exit(1)
    base = os.path.dirname(os.path.abspath(__file__))
    txd_arg = sys.argv[1]
    eax_arg = sys.argv[2] if len(sys.argv) > 2 else os.path.join(base, "assets", "splash_eax.jpeg")
    nv_arg = sys.argv[3] if len(sys.argv) > 3 else os.path.join(base, "assets", "splash_nvidia_qr.jpeg")
    ok, names, msg = patch_loadscs_txd(txd_arg, eax_arg, nv_arg)
    print(f"[{'OK' if ok else 'FAIL'}] {msg}")
    sys.exit(0 if ok else 2)
