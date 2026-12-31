#!/usr/bin/env python3
"""Build a 100-slot garage binary or legacy INI from GTA6 Plus JSON snapshots, offline.
Never modify a game's existing garage in place. Output a new file and let
the user explicitly replace/merge the actual native garage with the game closed.
"""
import argparse
import json
import math
import pathlib
import re
import struct
import sys
import zlib

HEADER = "# GTA6 Plus restored saved vehicles (native garage format v1)\n"
SCHEMA = "gta6plus.vehicle.v1"
STOCK_BASE = 0xF4E78C00
FACTORY_BASE = 0xF5D92000
STOCK_SLOTS = (
    0x46268FEE, 0x805D8F10,
    0x312AAB15, 0x75139CD6, 0x8148C386, 0x84FC20A8, 0x8FA5BFC6, 0x55EC5A10, 0x1EAD7C99,
    0x673756C7, 0x607F6345, 0x3125CF57, 0x12B3C14C, 0x22C10B34, 0x24CFF432, 0x2B768E01, 0x32E44EFB,
    0x39CB466B, 0x5247AAE2, 0x5461695B, 0x62193769, 0x6EFC5677, 0x7FB0F9CC, 0x97B2584C, 0xA8729566,
)
TRACKER_HASHES = {0x24532939, 0x2AD1965B, 0x2650B00F, 0xAC17B5F3, 0x8BC8BE8D, 0x3A402C7E, 0xBCD8A25F, 0x2147F71C, 0x6CFDDD3E}

def uint(obj, key, limit=0xffffffff):
    v = obj[key]
    if type(v) is not int or not 0 <= v <= limit:
        raise ValueError(f"invalid {key}")
    return v

def flag(obj, key):
    v = obj[key]
    if type(v) is not bool:
        raise ValueError(f"invalid {key}")
    return int(v)

def text(obj, key, cap):
    v = obj[key]
    if not isinstance(v, str) or len(v.encode("utf-8")) > cap or any(ord(c) < 32 or ord(c) == 127 for c in v):
        raise ValueError(f"invalid {key}: control character or length")
    return v

def floating(obj, key):
    # Use the exact binary32 value; the original INI reader accepts floats.
    value, = struct.unpack("<f", struct.pack("<I", uint(obj, key+"_bits")))
    if not math.isfinite(value):
        raise ValueError(f"non-finite {key}")
    return format(value, ".9g")

def parse_snapshot(path):
    if path.stat().st_size > 8192:
        raise ValueError(f"{path.name}: snapshot too large")
    x = json.loads(path.read_text(encoding="utf-8"))
    if not isinstance(x, dict) or x.get("schema") != SCHEMA:
        raise ValueError(f"{path.name}: wrong schema")
    slot = uint(x, "slot", 100)
    if slot < 1 or path.name != f"Slot-{slot:02}.json":
        raise ValueError(f"{path.name}: invalid slot number")
    model = uint(x, "model_hash")
    mods = x["installed_mod_hashes"]
    if not model or not isinstance(mods, list) or len(mods) > 256 or any(type(v) is not int or not 0 < v <= 0xffffffff for v in mods):
        raise ValueError(f"{path.name}: invalid model or modification hashes")
    stock = x.get("stock_mod_slots", [])
    if (not isinstance(stock, list) or any(type(v) is not int or v not in STOCK_SLOTS for v in stock)
            or len(set(stock)) != len(stock)):
        raise ValueError(f"{path.name}: invalid stock slot list")
    if any(STOCK_BASE <= v < STOCK_BASE + len(STOCK_SLOTS) or FACTORY_BASE <= v < FACTORY_BASE+0x800 for v in mods):
        raise ValueError(f"{path.name}: private stock token in modification list")
    mods = [v for v in mods if v not in TRACKER_HASHES]
    mods += [STOCK_BASE + STOCK_SLOTS.index(v) for v in stock]
    if "factory_kit" in x or "factory_preset" in x:
        kit, preset = uint(x, "factory_kit"), uint(x, "factory_preset")
        if not kit or kit == 0xffffffff or preset == 0xffffffff:
            raise ValueError(f"{path.name}: invalid factory state")
        mods += [FACTORY_BASE+(i<<8)+(((kit if i<4 else preset)>>((i&3)*8))&255) for i in range(8)]
    if len(mods) > 256:
        raise ValueError(f"{path.name}: stock and fitted modifications exceed native capacity")
    lines = [
        f"[slot_{slot}]",
        f"name={text(x,'name',47)}",
        f"model_hash=0x{model:08X}",
        f"model={text(x,'model_name',47)}",
        f"neon_on={flag(x,'neon_enabled')}",
        f"neon_rgb=0x{uint(x,'neon_rgb',0xffffff):06X}",
        f"whl_snap={flag(x,'wheel_snapshot_valid')}",
        f"whl_size={floating(x,'wheel_size')}",
        f"whl_width={floating(x,'wheel_width')}",
        f"whl_spacer={floating(x,'wheel_spacing')}",
        f"whl_camber={floating(x,'wheel_camber')}",
        f"ride_snap={flag(x,'ride_height_snapshot_valid')}",
        f"ride_off={floating(x,'ride_height_offset')}",
        f"plate={text(x,'plate',8)}",
        "mods="+",".join(f"{v:08X}" for v in mods),
    ]
    record=bytearray(0x498)
    record[0]=1
    for offset,key,length in ((1,"name",47),(0x38,"model_name",47),(0x46c,"plate",8)):
        val=text(x,key,length).encode("utf-8");record[offset:offset+len(val)]=val
    struct.pack_into("<I",record,0x34,model)
    struct.pack_into("<I",record,0x68,len(mods))
    for i,h in enumerate(mods):struct.pack_into("<I",record,0x6c+4*i,h)
    record[0x475]=flag(x,"neon_enabled")
    struct.pack_into("<I",record,0x478,uint(x,"neon_rgb",0xffffff))
    record[0x47c]=flag(x,"wheel_snapshot_valid")
    record[0x490]=flag(x,"ride_height_snapshot_valid")
    for offset,key in ((0x480,"wheel_size"),(0x484,"wheel_width"),(0x488,"wheel_spacing"),(0x48c,"wheel_camber"),(0x494,"ride_height_offset")):
        struct.pack_into("<I",record,offset,uint(x,key+"_bits"))
    return slot, ("\n".join(lines)+"\n",bytes(record))

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("json_folder", type=pathlib.Path, help="Saved Vehicles folder")
    p.add_argument("output", type=pathlib.Path, help="a NEW output .bin (100 slots) or .ini (legacy up to 16 only)")
    args=p.parse_args()
    try:
        records = dict(parse_snapshot(f) for f in sorted(args.json_folder.glob("Slot-*.json")))
        if not records:
            raise ValueError("no saved vehicle JSON files found")
        if args.output.suffix.lower()==".bin":
            slots=bytearray(100*0x498)
            for k,(_,record) in records.items():
                slots[(k-1)*0x498:k*0x498]=record
            head=struct.pack("<4I",0x30303147,1,100,zlib.crc32(slots))
            with args.output.open("xb") as f:f.write(head+slots)
            print(f"Restored {len(records)} slots to {args.output}")
            print("With the game CLOSED, back up the Saved Vehicles folder and install this file as Saved Vehicles/garage100.bin.")
        elif args.output.suffix.lower()==".ini":
            if max(records)>16:raise ValueError("slots above 16 require a .bin output")
            body=HEADER+"\n"+"\n".join(records[k][0] for k in sorted(records))
            with args.output.open("x", encoding="utf-8", newline="\n") as f:f.write(body)
            print(f"Restored {len(records)} slots to {args.output}")
            print("This is a legacy INI; expanded versions prefer Saved Vehicles/garage100.bin. Back up existing files before replacing.")
        else:raise ValueError("output must end in .bin or .ini")
    except (OSError, ValueError, KeyError, TypeError) as e:
        print(f"Restore refused: {e}", file=sys.stderr)
        return 1
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
