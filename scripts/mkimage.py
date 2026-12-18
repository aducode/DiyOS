#!/usr/bin/env python3
"""Cross-platform disk image builder for DiyOS.

Creates:
  1. 1.44MB FAT12 bootable floppy images (a.img) without mount/sudo/bximage/mtools.
  2. 80MB raw IDE hard disk images (80m.img) with a valid MBR partition table.
"""

import argparse
import os
import struct
import sys

SECTOR_SIZE = 512

# Standard 1.44MB 3.5" FAT12 geometry (must match boot/include/fat12hdr.inc)
FD_TOTAL_SECTORS = 2880
FD_RESERVED_SECTORS = 1
FD_NUM_FATS = 2
FD_FAT_SECTORS = 9
FD_ROOT_ENTRIES = 224
FD_ROOT_DIR_SECTORS = (FD_ROOT_ENTRIES * 32 + SECTOR_SIZE - 1) // SECTOR_SIZE  # 14
FD_ROOT_DIR_START = FD_RESERVED_SECTORS + FD_NUM_FATS * FD_FAT_SECTORS  # 19
FD_DATA_START = FD_ROOT_DIR_START + FD_ROOT_DIR_SECTORS  # 33
FD_MEDIA_BYTE = 0xF0
FD_MAX_DATA_CLUSTERS = FD_TOTAL_SECTORS - FD_DATA_START  # 2847 (clusters 2..2848)


def to_fat83_name(name: str) -> bytes:
    """Convert a filename like 'loader.bin' to 11-byte uppercase FAT 8.3 format."""
    base = os.path.basename(name).upper()
    if "." in base:
        stem, ext = base.rsplit(".", 1)
    else:
        stem, ext = base, ""
    if not stem or len(stem) > 8 or len(ext) > 3:
        raise ValueError(f"Filename '{name}' does not fit FAT 8.3 format")
    return (stem.ljust(8) + ext.ljust(3)).encode("ascii")


def pack_fat12(entries: dict[int, int], fat_bytes_len: int) -> bytearray:
    """Pack cluster->next_cluster mapping into a raw 12-bit FAT table."""
    fat = bytearray(fat_bytes_len)
    for cluster, val in entries.items():
        val &= 0x0FFF
        byte_offset = (cluster * 3) // 2
        if cluster % 2 == 0:
            fat[byte_offset] = val & 0xFF
            fat[byte_offset + 1] = (fat[byte_offset + 1] & 0xF0) | ((val >> 8) & 0x0F)
        else:
            fat[byte_offset] = (fat[byte_offset] & 0x0F) | ((val & 0x0F) << 4)
            fat[byte_offset + 1] = (val >> 4) & 0xFF
    return fat


def build_floppy(output: str, boot_path: str, file_specs: list[str]) -> None:
    with open(boot_path, "rb") as f:
        boot = f.read()
    if len(boot) != SECTOR_SIZE:
        raise ValueError(f"Boot sector '{boot_path}' must be {SECTOR_SIZE} bytes, got {len(boot)}")
    if boot[510:512] != b"\x55\xAA":
        raise ValueError(f"Boot sector '{boot_path}' is missing 0x55AA signature")

    img = bytearray(FD_TOTAL_SECTORS * SECTOR_SIZE)
    img[0:SECTOR_SIZE] = boot

    fat_entries: dict[int, int] = {
        0: 0xF00 | FD_MEDIA_BYTE,  # 0xFF0
        1: 0xFFF,
    }
    next_cluster = 2
    root_entry_idx = 0

    for spec in file_specs:
        if "=" in spec:
            target_name, src_path = spec.split("=", 1)
        else:
            src_path = spec
            target_name = os.path.basename(spec)

        fat_name = to_fat83_name(target_name)
        with open(src_path, "rb") as f:
            data = f.read()

        if root_entry_idx >= FD_ROOT_ENTRIES:
            raise ValueError("Too many files for FAT12 root directory")

        file_size = len(data)
        if file_size == 0:
            first_cluster = 0
        else:
            num_clusters = (file_size + SECTOR_SIZE - 1) // SECTOR_SIZE
            if (next_cluster - 2) + num_clusters > FD_MAX_DATA_CLUSTERS:
                raise ValueError(f"Floppy image out of space while adding '{src_path}'")

            first_cluster = next_cluster
            for i in range(num_clusters):
                clus = first_cluster + i
                fat_entries[clus] = (clus + 1) if (i + 1 < num_clusters) else 0xFFF
                sec = FD_DATA_START + (clus - 2)
                chunk = data[i * SECTOR_SIZE : (i + 1) * SECTOR_SIZE]
                img[sec * SECTOR_SIZE : sec * SECTOR_SIZE + len(chunk)] = chunk
            next_cluster += num_clusters

        # 32-byte FAT12 directory entry
        entry = bytearray(32)
        entry[0:11] = fat_name
        entry[11] = 0x20  # ATTR_ARCHIVE
        struct.pack_into("<HI", entry, 26, first_cluster, file_size)

        entry_off = FD_ROOT_DIR_START * SECTOR_SIZE + root_entry_idx * 32
        img[entry_off : entry_off + 32] = entry
        root_entry_idx += 1

    fat_raw = pack_fat12(fat_entries, FD_FAT_SECTORS * SECTOR_SIZE)
    fat1_off = FD_RESERVED_SECTORS * SECTOR_SIZE
    fat2_off = (FD_RESERVED_SECTORS + FD_FAT_SECTORS) * SECTOR_SIZE
    img[fat1_off : fat1_off + len(fat_raw)] = fat_raw
    img[fat2_off : fat2_off + len(fat_raw)] = fat_raw

    tmp_output = f"{output}.tmp"
    with open(tmp_output, "wb") as f:
        f.write(img)
    os.replace(tmp_output, output)
    print(f"[mkimage] created FAT12 floppy '{output}' ({len(img)} bytes, {root_entry_idx} files)")


def lba_to_chs(lba: int, heads: int, spt: int) -> tuple[int, int, int]:
    """Convert LBA to MBR packed (head, sector_cyl_hi, cyl_lo)."""
    cyl = lba // (heads * spt)
    temp = lba % (heads * spt)
    head = temp // spt
    sector = (temp % spt) + 1
    if cyl > 1023:
        cyl, head, sector = 1023, heads - 1, spt
    sec_byte = (sector & 0x3F) | ((cyl >> 2) & 0xC0)
    cyl_byte = cyl & 0xFF
    return head & 0xFF, sec_byte, cyl_byte


def build_disk(output: str, cylinders: int, heads: int, spt: int, force: bool) -> None:
    if os.path.exists(output) and not force:
        print(f"[mkimage] disk '{output}' already exists (use --force to recreate)")
        return

    total_sectors = cylinders * heads * spt
    total_bytes = total_sectors * SECTOR_SIZE
    part_start = 2048 if total_sectors > 4096 else spt
    part_sectors = total_sectors - part_start

    mbr = bytearray(SECTOR_SIZE)
    sh, ss, sc = lba_to_chs(part_start, heads, spt)
    eh, es, ec = lba_to_chs(total_sectors - 1, heads, spt)

    # Primary partition 1 at 0x1BE (sys_id=0x83, bootable=0x80)
    struct.pack_into(
        "<BBBBBBBBII",
        mbr,
        0x1BE,
        0x80,         # boot_ind
        sh, ss, sc,   # start CHS
        0x83,         # sys_id
        eh, es, ec,   # end CHS
        part_start,   # start_sect (LBA)
        part_sectors, # nr_sects
    )
    mbr[510] = 0x55
    mbr[511] = 0xAA

    tmp_output = f"{output}.tmp"
    with open(tmp_output, "wb") as f:
        f.write(mbr)
        f.seek(total_bytes - 1)
        f.write(b"\x00")
    os.replace(tmp_output, output)
    print(
        f"[mkimage] created raw IDE disk '{output}' "
        f"({total_bytes // (1024 * 1024)} MiB, C/H/S={cylinders}/{heads}/{spt}, "
        f"part1 LBA {part_start}..{total_sectors - 1})"
    )


def main() -> int:
    parser = argparse.ArgumentParser(description="DiyOS cross-platform image builder")
    sub = parser.add_subparsers(dest="cmd", required=True)

    p_fd = sub.add_parser("floppy", help="Build a 1.44MB FAT12 floppy image")
    p_fd.add_argument("-o", "--output", required=True, help="Output floppy image path")
    p_fd.add_argument("-b", "--boot", required=True, help="512-byte boot sector binary")
    p_fd.add_argument(
        "-f",
        "--file",
        action="append",
        default=[],
        help="File to copy into root dir: [FATNAME=]LOCAL_PATH",
    )

    p_hd = sub.add_parser("disk", help="Build an MBR-partitioned raw IDE disk image")
    p_hd.add_argument("-o", "--output", required=True, help="Output disk image path")
    p_hd.add_argument("--cylinders", type=int, default=162)
    p_hd.add_argument("--heads", type=int, default=16)
    p_hd.add_argument("--spt", type=int, default=63)
    p_hd.add_argument("--force", action="store_true", help="Overwrite if already exists")

    args = parser.parse_args()
    if args.cmd == "floppy":
        build_floppy(args.output, args.boot, args.file)
    elif args.cmd == "disk":
        build_disk(args.output, args.cylinders, args.heads, args.spt, args.force)
    return 0


if __name__ == "__main__":
    sys.exit(main())
