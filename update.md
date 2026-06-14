# LỊCH SỬ CẬP NHẬT FIRMWARE XE DO LINE (ATmega32)

## Tổng Quan

Firmware điều khiển xe do line sử dụng vi điều khiển ATmega32 @ 16MHz, chuẩn C89/C90.
Module: 5 cảm biến hồng ngoại, động cơ L298N, OLED SSD1306 I2C, EEPROM nội.

---

## [v4.1] - Cập nhật Menu và biến điều chỉnh

```
Ngày:     12/06/2026
Người:    Kỹ sư lập trình nhúng
Trạng thái: ✅ Đã kiểm tra, sẵn sàng chạy thực tế
```

### I. THAY ĐỔI LỚN - CẤU TRÚC MENU VÀ BIẾN TOÀN CỤC

#### 1. CẤU TRÚC LẠI MAIN MENU (menu.c)
- **Mô tả**: Sắp xếp lại thứ tự menu chính từ 5 lên 6 mục, thêm mục THRESHOLD.
- **Menu cũ**:
  ```
  1. RUN ROBOT
  2. PID TUNING
  3. SPEED SET
  4. SENSORS
  5. OPTIONS
  ```
- **Menu mới**:
  ```
  1. RUN ROBOT
  2. PID TUNING       → Kp, Ki, Kd
  3. SPEED SET        → Max Speed, Base Speed, Turn Speed, Min PWM, Slow Down
  4. THRESHOLD        → On Line, Outer, Inner, Finish
  5. SENSORS          → Calibrate, View Values, View Readings
  6. OPTIONS          → Color, Mode, Finish, Turn Time, Lost Time, Save Config
  ```
- **Ý nghĩa**: Tách riêng ngưỡng cảm biến (THRESHOLD) khỏi OPTIONS để dễ điều chỉnh hơn. OPTIONS tập trung cho các tùy chọn vận hành. THRESHOLD cho các ngưỡng kỹ thuật.

#### 2. MỞ RỘNG SPEED SET LÊN 5 MỤC (menu.c, robot.h, app.c)
- **Mô tả**: Thêm 2 thông số mới vào menu Speed: Min PWM (dead zone) và Slow Down (corner slow).
- **Thông số cũ**: Max Speed, Base Speed, Turn Speed (3 mục)
- **Thông số mới**: Max Speed, Base Speed, Turn Speed, Min PWM, Slow Down (5 mục)
- **Ý nghĩa**: Cho phép điều chỉnh mức PWM tối thiểu cho motor (quan trọng khi đổi pin/động cơ) và mức giảm tốc khi vào cua (quan trọng với line gấp/thoải).

#### 3. THÊM MENU THRESHOLD (menu.c, sensor.c)
- **Mô tả**: Thêm sub-menu mới THRESHOLD với 4 ngưỡng có thể điều chỉnh.
- **Các ngưỡng**:
  - `On Line (180)` : Ngưỡng phát hiện có line hay không
  - `Outer (360)`   : Ngưỡng phát hiện ngã ba - cảm biến ngoài L2/R2
  - `Inner (300)`   : Ngưỡng phát hiện ngã ba - cảm biến trong L1/R1
  - `Finish (650)`  : Ngưỡng phát hiện vạch đích
- **Trước**: Các ngưỡng là hằng số `#define` cứng, phải sửa code và nạp lại firmware để thay đổi.
- **Sau**: Các ngưỡng là biến toàn cục (`g_line_threshold`, `g_junc_outer`, `g_junc_inner`, `g_finish_threshold`), điều chỉnh qua menu và lưu vào EEPROM.
- **Ý nghĩa**: Cực kỳ quan trọng khi chạy thực tế - mỗi môi trường (ánh sáng, độ tương phản line, loại cảm biến) cần ngưỡng khác nhau. Không cần nạp lại firmware.

#### 4. SẮP XẾP LẠI OPTIONS (menu.c)
- **Mô tả**: Sắp xếp lại thứ tự OPTIONS, thêm Turn Time.
- **Options cũ**: Color, Mode, Lost Time, Finish, Save Config
- **Options mới**: Color, Mode, Finish, Turn Time, Lost Time, Save Config
  ```
  > Color    :Dark        (chọn Dark/Light/Auto)
    Mode     :Straight    (chọn Straight/Left/Right)
    Finish   :ON          (bật/tắt phát hiện vạch đích)
    Turn Time:200ms       [MỚI] thời gian rẽ tại ngã ba
    Lost Time:100ms       (thời gian mò line khi mất line)
    Save Config           (lưu tất cả vào EEPROM)
  ```
- **Turn Time**: Là thời gian robot rẽ tại ngã ba, đơn vị 5ms. Giá trị 40 = 200ms. Quan trọng vì góc cua khác nhau cần thời gian rẽ khác nhau. Chuyển từ hằng số cứng `turn_ticks = 40` trong app.c sang biến `g_turn_ticks` điều chỉnh qua menu.
- **Ý nghĩa**: Tập trung Finish ON/OFF với Turn Time (cùng nhóm hành vi tại junction). Lost Time để gần cuối. Giao diện trực quan hơn.

### II. THAY ĐỔI BIẾN - TỪ HẰNG SỐ SANG BIẾN TOÀN CỤC

#### 5. THÊM BIẾN TOÀN CỤC MỚI (robot.h, app.c)

| Biến | Kiểu | Giá trị mặc định | Mô tả |
|------|:----:|:---------------:|-------|
| `g_dead_zone` | uint8_t | 40 | PWM tối thiểu motor |
| `g_corner_slow` | uint8_t | 55 | Giảm tốc khi vào cua |
| `g_turn_ticks` | uint8_t | 40 | Thời gian rẽ (x5ms) |
| `g_line_threshold` | uint16_t | 180 | Ngưỡng phát hiện line |
| `g_junc_outer` | uint16_t | 360 | Ngưỡng ngã ba ngoài |
| `g_junc_inner` | uint16_t | 300 | Ngưỡng ngã ba trong |
| `g_finish_threshold` | uint16_t | 650 | Ngưỡng vạch đích |

- **Trước**: Các giá trị này là `#define` hằng số cứng trong robot.h hoặc hằng số local trong .c
- **Sau**: Là biến toàn cục `extern` trong robot.h, khởi tạo trong app.c
- **Ý nghĩa**: Cho phép menu.c đọc/ghi trực tiếp, EEPROM lưu/đọc, thay đổi linh hoạt.

#### 6. EEPROM MỞ RỘNG (eeprom.c, robot.h)
- **Mô tả**: Mở rộng vùng EEPROM từ 0x00-0x26 lên 0x00-0x2E để lưu 7 thông số mới.
- **Layout mới**:
  ```
  0x27 : Dead zone (Min PWM)
  0x28 : Corner slow
  0x29 : Turn ticks
  0x2A : Line threshold
  0x2B : Junction outer
  0x2C : Junction inner
  0x2D : Finish threshold
  0x2E : Checksum XOR (mới)
  ```
- **Thêm**: Hàm `extra_write()` và `extra_read()` để đọc/ghi batch các thông số mới.
- **EE_CHECKSUM_OLD (0x26)**: Giữ lại vì nếu EEPROM cũ có checksum tại 0x26, verify sẽ thất bại → fallback về mặc định. Checksum mới tại 0x2E.
- **Ý nghĩa**: Tương thích ngược với EEPROM cũ. Nếu nạp firmware lên EEPROM chưa format, verify sẽ fail và dùng giá trị mặc định.

#### 7. MOTOR MAP DÙNG BIẾN g_dead_zone (motor.c)
- **Mô tả**: `motor_map()` đọc `g_dead_zone` thay vì hằng số `DEF_DEAD_ZONE`.
- **Trước**: `pwm = abs_val * (255 - DEF_DEAD_ZONE) / 255 + DEF_DEAD_ZONE`
- **Sau**: `pwm = abs_val * (255 - g_dead_zone) / 255 + g_dead_zone`
- **Ý nghĩa**: Dead zone có thể thay đổi trong lúc chạy mà không cần nạp lại firmware. Quan trọng vì motor trái/phải thường có dead zone khác nhau (do ma sát, dung sai cơ khí).

#### 8. SENSOR DÙNG BIẾN TOÀN CỤC (sensor.c)
- **Mô tả**: Các hàm sensor dùng biến toàn cục thay vì hằng số:
  - `Sensor_OnLine()`: dùng `g_line_threshold` thay `LINE_THRESHOLD`
  - `Sensor_DetectJunction()`: dùng `g_junc_outer`, `g_junc_inner`, `g_finish_threshold`
  - `Sensor_DetectFinishLine()`: dùng `g_finish_threshold` thay `FINISH_THRESHOLD`
- **Ý nghĩa**: Mọi ngưỡng phát hiện đều có thể điều chỉnh qua menu THRESHOLD.

#### 9. APP_RUN DÙNG BIẾN TOÀN CỤC (app.c)
- **Mô tả**: Thay hằng số cứng bằng biến:
  - `turn_ticks = 40` → `turn_ticks = g_turn_ticks`
  - `slow = abs_pos * CORNER_SLOW_MAX / 1000` → `slow = abs_pos * g_corner_slow / 1000`
  - `CLAMP(slow, 0, CORNER_SLOW_MAX)` → `CLAMP(slow, 0, (int16_t)g_corner_slow)`
  - `base < DEF_DEAD_ZONE + 20` → `base < g_dead_zone + 20`
- **Ý nghĩa**: Toàn bộ hành vi robot có thể tinh chỉnh qua menu, không cần nạp firmware.

### III. CÁC SỬA LỖI KHÁC

#### 10. TĂNG DEF_DEAD_ZONE (robot.h)
- **Từ**: `DEF_DEAD_ZONE 35`
- **Thành**: `DEF_DEAD_ZONE 40`
- **Lý do**: PWM tối thiểu để motor L298N khởi động thực tế là ~40. Giá trị 35 cũ khiến motor không quay được ở mức PWM thấp (dù đã bù dead zone), gây mất kiểm soát khi PID output nhỏ.

#### 11. CẢI TIẾN I2C NACK HANDLING (oled.c)
- **Vấn đề**: Khi slave NACK, code tiếp tục gọi I2C dẫn đến treo bus.
- **Giải pháp**: Thêm `g_i2c_nack` flag, kiểm tra NACK mọi bước, `i2c_recover()` giải phóng bus.
- **Ý nghĩa**: Robot không bị treo khi OLED tạm thời không phản hồi.

#### 12. CẢI TIẾN g_filter_ready TRONG Sensor_ResetState (sensor.c)
- **Vấn đề**: Reset bộ lọc khi vào RUN gây nhiễu PID 10-15ms đầu.
- **Giải pháp**: Bỏ `g_filter_ready = 0`, giữ nguyên bộ lọc đã ổn định.
- **Ý nghĩa**: PID nhận tín hiệu ổn định ngay từ chu kỳ đầu tiên.

---

## Kế Hoạch Cập Nhật Tương Lai

### [v4.2] - Dự kiến

#### 1. TỰ ĐỘNG PHÁT HIỆN NGÃ BA DÙNG 3 SENSOR GIỮA
- **Vấn đề**: Với line 30mm, sensor ngoài (L2/R2) cách tim line 42mm, tín hiệu yếu.
- **Giải pháp**: Dùng phối hợp 3 sensor giữa (L1, C, R1) để phát hiện ngã ba.

#### 2. ADC FREE-RUNNING MODE
- **Vấn đề**: ADC blocking, tốn ~1.3ms cho 5 sensor mỗi chu kỳ 5ms.
- **Giải pháp**: Dùng ADC auto-trigger + free-running mode, đọc không blocking.

#### 3. THÊM CẢNH BÁO KHI GIÁ TRỊ BẤT THƯỜNG
- **Vấn đề**: Nếu line threshold > finish threshold, finish không bao giờ kích hoạt.
- **Giải pháp**: Thêm kiểm tra chéo và cảnh báo trên OLED.