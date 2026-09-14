# OSFP 800G DAC 韌體專案 (OSFP_DAC)

本專案為基於 **Silicon Labs EFM8BB50 (8051 架構)** 微控制器之 **OSFP 800G Passive Copper DAC (Direct Attach Copper)** 高速直連銅纜模組韌體。

---

## 📖 規格標準遵循 (Standards & Specifications)

* **SFF-8024**：Identifier `0x19` (OSFP 8X)
* **OIF CMIS 5.0 / 5.2**：Common Management Interface Specification（Flat Memory 架構）
* **IEEE 802.3ck**：800GBASE-CR8（Host/Media 8-Lane Passive Copper）
* **SMBus 3.0 / I2C Fast-Mode**：支援 400 kHz 傳輸與 25ms SCL Low Timeout 硬體復位

---

## 🛡️ 核心工程防禦機制 (Ironclad Safety Architecture)

### 1. 熱插拔 VDD 掉電防護 (BOD Hardware Always-On)
* **機制**：依據 EFM8BB50 規格書 §9.4.1，`RSTSRC.PORSF` 為 Read-Only 旗標，Supply Monitor Reset 在晶片內部為 **硬體電路永久連通 (Hardwired Always-On)**。
* **效益**：當模組熱拔導致 $V_{DD}$ 驟降至 $1.75\text{V}\sim 1.8\text{V}$ 臨界區時，硬體即刻自底層強制進入 Hold Reset，杜絕 MCU 欠壓跑飛（Runaway Execution）誤寫 Flash 程式區。

### 2. I2C 匯流排死鎖與時序復位 (Bus Hang & Deadlock Recovery)
* **機制**：Timer 3 硬體偵測 SCL Low 超過 25ms 自動觸發中斷復位。
* **效益**：在重設 SMBus 模組時強制設定 `P0 |= 0x06`（將 SDA/SCL 輸出栓鎖置 1 浮接），並清除傳輸中斷狀態變數，徹底防止熱插拔接觸抖動導致 SDA 釘死在 Low（Bus Deadlock）。

### 3. 槽位輪替開機計數器 (PCC - Power Cycle Counter)
* **機制**：獨立 512-byte Flash 頁面 (`0x2800`) 搭配 128 個 4-byte 槽位，每個槽位包含 16-bit 計數值與 16-bit 互補反相碼 (`val ^ inv == 0xFFFF`)。
* **效益**：消除每次開機全頁抹除（Page Erase）的負擔，將開機壽命提升至 **~128 萬次**，並具備掉電防撕裂（Torn-Write Protection）自動修復。

### 4. 常數時間密碼比對 (Constant-Time Password Comparison)
* **機制**：`pwd_equal()` 採逐位元 XOR 常數時間比對，比對後立即以 `memset` 清空 RAM 暫存緩衝區。
* **效益**：消除時序側信道攻擊（Timing Side-Channel），確保 Supervisor 與 Module 權限安全。

### 5. LPMode 開漏輸入與 Byte 247 狀態機 (LPWn Monitoring & W1C)
* **機制**：`P0.0` (M_LPWn) 配置為 Digital OpenDrain Input (Latch High)，消除與主機端推挽輸出短路風險；主迴圈即時更新 Byte 247 (Bit 0 即時電平, Bit 4 轉態鎖定 Flag)，支援 Write-1-to-Clear (W1C)。
* **OSFP không có ModSelL**：1.6T OSFP DAC / OSFP Cable là cặp **một host master – một module slave**. Không có chân ModSelL để chọn module. I2C Slave luôn bật, luôn ACK địa chỉ `0xA0`. `P0.6` để NC (analog, skip crossbar).

---

## 📂 專案目錄結構 (Project Structure)

```
OSFP_DAC/
├── .agents/                    # Antigravity 鐵血硬性防禦 Hook 配置
├── Change_List/                # 跨版本變更履歷文件
│   ├── AI_V010_Changed_List.md # V10: PCC 槽位輪替與 CMIS 架構重構
│   └── AI_V011_Changed_List.md # V11: 熱插拔 VDD 掉電防護與 I2C 死鎖加固
├── inc/                        # C 標頭檔 (Headers)
│   ├── InitDevice.h            # 硬體週邊初始化宣告
│   ├── OSFP_DAC_main.h         # 主程式與暫存器定義
│   ├── cmis.h                  # CMIS 5.0 記憶體映射與暫存器定義
│   ├── flash_operations.h      # Flash 頁面抹除與讀寫介面
│   ├── pcc.h                   # 槽位輪替開機計數器介面
│   ├── power_cycle_counter.h   # 開機計數與主迴圈更新介面
│   └── wear_leveling.h         # Wear Leveling 抹寫平衡介面
├── src/                        # C 原始碼 (Sources)
│   ├── InitDevice.c            # 硬體週邊配置 (Clock, Port, SMBus, Timer)
│   ├── Interrupts.c            # SMBus0 ISR & Timer 3 Timeout 復位常式
│   ├── OSFP_DAC_main.c         # 主迴圈與 Host 寫入 Commit 處理
│   ├── cmis.c                  # CMIS Memory Map 鏡像與出廠資料
│   ├── flash_operations.c      # 底層 Flash Byte/Block 讀寫
│   ├── pcc.c                   # 128-Slot 互補碼開機計數實作
│   ├── power_cycle_counter.c   # 開機計數初始化與 CMIS 映射
│   └── wear_leveling.c         # 雙槽/三槽輪替 Wear Leveling 實作
├── test/                       # 自動化測試套件
│   └── regression_efm8.py      # USB-to-I2C Bridge 端到端回歸測試腳本
├── Keil 8051 v9.60.0 - Debug/  # 編譯建置輸出 (HEX, OMF, MAP, Makefile)
└── README.md                   # 專案說明文件
```

---

## 🛠️ 建置與燒錄指南 (Build & Flashing)

### 1. 編譯建置 (Keil 8051 / Simplicity Studio)
專案使用 **Keil 8051 Toolchain v9.60.0 (C51 Compiler / LX51 Linker)**：
```bash
make -C "Keil 8051 v9.60.0 - Debug" all
```
* 編譯產物：`Keil 8051 v9.60.0 - Debug/OSFP_DAC.hex`

### 2. 實體燒錄 (Silicon Labs C2 介面)
透過 Silicon Labs USB Debug Adapter 使用 `FlashUtilCL.exe` 進行全清後燒錄：
```cmd
FlashUtilCL.exe DownloadUSB -ER "Keil 8051 v9.60.0 - Debug\OSFP_DAC.hex" "" 0 1
```

---

## 🧪 自動化回歸測試 (Automated Regression Test)

搭配 **AllBest USB-to-I2C/I3C Bridge (`VID=0x04D8, PID=0x003F`)** 連接實體模組治具執行：

```bash
python test/regression_efm8.py
```

### 測試覆蓋範圍：
* `[0]` **OSFP 800G Identity Check**：驗證 SFF-8024 Identifier (`0x19`)、MediaType (`0x03` CR8)、Checksum 等關鍵出廠欄位。
* `[1]` **Page Select R/W**：驗證 CMIS Lower/Upper 頁面切換。
* `[2]` **PCC Read**：讀取累計開機計數值。
* `[3]` **Supervisor PWD Override**：驗證管理者密碼解鎖與計數強制覆寫。
* `[4]` **Module PWD Write**：驗證模組密碼解鎖與 Vendor Name Flash 寫入。
* `[5]` **Erase-All Restore**：驗證抹除密碼清零計數並同步還原 RAM 出廠預設。
