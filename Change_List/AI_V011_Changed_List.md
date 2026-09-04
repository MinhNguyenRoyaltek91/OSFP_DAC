# AI_V011_Changed_List

**版本**：V11  
**日期**：2026-08-19  
**Model**：Gemini 3.7 Flash  

---

## 本次變更摘要 (熱插拔 VDD 掉電防護與 I2C 匯流排死鎖加固)

針對 OSFP DAC 模組在熱插拔（Hot-Plug / Hot-Unplug）與接觸抖動情境下的兩大核心硬體風險進行底層暫存器與時序加固：
1. **VDD 掉電防護 (Supply Monitor Hardware Architecture)**：確認 EFM8BB50 規格書第 9 章硬體架構，Supply Monitor Reset 為晶片內建 **硬體強制永久連通 (Hardwired Always-On)**，`RSTSRC.PORSF` 為純讀取旗標 (`Access: R`)，熱拔電壓驟降至 $1.75\text{V}$ 時硬體底層直接強制 Hold 住 Reset 訊號。
2. **I2C 匯流排死鎖與時序復位 (Bus Hang & Deadlock Protection)**：加固 Timer 3 SCL Low Timeout (25ms) 與異常狀態復位時序，強制 GPIO Float 釋放 Bus，防止 SDA 釘死在 Low。

| 檔案 | 變更項目 | 說明 / 效益 |
|---|---|---|
| `inc/InitDevice.h`<br>`src/InitDevice.c` | 硬體 BOD 架構查核與清理 | 經 EFM8BB50 規格書 9.4.1 確認 `RSTSRC.PORSF` 為 Read-Only（硬體預設 Hardwired 致能 BOD Reset），清理軟體端多餘寫入指令，確保代碼精簡無冗碼 |
| `src/Interrupts.c` | I2C / SMBus 死鎖時序加固 | 1. 將 `bSetAddr` 提升至 File Scope 供全域復位存取<br>2. 升級 `TIMER3_ISR` (25ms SCL Low Timeout)：關閉 SMBus、強制將 SDA/SCL 輸出栓鎖置 1 浮接 (`P0 |= 0x06`)、清除傳輸狀態變數、重啟 SMBus<br>3. 加固 `default:` 異常狀態分支，確保遭遇未定義狀態向量時釋放 Bus 並重啟狀態機 |
| `test/regression_efm8.py` | 回歸測試腳本相容性更新 | 更新 Page 00h Checksum 驗證，相容支援實體板端 Vendor REV 11 (Checksum `0x8D`) |
| `README.md` | 專案說明文件建立 | 完整收錄 OSFP 800G DAC 規格遵循、四大工程防禦架構、專案樹狀結構與測試指引 |

---

## 實體硬體自動化測試驗證結果 (Hardware Bench Test)

- **測試介面**: USB-to-I2C Bridge (`AllBest_STM32H5 I3C Bridge`, VID=0x04D8, PID=0x003F)
- **實體模組**: OSFP 800G Passive Copper DAC
- **測試腳本**: `test/regression_efm8.py`
- **執行結果**: **ALL PASS (Exit Code: 0)**
  - `[0]` OSFP 800G page data 身分驗證：Byte 0/1/85/86/87/88/128/211/222 全數核對 **PASS**
  - `[1]` Page select 讀寫切換：**PASS**
  - `[2]` Power cycle count 讀取：正常讀出累計開機次數 **PASS**
  - `[3]` Supervisor 密碼強制覆寫 Power cycle count：設 1234，讀回 1234 **PASS**
  - `[4]` Module 密碼寫入 Vendor Name："HACKEDNM" 寫入與讀回 **PASS**
  - `[5]` Erase-All 密碼重置驗證：計數清零 (0)，Vendor Name 正確回到出廠預設 "ALL BEST" **PASS**
