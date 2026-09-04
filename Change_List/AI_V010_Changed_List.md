# AI_V010_Changed_List

**版本**：V10（前版 V09 / 1.0，`src/cmis.c` 的 `fw_ver[]` 末兩碼改為 `0x31 0x30`）  
**日期**：2026-08-18  
**Model**：Gemini 3.7 Flash  

---

## 本次同步變更摘要

依據 `EFM8BB50_QSFP400G_DAC`（V02 ~ V06）架構修復與審查成果，將核心安全、壽命與 I2C 總線相容性全面同步至本專案（`OSFP_DAC`），並保留 OSFP 800G DAC 出廠識別碼。

| 檔案 | 變更項目 | 說明 / 效益 |
|---|---|---|
| `inc/pcc.h`<br>`src/pcc.c` | 槽位輪替 PCC 模組 | 新增獨立 512-byte 頁面 (`0x2800`) 與 128 個 4-byte 互補碼槽位，開機壽命提升至 ~128 萬次 |
| `src/power_cycle_counter.c`<br>`inc/power_cycle_counter.h` | 開機計數重構 | 開機改呼叫 `pcc_update_on_boot()`，實作 `power_cycle_set_count()` 供 Host 覆寫與 Erase 歸零 |
| `src/cmis.c` | 密碼安全 & RAM 重置 | 1. `pwd_equal()` 常數時間 XOR 比對消除 timing side-channel<br>2. 比對後一律清空 `PwdWriteBuf`<br>3. Erase-All 同步將 `cmis_page_buffer` 重設為出廠預設<br>4. `cmis_init()` 加入 `wl_init()` 初始化<br>5. 保留 OSFP 800G 出廠資料，水印更新為 `V10` |
| `src/OSFP_DAC_main.c` | Flash Commit 中斷優化 | 移除 `power_cycle_increment()` 外圍粗粒度關中斷，消除連續 ~44.4 ms 的 I2C 盲區 |
| `src/flash_operations.c`<br>`inc/flash_operations.h` | 死碼清理 | 移除未使用的 `flash_copy()` |
| `src/wear_leveling.c`<br>`inc/wear_leveling.h` | 舊分支與介面清理 | 移除 `POWER_CYCLE_WRITE` 舊分支與未使用的 `bFlashUpdateWrite` 參數 |
| `subdir.mk` / `OSFP_DAC.lnp` | 建置腳本更新 | 加入 `pcc.c` / `pcc.OBJ` 編譯與連結，修復 compiler include / command file 相對路徑 |
| `test/regression_efm8.py` | 回歸測試腳本 | 新增 OSFP 800G 自動化端到端驗證腳本 |

---

## 建置與燒錄驗證結果
- **Toolchain**: Keil 8051 v9.60.0 (C51 / LX51 via GNU make)
- **編譯建置**: **PASS**（0 WARNING(S), 0 ERROR(S)）
- **Program Size**: data=63.2, xdata=256, const=286, **code=3234 bytes**
- **實機燒錄**: **PASS**（`FlashUtilCL.exe DownloadUSB -ER "Keil 8051 v9.60.0 - Debug\OSFP_DAC.hex" "" 0 1`，C2 介面全清後燒錄成功）
- **實機自動化回歸 (`test/regression_efm8.py`)**: **ALL PASS**
  - `[0]` OSFP 800G page data 身分驗證：Byte 0/1/85/86/87/88/128/211/222 全數核對 PASS
  - `[1]` Page select 讀寫切換：PASS
  - `[2]` Power cycle count 讀取：正常讀取
  - `[3]` Supervisor 密碼強制覆寫 Power cycle count：設 1234，讀回 1234 PASS
  - `[4]` Module 密碼寫入 Vendor Name："HACKEDNM" 寫入與讀回 PASS
  - `[5]` Erase-All 密碼重置驗證：計數清零 (0)，Vendor Name 正確回到預設 `"ALL BEST"` PASS
