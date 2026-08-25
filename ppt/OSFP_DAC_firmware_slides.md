# OSFP DAC Firmware — PowerPoint outline
Copy each **Slide** block into PowerPoint (title + bullets). Diagrams are ASCII — screenshot or redraw as shapes.

---

## Slide 1 — Title
**OSFP DAC firmware (EFM8BB50)**  
Internal version V09 · CMIS EEPROM on the cable plug

---

## Slide 2 — What is OSFP?
- OSFP = Octal Small Form Factor Pluggable
- It is the **plug shape** (like USB-C), not a chip
- 8 high-speed lanes for 400G / 800G
- This product: OSFP copper cable (DAC)

```
Switch cage  <== OSFP plug == copper == OSFP plug ==> Switch
                    MCU inside the plug
```

---

## Slide 3 — What is DAC?
- DAC = Direct Attach Copper (not digital-to-analog)
- Short copper cable, typically 0.5–3 m, same rack
- No laser, no fiber
- 800G traffic rides on the copper — **not** through the MCU

---

## Slide 4 — Two MCUs (I2C)
- Coworker board / switch = **I2C master** (starts every transfer)
- EFM8 in the cable = **I2C slave** at **0xA0** (this firmware)
- “Transceiver” in the lab often means this OSFP module

```
Master (test board)  -- SCL/SDA --  Slave (this EFM8)
```

---

## Slide 5 — MCU does not set 800G
- EFM8 = management only (ID, SN, passwords, insertion count)
- Speed comes from **hardware** (copper, length, connector)
- Firmware only **reports** CMIS labels (OSFP800, 800G CR8, 1 m…)

---

## Slide 6 — Chip memory (not 8G)
- Part: **EFM8BB50F16G** → about **16 KB flash**, not 8 GB
- Firmware size ~3.2 KB
- Live CMIS map: **256 bytes RAM**

---

## Slide 7 — One flash, two jobs
```
0x0000  FIRMWARE (the .hex / C program)     debugger only
0x1000  Page A  “EEPROM” data
0x1800  Page B  wear-leveling copies
0x2000  Page C
```
- Firmware ≠ EEPROM
- I2C can change SN (EEPROM), **not** the program

---

## Slide 8 — CMIS
- CMIS = Common Management Interface Specification
- Rule book for the 256-byte table the host reads over I2C
- `cmis.c` = this product’s values in that table

---

## Slide 9 — EEPROM vs RAM vs flash
- Host sees a 256-byte EEPROM at 0xA0
- There is **no** separate EEPROM chip
- **RAM** `cmis_page_buffer[256]` = live table (I2C)
- **Flash** pages A/B/C = saved copy (survives unplug)

---

## Slide 10 — I2C 0xA0 vs 0xA1
- Same device; last bit = write vs read
- **0xA0** = host sends (offset, SN, password)
- **0xA1** = MCU sends (CMIS bytes)
- Read: first 0xA0 + offset, then 0xA1 + data

---

## Slide 11 — Where I2C lives (not in main)
- Silicon Labs name: **SMBus** = I2C
- `InitDevice.c` = turn on SMBus, address 0x50 / 0xA0
- `Interrupts.c` → `SMBUS0_ISR` = every byte
- `main()` = after STOP, maybe save flash

---

## Slide 12 — ISR in one picture
```
WRITE:  SRADD(A0) → SRDB offset → SRDB data → STOP
READ:   SRADD(A0) → SRDB offset → SRADD(A1) → STDB… → STOP
```
- First data byte = memory offset (0–255)
- Default locked (read-only) until password

---

## Slide 13 — Flash rule
- One **flash page** = **2048 bytes**
- Erase always wipes **2048** (cannot erase 300 bytes)
- Pages A/B/C start at 0x1000 / 0x1800 / 0x2000
- CMIS “page” = 128 bytes (different word)

---

## Slide 14 — Original wear-leveling (V09)
- 3 pages, **one record per page**
- Each save: erase **next** 2048-byte page, write ~280 bytes
- Rest of the page stays 0xFF (unused)
- **Safer:** old page still valid while new page is written
- **Lasts longer:** wear is shared (each address erased 1/3 as often)

---

## Slide 15 — Original: how they keep track
- **No slot index**
- One 8-byte header per page at **page + 280**

| Page | SN starts | Header |
|------|-----------|--------|
| A | 0x1000 | 0x1118 |
| B | 0x1800 | 0x1918 |
| C | 0x2000 | 0x2118 |

- Boot: read 3 headers; `magic == 0x5AA5` and **largest sequence** wins
- SN is at that **page start**
- V09 checksum in header is written 0 and **not** checked

---

## Slide 16 — Sequence ≠ slot
- **Sequence** = save number 1, 2, 3, 4… (grows)
- **Slot index** = 0, 1, 2 on a page (safer design only)
- Original has sequence only, no slots

---

## Slide 17 — Improvement idea (not in V09 link)
- Keep **3 pages**
- Put **several slots** on one page; append while bytes are 0xFF (**no erase**)
- When page is full: write the **other page first**, then erase the full one later
- Packed record ~272 bytes → up to **7 slots** per 2048-byte page
- ~**7× fewer erases** than original (1 save = 1 erase)

---

## Slide 18 — Tracking a slot (safer)
8 bytes at **slot + 280** (or +256 if packed):

| Bytes | Meaning |
|-------|---------|
| magic 0x5AA5 | finished (write **last**) |
| sequence | newest = largest |
| checksum | reject half-write |

- Data (SN) = **slot start**, not at the header
- No extra “current pointer” byte
- Boot scans all slots, picks max valid sequence

---

## Slide 19 — Power loss (half write)
```
slot 0  seq=4  magic 5AA5     GOOD
slot 1  SN half written
        magic still FF        IGNORE
```
- Boot uses seq 4
- That is why magic is **last**, not first

---

## Slide 20 — How to update firmware
- **Not** over I2C, **not** over the air (no Wi-Fi)
- Program via **C2 debugger** / Simplicity Studio / factory programmer
- I2C + password only updates **EEPROM** (SN, vendor)

---

## Slide 21 — File map (for questions)
| File | Role |
|------|------|
| OSFP_DAC_main.c | loop, commit flash |
| Interrupts.c | I2C slave |
| cmis.c | default map, password, load |
| flash_operations.c | erase/write/read |
| wear_leveling.c | A/B/C rotate (V09) |
| power_cycle_counter.c | insertion count → CMIS 253–254 |
| voltage_monitor.c | off (`VOLTAGE_TEMP_MONITOR_ENABLE`) |
| wear_leveling_safer.c | extra idea, not linked in V09 |

---

## Suggested PowerPoint design
- Dark title, light body
- One idea per slide
- Redraw ASCII boxes as 3 rectangles labeled A B C
- Highlight header bytes in a different color
