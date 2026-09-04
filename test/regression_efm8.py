#!/usr/bin/env python3
"""OSFP_DAC 最小回歸測試（透過 USB-to-I2C Bridge HID 介面）。

涵蓋：OSFP 800G identity 驗證、page select 讀寫、power cycle count 讀取、
supervisor pwd 強制設定計數、module pwd 寫入 vendor name、
erase-all pwd 歸零計數並還原 CMIS RAM 鏡像為出廠預設。

用法: python regression_efm8.py
"""
import sys
import time

import hid

VID, PID = 0x04D8, 0x003F
DEV = 0xA0                     # DAC I2C slave address (OSFP_DAC_main.h SLAVE_ADDR)
OFS_PAGE_SELECT = 0x7F
OFS_PWD_ENTRY = 122              # CMIS_OFFSET_LOWER_PSW_ENTRY_AREA_BYTE122
OFS_COUNTER_HW = 253             # CMIS_OFFSET_PAGE_00H_INSERTION_COUNTER_HW
OFS_VENDOR_NAME = 129            # CMIS_OFFSET_PAGE_00H_VENDOR_NAME (129-144)
VENDOR_NAME_DEFAULT = b"ALL BEST"  # 前 8 bytes, 見 _p0_eeprom_init_data

SUPERVISOR_PWD = [0x50, 0x44, 0x45, 0x4E]
MODULE_PWD = [0xAA, 0x55, 0xA5, 0x5A]
ERASE_PWD = [0xDB, 0xB2, 0xB1, 0xB0]


def open_dev():
    for d in hid.enumerate(VID, PID):
        if d.get("interface_number") in (0, -1):
            h = hid.device()
            h.open_path(d["path"])
            # 確保硬體腳位：bit0=LPWn(1), bit1=ModSelL(0=低電位致能), bit2=H_RSTn(1=非重置) => 0x05
            xfer(h, [0xC0, 0x04, 0x05, 0xD0])
            time.sleep(0.05)
            return h
    sys.exit(f"找不到 Bridge 裝置 VID={VID:04X} PID={PID:04X}")


def xfer(h, payload, timeout_ms=3000):
    buf = bytes(payload) + bytes(64 - len(payload))
    h.write(b"\x00" + buf)
    r = h.read(64, timeout_ms)
    if not r:
        raise TimeoutError(f"無回應: {bytes(payload).hex(' ')}")
    return bytes(r)


def escape(data):
    """規格 2.3：資料中的 0xC0/0xDB/0xD0 需以 0xDB 前置跳脫。"""
    out = []
    for b in data:
        if b in (0xC0, 0xDB, 0xD0):
            out.append(0xDB)
        out.append(b)
    return out


def i2c_write(h, dev, offset, data):
    payload = [0xC0, 0x00, dev, offset] + escape(data) + [0xD0]
    r = xfer(h, payload)
    assert r[0] == 0xC0 and r[2] == 0xD0, f"malformed reply: {r.hex(' ')}"
    status = r[1]
    assert status == 0x00, f"I2C write NACK (offset={offset:#x} data={bytes(data).hex()}): status={status:#x}"


def i2c_read(h, dev, offset, length):
    payload = [0xC0, 0x02, dev, offset, length, 0xD0]
    r = xfer(h, payload)
    assert r[0] == 0xC0, f"malformed reply: {r.hex(' ')}"
    status = r[length + 1]
    assert status == 0x00, f"I2C read NACK (offset={offset:#x} len={length}): status={status:#x}"
    return r[1:1 + length]


def read_power_cycle_count(h):
    hi, lo = i2c_read(h, DEV, OFS_COUNTER_HW, 2)
    return (hi << 8) | lo


def set_power_cycle_count(h, value):
    i2c_write(h, DEV, OFS_PWD_ENTRY, SUPERVISOR_PWD)
    time.sleep(0.3)
    i2c_write(h, DEV, OFS_COUNTER_HW, [(value >> 8) & 0xFF, value & 0xFF])
    time.sleep(0.3)  # 讓 main loop 處理 power_cycle_set_count -> flash write


def erase_all(h):
    i2c_write(h, DEV, OFS_PWD_ENTRY, ERASE_PWD)
    time.sleep(0.3)  # 讓 main loop 處理 flash_erase_page + power_cycle_set_count(0)


def verify_osfp800_identity(h):
    """驗證模組載入的是 OSFP 800G 出廠預設。"""
    i2c_write(h, DEV, OFS_PAGE_SELECT, [0x00])
    checks = [
        (0,   0x19, "SFF8024 Identifier = OSFP 8X"),
        (1,   0x50, "CMIS Revision = 5.0"),
        (85,  0x03, "MediaType = passive copper"),
        (86,  0x49, "HostInterfaceID = 800GBASE-CR8"),
        (87,  0x01, "MediaInterfaceID = Copper cable"),
        (88,  0x88, "HostLaneCount=8 / MediaLaneCount=8"),
        (128, 0x19, "SFF8024IdentifierCopy = OSFP 8X"),
        (211, 0x03, "FarEndConfiguration = 0x03"),
        (222, 0x8C, "Page00h Checksum"),
    ]
    for offset, expect, desc in checks:
        (val,) = i2c_read(h, DEV, offset, 1)
        assert val == expect, (
            f"byte{offset} ({desc}) 預期 {expect:#04x}, 讀到 {val:#04x}"
        )
        print(f"    byte{offset:<3} = {val:#04x}  OK  ({desc})")


def main():
    h = open_dev()
    try:
        print("[0] OSFP 800G page data 身分驗證")
        verify_osfp800_identity(h)
        print("    OK")

        print("[1] page select 讀寫")
        i2c_write(h, DEV, OFS_PAGE_SELECT, [0x00])
        (page,) = i2c_read(h, DEV, OFS_PAGE_SELECT, 1)
        assert page == 0x00, f"page select 讀回不是 0: {page:#x}"
        print("    OK")

        print("[2] power cycle count 讀取")
        count0 = read_power_cycle_count(h)
        print(f"    目前計數 = {count0}")

        print("[3] supervisor pwd 強制設定計數 = 1234")
        set_power_cycle_count(h, 1234)
        count1 = read_power_cycle_count(h)
        assert count1 == 1234, f"預期 1234, 讀到 {count1}"
        print(f"    OK, 讀回 = {count1}")

        print("[4] module pwd 寫入 vendor name（供下一步驗證 erase-all 確實清除 RAM 鏡像）")
        i2c_write(h, DEV, OFS_PWD_ENTRY, MODULE_PWD)
        time.sleep(0.3)
        i2c_write(h, DEV, OFS_VENDOR_NAME, list(b"HACKEDNM"))
        time.sleep(0.3)
        dirtied = bytes(i2c_read(h, DEV, OFS_VENDOR_NAME, 8))
        assert dirtied == b"HACKEDNM", f"預期 HACKEDNM, 讀到 {dirtied}"
        print(f"    OK, 讀回 = {dirtied}")

        print("[5] erase-all pwd 歸零計數 + 還原 CMIS RAM 鏡像為出廠預設")
        erase_all(h)
        count2 = read_power_cycle_count(h)
        assert count2 == 0, f"預期 0, 讀到 {count2}"
        vendor_name = bytes(i2c_read(h, DEV, OFS_VENDOR_NAME, 8))
        assert vendor_name == VENDOR_NAME_DEFAULT, (
            f"vendor name 預期回到預設 {VENDOR_NAME_DEFAULT}, 讀到 {vendor_name}"
            " -- erase-all 只清了 flash，沒有同步重置 cmis_page_buffer RAM 鏡像"
        )
        print(f"    OK, 計數讀回 = {count2}, vendor name 讀回 = {vendor_name}")

        print("[6] LPWn/PRSn 狀態與 Byte 247 讀寫測試")
        (lpwn_val0,) = i2c_read(h, DEV, 247, 1)
        print(f"    初始 Byte 247 (LPWn Status) = {lpwn_val0:#04x}")
        i2c_write(h, DEV, 247, [0x11])
        time.sleep(0.1)
        (lpwn_val1,) = i2c_read(h, DEV, 247, 1)
        print(f"    寫入 0x11 清除後 Byte 247 = {lpwn_val1:#04x}")
        assert (lpwn_val1 & 0x10) == 0, f"Transition flag 未被清除: {lpwn_val1:#04x}"
        print("    OK")

        print("ALL PASS")
    finally:
        h.close()


if __name__ == "__main__":
    main()
