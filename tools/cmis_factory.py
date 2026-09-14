#!/usr/bin/env python3
"""Factory CMIS pages for 1.6T OSFP DAC / OSFP Cable.

Do NOT type hex into src/cmis_eeprom_data.c.

1. Edit PRODUCT (vendor / PN / SN / date / length).
2. Run:  python tools/cmis_factory.py
3. Script fills SFF-8024 / CMIS / OSFP MSA codes, checksum, then writes C.

SPEC is locked to this product. Do not change it unless the MSA/SFF code changes.
"""
from __future__ import annotations

import sys
from pathlib import Path

PAGE_SIZE = 128
CHECKSUM_START = 128
CHECKSUM_AT = 222
CHECKSUM_LEN = CHECKSUM_AT - CHECKSUM_START  # 94

# ---------------------------------------------------------------------------
# Locked by spec — 1.6T OSFP DAC, OSFP Cable (OSFP MSA Rev 5.22 + SFF-8024)
# ---------------------------------------------------------------------------
SPEC = {
    "identifier": 0x19,              # SFF-8024 Table 4-1: OSFP 8X
    "cmis_revision": 0x50,           # CMIS 5.0
    "hw_management": 0x84,           # flat memory + I2C Fast-mode Plus
    "module_status": 0x07,           # ModuleReady, IntL not asserted
    "media_type": 0x03,              # SFF-8024: passive copper cable (DAC)
    "host_interface_id": 0x58,       # SFF-8024 Table 4-5: 1.6TBASE-CR8
    "media_interface_id": 0x01,      # copper cable
    "host_lane_count": 8,            # OSFP MSA: 8 lanes (1.6TAUI-8)
    "media_lane_count": 8,
    "host_lane_assignment": 0x01,
    "app2_host_interface_id": 0xFF,  # end of application list
    "media_connector": 0x23,         # no separable connector (cable assembly)
    "media_interface_type": 0x0A,    # copper unequalized (passive DAC)
    "far_end_configuration": 0x03,
    "power_class": 0x00,             # OSFP MSA 15.5.3: DAC may be Power Class 1
    "max_power_025w": 0x01,          # 0.25 W
}

# CMIS Cable Assembly Link Length (byte 202) for common DAC lengths
LENGTH_M_TO_BYTE = {
    1: 0x41,  # current factory default (1 m)
}

# ---------------------------------------------------------------------------
# Fill these by hand (text only). Script pads ASCII and computes checksum.
# ---------------------------------------------------------------------------
PRODUCT = {
    "watermark": "ABCo.Ltd V13",     # exactly 12 ASCII chars
    "fw_major": 0x01,
    "fw_minor": 0x00,
    "vendor_name": "ALL BEST",       # max 16
    "vendor_oui": (0x00, 0x00, 0x00),
    "part_number": "ITT111143001",   # max 16
    "vendor_rev": "10",              # max 2
    "serial_number": "TESTMAYA",     # max 16
    "date_code": "260101",           # YYMMDD, max 8
    "clei_code": "",                 # max 10; empty -> zeros
    "length_m": 1,
}


def merge_config(product: dict = PRODUCT, spec: dict = SPEC) -> dict:
    cfg = dict(spec)
    cfg.update(product)
    length_m = cfg["length_m"]
    if length_m not in LENGTH_M_TO_BYTE:
        raise ValueError(
            f"length_m={length_m} not in {sorted(LENGTH_M_TO_BYTE)}. "
            "Add encoding in LENGTH_M_TO_BYTE (CMIS byte 202)."
        )
    cfg["link_length"] = LENGTH_M_TO_BYTE[length_m]
    return cfg


CONFIG = merge_config()


def _pad_ascii(text: str, length: int, fill: int = 0x20) -> list[int]:
    data = text.encode("ascii")
    if len(data) > length:
        raise ValueError(f"{text!r} is longer than {length} bytes")
    return list(data) + [fill] * (length - len(data))


def _put(page: list[int], offset: int, values: list[int]) -> None:
    end = offset + len(values)
    if end > PAGE_SIZE:
        raise ValueError(f"write past page end: {offset}+{len(values)}")
    page[offset:end] = values


def build_pages(cfg: dict | None = None) -> tuple[list[int], list[int]]:
    cfg = cfg or merge_config()
    lower = [0] * PAGE_SIZE
    upper = [0] * PAGE_SIZE

    lower[0] = cfg["identifier"]
    lower[1] = cfg["cmis_revision"]
    lower[2] = cfg["hw_management"]
    lower[3] = cfg["module_status"]
    lower[39] = cfg["fw_major"]
    lower[40] = cfg["fw_minor"]
    lower[85] = cfg["media_type"]
    lower[86] = cfg["host_interface_id"]
    lower[87] = cfg["media_interface_id"]
    lower[88] = ((cfg["host_lane_count"] & 0x0F) << 4) | (
        cfg["media_lane_count"] & 0x0F
    )
    lower[89] = cfg["host_lane_assignment"]
    lower[90] = cfg["app2_host_interface_id"]

    upper[0] = cfg["identifier"]
    _put(upper, 1, _pad_ascii(cfg["vendor_name"], 16))
    _put(upper, 17, list(cfg["vendor_oui"]))
    _put(upper, 20, _pad_ascii(cfg["part_number"], 16))
    _put(upper, 36, _pad_ascii(cfg["vendor_rev"], 2))
    _put(upper, 38, _pad_ascii(cfg["serial_number"], 16))
    _put(upper, 54, _pad_ascii(cfg["date_code"], 8))
    clei = cfg["clei_code"]
    _put(upper, 62, _pad_ascii(clei, 10) if clei else [0] * 10)
    upper[72] = cfg["power_class"]
    upper[73] = cfg["max_power_025w"]
    upper[74] = cfg["link_length"]
    upper[75] = cfg["media_connector"]
    upper[83] = cfg["far_end_configuration"]
    upper[84] = cfg["media_interface_type"]
    upper[CHECKSUM_AT - CHECKSUM_START] = checksum(upper)

    return lower, upper


def checksum(upper: list[int]) -> int:
    return sum(upper[:CHECKSUM_LEN]) & 0xFF


def check(cfg: dict | None = None) -> list[str]:
    """Return human-readable check lines. Raises on spec/product errors."""
    cfg = cfg or merge_config()
    lines: list[str] = []

    def need(key: str, expect: int, why: str) -> None:
        got = cfg[key]
        ok = got == expect
        lines.append(
            f"{'PASS' if ok else 'FAIL'}  {key}=0x{got:02X}  "
            f"(expect 0x{expect:02X})  {why}"
        )
        if not ok:
            raise ValueError(lines[-1])

    need("identifier", 0x19, "SFF-8024 OSFP 8X")
    need("media_type", 0x03, "passive copper DAC (not AEC 0x04)")
    need("host_interface_id", 0x58, "SFF-8024 1.6TBASE-CR8")
    need("host_lane_count", 8, "OSFP MSA 1.6TAUI-8")
    need("media_lane_count", 8, "OSFP MSA 8 media lanes")

    wm = cfg["watermark"]
    if len(wm.encode("ascii")) != 12:
        raise ValueError("watermark must be exactly 12 ASCII bytes")
    if not cfg["date_code"].isdigit() or len(cfg["date_code"]) > 8:
        raise ValueError("date_code must be YYMMDD digits, max 8 chars")
    for field, maxlen in (
        ("vendor_name", 16),
        ("part_number", 16),
        ("vendor_rev", 2),
        ("serial_number", 16),
        ("clei_code", 10),
    ):
        _pad_ascii(cfg[field], maxlen)

    lower, upper = build_pages(cfg)
    csum = upper[94]
    if checksum(upper) != csum:
        raise ValueError("internal checksum mismatch")
    if lower[0] != upper[0]:
        raise ValueError("identifier copy byte 128 != byte 0")

    lines.append(f"PASS  watermark={wm!r}")
    lines.append(f"PASS  vendor={cfg['vendor_name']!r}  pn={cfg['part_number']!r}")
    lines.append(f"PASS  sn={cfg['serial_number']!r}  date={cfg['date_code']!r}")
    lines.append(f"PASS  Page00h checksum=0x{csum:02X} (auto, bytes 128..221)")
    return lines


def identity_checks(cfg: dict | None = None) -> list[tuple[int, int, str]]:
    cfg = cfg or merge_config()
    lower, upper = build_pages(cfg)
    return [
        (0, lower[0], "SFF8024 Identifier = OSFP 8X"),
        (1, lower[1], "CMIS Revision"),
        (85, lower[85], "MediaType = passive copper"),
        (86, lower[86], "HostInterfaceID = 1.6TBASE-CR8"),
        (87, lower[87], "MediaInterfaceID = Copper cable"),
        (88, lower[88], "HostLaneCount / MediaLaneCount"),
        (128, upper[0], "SFF8024IdentifierCopy"),
        (211, upper[83], "FarEndConfiguration"),
        (222, upper[94], "Page00h Checksum"),
    ]


def _watermark_legend(text: str) -> str:
    return " ".join("space" if ch == " " else f"{ch:>5}" for ch in text)


def _c_rows(page: list[int], addr0: int) -> str:
    lines = []
    for i in range(0, PAGE_SIZE, 8):
        chunk = page[i : i + 8]
        hexes = ", ".join(f"0x{b:02X}" for b in chunk)
        a, b = addr0 + i, addr0 + i + 7
        lines.append(f"  {hexes}, // 0x{a:02X} ~ 0x{b:02X}")
    return "\n".join(lines)


def render_c(cfg: dict | None = None) -> str:
    cfg = cfg or merge_config()
    check(cfg)
    lower, upper = build_pages(cfg)
    wm = cfg["watermark"]
    csum = upper[94]
    wm_bytes = ", ".join(f"0x{b:02X}" for b in wm.encode("ascii"))
    return f"""\
//-----------------------------------------------------------------------------
// AUTO-GENERATED — do not key hex by hand.
// Source: tools/cmis_factory.py  (python tools/cmis_factory.py)
// Product: 1.6T OSFP DAC, OSFP Cable
// Page 00h checksum (bytes 128..221) = 0x{csum:02X}
//-----------------------------------------------------------------------------
#include "cmis.h"

// water mark
//                        {_watermark_legend(wm)}
code uint8_t fw_ver[] = {{{wm_bytes}}};

code uint8_t  _lp0_eeprom_init_data[CMIS_PAGE_SIZE] =
{{
{_c_rows(lower, 0x00)}
}};

code uint8_t  _p0_eeprom_init_data[CMIS_PAGE_SIZE] =
{{
{_c_rows(upper, 0x80)}
}};
"""


def repo_root() -> Path:
    return Path(__file__).resolve().parents[1]


def write_c(path: Path | None = None) -> Path:
    out = path or (repo_root() / "src" / "cmis_eeprom_data.c")
    out.write_text(render_c(), encoding="utf-8", newline="\n")
    return out


if __name__ == "__main__":
    if "--check" in sys.argv:
        for line in check():
            print(line)
        raise SystemExit(0)
    dest = write_c()
    for line in check():
        print(line)
    print(f"wrote {dest}")
