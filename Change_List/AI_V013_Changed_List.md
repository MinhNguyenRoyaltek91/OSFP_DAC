# AI_V013_Changed_List

**版本**：V13  
**日期**：2026-09-04  
**產品**：1.6T OSFP DAC, OSFP Cable

## 本次變更摘要 (Gỡ ModSelL — một master / một slave)

1. **Không còn chân ModSelL**：
   - Sản phẩm chỉ có một host master tương ứng một module slave, nên không dùng chân chọn module (ModSelL) như QSFP.
   - I2C / SMBus slave luôn bật, luôn ACK địa chỉ `0xA0`.

2. **Firmware**：
   - Xóa hoàn toàn `FEATURE_I2C_GPIO_ENABLE` và `I2C_EN_PIN` khỏi `inc/OSFP_DAC_main.h` và `src/OSFP_DAC_main.c`. Main loop không còn nhánh disable SMBus theo GPIO.
   - `P0.6` trong `custom_efm8bb50f16g-a-qfn12.hwconf` và `src/InitDevice.c`: bỏ nhãn ModSelL, cấu hình NC (analog, skip crossbar). `EX1` vẫn disabled.

3. **Test**：
   - `test/regression_efm8.py` fixture GPIO đổi `0x05` → `0x07` (không kéo ModSelL thấp). I2C phải vẫn ACK.

4. **版本水印**：
   - `fw_ver[]` cập nhật thành `"ABCo.Ltd V13"`.
