#!/usr/bin/env python3
"""Export esp32lightctl IR blobs from a dumped ir_data NVS partition."""

import argparse
import base64
import hashlib
import json
import os
from pathlib import Path
import struct
import sys
from datetime import datetime, timezone


IR_STRUCT = struct.Struct("<IHHIIHBBBB2xII1024HI")
IR_MAGIC = 0x49524335
SLOTS = {
    "code0": ("off", "关闭（两台空调共用）"),
    "cool_on": ("cool_on", "制冷开机场景（完整状态）"),
    "heat_on": ("heat_on", "制热开机场景（完整状态）"),
}
PROTOCOLS = {
    0: "RAW_UNDECODED",
    1: "LG_LIKE_28BIT_UNCONFIRMED",
    2: "LG_28_VALID_CHECKSUM",
}


def load_nvs_parser():
    idf_path = os.environ.get("IDF_PATH")
    if not idf_path:
        raise RuntimeError("IDF_PATH is not set; run ESP-IDF export.bat first")
    tool_dir = Path(idf_path) / "components" / "nvs_flash" / "nvs_partition_tool"
    sys.path.insert(0, str(tool_dir))
    import nvs_parser  # pylint: disable=import-outside-toplevel
    return nvs_parser


def find_blobs(partition):
    chunks = {key: [] for key in SLOTS}
    legacy = {}
    for page in partition.pages:
        for entry in page.entries:
            if entry.state != "Written" or entry.key not in SLOTS:
                continue
            entry_type = entry.metadata.get("type")
            if not entry.data or entry_type not in ("blob", "blob_data"):
                continue
            size = int(entry.data["size"])
            raw = b"".join(bytes(child.raw) for child in entry.children)[:size]
            if len(raw) == size:
                if entry_type == "blob_data":
                    chunks[entry.key].append((int(entry.metadata["chunk_index"]), raw))
                else:
                    legacy[entry.key] = raw
    found = dict(legacy)
    for key, parts in chunks.items():
        if parts:
            found[key] = b"".join(raw for _index, raw in sorted(parts))
    return found


def decode_code(key, raw):
    if len(raw) != IR_STRUCT.size:
        raise ValueError(f"{key}: unexpected blob size {len(raw)} (expected {IR_STRUCT.size})")
    values = IR_STRUCT.unpack(raw)
    magic, version, count, resolution, carrier, duty = values[:6]
    mark_level, carrier_measured, protocol, _reserved = values[6:10]
    decoded_value, total_us = values[10:12]
    durations = list(values[12:12 + 1024])[:count]
    stored_crc = values[-1]
    if magic != IR_MAGIC or version != 1 or not 1 <= count <= 1024:
        raise ValueError(f"{key}: invalid IR header")
    role, label = SLOTS[key]
    levels = ["mark" if ((index % 2 == 0) == bool(mark_level)) else "space"
              for index in range(count)]
    return {
        "role": role,
        "label": label,
        "command_semantics": "explicit_off" if role == "off" else "full_state_on_scene",
        "protocol": PROTOCOLS.get(protocol, f"UNKNOWN_{protocol}"),
        "protocol_id": protocol,
        "decoded_value_hex": f"0x{decoded_value:08x}",
        "duration_count": count,
        "total_duration_us": total_us,
        "resolution_hz": resolution,
        "carrier_hz_configured": carrier,
        "carrier_measured": bool(carrier_measured),
        "carrier_note": "Configured/estimated value; a demodulating receiver cannot measure the actual carrier",
        "duty_percent": duty,
        "mark_level": mark_level,
        "idle_level": 0 if mark_level else 1,
        "durations_us": durations,
        "sequence": [{"type": level, "duration_us": duration}
                     for level, duration in zip(levels, durations)],
        "esp32lightctl_crc32_hex": f"0x{stored_crc:08x}",
        "blob_sha256": hashlib.sha256(raw).hexdigest(),
        "raw_blob_base64": base64.b64encode(raw).decode("ascii"),
    }


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("input", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    raw_partition = args.input.read_bytes()
    nvs_parser = load_nvs_parser()
    partition = nvs_parser.NVS_Partition(args.input.name, bytearray(raw_partition))
    blobs = find_blobs(partition)
    missing = [key for key in SLOTS if key not in blobs]
    if missing:
        raise RuntimeError(f"missing saved IR profiles: {', '.join(missing)}")
    document = {
        "format": "esp32lightctl-ir-backup",
        "format_version": 1,
        "created_utc": datetime.now(timezone.utc).isoformat(),
        "source_device": "ESP32-C6",
        "source_partition": {"name": "ir_data", "offset_hex": "0x381000", "size_hex": "0x10000"},
        "source_nvs_sha256": hashlib.sha256(raw_partition).hexdigest(),
        "contains_secrets": False,
        "profiles": [decode_code(key, blobs[key]) for key in ("code0", "cool_on", "heat_on")],
        "replay_warning": "ON scenes restore the learned mode, temperature and fan settings. OFF is explicit, not toggle.",
        "verification": "IR transmissions were observed from RMT; physical AC state is not independently confirmed.",
    }
    args.output.write_text(json.dumps(document, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(f"Exported {len(document['profiles'])} IR profiles to {args.output}")
    for profile in document["profiles"]:
        print(f"{profile['role']}: {profile['duration_count']} durations, "
              f"{profile['protocol']}, {profile['esp32lightctl_crc32_hex']}")


if __name__ == "__main__":
    main()
