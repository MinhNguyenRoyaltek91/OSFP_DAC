# AI_V012_Changed_List

**版本**：V12  
**日期**：2026-08-28  
**Model**：Gemini 3.7 Flash (Thinking)

## 本次變更摘要 (LPMode 接腳開漏輸入修正與 Byte 247 狀態機實作)

1. **LPMode / LPWn (P0.0) 腳位電氣模式修正**：
   - 經核對 OSFP 規範，Pin 31 / LPMode 是由 Host 端主動驅動進模組的輸入信號。
   - 在 `custom_efm8bb50f16g-a-qfn12.hwconf` 與 `src/InitDevice.c` 中將 `P0.0` (M_LPWn) 修正為 **Digital OpenDrain I/O (Latch High)**，防止模組開機時與 Host 端推挽輸出發生電氣對撞短路。

2. **Byte 247 (LPWn Status) 動態狀態機與 Write-1-to-Clear (W1C)**：
   - 在 `inc/cmis.h` 與 `src/cmis.c` 中實作 `cmis_lpwn_init()`、`cmis_lpwn_process()` 與 `cmis_lpwn_handle_write()`。
   - **Bit 0 (`0x01`)**：即時反映 `P0.0` 電平（`1b` = Low Power Mode / LPWn active）。
   - **Bit 4 (`0x10`)**：電平邊緣轉態鎖定 Flag（State Transition Latched Flag）。
   - 在 `src/Interrupts.c` 攔截 Byte 247 寫入，支援 CMIS 5.2 規範的 **Write-1-to-Clear (W1C)**。

3. **確認 OSFP 無 ModSel 特性**：
   - 確認 OSFP Flat Memory 模組無 ModSel 硬體選通腳位，在 `inc/OSFP_DAC_main.h` 與 `src/OSFP_DAC_main.c` 明確標註並保持 `FEATURE_I2C_GPIO_ENABLE` 停用，I2C Slave 恆常響應 `0xA0`。

4. **版本水印更新**：
   - `src/cmis.c` 中 `fw_ver[]` watermark 更新為 `"ABCo.Ltd V12"`。

## 回歸測試結果

- **建置**：**PASS**（Keil 8051 v9.60，`0 Warning(s), 0 Error(s)`，code=3276 bytes, data=60.2 bytes）。
- **實機燒錄**：**PASS**（`FlashUtilCL.exe DownloadUSB -ER OSFP_DAC.hex EC3005B635D 0 1` 全清後燒錄並重啟，exit code 0）。
- **實機 I2C 迴歸測試**（`test/regression_efm8.py`）：**ALL PASS**（0~6 項端到端測試全數通過）。
