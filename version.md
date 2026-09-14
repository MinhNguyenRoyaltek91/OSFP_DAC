# Version History

## V13 — 2026-09-04
- Gỡ hẳn cổng ModSelL: sản phẩm 1.6T OSFP DAC / OSFP Cable chỉ một host master tương ứng một SMBus slave, không có chân chọn module.
- Xóa `FEATURE_I2C_GPIO_ENABLE`; SMBus luôn enable tại `0xA0`.
- `P0.6` đổi từ nhãn ModSelL sang NC (analog + skip crossbar). INT1 trên P0.6 vẫn tắt (`EX1` disabled).
- Test fixture không còn kéo ModSelL thấp để enable I2C (GPIO `0x07`).
- Watermark `"ABCo.Ltd V13"`.
- Chi tiết: [`Change_List/AI_V013_Changed_List.md`](Change_List/AI_V013_Changed_List.md).

---

## V12 — 2026-08-28
- 修正 `P0.0` (LPMode / LPWn) 為 OpenDrain Input (Latch High)，消除與 Host 推挽輸出對撞短路風險。
- 實作 Byte 247 (LPWn Status) 動態狀態機，支援轉態鎖定 Flag (Bit 4) 與 Write-1-to-Clear (W1C)。
- 確認 OSFP Flat Memory 模組無 ModSel 硬體選通腳位，保持 `FEATURE_I2C_GPIO_ENABLE` 停用。
- 水印版本更新為 `"ABCo.Ltd V12"`。
- 詳見 [`Change_List/AI_V012_Changed_List.md`](file:///d:/AI/Antigravity/OSFP_DAC/Change_List/AI_V012_Changed_List.md)。

---

## V11 — 2026-08-19
- 熱插拔 VDD 掉電防護與 I2C 匯流排死鎖加固（Timer 3 25ms SCL Low Timeout 升級）。
- 詳見 [`Change_List/AI_V011_Changed_List.md`](file:///d:/AI/Antigravity/OSFP_DAC/Change_List/AI_V011_Changed_List.md)。

---

## V10 — 2026-08-18
- 同步 `EFM8BB50_QSFP400G_DAC` 核心架構改進與審查修復：
  - **Power Cycle Counter (PCC) 128-槽位輪替**：引入獨立 512-byte Flash 頁面 (`0x2800`) 與 128 個 4-byte 互補碼槽位，徹底消除開機整頁抹除，開機 Flash 壽命提升至 ~128 萬次。
  - **PCC Host 強制覆寫與歸零**：支援 Host 透過 Supervisor 密碼覆寫 Power Cycle Count 及 Erase-All 密碼清零。
  - **密碼比對常數時間防護**：`pwd_equal()` 採常數時間 XOR 比較，消除 timing side-channel；比對後一律清空 `PwdWriteBuf`。
  - **Erase-All RAM 鏡像重置**：Erase-All 執行時同步將 `cmis_page_buffer` (RAM 鏡像) 還原為出廠預設值。
  - **Flash Commit 中斷響應粒度優化**：移除主迴圈粗粒度關中斷，消除連續 ~44.4 ms 的 I2C 總線盲區，提升 Host 相容性。
  - **死碼清理**：移除未使用的 `flash_copy()` 函式與 `wear_leveling.c` 的 `POWER_CYCLE_WRITE` 舊分支。
  - **浮水印更新**：`fw_ver[]` 更新為 `"ABCo.Ltd V10"`。
  - **自動化測試**：新增 `test/regression_efm8.py` 回歸驗證腳本（實機測試 ALL PASS）。
- 保留本專案 OSFP 800G DAC 出廠 EEPROM 配置與 CMIS 識別碼。
- **Program Size**: `data=63.2 xdata=256 const=286 code=3234`（LX51: 0 Warning, 0 Error）
- 詳見 [`Change_List/AI_V010_Changed_List.md`](file:///d:/AI/Antigravity/OSFP_DAC/Change_List/AI_V010_Changed_List.md)

---

## V09 (Outside V1.0) — 2026-07-02
- Claude AI 協同設計、使用 ponytail 套件精簡程式碼與 Review。
- OSFP GUI 讀寫測試通過。
- Byte 87 (MediaInterfaceID) 數值由 `0x03` 改為 `0x01` (Copper Cable)。
- **Program Size**: `data=65.1 xdata=256 const=286 code=3253`（LX51: 0 Warning, 0 Error）

---

## V08 — 2026-06-05
- 硬體重置計數器 (Power Cycling Counter) 位址由 Byte 251 變更為 Byte 253 (長度 2 Bytes)。
- 調整 Supervisor 密碼存取範圍（涵蓋 Power-Cycling / HW Reset 欄位數值）。
- 新增 `void power_cycle_set_count(uint16_t u16count)` 函式用於設定計數值。

---

## V07 — 2026-05-25
- 新增 Supervisor 密碼 (`back_door_pwd`) 用於更新所有 Pages 資料。
- Supervisor 密碼驗證通過時開放全 Pages 資料寫入功能。
- 新增 Erase All Flash Pages 密碼 (後門清除機制)。
- 調整開機 `cmis_load_page()` 行為：取消 Upper Page 讀取範圍限制（上次斷電前若使用 Supervisor 密碼寫入，開機直接載入顯示寫入內容）。
- 修復低速信號腳位問題 (`Prsn_L`, `Rst_H`)。
- 修復 Reset 相關問題。
- **Program Size**: `data=70.0 xdata=256 const=286 code=3480`（LX51: 0 Warning, 0 Error）

---

## V06 — 2026-05-07
- 修復電流讀取 (Current Read) 問題。
- 在 `cmis.c` 中加入 `fw_ver[]` 作為防盜版浮水印。
- 修復 `cmis.c` 中 Lower Page Byte 03 Bit 7 定義。

---

## V05 — 2026-04-15
- 修復 Power Cycle 顯示問題。
- 強化錯誤處理機制 (Error Handling)。
- **Program Size**: `data=67.1 xdata=256 const=266 code=3328`（LX51: 0 Warning, 0 Error）

---

## V04 (IPN) — 2026-03-18
- 維持 IPN（版本號維持 V04）。
- 修復 Power Cycle 顯示問題。
- **Program Size**: `data=67.1 xdata=256 const=266 code=3239`（LX51: 0 Warning, 0 Error）

---

## V04 — 2026-01-23
- 若 Upper Page > 0，清除 Offset 128~255 的數值。
- **Program Size**: `data=67.1 xdata=256 const=266 code=3221`（LX51: 0 Warning, 0 Error）

---

## V03 — 2025-12-05
- 開啟外部中斷（`M_RSTn` 腳位）。
- 新增外部中斷 ISR 處理邏輯（透過 `#define M_RSTn_PIN_ENABLE` 控制功能開關）。
- `module_pwd` 由 `code` 區改至 `data` 區。
- 變更 Lower / Upper Page 出廠預設資料。
- **Program Size**: `data=67.0 xdata=256 const=266 code=3178`（LX51: 0 Warning, 0 Error）

---

## V02 (Outside V1.0) — 2025-12-03
- 對外版本為 1.0（CMIS "VendorRev" 欄位值 = `10`）。
- 死碼清理 (Dead Code Elimination)。
- 優化 Flash 程式化寫入效率。
- 依 Code Review 建議修正程式碼風格與潛在問題。
- 變更 PN、REV、Date Code、SN 預設值（包含 Checksum 重新計算）。
- 修復 `flash_page_data_valid_check()` 問題。

---

## V01 — 2025-12-02
- 修復 SMBus 通訊問題（因 Crossbar 未開啟導致）。
- 修復 Power Cycling Counter 邊界檢查問題。
- **Program Size**: `data=68.0 xdata=256 const=266 code=3195`（LX51: 0 Warning, 0 Error）

---

## V00 — 2025-11-28
- 自 LB1 V02 專案遷移。
- 硬體設定完成。
- **Program Size**: `data=70.0 xdata=256 const=266 code=3089`（LX51: 0 Warning, 0 Error）

---

## LB1 基準版本 (LB1 V02) — 2025-11-13
- 啟用看門狗計時器 (WDT，3.2 秒超時間隔)。
- 變更預設 CMIS Pages Byte 數值。
- 啟用 ADC 電壓監控功能：
  - 於 `voltage_monitor.h` 新增電壓門檻定義。
  - 監控 Vdd 電壓並調校 SAR 時脈。
- 死碼清理。
- Power Cycle Header 新增 Reserved 欄位。
- SMBus ISR 新增 Slave 位址檢查。
