# TÀI LIỆU FIRMWARE XE DÒ LINE
## Vi điều khiển ATmega32 @ 16MHz - Chuẩn C89/C90

---

# MỤC LỤC

1. [TỔNG QUAN HỆ THỐNG](#1-tổng-quan-hệ-thống)
2. [YÊU CẦU PHẦN CỨNG](#2-yêu-cầu-phần-cứng)
3. [YÊU CẦU PHẦN MỀM](#3-yêu-cầu-phần-mềm)
4. [CẤU TRÚC THƯ MỤC & FILE](#4-cấu-trúc-thư-mục--file)
5. [GIẢI THÍCH CHI TIẾT TỪNG MODULE](#5-giải-thích-chi-tiết-từng-module)
   - [5.1. robot.h - Header tổng hợp](#51-roboth---header-tổng-hợp)
   - [5.2. main.c - Khởi tạo và vòng lặp chính](#52-mainc---khởi-tạo-và-vòng-lặp-chính)
   - [5.3. motor.c - Điều khiển động cơ L298N](#53-motorc---điều-khiển-động-cơ-l298n)
   - [5.4. sensor.c - Cảm biến dò line 5 mắt](#54-sensorc---cảm-biến-dò-line-5-mắt)
   - [5.5. pid.c - Bộ điều khiển PID](#55-pidc---bộ-điều-khiển-pid)
   - [5.6. oled.c - Driver OLED SSD1306 I2C](#56-oledc---driver-oled-ssd1306-i2c)
   - [5.7. eeprom.c - Bộ nhớ EEPROM](#57-eepromc---bộ-nhớ-eeprom)
   - [5.8. app.c - Logic ứng dụng](#58-appc---logic-ứng-dụng)
   - [5.9. menu.c - Giao diện người dùng (FSM)](#59-menuc---giao-diện-người-dùng-fsm)
6. [GIAO DIỆN HIỂN THỊ OLED](#6-giao-diện-hiển-thị-oled)
7. [THAM SỐ CẤU HÌNH & HẰNG SỐ](#7-tham-số-cấu-hình--hằng-số)
8. [LƯU ĐỒ HOẠT ĐỘNG](#8-lưu-đồ-hoạt-động)
9. [HƯỚNG DẪN SỬ DỤNG](#9-hướng-dẫn-sử-dụng)

---

# 1. TỔNG QUAN HỆ THỐNG

## 1.1. Giới thiệu

Firmware xe dò line sử dụng vi điều khiển **ATmega32 @ 16MHz**, điều khiển 2 động cơ DC qua module **L298N**, đọc line bằng **5 cảm biến hồng ngoại** ADC, hiển thị qua **OLED SSD1306** (I2C 400kHz), và lưu cấu hình vào **EEPROM** nội 1KB.

## 1.2. Sơ đồ khối tổng thể

```
                         ┌──────────────────────────────────┐
                         │           ATmega32               │
                         │          @ 16 MHz                │
[5x Sensor IR] ──ADC──►  │  PA0-PA4 (ADC0-ADC4)            │
(Phản xạ hồng ngoại)    │                                  │
                         │  PB0-PB1 ──────► L298N IN1/IN2    │──► Motor Trái (DC)
                         │  PB3 (OC0) ────► L298N ENA (PWM) │
                         │  PD4, PD6 ─────► L298N IN3/IN4    │──► Motor Phải (DC)
                         │  PD5 (OC1A) ───► L298N ENB (PWM) │
                         │                                  │
[OLED SSD1306] ──I2C──►  │  PC0 (SCL), PC1 (SDA)           │
                         │                                  │
[4 Nút nhấn] ──────GPIO► │  PB4 (DOWN), PB5 (UP)           │
                         │  PB6 (SELECT), PB7 (BACK)        │
                         │                                  │
[2 LED] ────────────GPIO► │  PD2 (Power), PD3 (Status)      │
                         │                                  │
[EEPROM] ──────────NỘI──►│  1KB EEPROM nội (lưu cấu hình)  │
                         └──────────────────────────────────┘
```

## 1.3. Đặc điểm nổi bật

- **Điều khiển PID**: Bộ PID với hệ số lưu dạng x100 (số nguyên), tránh dùng float
- **5 cảm biến**: Bố trí [L2][L1][C][R1][R2] phát hiện line chính xác
- **Phát hiện ngã ba**: Phân biệt rẽ trái, rẽ phải, ngã tư
- **Phát hiện vạch đích**: Debounce 3 lần, chống nhiễu
- **Xử lý mất line**: Nhớ vị trí cuối, quay tìm line, timeout
- **Giao diện FSM 5 trạng thái**: Menu phân cấp đầy đủ
- **Calibrate tự động**: Quay 2 chiều ghi min/max sensor
- **Tự động phát hiện màu line**: Dark / Light / Auto
- **Lưu cấu hình EEPROM**: Có magic byte + checksum XOR
- **Chế độ mô phỏng Proteus**: CALIB_PROTEUS = 1 dùng giá trị cố định

---

# 2. YÊU CẦU PHẦN CỨNG

## 2.1. Danh sách linh kiện

| STT | Linh kiện | Số lượng | Ghi chú |
|-----|-----------|----------|---------|
| 1 | Vi điều khiển ATmega32 | 1 | TQFP-44 hoặc DIP-40 |
| 2 | Thạch anh 16MHz | 1 | Kèm 2 tụ 22pF |
| 3 | Module L298N | 1 | Cầu H điều khiển 2 động cơ DC |
| 4 | Động cơ DC giảm tốc 1:48 | 2 | Điện áp 3-9V, khuyên dùng 6V |
| 5 | Bánh xe (đường kính ~65mm) | 2 | Chu vi ~204mm |
| 6 | Cảm biến hồng ngoại TCRT5000 (hoặc tương đương) | 5 | Dạng module hoặc rời |
| 7 | OLED SSD1306 128x64 I2C | 1 | Địa chỉ 0x3C (7-bit) |
| 8 | Nút nhấn (tactile switch 4 chân) | 4 | UP, DOWN, SELECT, BACK |
| 9 | LED (thường 3mm-5mm) | 2 | Power (xanh), Status (đỏ) |
| 10 | Điện trở hạn dòng LED 220-470Ω | 2 | Mỗi LED 1 điện trở |
| 11 | Tụ điện 100µF (lọc nguồn) | 2 | Một cho nguồn motor, một cho ATmega32 |
| 12 | Tụ điện 100nF (decoupling) | Vài cái | Gần mỗi IC |
| 13 | Nguồn pin / adapter | 1 | 7.4V-12V cho L298N, 5V cho ATmega32 |

## 2.2. Sơ đồ chân kết nối chi tiết

### PORT A - ADC (Cảm biến hồng ngoại)

| Chân ATmega32 | Chức năng | Vị trí sensor | Khoảng cách từ tâm | Ghi chú |
|---------------|-----------|---------------|-------------------|---------|
| PA0 (ADC0) | Sensor L2 | Ngoài cùng trái | 84mm (gốc 0mm) | Định danh SENSOR_L2 = 0 |
| PA1 (ADC1) | Sensor L1 | Trong trái | 62mm | Định danh SENSOR_L1 = 1 |
| PA2 (ADC2) | Sensor C | Trung tâm | 42mm | Định danh SENSOR_C = 2 |
| PA3 (ADC3) | Sensor R1 | Trong phải | 22mm | Định danh SENSOR_R1 = 3 |
| PA4 (ADC4) | Sensor R2 | Ngoài cùng phải | 0mm | Định danh SENSOR_R2 = 4 |

> **Khoảng cách thực tế giữa các cảm biến:**
> - C đến L1/R1: 20mm
> - L1 đến L2 / R1 đến R2: 22mm
> - Tổng chiều rộng mảng sensor: 84mm
> - Độ rộng line thường dùng: 30mm

### PORT B - Motor trái + Nút nhấn + PWM

| Chân ATmega32 | Chức năng | Ghi chú |
|---------------|-----------|---------|
| PB0 | Motor Left IN1 | Điều khiển hướng motor trái |
| PB1 | Motor Left IN2 | Điều khiển hướng motor trái |
| PB3 (OC0) | Motor Left PWM | PWM Timer0, tần số ~7.8kHz |
| PB4 | BTN_DOWN | Nút DOWN, pull-up nội, nhấn = 0 (LOW) |
| PB5 | BTN_UP | Nút UP, pull-up nội, nhấn = 0 (LOW) |
| PB6 | BTN_SEL | Nút SELECT, pull-up nội, nhấn = 0 (LOW) |
| PB7 | BTN_BACK | Nút BACK, pull-up nội, nhấn = 0 (LOW) |

### PORT C - OLED I2C

| Chân ATmega32 | Chức năng | Ghi chú |
|---------------|-----------|---------|
| PC0 | SCL | I2C Clock, 400kHz |
| PC1 | SDA | I2C Data |

### PORT D - Motor phải + LED

| Chân ATmega32 | Chức năng | Ghi chú |
|---------------|-----------|---------|
| PD2 | LED Power | Báo nguồn, bật khi khởi động |
| PD3 | LED Status | Báo trạng thái hoạt động |
| PD4 | Motor Right IN3 | Điều khiển hướng motor phải |
| PD5 (OC1A) | Motor Right PWM | PWM Timer1, tần số ~7.8kHz |
| PD6 | Motor Right IN4 | Điều khiển hướng motor phải |

## 2.3. Module L298N

L298N là cầu H kép điều khiển 2 động cơ DC.

**Bảng trạng thái điều khiển (1 kênh motor):**

| IN1 (IN3) | IN2 (IN4) | PWM (ENA/ENB) | Kết quả motor |
|-----------|-----------|---------------|---------------|
| 0 | 0 | X | **Freewheel** (trôi tự do) |
| 1 | 0 | PWM | **Tiến** với tốc độ PWM |
| 0 | 1 | PWM | **Lùi** với tốc độ PWM |
| 1 | 1 | X | **Brake** (phanh) - KHÔNG dùng |

> **Lưu ý:** Code sử dụng chế độ freewheel (IN1=IN2=0) khi dừng, KHÔNG dùng chế độ brake.

## 2.4. Động cơ DC giảm tốc

| Thông số | Giá trị |
|----------|---------|
| Loại | Động cơ DC vàng (golden motor) |
| Điện áp hoạt động | 3V - 9V (Khuyên dùng 6V-8V) |
| Tỷ số truyền | 1:48 |
| Tốc độ @3V (không tải) | 90 - 120 vòng/phút |
| Tốc độ @6V-8V (không tải) | 120 - 200 vòng/phút |
| Dòng không tải | ~70mA |
| Dòng tối đa (stall) | ~250mA @ 3V |
| Đường kính bánh xe | ~65mm |
| Chu vi bánh xe | π × 65mm ≈ 204mm |
| Tốc độ tịnh tiến @6V | ≈ 0.4 - 0.7 m/s (tùy tải) |

## 2.5. Pin / Nguồn

- **Nguồn cho L298N (motor):** 6V - 12V (pin Li-Po 2S 7.4V hoặc adapter)
- **Nguồn cho ATmega32:** 5V (lấy từ L298N 5V out hoặc nguồn riêng với 7805)
- **Dòng tổng:** ~100mA (ATmega32 + OLED) + dòng motor (70-250mA mỗi motor)

---

# 3. YÊU CẦU PHẦN MỀM

## 3.1. Công cụ phát triển

| Công cụ | Mô tả |
|---------|-------|
| **Trình biên dịch** | AVR-GCC (avr-gcc) với chuẩn C89/C90 (flag `-std=c89`) |
| **AVR Libc** | Thư viện C chuẩn cho AVR (`<avr/io.h>`, `<avr/interrupt.h>`, `<avr/eeprom.h>`, `<avr/pgmspace.h>`) |
| **Trình nạp** | AVRDUDE (nạp qua USBasp, AVR ISP mkII, Arduino-as-ISP, ...) |
| **IDE khuyến nghị** | Atmel Studio 7, VS Code + PlatformIO, hoặc Eclipse + AVR Plugin |
| **Mô phỏng** | Proteus 8 Professional (hỗ trợ mô phỏng ATmega32) |

## 3.2. Cấu hình AVR-GCC

```
MCU = atmega32
F_CPU = 16000000UL
CFLAGS = -std=c89 -Os -Wall -Wextra -mmcu=$(MCU) -DF_CPU=$(F_CPU)
LDFLAGS = -mmcu=$(MCU) -Wl,-u,vfprintf -lprintf_min
```

## 3.3. Cấu hình Fuse bit ATmega32

| Fuse | Byte giá trị | Ý nghĩa |
|------|------------|---------|
| HIGH | 0x81 (mặc định) | JTAGEN=1 (tắt JTAG), SPIEN=0 (cho phép SPI) |
| LOW | 0xBF | CKSEL=1111 (thạch anh), SUT=11 (thời gian khởi động tối đa), CKDIV8=1 (chia 8, nhưng code không dùng) |
| EXTENDED | 0xFF | BODLEVEL không dùng |

> **Ghi chú:** Fuse CKDIV8 có thể gây nhầm lẫn. Nếu CKDIV8=1, xung thực tế là 16MHz/8=2MHz. **Cần đảm bảo CKDIV8=0** (không chia) để Timer/PWM/ADC hoạt động đúng tần số. Nếu dùng lệnh AVRDUDE:
> ```
> avrdude -c usbasp -p m32 -U lfuse:w:0xFF:m  (không chia)
> avrdude -c usbasp -p m32 -U lfuse:w:0xBF:m  (chia 8 - mặc định)
> ```

## 3.4. Cấu hình Makefile (tham khảo)

```makefile
MCU     = atmega32
F_CPU   = 16000000UL
CC      = avr-gcc
CFLAGS  = -std=c89 -Os -Wall -Wextra -mmcu=$(MCU) -DF_CPU=$(F_CPU)
LDFLAGS = -mmcu=$(MCU)

SRCS = main.c motor.c sensor.c pid.c oled.c eeprom.c app.c menu.c
OBJS = $(SRCS:.c=.o)
TARGET = robot

$(TARGET).hex: $(TARGET).elf
	avr-objcopy -O ihex $(TARGET).elf $(TARGET).hex

$(TARGET).elf: $(OBJS)
	$(CC) $(LDFLAGS) -o $(TARGET).elf $(OBJS)

%.o: %.c robot.h
	$(CC) $(CFLAGS) -c $<

flash: $(TARGET).hex
	avrdude -c usbasp -p m32 -U flash:w:$(TARGET).hex:i

clean:
	rm -f $(OBJS) $(TARGET).elf $(TARGET).hex
```

## 3.5. Chế độ mô phỏng Proteus (CALIB_PROTEUS)

Trong `robot.h`:

```c
#define CALIB_PROTEUS   0   // = 0: dùng EEPROM thực tế
                            // = 1: dùng giá trị calibrate cố định cho Proteus
```

Khi `CALIB_PROTEUS = 1`:
- `App_EepromLoad()` dùng giá trị cố định (PROTO_SMIN_x = 20, PROTO_SMAX_x = 870)
- Bỏ qua đọc EEPROM
- Dùng cho mô phỏng Proteus, không cần calibrate thực tế

---

# 4. CẤU TRÚC THƯ MỤC & FILE

## 4.1. Danh sách file

| File | Kích thước (dòng) | Chức năng chính |
|------|-------------------|-----------------|
| `robot.h` | 315 | Header tổng hợp: định nghĩa chân, hằng số, khai báo hàm |
| `main.c` | 36 | Hàm main(): khởi tạo phần cứng, vòng lặp menu |
| `motor.c` | 153 | Điều khiển L298N: PWM Timer0+Timer1, slew rate |
| `sensor.c` | 393 | Đọc ADC 5 kênh, tính vị trí line, phát hiện ngã ba/vạch đích |
| `pid.c` | 78 | Bộ điều khiển PID: tính P+I+D, integral clamp, anti-windup |
| `oled.c` | 240 | Driver SSD1306: I2C 400kHz, font 5x7, thanh bar |
| `eeprom.c` | 130 | EEPROM: magic byte, XOR checksum, save/load config |
| `app.c` | 719 | Logic ứng dụng: calibrate, view sensor, run robot |
| `menu.c` | 342 | Giao diện FSM 5 trạng thái, xử lý nút bấm |
| `DOCUMENTATION.md` | THIS | Tài liệu kỹ thuật |

## 4.2. Quan hệ giữa các file

```
main.c
  ├── robot.h (header chính)
  │     ├── <avr/io.h>
  │     ├── <stdint.h>
  │     │
  │     ├── motor.c → motor.h (trong robot.h)
  │     ├── sensor.c → sensor.h
  │     ├── pid.c → pid.h
  │     ├── oled.c → oled.h
  │     ├── eeprom.c → eeprom.h
  │     ├── app.c → app.h (khai báo biến toàn cục + hàm)
  │     └── menu.c → menu.h
  │
  └── <avr/interrupt.h> (chỉ main.c dùng sei())
```

---

# 5. GIẢI THÍCH CHI TIẾT TỪNG MODULE

---

## 5.1. robot.h - Header tổng hợp

**File:** `robot.h` (315 dòng)

### Vai trò
- Định nghĩa toàn bộ hằng số, macro, kiểu dữ liệu
- Khai báo tất cả hàm cho các module
- Định nghĩa chân GPIO cho phần cứng
- Định nghĩa layout EEPROM

### Các nhóm định nghĩa chính

#### (A) Định nghĩa chân động cơ (Motor pins)

| Macro | Giá trị | Mục đích |
|-------|---------|----------|
| `MOTOR_LEFT_DDR` | DDRB | Thanh ghi DDR cho motor trái |
| `MOTOR_LEFT_PORT` | PORTB | Thanh ghi PORT cho motor trái |
| `MOTOR_LEFT_IN1` | PB0 | Chân IN1 L298N (motor trái) |
| `MOTOR_LEFT_IN2` | PB1 | Chân IN2 L298N (motor trái) |
| `MOTOR_LEFT_PWM` | PB3 | Chân OC0 (Timer0 PWM) motor trái |
| `MOTOR_RIGHT_DDR` | DDRD | Thanh ghi DDR cho motor phải |
| `MOTOR_RIGHT_PORT` | PORTD | Thanh ghi PORT cho motor phải |
| `MOTOR_RIGHT_IN3` | PD4 | Chân IN3 L298N (motor phải) |
| `MOTOR_RIGHT_IN4` | PD6 | Chân IN4 L298N (motor phải) |
| `MOTOR_RIGHT_PWM` | PD5 | Chân OC1A (Timer1 PWM) motor phải |

#### (B) Định danh cảm biến (Sensor indices)

| Macro | Giá trị | Vị trí |
|-------|---------|--------|
| `SENSOR_COUNT` | 5 | Số lượng cảm biến |
| `SENSOR_L2` | 0 | Ngoài cùng trái |
| `SENSOR_L1` | 1 | Trong trái |
| `SENSOR_C` | 2 | Trung tâm |
| `SENSOR_R1` | 3 | Trong phải |
| `SENSOR_R2` | 4 | Ngoài cùng phải |

#### (C) Định nghĩa nút nhấn (Button pins)

| Macro | Giá trị | Ghi chú |
|-------|---------|---------|
| `BTN_DDR` | DDRB | DDR cho nút nhấn |
| `BTN_PORT` | PORTB | PORT cho pull-up |
| `BTN_PIN` | PINB | PIN để đọc trạng thái |
| `BTN_UP` | PB5 | Nút UP |
| `BTN_DOWN` | PB4 | Nút DOWN |
| `BTN_SEL` | PB6 | Nút SELECT |
| `BTN_BACK` | PB7 | Nút BACK |
| `KEY_NONE` | 0 | Không có nút nào |
| `KEY_UP` | 1 | Mã nút UP |
| `KEY_DOWN` | 2 | Mã nút DOWN |
| `KEY_SEL` | 3 | Mã nút SELECT |
| `KEY_BACK` | 4 | Mã nút BACK |

#### (D) Định nghĩa LED

| Macro | Giá trị | Chức năng |
|-------|---------|-----------|
| `LED_DDR` | DDRD | Thanh ghi DDR |
| `LED_PORT` | PORTD | Thanh ghi PORT |
| `LED_POWER` | PD2 | LED nguồn |
| `LED_STATUS` | PD3 | LED trạng thái |
| `LED_POWER_ON()` | PORTD |= (1<<2) | Bật LED nguồn |
| `LED_POWER_OFF()` | PORTD &= ~(1<<2) | Tắt LED nguồn |
| `LED_STATUS_ON()` | PORTD |= (1<<3) | Bật LED trạng thái |
| `LED_STATUS_OFF()` | PORTD &= ~(1<<3) | Tắt LED trạng thái |
| `LED_STATUS_TOGGLE()` | PORTD ^= (1<<3) | Đảo LED trạng thái |

#### (E) Hằng số màu line và chế độ rẽ

```c
#define COLOR_DARK   0   // Line tối (đen) trên nền sáng (trắng)
#define COLOR_LIGHT  1   // Line sáng (trắng) trên nền tối (đen)
#define COLOR_AUTO   2   // Tự động phát hiện dựa trên calibrate

#define MODE_STRAIGHT  0  // Chạy thẳng, bỏ qua ngã ba
#define MODE_LEFT      1  // Rẽ trái ở ngã ba
#define MODE_RIGHT     2  // Rẽ phải ở ngã ba
```

#### (F) Hằng số mặc định (Default values)

| Macro | Giá trị | Giá trị thực | Ý nghĩa |
|-------|---------|-------------|---------|
| `DEF_KP` | 45U | Kp = 0.45 | Hệ số tỷ lệ PID |
| `DEF_KI` | 0U | Ki = 0.0 | Hệ số tích phân PID (tắt) |
| `DEF_KD` | 120U | Kd = 1.20 | Hệ số vi phân PID |
| `DEF_SPD_MAX` | 190U | 190/255 | PWM tối đa cho motor |
| `DEF_SPD_BASE` | 125U | 125/255 | PWM nền khi chạy RUN |
| `DEF_SPD_TURN` | 95U | 95/255 | PWM khi rẽ/quay tìm line |
| `DEF_LOST_TIME` | 20U | 20 × 5ms = 100ms | Thời gian timeout mất line |
| `DEF_DEAD_ZONE` | 42U | 42/255 | PWM tối thiểu để motor khởi động |
| `DEF_COLOR_MODE` | COLOR_DARK | 0 | Mặc định dò line đen |

#### (G) Hằng số thời gian thực (Real-time scheduling)

| Macro | Giá trị | Ý nghĩa |
|-------|---------|---------|
| `CONTROL_PERIOD_MS` | 5U | Chu kỳ vòng lặp điều khiển PID (5ms) |
| `OLED_RUN_PERIOD_MS` | 100U | Chu kỳ cập nhật OLED (100ms) |
| `LED_RUN_PERIOD_MS` | 100U | Chu kỳ nhấp nháy LED (100ms) |
| `MOTOR_SLEW_STEP` | 8 | Tốc độ thay đổi PWM khi cùng hướng |
| `MOTOR_REV_SLEW_STEP` | 5 | Tốc độ thay đổi PWM khi đảo chiều |
| `PID_D_FILTER_SHIFT` | 2 | Bộ lọc D-term (chia 4) |
| `SENSOR_LPF_SHIFT` | 2 | Bộ lọc sensor (chia 4) |
| `CORNER_SLOW_ERR` | 360 | Ngưỡng position để giảm tốc ở góc cua |
| `CORNER_SLOW_MAX` | 55 | Mức giảm tốc tối đa ở góc cua |
| `SCAN_TEST_PWM_MAX` | 80 | PWM tối đa ở chế độ SCAN |

#### (H) Cấu trúc PID (typedef)

```c
typedef struct {
    uint32_t kp_x100;      // Kp × 100 (VD: Kp=0.45 → kp_x100=45)
    uint32_t ki_x100;      // Ki × 100
    uint32_t kd_x100;      // Kd × 100
    int16_t  last_error;   // Sai số lần trước (cho D-term)
    int16_t  d_filt;       // D-term đã lọc
    int32_t  integral;     // Tích phân (sum of errors)
    int16_t  out_min;      // Giới hạn output dưới
    int16_t  out_max;      // Giới hạn output trên
    uint8_t  initialized;  // Cờ khởi tạo lần tính đầu
} PID_t;
```

#### (I) Định danh ngã ba (Junction types)

```c
#define JUNCTION_NONE   0  // Không có ngã ba
#define JUNCTION_LEFT   1  // Ngã ba rẽ trái
#define JUNCTION_RIGHT  2  // Ngã ba rẽ phải
#define JUNCTION_CROSS  3  // Ngã tư
```

#### (J) Layout địa chỉ EEPROM

```
Địa chỉ:    Nội dung:             Kích thước:
0x00        Magic byte (0xAB)     1 byte
0x01        Reserved (0x00)       1 byte
0x02-0x03   Kp × 100              2 byte (uint16)
0x04-0x05   Ki × 100              2 byte (uint16)
0x06-0x07   Kd × 100              2 byte (uint16)
0x08-0x09   Speed max             2 byte (uint16)
0x0A-0x0B   Speed base            2 byte (uint16)
0x0C-0x0D   Speed turn            2 byte (uint16)
0x0E        Color mode            1 byte
0x0F        Line mode             1 byte
0x10        Lost time (×5ms)      1 byte
0x11        Finish detect enable  1 byte
0x12-0x1B   Cal min[5]           10 byte (5 × uint16)
0x1C-0x25   Cal max[5]           10 byte (5 × uint16)
0x26        XOR checksum          1 byte
                                -----------
           Tổng:                 39 byte
```

#### (K) Biến toàn cục (extern)

Khai báo extern để dùng chung giữa `app.c` và `menu.c`:

```c
extern uint32_t g_kp, g_ki, g_kd;                    // Hệ số PID (×100)
extern uint16_t g_spd_max, g_spd_base, g_spd_turn;    // Tốc độ
extern uint8_t  g_color_mode, g_dark_line, g_line_mode; // Cấu hình
extern uint8_t  g_lost_time_x5ms, g_finish_detect;     // Tùy chọn
extern uint16_t g_smin[SENSOR_COUNT];                  // Cal min
extern uint16_t g_smax[SENSOR_COUNT];                  // Cal max
```

#### (L) Hàm tiện ích chuyển đổi số

```c
void u16_to_str(uint16_t n, char *buf, uint8_t pad);
// Chuyển uint16 → chuỗi, padding space bên phải
// VD: u16_to_str(42, buf, 4) → "42  "

void f_to_str(uint32_t nx100, char *buf);
// Chuyển số ×100 → chuỗi thập phân
// VD: f_to_str(45, buf) → "0.45   " (7 ký tự + null)
```

---

## 5.2. main.c - Khởi tạo và vòng lặp chính

**File:** `main.c` (36 dòng)

### Hàm `main(void)`

#### Chức năng
Điểm vào chương trình, khởi tạo toàn bộ phần cứng và phần mềm, sau đó vào vòng lặp menu vô hạn.

#### Thứ tự khởi tạo

```c
int main(void) {
    // Bước 1: Khởi tạo LED
    LED_DDR  |= (1 << LED_POWER) | (1 << LED_STATUS);
    LED_POWER_ON();
    LED_STATUS_OFF();

    // Bước 2: Khởi tạo SysTick (Timer2, 1ms)
    SysTick_Init();
    sei();  // Cho phép ngắt toàn cục

    // Bước 3: Khởi tạo ngoại vi
    OLED_Init();     // I2C + SSD1306
    Motor_Init();    // Timer0 + Timer1 PWM
    Sensor_Init();   // ADC + dummy read

    // Bước 4: Nút nhấn (INPUT + pull-up)
    BTN_DDR  &= ~((1 << BTN_UP) | (1 << BTN_DOWN)
                | (1 << BTN_SEL) | (1 << BTN_BACK));
    BTN_PORT |=  ((1 << BTN_UP) | (1 << BTN_DOWN)
                | (1 << BTN_SEL) | (1 << BTN_BACK));

    // Bước 5: Load cấu hình EEPROM (nếu có)
    App_EepromLoad();

    // Bước 6: Khởi tạo FSM menu
    Menu_Init();

    // Bước 7: Vòng lặp chính
    while (1) {
        Menu_Loop();
    }
}
```

#### Chi tiết từng bước

| Bước | Mô tả | Hàm gọi |
|------|-------|---------|
| 1 | Cấu hình PD2, PD3 là OUTPUT. Bật LED nguồn, tắt LED status | Trực tiếp |
| 2 | Cấu hình Timer2 CTC 1ms, bật ngắt toàn cục | `SysTick_Init()`, `sei()` |
| 3a | Khởi tạo I2C 400kHz và SSD1306 (27 lệnh init) | `OLED_Init()` |
| 3b | Cấu hình Timer0+Timer1 Fast PWM 8-bit ~7.8kHz | `Motor_Init()` |
| 3c | Cấu hình ADC prescaler 64 (~250kHz), dummy read | `Sensor_Init()` |
| 4 | PB4-PB7 là INPUT, bật pull-up nội | Trực tiếp |
| 5 | Load cấu hình từ EEPROM (hoặc dùng mặc định) | `App_EepromLoad()` |
| 6 | Reset FSM về trạng thái MAIN | `Menu_Init()` |
| 7 | Lặp vô hạn xử lý menu | `Menu_Loop()` |

#### Lưu ý
- Không dùng Watchdog Timer
- Tất cả vòng lặp `while(1)` trong chương trình đều có điều kiện thoát qua nút BACK
- Sử dụng `sei()` sau `SysTick_Init()` để cho phép ngắt Timer2

### Hàm `SysTick_Init(void)`

```c
void SysTick_Init(void) {
    TCCR2 = (1 << WGM21) | (1 << CS22);   // CTC mode, prescaler 64
    OCR2 = 249;                             // 16MHz/64/(249+1) = 1ms
    TIMSK |= (1 << OCIE2);                  // Bật ngắt compare match
}
```

**Công thức tính OCR2:**
```
f_tick = F_CPU / (prescaler × (OCR2 + 1))
16MHz / (64 × (249 + 1)) = 1ms
```

### ISR Timer2 (định nghĩa trong app.c)

```c
ISR(TIMER2_COMP_vect) {
    g_ms_ticks++;  // Biến volatile uint32_t
}
```

---

## 5.3. motor.c - Điều khiển động cơ L298N

**File:** `motor.c` (153 dòng)

### Nguyên lý hoạt động

Module sử dụng 2 timer PWM:
- **Timer0 (8-bit):** OC0/PB3 → Motor trái
- **Timer1 (16-bit nhưng dùng 8-bit mode):** OC1A/PD5 → Motor phải

**Tần số PWM:**
```
f_PWM = F_CPU / (prescaler × 256)
16MHz / (8 × 256) ≈ 7.8kHz
```

### Biến static nội bộ

```c
static int16_t g_left_target;   // Tốc độ đích motor trái (-255..255)
static int16_t g_right_target;  // Tốc độ đích motor phải (-255..255)
static int16_t g_left_actual;   // Tốc độ thực tế motor trái (sau slew)
static int16_t g_right_actual;  // Tốc độ thực tế motor phải (sau slew)
```

### Chi tiết từng hàm

---

#### `void Motor_Init(void)`

**Chức năng:** Khởi tạo Timer0 và Timer1 cho PWM, cấu hình chân điều khiển.

**Cấu hình Timer0 (Motor trái):**

```c
TCCR0 = (1 << WGM00) | (1 << WGM01)   // Fast PWM 8-bit (Mode 3)
      | (1 << COM01)                   // Non-inverting: OC0 = HIGH khi BOTTOM, LOW khi match
      | (1 << CS01);                   // Prescaler = 8
OCR0 = 0;                              // Duty cycle = 0% (dừng)
```

**Cấu hình Timer1 (Motor phải):**

```c
TCCR1A = (1 << WGM10) | (1 << COM1A1);              // Fast PWM 8-bit (WGM=0101), non-inverting
TCCR1B = (1 << WGM12) | (1 << CS11);                // Prescaler = 8
OCR1A  = 0;                                          // Duty cycle = 0%
```

---

#### `static int16_t motor_map(int16_t speed)`

**Chức năng:** Ánh xạ tốc độ đầu vào (-255..255) sang PWM thực tế có bù dead zone.

**Input:** `speed` - Giá trị tốc độ -255 đến +255

**Output:** Giá trị PWM đã bù dead zone, cùng dấu với input

**Giải thuật:**
```
abs_val = |speed|
pwm = DEF_DEAD_ZONE + (255 - DEF_DEAD_ZONE) × abs_val / 255
```

Với `DEF_DEAD_ZONE = 42`:
- speed = 0   → pwm = 0
- speed = 1   → pwm ≈ 42 (dead zone)
- speed = 128 → pwm ≈ 149 (tuyến tính)
- speed = 255 → pwm = 255

**Mục đích:** Bù vùng chết của động cơ DC (dưới ~40/255 PWM thì motor không quay).

---

#### `static int16_t motor_slew(int16_t actual, int16_t target)`

**Chức năng:** Giới hạn tốc độ thay đổi PWM (slew rate) để tránh giật.

**Input:**
- `actual` - Tốc độ thực tế hiện tại
- `target` - Tốc độ đích

**Output:** Tốc độ mới sau khi áp dụng slew

**Giải thuật:**
```
diff = target - actual
Nếu actual và target khác dấu (đảo chiều):
    step = MOTOR_REV_SLEW_STEP (= 5)
Ngược lại:
    step = MOTOR_SLEW_STEP (= 8)

Nếu diff > step:  actual += step
Nếu diff < -step: actual -= step
Ngược lại:        actual = target
```

**Mục đích:** Tránh thay đổi tốc độ đột ngột gây giật robot, đặc biệt khi đảo chiều.

---

#### `static void motor_apply_left(int16_t speed)`

**Chức năng:** Áp dụng tốc độ lên motor trái (gọi PWM + IN1/IN2).

**Input:** `speed` -255..+255

**Logic:**
```
speed = motor_map(CLAMP(speed, -255, 255))

Nếu speed > 0 (tiến):
    IN1=1, IN2=0
    OCR0 = speed (PWM)
Nếu speed < 0 (lùi):
    IN1=0, IN2=1
    OCR0 = -speed (PWM)
Nếu speed == 0 (dừng):
    IN1=0, IN2=0 (freewheel)
    OCR0 = 0
```

---

#### `static void motor_apply_right(int16_t speed)`

**Chức năng:** Áp dụng tốc độ lên motor phải. Tương tự `motor_apply_left()`.

---

#### `void Motor_Left(int16_t speed)`

**Chức năng:** Đặt tốc độ đích cho motor trái.

**Input:** `speed` -255..+255 (tự động clamp)

**Ghi chú:** Chỉ đặt target, chưa áp dụng ngay. `Motor_Update()` mới thực sự áp dụng.

---

#### `void Motor_Right(int16_t speed)`

**Chức năng:** Đặt tốc độ đích cho motor phải.

---

#### `void Motor_Stop(void)`

**Chức năng:** Dừng cả 2 motor.

```c
void Motor_Stop(void) {
    g_left_target = 0;
    g_right_target = 0;
    g_left_actual = 0;
    g_right_actual = 0;
    motor_apply_left(0);   // Freewheel
    motor_apply_right(0);  // Freewheel
}
```

**Lưu ý:** Dùng chế độ freewheel (IN1=IN2=0), KHÔNG dùng brake.

---

#### `void Motor_Update(void)`

**Chức năng:** Cập nhật tốc độ thực tế với slew rate, áp dụng lên motor.

**Cách gọi:** Gọi trong vòng lặp chính (mỗi 5ms).

```c
void Motor_Update(void) {
    g_left_actual = motor_slew(g_left_actual, g_left_target);
    g_right_actual = motor_slew(g_right_actual, g_right_target);
    motor_apply_left(g_left_actual);
    motor_apply_right(g_right_actual);
}
```

---

#### `void Motor_ResetSlew(void)`

**Chức năng:** Reset slew về 0 (dừng khẩn cấp).

---

## 5.4. sensor.c - Cảm biến dò line 5 mắt

**File:** `sensor.c` (393 dòng)

### Nguyên lý hoạt động

5 cảm biến hồng ngoại bố trí dọc theo line, đọc giá trị analog qua ADC 10-bit (0-1023).

**Quy trình xử lý:**
1. **ADC Raw** (0-1023) → Lọc LPF (bậc 2)
2. **Calibrated** (0-1000) → Chuẩn hóa dùng min/max
3. **Sensor Value** → Đảo chiều nếu line tối
4. **Position** → Tính trọng tâm line (-2000..+2000)
5. **Junction/Finish Detection** → Phát hiện ngã ba/vạch đích

### Hằng số ngưỡng

| Hằng số | Giá trị | Ý nghĩa |
|---------|---------|---------|
| `LINE_THRESHOLD` | 180 | Ngưỡng phát hiện có line (thang 0-1000) |
| `FINISH_THRESHOLD` | 650 | Ngưỡng phát hiện vạch đích |
| `JUNC_OUTER` | 360 | Ngưỡng sensor ngoài (L2/R2) cho ngã ba |
| `JUNC_INNER` | 300 | Ngưỡng sensor trong (L1/R1) cho ngã ba |
| `FINISH_DEBOUNCE` | 3 | Số lần xác nhận vạch đích (debounce) |
| `SENSOR_LPF_SHIFT` | 2 | Bậc lọc LPF = 4 (dịch phải 2 bit) |

### Biến static nội bộ

```c
static SensorState_t g_sensor_state = STATE_NORMAL;
static int16_t g_last_position = 0;
static uint8_t g_finish_counter = 0;
static uint16_t g_raw_filt[SENSOR_COUNT];
static uint8_t g_filter_ready = 0;
```

### State machine sensor

```c
typedef enum {
    STATE_NORMAL,      // Đang chạy bình thường trên line
    STATE_JUNCTION,    // Phát hiện ngã ba
    STATE_FINISH,      // Phát hiện vạch đích
    STATE_LOST         // Mất line
} SensorState_t;
```

### Chi tiết từng hàm

---

#### `void Sensor_Init(void)`

**Chức năng:** Khởi tạo ADC.

```c
void Sensor_Init(void) {
    ADMUX  = (1 << REFS0);                    // AVCC làm điện áp tham chiếu (5V)
    ADCSRA = (1 << ADEN) | (1 << ADPS2)
           | (1 << ADPS1);                    // Bật ADC, prescaler 64 → ~250kHz

    // Dummy read: đọc giả để ổn định mạch analog
    ADCSRA |= (1 << ADSC);
    while (ADCSRA & (1 << ADSC));
    (void)ADC;

    // Reset state machine
    g_sensor_state = STATE_NORMAL;
    g_last_position = 0;
    g_finish_counter = 0;
    g_filter_ready = 0;
}
```

**Công thức tần số ADC:**
```
f_ADC = F_CPU / prescaler = 16MHz / 64 = 250kHz
Thời gian 1 mẫu ADC: 13 chu kỳ ADC ≈ 52µs
```

---

#### `static uint16_t adc_read_channel(uint8_t ch)`

**Chức năng:** Đọc 1 kênh ADC với lần đọc kép (discard mẫu đầu sau đổi MUX).

**Input:** `ch` - Kênh ADC (0..4 tương ứng PA0..PA4)

**Output:** Giá trị ADC 10-bit (0..1023)

**Giải thuật:**
```
(1) Chọn kênh: ADMUX = (ADMUX & 0xE0) | ch
(2) Bắt đầu chuyển đổi: ADCSRA |= (1<<ADSC)
(3) Chờ hoàn tất: while (ADCSRA & (1<<ADSC))
(4) Bỏ mẫu đầu: (void)ADC
(5) Bắt đầu chuyển đổi lại
(6) Chờ hoàn tất
(7) Trả về ADC
```

**Mục đích:** Đọc 2 lần để bỏ mẫu nhiễu khi chuyển kênh (theo datasheet ATmega32).

---

#### `void Sensor_ReadRaw(uint16_t *values)`

**Chức năng:** Đọc raw giá trị 5 cảm biến với bộ lọc LPF.

**Output:** `values[5]` - Mảng 5 giá trị ADC đã lọc (0..1023)

**Giải thuật lọc:**
```
raw = adc_read_channel(i)
Nếu chưa ready (lần đầu):
    g_raw_filt[i] = raw
Ngược lại:
    Nếu raw > g_raw_filt[i]:
        g_raw_filt[i] += (raw - g_raw_filt[i]) >> 2
    Ngược lại:
        g_raw_filt[i] -= (g_raw_filt[i] - raw) >> 2
```

Đây là bộ lọc thông thấp (Low-Pass Filter) bậc nhất:
```
y[n] = y[n-1] + (x[n] - y[n-1]) / 4
```

---

#### `void Sensor_ReadCalibrated(uint16_t *values, uint16_t *min_v, uint16_t *max_v)`

**Chức năng:** Chuẩn hóa giá trị raw (0-1023) sang thang calibrated (0-1000) dùng min/max.

**Input:**
- `min_v[5]` - Giá trị ADC tối thiểu (khi sensor ở trên line)
- `max_v[5]` - Giá trị ADC tối đa (khi sensor ở trên nền)

**Output:** `values[5]` - Giá trị calibrated 0-1000

**Công thức:**
```
cal[i] = (raw[i] - min_v[i]) × 1000 / (max_v[i] - min_v[i])
CLAMP(cal[i], 0, 1000)
```

Với line tối (dark line):
- raw gần min (trên line) → cal gần 0
- raw gần max (trên nền) → cal gần 1000

---

#### `static uint16_t sensor_val(uint16_t raw_cal, uint8_t is_dark)`

**Chức năng:** Đảo ngược giá trị calibrated để có giá trị sensor (cao = line, thấp = nền).

**Input:**
- `raw_cal` - Giá trị calibrated (0-1000)
- `is_dark` - 1 nếu line tối, 0 nếu line sáng

**Output:** Giá trị sensor (0-1000)

```
Nếu is_dark=1 (line tối): sensor_val = 1000 - raw_cal
Nếu is_dark=0 (line sáng): sensor_val = raw_cal
```

Với line tối:
- Trên line (raw_cal≈0) → sensor_val≈1000 (cao)
- Trên nền (raw_cal≈1000) → sensor_val≈0 (thấp)

---

#### `int16_t Sensor_GetPosition(uint16_t *cal, uint8_t is_dark_line)`

**Chức năng:** Tính vị trí line bằng phương pháp weighted average (PID position).

**Input:**
- `cal[5]` - Giá trị calibrated 0-1000
- `is_dark_line` - 1 nếu line tối

**Output:** Position từ -2000 đến +2000 (0 = giữa, âm = trái, dương = phải)

**Công thức:**
```
               Σ(sensor_val[i] × weight[i])
position = ────────────────────────────────── - 1000
                   Σ(sensor_val[i])
```

**Trọng số mới theo khoảng cách thực tế (mm):**

| Sensor | Vị trí (mm) | Weight |
|--------|-------------|--------|
| L2 | 0mm (gốc) | 0 |
| L1 | 22mm | 524 |
| C | 42mm | 1000 |
| R1 | 62mm | 1476 |
| R2 | 84mm | 2000 |

**Cách tính trọng số:**
```
C = 42mm → weight = 1000 (chính giữa, căn chỉnh)
L1 = 22mm → weight = 22/42 × 1000 = 524
R1 = 62mm → weight = 62/42 × 1000 = 1476
L2 = 0mm → weight = 0/42 × 1000 = 0 (gốc)
R2 = 84mm → weight = 84/42 × 1000 = 2000
```

**Xử lý đặc biệt:**
- Nếu `total = 0`: Mất line → trả về `g_last_position`, cập nhật state = STATE_LOST
- Nếu `g_sensor_state == STATE_LOST`: chuyển về STATE_NORMAL

---

#### `uint8_t Sensor_OnLine(uint16_t *cal, uint8_t is_dark_line)`

**Chức năng:** Kiểm tra còn line không.

**Output:** 1 = còn line (ít nhất 1 sensor thấy line), 0 = mất line

**Giải thuật:**
```
for i = 0 to 4:
    if sensor_val(cal[i], is_dark_line) > LINE_THRESHOLD (180):
        return 1
return 0
```

---

#### `uint8_t Sensor_DetectJunction(uint16_t *cal, uint8_t is_dark_line)`

**Chức năng:** Phát hiện ngã ba / giao lộ.

**Output:**
- `JUNCTION_NONE` (0) - Không có ngã ba
- `JUNCTION_LEFT` (1) - Ngã ba rẽ trái
- `JUNCTION_RIGHT` (2) - Ngã ba rẽ phải
- `JUNCTION_CROSS` (3) - Ngã tư

**Giải thuật cải tiến:**

```
// Bước 1: Loại trừ vạch đích
if (vL2 > FINISH_THRESHOLD && vL1 > FINISH_THRESHOLD && vC > FINISH_THRESHOLD
    && vR1 > FINISH_THRESHOLD && vR2 > FINISH_THRESHOLD):
    return JUNCTION_NONE (đây là vạch đích, không phải ngã ba)

// Bước 2: Kiểm tra ngã ba
left_branch  = (vL2 > JUNC_OUTER && vL1 > JUNC_INNER)
right_branch = (vR2 > JUNC_OUTER && vR1 > JUNC_INNER)

if (left_branch && right_branch): return JUNCTION_CROSS
if (left_branch && !right_branch): return JUNCTION_LEFT
if (right_branch && !left_branch): return JUNCTION_RIGHT
return JUNCTION_NONE
```

**Ngưỡng phát hiện:**
- Sensor ngoài (L2/R2) > 360 (JUNC_OUTER)
- Sensor trong (L1/R1) > 300 (JUNC_INNER)

---

#### `uint8_t Sensor_DetectFinishLine(uint16_t *cal, uint8_t is_dark_line)`

**Chức năng:** Phát hiện vạch đích (line ngang) có debounce.

**Output:** 1 = đã phát hiện vạch đích, 0 = chưa

**Giải thuật:**
```
// Kiểm tra tất cả 5 sensor
all_detected = (vL2 > FINISH_THRESHOLD && vL1 > FINISH_THRESHOLD 
             && vC > FINISH_THRESHOLD && vR1 > FINISH_THRESHOLD 
             && vR2 > FINISH_THRESHOLD)

if all_detected:
    g_finish_counter++
    if g_finish_counter >= FINISH_DEBOUNCE (3):
        g_finish_counter = 0
        return 1
else:
    g_finish_counter = 0
    return 0
```

**Mục đích debounce:** Tránh phát hiện sai do nhiễu, chỉ xác nhận vạch đích khi phát hiện 3 lần liên tiếp.

---

#### `uint8_t Sensor_AutoDetectColor(uint16_t *min_v, uint16_t *max_v)`

**Chức năng:** Tự động phát hiện màu line dựa trên dữ liệu calibrate.

**Output:** 1 = line tối (dark), 0 = line sáng (light)

**Giải thuật:**
```
sum_max = Σ(max_v[i])  // Tổng giá trị ADC trên nền
sum_min = Σ(min_v[i])  // Tổng giá trị ADC trên line

If sum_max > sum_min + 200 × SENSOR_COUNT (= 1000):
    return 1 (dark line: nền sáng hơn line rõ rệt)
else:
    return 0 (light line)
```

---

#### `uint8_t Sensor_GetState(void)`

**Chức năng:** Lấy trạng thái hiện tại của sensor.

**Output:** 0 = NORMAL, 1 = JUNCTION, 2 = FINISH, 3 = LOST

---

#### `void Sensor_ResetState(void)`

**Chức năng:** Reset state machine sensor về NORMAL, reset bộ lọc.

```c
void Sensor_ResetState(void) {
    g_sensor_state = STATE_NORMAL;
    g_finish_counter = 0;
    g_filter_ready = 0;  // Reset bộ lọc cho lần chạy mới
}
```

---

#### `int16_t Sensor_GetLastPosition(void)`

**Chức năng:** Lấy vị trí line cuối cùng (dùng khi mất line để quay tìm).

---

#### `uint16_t Sensor_AdaptiveThreshold(uint16_t *cal, uint8_t is_dark_line)`

**Chức năng:** Tính ngưỡng thích nghi dựa trên giá trị sensor hiện tại.

**Output:** Ngưỡng mới (trung bình của max và min sensor_val)

```c
uint16_t Sensor_AdaptiveThreshold(uint16_t *cal, uint8_t is_dark_line) {
    max_val = max(sensor_val(cal[i]))
    min_val = min(sensor_val(cal[i]))
    return (max_val + min_val) / 2
}
```

**Ghi chú:** Hàm này hiện chưa được sử dụng trong code chính, là tính năng sẵn sàng cho nâng cấp sau.

---

#### `void Sensor_PrintValues(uint16_t *cal, uint8_t is_dark_line)`

**Chức năng:** Hàm debug (hiện là stub, chưa implement).

---

## 5.5. pid.c - Bộ điều khiển PID

**File:** `pid.c` (78 dòng)

### Nguyên lý PID

Công thức PID tiêu chuẩn:
```
output = Kp × error + Ki × Σ(error) + Kd × (error - error_prev)
```

Hệ số lưu dạng `×100` (số nguyên):
- Kp thực tế = kp_x100 / 100
- Ki thực tế = ki_x100 / 100
- Kd thực tế = kd_x100 / 100

### Chi tiết từng hàm

---

#### `void PID_Init(PID_t *p, uint32_t kp, uint32_t ki, uint32_t kd)`

**Chức năng:** Khởi tạo bộ điều khiển PID.

**Input:**
- `p` - Con trỏ tới struct PID
- `kp` - Hệ số Kp × 100
- `ki` - Hệ số Ki × 100
- `kd` - Hệ số Kd × 100

```c
void PID_Init(PID_t *p, uint32_t kp, uint32_t ki, uint32_t kd) {
    p->kp_x100    = kp;
    p->ki_x100    = ki;
    p->kd_x100    = kd;
    p->last_error = 0;
    p->d_filt     = 0;
    p->integral   = 0;
    p->out_min    = -255;   // Giới hạn output mặc định
    p->out_max    =  255;
    p->initialized = 0;     // Chưa initialized
}
```

---

#### `int16_t PID_Compute(PID_t *p, int16_t error)`

**Chức năng:** Tính toán output PID dựa trên sai số.

**Input:**
- `p` - Con trỏ tới struct PID
- `error` - Sai số vị trí (position)

**Output:** Giá trị điều khiển đã clamp trong [-out_min, out_max]

**Giải thuật chi tiết:**

```
// Bước 1: Tính P-term
P = (kp_x100 × error) / 100

// Bước 2: Initialize nếu lần đầu
if (!initialized):
    last_error = error
    d_filt = 0
    initialized = 1

// Bước 3: Tính D-term với lọc
derr = error - last_error
d_filt = d_filt + ((derr - d_filt) >> PID_D_FILTER_SHIFT)  // Lọc LPF
D = (kd_x100 × d_filt) / 100

// Bước 4: Tính output tạm (chưa có I)
out_no_i = P + D

// Bước 5: Tính integral mới (có clamp chống windup)
new_integral = CLAMP(integral + error, -PID_INTEGRAL_MAX, PID_INTEGRAL_MAX)
I = (ki_x100 × new_integral) / 100
out = out_no_i + I

// Bước 6: Anti-windup: nếu output bão hòa và error cùng dấu → không cập nhật integral
if (out > out_max && error > 0) || (out < out_min && error < 0):
    I = (ki_x100 × integral) / 100  // Dùng integral cũ
    out = out_no_i + I
else:
    integral = new_integral          // Cập nhật integral

// Bước 7: Clamp output
out = CLAMP(out, out_min, out_max)

// Bước 8: Cập nhật last_error
last_error = error
return out
```

**Anti-windup:** Ngăn integral tích tụ quá lớn khi output bão hòa.

---

#### `void PID_Reset(PID_t *p)`

**Chức năng:** Reset bộ PID (clear integral, last_error).

```c
void PID_Reset(PID_t *p) {
    p->last_error = 0;
    p->d_filt     = 0;
    p->integral   = 0;
    p->initialized = 0;
}
```

**Khi nào gọi:** Trước mỗi ngã ba, khi mất line, khi chuyển từ SCAN sang RUN.

---

#### `void PID_SetTunings(PID_t *p, uint32_t kp, uint32_t ki, uint32_t kd)`

**Chức năng:** Thay đổi hệ số PID.

---

#### `void PID_SetLimits(PID_t *p, int16_t mn, int16_t mx)`

**Chức năng:** Thay đổi giới hạn output.

---

## 5.6. oled.c - Driver OLED SSD1306 I2C

**File:** `oled.c` (240 dòng)

### Thông số kỹ thuật

| Tham số | Giá trị |
|---------|---------|
| Giao tiếp | I2C (TWI) |
| Địa chỉ | 0x3C (7-bit) → 0x78 (8-bit, R/W=0) |
| Tốc độ I2C | 400kHz |
| Độ phân giải | 128 × 64 pixel |
| Điều khiển | SSD1306 |
| Font | 5×7 pixel, ASCII 32-126 (95 ký tự) |
| Bố cục | 8 page × 128 cột (1 page = 8 pixel) |

### Chi tiết từng hàm

---

#### `static void i2c_init(void)`

**Chức năng:** Khởi tạo I2C ở 400kHz.

```c
TWSR = 0x00;                // Prescaler = 1
TWBR = 12;                  // SCL = 16MHz / (16 + 2×12×1) = 400kHz
TWCR = (1 << TWEN);         // Bật TWI
```

**Công thức tính TWBR:**
```
f_SCL = F_CPU / (16 + 2 × TWBR × prescaler)
400kHz = 16MHz / (16 + 2 × 12 × 1) = 16MHz / 40 = 400kHz
```

---

#### `static void i2c_start(void)`, `i2c_stop(void)`, `i2c_write(uint8_t d)`

Các hàm I2C cơ bản:
- `i2c_start()`: Gửi điều kiện START
- `i2c_stop()`: Gửi điều kiện STOP
- `i2c_write(d)`: Ghi 1 byte, kiểm tra ACK

---

#### `void OLED_Init(void)`

**Chức năng:** Khởi tạo SSD1306 với 27 lệnh.

```c
// Chờ 20ms cho SSD1306 ổn định nguồn
t = SysTick_Millis();
while ((uint32_t)(SysTick_Millis() - t) < 20U);

// 27 lệnh init (theo datasheet SSD1306):
oled_cmd(0xAE);  // Display OFF
oled_cmd(0x20);  // Set memory addressing mode
oled_cmd(0x02);  // Page addressing mode
oled_cmd(0xB0);  // Set page start address
oled_cmd(0xC8);  // COM scan direction: từ trên xuống
oled_cmd(0x00);  // Set low column (start)
oled_cmd(0x10);  // Set high column (start)
oled_cmd(0x40);  // Set display start line
oled_cmd(0x81);  // Set contrast
oled_cmd(0xFF);  // Contrast max
oled_cmd(0xA1);  // Segment remap: cột 127 = SEG0
oled_cmd(0xA6);  // Normal display (không đảo)
oled_cmd(0xA8);  // Set multiplex ratio
oled_cmd(0x3F);  // 64 lines
oled_cmd(0xA4);  // Display on resume (không dùng charge pump)
oled_cmd(0xD3);  // Set display offset
oled_cmd(0x00);  // Offset = 0
oled_cmd(0xD5);  // Set oscillator frequency
oled_cmd(0xF0);  // Frequency
oled_cmd(0xD9);  // Set pre-charge period
oled_cmd(0x22);  // Phase 1 = 2, Phase 2 = 2
oled_cmd(0xDA);  // Set COM pins hardware config
oled_cmd(0x12);  // Alternative pin, disable left-right remap
oled_cmd(0xDB);  // Set VCOMH deselect level
oled_cmd(0x20);  // ~0.77 × VCC
oled_cmd(0x8D);  // Charge pump setting
oled_cmd(0x14);  // Enable charge pump
oled_cmd(0xAF);  // Display ON

OLED_Clear();    // Xóa toàn bộ màn hình
```

---

#### `void OLED_Clear(void)`

**Chức năng:** Xóa toàn bộ OLED (8 page × 128 byte = 1024 byte).

```c
for (page = 0; page < 8; page++) {
    oled_cmd(0xB0 + page);  // Chọn page
    oled_cmd(0x00);         // Cột thấp = 0
    oled_cmd(0x10);         // Cột cao = 0
    oled_data_start();
    for (col = 0; col < 128; col++) {
        oled_data_write(0x00);  // Ghi 0 vào mỗi cột
    }
    oled_data_stop();
}
```

---

#### `void OLED_Cursor(uint8_t page, uint8_t col)`

**Chức năng:** Đặt con trỏ tại vị trí page và cột.

```c
oled_cmd(0xB0 + page);      // Set page (0-7)
oled_cmd(col & 0x0F);        // Set low column (4 bits thấp)
oled_cmd(0x10 | (col >> 4)); // Set high column (4 bits cao)
```

---

#### `void OLED_Str(uint8_t page, uint8_t col, const char *s)`

**Chức năng:** In chuỗi ký tự lên OLED (font 5×7).

**Input:**
- `page` - Trang (0-7), mỗi trang = 8 pixel chiều cao
- `col` - Cột (0-127)
- `s` - Chuỗi kết thúc null, chỉ ASCII 32-126

**Cách hiển thị:**
- Mỗi ký tự: 5 byte font + 1 byte khoảng cách (0x00) = 6 pixel
- Số ký tự tối đa trên 1 dòng: 128/6 ≈ 21 ký tự
- Font lưu trong Flash (`PROGMEM`) để tiết kiệm RAM

**Ví dụ font 'A' (ASCII 65):**
```
Ký tự: A
Mã hóa: 0x7E, 0x11, 0x11, 0x11, 0x7E
        01111110
        00010001
        00010001
        00010001
        01111110
```

---

#### `void OLED_Bar(uint8_t page, uint8_t col, uint8_t pct)`

**Chức năng:** Vẽ thanh ngang (progress bar) 8 pixel tại vị trí chỉ định.

**Input:**
- `page` - Trang (0-7)
- `col` - Cột (0-127)
- `pct` - Phần trăm (0-100)

**Mapping:**
| pct | mask | Hiển thị (8 pixel) |
|-----|------|-------------------|
| >80 | 0xFF | ████████ |
| >60 | 0x7E | ██████  |
| >40 | 0x3C | ████    |
| >20 | 0x18 | ██      |
| ≤20 | 0x00 |         |

---

## 5.7. eeprom.c - Bộ nhớ EEPROM

**File:** `eeprom.c` (130 dòng)

### Bố cục EEPROM (39 byte)

```
Offset | Kích thước | Nội dung         | Ghi chú
0x00   | 1 byte     | Magic byte       | = 0xAB (EE_MAGIC_VAL)
0x01   | 1 byte     | Reserved         | = 0x00 (đệm)
0x02   | 2 byte     | Kp × 100         | uint16
0x04   | 2 byte     | Ki × 100         | uint16
0x06   | 2 byte     | Kd × 100         | uint16
0x08   | 2 byte     | Speed max        | uint16
0x0A   | 2 byte     | Speed base       | uint16
0x0C   | 2 byte     | Speed turn       | uint16
0x0E   | 1 byte     | Color mode       | 0=Dark, 1=Light, 2=Auto
0x0F   | 1 byte     | Line mode        | 0=Straight, 1=Left, 2=Right
0x10   | 1 byte     | Lost time (×5ms)| uint8
0x11   | 1 byte     | Finish enable    | 0/1
0x12-0x1B | 10 byte | Cal min[5]       | 5 × uint16
0x1C-0x25 | 10 byte | Cal max[5]       | 5 × uint16
0x26   | 1 byte     | XOR checksum     | XOR 0x00..0x25
```

### Chi tiết từng hàm

---

#### `uint8_t EEPROM_CalculateChecksum(void)`

**Chức năng:** Tính XOR checksum từ địa chỉ 0x00 đến 0x25.

**Output:** Giá trị checksum (1 byte)

```c
uint8_t EEPROM_CalculateChecksum(void) {
    cs = 0;
    for (i = 0; i < 0x26; i++) {  // Từ 0x00 đến 0x25
        cs ^= eeprom_read_byte(i);
    }
    return cs;
}
```

---

#### `uint8_t EEPROM_Verify(void)`

**Chức năng:** Kiểm tra EEPROM có dữ liệu hợp lệ không.

**Output:** 1 = hợp lệ, 0 = không hợp lệ

```c
uint8_t EEPROM_Verify(void) {
    // Kiểm tra magic byte
    if (eeprom_read_byte(EE_MAGIC_ADDR) != EE_MAGIC_VAL) return 0;
    // Kiểm tra checksum
    return (eeprom_read_byte(EE_CHECKSUM) == EEPROM_CalculateChecksum());
}
```

---

#### `void EEPROM_SaveCalibration(uint16_t *min_v, uint16_t *max_v)`

**Chức năng:** Lưu calibration + các tham số hiện tại vào EEPROM. Gọi sau khi calibrate.

**Lưu ý:** Hàm này lưu luôn PID, Speed, Options để tránh đọc ra giá trị rác, nhưng đây là hành vi không nhất quán (theo comment trong app.c, chỉ lưu calibration).

---

#### `void EEPROM_LoadCalibration(uint16_t *min_v, uint16_t *max_v)`

**Chức năng:** Đọc calibration từ EEPROM.

---

#### `void EEPROM_SaveAll(...)`

**Chức năng:** Lưu toàn bộ cấu hình (PID + Speed + Options + Calibration). Gọi từ menu "Save Config".

---

#### `uint8_t EEPROM_LoadAll(...)`

**Chức năng:** Đọc toàn bộ cấu hình.

**Output:** 1 = thành công, 0 = EEPROM rỗng hoặc checksum sai.

```c
uint8_t EEPROM_LoadAll(...) {
    if (!EEPROM_Verify()) return 0;  // Kiểm tra magic + checksum

    *kp         = eeprom_read_word(EE_KP);
    *ki         = eeprom_read_word(EE_KI);
    // ... (đọc tất cả các tham số)
    calib_read(min_v, max_v);
    return 1;
}
```

---

## 5.8. app.c - Logic ứng dụng

**File:** `app.c` (719 dòng)

### Biến toàn cục (định nghĩa tại đây, extern trong robot.h)

```c
uint32_t g_kp   = DEF_KP;       // 45  → Kp = 0.45
uint32_t g_ki   = DEF_KI;       // 0   → Ki = 0.0
uint32_t g_kd   = DEF_KD;       // 120 → Kd = 1.20

uint16_t g_spd_max  = DEF_SPD_MAX;   // 190
uint16_t g_spd_base = DEF_SPD_BASE;  // 125
uint16_t g_spd_turn = DEF_SPD_TURN;  // 95

uint8_t  g_color_mode     = DEF_COLOR_MODE;  // COLOR_DARK (0)
uint8_t  g_dark_line      = 1;               // Line tối
uint8_t  g_line_mode      = MODE_STRAIGHT;   // Chạy thẳng
uint8_t  g_lost_time_x5ms = DEF_LOST_TIME;   // 20 × 5ms = 100ms
uint8_t  g_finish_detect  = 1;               // Bật phát hiện vạch đích

uint16_t g_smin[SENSOR_COUNT] = {1023, 1023, 1023, 1023, 1023};
uint16_t g_smax[SENSOR_COUNT] = {0, 0, 0, 0, 0};
```

---

### Hàm `uint8_t btn_pressed(uint8_t pin)`

**Chức năng:** Kiểm tra nhanh nút nhấn (không debounce) - dùng trong loop chạy robot.

**Input:** `pin` - Chân cần kiểm tra (BTN_BACK)

**Output:** 1 = đang nhấn, 0 = không nhấn

```c
uint8_t btn_pressed(uint8_t pin) {
    return !(BTN_PIN & (1 << pin));
}
```

---

### Hàm `uint8_t get_btn(void)`

**Chức năng:** Đọc nút nhấn với debounce 20ms, trả về mã nút 1 lần (edge trigger).

**Output:**
- `KEY_UP` (1) - Nút UP
- `KEY_DOWN` (2) - Nút DOWN
- `KEY_SEL` (3) - Nút SELECT
- `KEY_BACK` (4) - Nút BACK
- `KEY_NONE` (0) - Không có nút nào

**Giải thuật debounce:**

```
// Bước 1: Đọc raw
raw = NONE
if (!PIN(BTN_UP)):   raw = KEY_UP
elif (!PIN(BTN_DOWN)): raw = KEY_DOWN
elif (!PIN(BTN_SEL)):  raw = KEY_SEL
elif (!PIN(BTN_BACK)): raw = KEY_BACK

// Bước 2: Debounce (phát hiện thay đổi sau 20ms ổn định)
if raw != last_raw:
    last_raw = raw
    t_change = now()
if (now - t_change >= 20ms) && raw != stable:
    stable = raw
    if stable == NONE:
        reported = 0  // Reset khi nhả nút

// Bước 3: Trigger 1 lần
if stable != NONE && !reported:
    reported = 1
    return stable
return NONE
```

---

### Hàm `void App_EepromSave(void)`

**Chức năng:** Lưu toàn bộ cấu hình hiện tại vào EEPROM.

**Cách gọi:** Từ menu "Save Config" trong OPTIONS.

---

### Hàm `void App_EepromLoad(void)`

**Chức năng:** Load cấu hình khi khởi động.

**Luồng xử lý:**
```
Nếu CALIB_PROTEUS == 1:
    Dùng giá trị calibrate cố định (Proteus mode)
    Return

Gọi EEPROM_LoadAll()
Nếu ok:
    Giữ nguyên giá trị load được
Nếu không (EEPROM rỗng):
    Dùng giá trị mặc định (DEF_KP, DEF_SPD_BASE, ...)

Xác định g_dark_line dựa trên g_color_mode:
    Nếu COLOR_AUTO: Sensor_AutoDetectColor()
    Nếu COLOR_DARK: g_dark_line = 1
    Nếu COLOR_LIGHT: g_dark_line = 0
```

---

### Hàm `void App_Calibrate(void)`

**Chức năng:** Calibrate cảm biến: quay phải 1.5s + quay trái 1.5s, ghi min/max.

**Luồng xử lý:**

```
// Bước 1: Reset min/max
g_smin[i] = 1023, g_smax[i] = 0

// Bước 2: Hiển thị "CALIBRATE" + "Quay phai..."
// Bước 3: Quay phải: MotorLeft=+150, MotorRight=-150
for (n = 0; n < 150; n++):
    delay(10ms)
    if (get_btn() == KEY_BACK): abort
    đọc ADC → cập nhật min/max
    LED toggle mỗi 10 lần

// Bước 4: Quay trái: MotorLeft=-150, MotorRight=+150
for (n = 0; n < 150; n++):
    delay(10ms)
    if (get_btn() == KEY_BACK): abort
    đọc ADC → cập nhật min/max
    LED toggle mỗi 10 lần

// Bước 5: Dừng motor
// Bước 6: Xác định màu line (AutoDetectColor nếu COLOR_AUTO)
// Bước 7: Lưu calibration vào EEPROM
// Bước 8: Hiển thị "CALIB DONE!" trong 800ms
```

**Thời gian calibrate:** 2 × 1.5s = 3 giây + 0.8s hiển thị ≈ 4 giây.

---

### Hàm `void App_ViewSensors(void)`

**Chức năng:** Xem giá trị min/max calibration.

**Màn hình hiển thị:**
```
         -- VIEW VALUES --
S       Min      Max
0:      20      870
1:      20      870
2:      20      870
3:      20      870
4:      20      870
         [BACK] thoat
```

**Nút bấm:** BACK = thoát.

---

### Hàm `void App_ViewReadings(void)`

**Chức năng:** Xem giá trị sensor realtime với 2 chế độ.

**Mode 0: Raw ADC (0-1023) + B/W indicator**

```
          -- READINGS --
S       Raw      D
0:      850      1
1:      920      1
2:      45       0
3:      80       0
4:      30       0
```

- Cột D: 1 = trên line, 0 = trên nền
- B/W xác định bằng cách so raw với ngưỡng (min+max)/2

**Mode 1: Calibrated (0-1000) + B/W indicator**

```
          -- READINGS --
S       Cal      D
0:      939      1
1:      964      1
2:      24       0
3:      5        0
4:      2        0
```

- Cột D: dùng sensor_val(cal, g_dark_line) > 200

**Nút bấm:**
- SEL: chuyển mode
- BACK: thoát
- Tự động cập nhật mỗi 50ms, chỉ vẽ lại khi giá trị thay đổi

---

### Hàm `static void disp_signed(uint8_t page, uint8_t col, int16_t val, uint8_t w)`

**Chức năng:** Hiển thị số có dấu lên OLED (hàm helper).

**Input:**
- `page`, `col` - Vị trí
- `val` - Giá trị (có thể âm)
- `w` - Độ rộng padding

```
Nếu val < 0: hiển thị "-" + |val| (padding w ký tự)
Nếu val >= 0: hiển thị "+" + val (padding w ký tự)
```

---

### Hàm `void App_Run(void)` - Hàm quan trọng nhất

**Chức năng:** Chạy robot với 2 giai đoạn: SCAN + RUN.

#### Biến local quan trọng

```c
PID_t    pid;                    // Bộ PID
uint16_t cal[SENSOR_COUNT];     // Giá trị calibrated
int16_t  pos, correction;       // Vị trí line, output PID
int16_t  spd_l, spd_r;          // Tốc độ motor
int16_t  base;                  // Tốc độ nền (có giảm tốc ở góc)
uint16_t lost = 0;              // Bộ đếm mất line
uint8_t  junction = JUNCTION_NONE;
uint8_t  turn_ticks = 0;        // Đếm số tick rẽ ngã ba
uint8_t  on_line;               // Còn line không
```

---

#### PHASE 1: SCAN

**Mục đích:** Hiển thị PID realtime, cho xe chạy thử với base=0 để định tâm.

**Màn hình SCAN:**
```
Kp:0.45      Ki:0.00
Kd:1.20      Col:Drk
Bas:125  Trn:095
Pos:   +43   P:  +12
I:    +5     D:  +34
L:   -34     R:  +34
[SEL]Run [B]Quit
```

**Giải thích các dòng:**
| Dòng | Nội dung | Ví dụ |
|------|----------|-------|
| 0 | `Kp:0.45` (cột 0), `Ki:0.00` (cột 60) | Hệ số PID, tự động format số thập phân |
| 1 | `Kd:1.20` (cột 0), `Col:Drk` (cột 60) | Hệ số PID + màu line (Drk/Lgt) |
| 2 | `Bas:125` (cột 0), `Trn:095` (cột 54) | Tốc độ nền, tốc độ rẽ |
| 3 | `Pos:+43` (cột 0), `P:+12` (cột 72) | Position và P-term (Kp×error/100) |
| 4 | `I:+5` (cột 0), `D:+34` (cột 72) | I-term và D-term |
| 5 | `L:-34` (cột 0), `R:+34` (cột 72) | Tốc độ motor trái & phải |
| 7 | `[SEL]Run [B]Quit` | Hướng dẫn |

**Logic SCAN:**
```c
while (1) {
    btn = get_btn();
    if (btn == KEY_BACK) { Motor_Stop(); return; }  // Thoát
    if (btn == KEY_SEL)  { break; }                  // Chuyển RUN

    if (SysTick_Elapsed(&t_control, 5ms)) {
        // Đọc sensor, tính position, PID
        Sensor_ReadCalibrated(cal, g_smin, g_smax);
        pos = Sensor_OnLine(cal, g_dark_line)
              ? Sensor_GetPosition(cal, g_dark_line) : 0;

        correction = PID_Compute(&pid, pos);

        // base = 0: chỉ chạy correction PID
        spd_l = CLAMP(0 - correction, -80, 80);
        spd_r = CLAMP(0 + correction, -80, 80);

        Motor_Left(spd_l);
        Motor_Right(spd_r);
        Motor_Update();

        // Cập nhật OLED mỗi 100ms (chỉ khi giá trị thay đổi)
        if (SysTick_Elapsed(&t_oled, 100ms)) {
            // Hiển thị pos, P, I, D, spd_l, spd_r
        }
    }
}
```

**Điểm khác biệt SCAN vs RUN:**
- base = 0 (chỉ có correction PID)
- PWM giới hạn ở SCAN_TEST_PWM_MAX = 80
- KHÔNG xử lý mất line, vạch đích, ngã ba
- LED status nhấp nháy

---

#### PHASE 2: RUN

**Mục đích:** Chạy robot thực tế với đầy đủ tính năng.

**Màn hình RUN:**
```
      -- RUNNING --
Pos:       +43
L:  +86     R: +154
< JUNCTION >
[BACK] dung
```

**Giải thích các dòng:**
| Dòng | Nội dung | Ghi chú |
|------|----------|---------|
| 0 | `-- RUNNING --` | Tiêu đề (căn giữa) |
| 1 | `Pos:+43` | Vị trí line (-2000..+2000) |
| 2 | `L:+86` (cột 0), `R:+154` (cột 54) | Tốc độ motor trái & phải |
| 3 | Thông báo junction | `< JUNCTION`, `JUNCTION >`, `< JUNCTION >`, hoặc trống |
| 7 | `[BACK] dung` | Hướng dẫn |

**Logic RUN:**

```c
// Reset PID, lost counter, turn_ticks
PID_Reset(&pid);
lost = 0;
turn_ticks = 0;

while (1) {
    btn = get_btn();
    if (btn == KEY_BACK) { break; }  // Thoát

    if (SysTick_Elapsed(&t_control, 5ms)) {
        Sensor_ReadCalibrated(cal, g_smin, g_smax);
        on_line = Sensor_OnLine(cal, g_dark_line);

        // === KIỂM TRA VẠCH ĐÍCH ===
        if (g_finish_detect && Sensor_DetectFinishLine(cal, g_dark_line)) {
            Motor_Stop();
            // Hiển thị "FINISH LINE! DETECTED"
            return;
        }

        // === XỬ LÝ MẤT LINE ===
        if (!on_line) {
            lost++;
            PID_Reset(&pid);
            pos = Sensor_GetLastPosition();
            if (pos < 0) {
                // Mất line bên trái → quay phải
                Motor_Left(-g_spd_turn); Motor_Right(+g_spd_turn);
            } else {
                // Mất line bên phải → quay trái
                Motor_Left(+g_spd_turn); Motor_Right(-g_spd_turn);
            }
            Motor_Update();
            // Nếu lost >= g_lost_time_x5ms: hiển thị "SEARCH LINE"
            continue;
        }
        lost = 0;

        // === XỬ LÝ NGÃ BA ===
        junction = Sensor_DetectJunction(cal, g_dark_line);
        if (turn_ticks > 0) {
            // Đang rẽ
            turn_ticks--;
            if (g_line_mode == MODE_LEFT) {
                Motor_Left(-g_spd_turn/2); Motor_Right(+g_spd_turn);
            } else {
                Motor_Left(+g_spd_turn); Motor_Right(-g_spd_turn/2);
            }
            continue;
        } else if (junction != JUNCTION_NONE) {
            PID_Reset(&pid);  // Reset PID trước junction
            if (g_line_mode == MODE_LEFT && 
                (junction == JUNCTION_LEFT || junction == JUNCTION_CROSS)) {
                turn_ticks = 40;  // Rẽ trái 40 tick × 5ms = 200ms
                continue;
            }
            if (g_line_mode == MODE_RIGHT &&
                (junction == JUNCTION_RIGHT || junction == JUNCTION_CROSS)) {
                turn_ticks = 40;  // Rẽ phải 40 tick × 5ms = 200ms
                continue;
            }
            // MODE_STRAIGHT: đi thẳng, không rẽ
        }

        // === TÍNH PID + ĐIỀU KHIỂN ===
        pos = Sensor_GetPosition(cal, g_dark_line);
        correction = PID_Compute(&pid, pos);

        // Giảm tốc ở góc cua (corner slow)
        abs_pos = (pos < 0) ? -pos : pos;
        slow = abs_pos * 55 / 1000;  // CORNER_SLOW_MAX = 55
        slow = CLAMP(slow, 0, 55);
        base = g_spd_base - slow;
        if (base < 62) base = 62;  // DEF_DEAD_ZONE + 20

        spd_l = CLAMP(base - correction, -g_spd_max, g_spd_max);
        spd_r = CLAMP(base + correction, -g_spd_max, g_spd_max);

        Motor_Left(spd_l);
        Motor_Right(spd_r);
        Motor_Update();

        // Cập nhật OLED mỗi 100ms
        if (SysTick_Elapsed(&t_oled, 100ms)) {
            // Hiển thị pos, spd_l, spd_r, junction type
        }
    }
}

Motor_Stop();  // Dừng khi thoát
```

**Các tình huống kết thúc RUN:**
1. Nhấn BACK → Motor_Stop(), quay về menu
2. Phát hiện vạch đích → Motor_Stop(), hiển thị "FINISH LINE!", quay về menu
3. Mất line quá thời gian → KHÔNG tự dừng (chỉ hiển thị "SEARCH LINE"), vẫn quay tìm

---

## 5.9. menu.c - Giao diện người dùng (FSM)

**File:** `menu.c` (342 dòng)

### Kiến trúc FSM (Finite State Machine)

Menu sử dụng máy trạng thái với 5 trạng thái chính:

```
                    ┌──────────┐
                    │  MAIN    │ ← Khởi tạo
                    └────┬─────┘
                         │
          ┌──────────────┼──────────────┬──────────────┐
          ▼              ▼              ▼              ▼
     ┌────────┐   ┌──────────┐   ┌──────────┐   ┌──────────┐
     │  PID   │   │  SPEED   │   │ SENSORS  │   │ OPTIONS  │
     └────────┘   └──────────┘   └──────────┘   └──────────┘
                                                    │
                                                    ▼
                                              ┌──────────┐
                                              │ Save Cfg │
                                              └──────────┘
```

### Các trạng thái

| State | Giá trị | Ý nghĩa |
|-------|---------|---------|
| `ST_MAIN` | 0 | Menu chính 5 mục |
| `ST_PID` | 1 | Chỉnh PID (Kp, Ki, Kd) |
| `ST_SPEED` | 2 | Chỉnh tốc độ (Max, Base, Turn) |
| `ST_SENSORS` | 3 | Menu sensor (Calibrate, View Values, View Readings) |
| `ST_OPTIONS` | 4 | Tùy chọn (Color, Mode, Lost, Finish, Save) |

### Biến trạng thái static

```c
static uint8_t g_state    = ST_MAIN;    // Trạng thái hiện tại
static uint8_t g_main_idx = 0;           // Mục chọn trong MAIN (0-4)
static uint8_t g_sub_idx  = 0;           // Mục chọn trong submenu
static uint8_t g_edit     = 0;           // Chế độ chỉnh sửa (0=xem, 1=sửa)
static uint8_t g_pid_digit = 0;          // Digit đang chỉnh (0=trăm, 1=chục, 2=đơn vị, 3=thập phân)
static uint8_t g_redraw   = 1;           // Cờ yêu cầu vẽ lại
static uint8_t g_clear    = 1;           // Cờ yêu cầu xóa màn hình
```

### Chi tiết từng hàm

---

#### `static const char *color_name(uint8_t mode)`

**Chức năng:** Chuyển mã màu sang chuỗi hiển thị.

| mode | Chuỗi |
|------|-------|
| COLOR_DARK (0) | "Dark " |
| COLOR_LIGHT (1) | "Light" |
| COLOR_AUTO (2) | "Auto " |

---

#### `static const char *line_name(uint8_t mode)`

**Chức năng:** Chuyển mã chế độ rẽ sang chuỗi hiển thị.

| mode | Chuỗi |
|------|-------|
| MODE_LEFT (1) | "Left " |
| MODE_RIGHT (2) | "Right " |
| MODE_STRAIGHT (0) | "Straight" |

---

#### `static void render_pid_value(uint8_t row, uint8_t selected, uint32_t value, uint8_t edit_active, uint8_t digit)`

**Chức năng:** Hiển thị giá trị PID + bar chỉ digit đang chỉnh.

---

#### `static void render_ui(void)`

**Chức năng:** Vẽ toàn bộ UI dựa trên trạng thái hiện tại.

**Mỗi trạng thái vẽ:**
| State | Màn hình |
|-------|----------|
| MAIN | 5 mục: RUN ROBOT, PID TUNING, SPEED SET, SENSORS, OPTIONS |
| PID | Kp, Ki, Kd + bar digit |
| SPEED | Max, Base, Turn |
| SENSORS | Calibrate, View Values, View Readings |
| OPTIONS | Color, Mode, Lost, Finish, Save Config |

---

#### `static void handle_main(uint8_t btn)`

**Chức năng:** Xử lý nút ở menu chính.

| Nút | Hành động |
|-----|-----------|
| UP/DOWN | Di chuyển con trỏ (wrap) |
| SEL | Vào mục chọn: RUN ROBOT → App_Run(), PID TUNING → ST_PID, ... |
| BACK | (Không có tác dụng ở MAIN) |

---

#### `static void handle_pid(uint8_t btn)`

**Chức năng:** Xử lý nút ở menu PID TUNING.

| Nút | Chế độ xem | Chế độ sửa |
|-----|------------|-------------|
| UP/DOWN | Chọn Kp/Ki/Kd | Tăng/giảm digit đang chọn |
| SEL | Vào chế độ sửa | Chuyển digit (trăm→chục→đơn vị→thập phân→trăm) |
| BACK | Về MAIN | Thoát chế độ sửa (về xem) |

**Bước chỉnh PID:**
| digit | delta | Ví dụ Kp=45 (0.45) |
|-------|-------|-------------------|
| 0 (trăm) | 1000 | Nhấn UP → 1045 (10.45) |
| 1 (chục) | 100 | Nhấn UP → 145 (1.45) |
| 2 (đơn vị) | 10 | Nhấn UP → 55 (0.55) |
| 3 (thập phân) | 1 | Nhấn UP → 46 (0.46) |

Giới hạn: 0-9999 (tương ứng 0.00 - 99.99).

---

#### `static void handle_speed(uint8_t btn)`

**Chức năng:** Xử lý nút ở menu SPEED SET.

| Nút | Chế độ xem | Chế độ sửa |
|-----|------------|-------------|
| UP/DOWN | Chọn Max/Base/Turn | Tăng/giảm 5 đơn vị |
| SEL | Vào sửa | Thoát sửa |
| BACK | Về MAIN | Thoát sửa → về MAIN |

Giới hạn: 0-255.

---

#### `static void handle_sensors(uint8_t btn)`

**Chức năng:** Xử lý nút ở menu SENSORS.

| Nút | Hành động |
|-----|-----------|
| UP/DOWN | Chọn mục |
| SEL | Vào: Calibrate → App_Calibrate(), View Values → App_ViewSensors(), View Readings → App_ViewReadings() |
| BACK | Về MAIN |

---

#### `static void handle_options(uint8_t btn)`

**Chức năng:** Xử lý nút ở menu OPTIONS.

| Mục | Hành động khi SEL |
|-----|-------------------|
| Color (0) | Chuyển Dark → Light → Auto → Dark |
| Mode (1) | Chuyển Straight → Left → Right → Straight |
| Lost (2) | Vào sửa, UP/DOWN tăng/giảm 1 đơn vị (1-200) |
| Finish (3) | Bật/Tắt phát hiện vạch đích |
| Save Config (4) | Lưu toàn bộ cấu hình vào EEPROM, hiển thị "Config Saved!" |

**Lost time:** Giá trị lưu là ×5ms, hiển thị là ms.
Ví dụ: lost = 20 → hiển thị "100 ms" (20 × 5ms = 100ms).

---

#### `void Menu_Init(void)`

**Chức năng:** Reset FSM về trạng thái MAIN.

---

#### `void Menu_Loop(void)`

**Chức năng:** Vòng lặp menu chính, gọi trong `while(1)` của `main()`.

```c
void Menu_Loop(void) {
    // LED nhấp nháy ở MAIN, sáng liên tục ở submenu
    if (g_state == ST_MAIN) {
        led_cnt++;
        if (led_cnt >= 100) { led_cnt = 0; LED_STATUS_TOGGLE(); }
    } else {
        LED_STATUS_ON();
        led_cnt = 0;
    }

    btn = get_btn();
    if (btn == KEY_NONE) {
        if (g_redraw) { render_ui(); g_redraw = 0; }
        return;
    }

    // Xử lý nút theo trạng thái
    switch (g_state) {
    case ST_MAIN:    handle_main(btn);    break;
    case ST_PID:     handle_pid(btn);     break;
    case ST_SPEED:   handle_speed(btn);   break;
    case ST_SENSORS: handle_sensors(btn); break;
    case ST_OPTIONS: handle_options(btn); break;
    }
}
```

---

# 6. GIAO DIỆN HIỂN THỊ OLED

## 6.1. MAIN MENU

```
       -- MAIN MENU --
> 1.RUN ROBOT
  2.PID TUNING
  3.SPEED SET
  4.SENSORS
  5.OPTIONS
```

| Ý nghĩa | Giá trị |
|---------|---------|
| `>` | Con trỏ mục hiện tại |
| RUN ROBOT | Vào chạy robot (SCAN → RUN) |
| PID TUNING | Chỉnh Kp, Ki, Kd |
| SPEED SET | Chỉnh Max, Base, Turn |
| SENSORS | Calibrate, View Values, View Readings |
| OPTIONS | Color, Mode, Lost, Finish, Save Config |

**LED:** Nhấp nháy ở MAIN, sáng liên tục ở submenu.

---

## 6.2. PID TUNING (Chế độ xem)

```
    -- PID TUNING --
  Kp:0.45
  Ki:0.00
  Kd:1.20
```

## 6.3. PID TUNING (Chế độ sửa - đang chỉnh Kp digit hàng đơn vị)

```
    -- PID TUNING --
>>Kp:0.45
          ████
  Ki:0.00
  Kd:1.20
```

| Ký hiệu | Ý nghĩa |
|---------|---------|
| `>>` | Đang chỉnh sửa mục này |
| `>` | Mục được chọn (chưa vào sửa) |
| `  ` | Mục không được chọn |
| `████` (bar) | Vị trí digit đang chỉnh (dòng dưới) |

---

## 6.4. SPEED SET

```
     -- SPEED SET --
> Max : 190
  Base: 125
  Turn: 095
```

- Chế độ sửa: Tăng/giảm 5 đơn vị, giới hạn 0-255

---

## 6.5. SENSORS

```
      -- SENSORS --
> 1.Calibrate
  2.View Values
  3.View Readings
```

| Mục | Chức năng | Thời gian |
|-----|-----------|-----------|
| Calibrate | Quay 2 chiều 1.5s mỗi chiều | ~4 giây |
| View Values | Xem min/max calibration | Chờ BACK |
| View Readings | Xem realtime sensor (2 mode) | Chờ BACK |

---

## 6.6. OPTIONS

```
       -- OPTIONS --
> Color: Dark
  Mode: Straight
  Lost: 100 ms
  Finish: ON
  Save Config
```

| Mục | Giá trị | Ghi chú |
|-----|---------|---------|
| Color | Dark / Light / Auto | Chọn màu line |
| Mode | Straight / Left / Right | Chọn hướng rẽ |
| Lost | 5..1000 ms | Thời gian timeout mất line |
| Finish | ON / OFF | Bật/tắt phát hiện vạch đích |
| Save Config | - | Lưu toàn bộ vào EEPROM |

---

## 6.7. SCAN Phase (PID Real-time)

```
Kp:0.45      Ki:0.00
Kd:1.20      Col:Drk
Bas:125  Trn:095
Pos:   +43   P:  +12
I:    +5     D:  +34
L:   -34     R:  +34
[SEL]Run [B]Quit
```

| Dòng | Cột 0-48 | Cột 54-127 |
|------|----------|------------|
| 0 | `Kp:0.45` | `Ki:0.00` |
| 1 | `Kd:1.20` | `Col:Drk` (hoặc `Col:Lgt`) |
| 2 | `Bas:125` | `Trn:095` |
| 3 | `Pos:+43` (position) | `P:+12` (P-term) |
| 4 | `I:+5` (I-term) | `D:+34` (D-term) |
| 5 | `L:-34` (speed trái) | `R:+34` (speed phải) |
| 7 | `[SEL]Run [B]Quit` | (không đổi) |

**Nút bấm:**
- **SEL** → Chuyển sang RUN phase
- **BACK** → Dừng motor, thoát về MAIN MENU

---

## 6.8. RUN Phase

```
      -- RUNNING --
Pos:       +43
L:  +86     R: +154
  JUNCTION >
[BACK] dung
```

| Dòng | Nội dung | Ghi chú |
|------|----------|---------|
| 0 | `-- RUNNING --` | Tiêu đề |
| 1 | `Pos:+43` | Vị trí line (-2000..+2000) |
| 2 | `L:+86` (cột 0), `R:+154` (cột 54) | Tốc độ motor |
| 3 | `< JUNCTION` / `JUNCTION >` / `< JUNCTION >` | Thông báo ngã ba (có thể trống) |
| 7 | `[BACK] dung` | Hướng dẫn |

**Nút bấm:**
- **BACK** → Dừng motor, thoát về MAIN MENU

---

## 6.9. FINISH LINE (kết thúc)

```
     FINISH LINE!
      DETECTED
```

**Xuất hiện khi:** Robot phát hiện vạch đích.
**Tự động:** Quay về MAIN MENU sau khi hiển thị.

---

## 6.10. CALIBRATE

```
    -- CALIBRATE --
Quay phai...
[BACK] dung
```

Sau đó chuyển sang:
```
    -- CALIBRATE --
Quay trai...
[BACK] dung
```

Kết thúc:
```
       CALIB DONE!
    Saved to EEPROM
```

Hoặc nếu hủy (BACK):
```
    CALIB ABORTED
```

---

# 7. THAM SỐ CẤU HÌNH & HẰNG SỐ

## 7.1. Hằng số mặc định (robot.h)

| Hằng số | Giá trị | Giá trị thực tế | Mô tả |
|---------|---------|-----------------|-------|
| `DEF_KP` | 45U | Kp = 0.45 | Hệ số tỷ lệ |
| `DEF_KI` | 0U | Ki = 0.0 | Hệ số tích phân (tắt) |
| `DEF_KD` | 120U | Kd = 1.20 | Hệ số vi phân |
| `DEF_SPD_MAX` | 190U | 190/255 = 74.5% | PWM tối đa |
| `DEF_SPD_BASE` | 125U | 125/255 = 49.0% | PWM nền |
| `DEF_SPD_TURN` | 95U | 95/255 = 37.3% | PWM rẽ |
| `DEF_LOST_TIME` | 20U | 20 × 5ms = 100ms | Timeout mất line |
| `DEF_DEAD_ZONE` | 42U | 42/255 = 16.5% | PWM tối thiểu motor quay |
| `DEF_COLOR_MODE` | COLOR_DARK (0) | - | Mặc định line tối |

## 7.2. Tham số PID

| Tham số | Giá trị | Ý nghĩa |
|---------|---------|---------|
| `PID_INTEGRAL_MAX` | 20000L | Giới hạn tích phân (chống windup) |
| `out_min` | -255 | Output tối thiểu |
| `out_max` | 255 | Output tối đa |
| `PID_D_FILTER_SHIFT` | 2 | Lọc D-term (÷4) |

## 7.3. Ngưỡng sensor (sensor.c)

| Hằng số | Giá trị | Mục đích |
|---------|---------|----------|
| `LINE_THRESHOLD` | 180 | Phát hiện line (thang 0-1000) |
| `FINISH_THRESHOLD` | 650 | Phát hiện vạch đích |
| `JUNC_OUTER` | 360 | Ngưỡng sensor ngoài (L2/R2) ngã ba |
| `JUNC_INNER` | 300 | Ngưỡng sensor trong (L1/R1) ngã ba |
| `FINISH_DEBOUNCE` | 3 | Số lần xác nhận vạch đích |

## 7.4. Tham số thời gian

| Tham số | Giá trị | Mô tả |
|---------|---------|-------|
| `CONTROL_PERIOD_MS` | 5ms | Chu kỳ vòng điều khiển PID |
| `OLED_RUN_PERIOD_MS` | 100ms | Chu kỳ cập nhật OLED (khi chạy) |
| `LED_RUN_PERIOD_MS` | 100ms | Chu kỳ nhấp nháy LED (khi chạy) |
| `MOTOR_SLEW_STEP` | 8 | Slew rate cùng hướng |
| `MOTOR_REV_SLEW_STEP` | 5 | Slew rate đảo chiều |
| Thời gian calibrate | ~3 giây | 2 × 150 × 10ms |
| Debounce nút nhấn | 20ms | get_btn() |

## 7.5. Tham số calibrate

| Hằng số | Giá trị | Ý nghĩa |
|---------|---------|---------|
| `CALIB_SPEED` | 150 | PWM quay khi calibrate |
| `CALIB_CYCLES` | 150 | Số chu kỳ mỗi chiều (150 × 10ms = 1.5s) |

## 7.6. Tham số Proteus

| Hằng số | Giá trị | Ý nghĩa |
|---------|---------|---------|
| `CALIB_PROTEUS` | 0 | =1 dùng giá trị cố định, =0 calibrate thực |
| `PROTO_SMIN_x` | 20 | Min giả cho Proteus |
| `PROTO_SMAX_x` | 870 | Max giả cho Proteus |

## 7.7. Bố cục EEPROM

```
Offset 0x00: Magic byte (0xAB)
Offset 0x01: Reserved (0x00)
Offset 0x02-0x03: Kp × 100 (uint16)
Offset 0x04-0x05: Ki × 100 (uint16)
Offset 0x06-0x07: Kd × 100 (uint16)
Offset 0x08-0x09: Speed max (uint16)
Offset 0x0A-0x0B: Speed base (uint16)
Offset 0x0C-0x0D: Speed turn (uint16)
Offset 0x0E: Color mode (1 byte)
Offset 0x0F: Line mode (1 byte)
Offset 0x10: Lost time ×5ms (1 byte)
Offset 0x11: Finish detect (1 byte)
Offset 0x12-0x1B: Cal min[5] (10 byte)
Offset 0x1C-0x25: Cal max[5] (10 byte)
Offset 0x26: XOR checksum (1 byte)
```

---

# 8. LƯU ĐỒ HOẠT ĐỘNG

## 8.1. Luồng khởi tạo

```
BẮT ĐẦU
│
├─ Cấu hình LED (PD2=OUT, PD3=OUT)
├─ Bật LED Power, tắt LED Status
├─ SysTick_Init() → Timer2 CTC 1ms
├─ sei() → Bật ngắt toàn cục
├─ OLED_Init() → I2C + SSD1306
├─ Motor_Init() → Timer0+Timer1 PWM 7.8kHz
├─ Sensor_Init() → ADC + dummy read
├─ Nút nhấn: PB4-PB7 INPUT Pull-up
├─ App_EepromLoad()
│   ├─ Proteus mode? → Dùng giá trị cố định
│   ├─ EEPROM Verify? → Load từ EEPROM
│   └─ Không → Dùng mặc định
├─ Menu_Init() → Reset FSM
└─ while(1) → Menu_Loop()
```

## 8.2. Luồng Menu FSM

```
Menu_Loop()
│
├─ LED: MAIN → nhấp nháy, submenu → sáng liên tục
├─ get_btn()
│
├─ KEY_NONE + g_redraw → render_ui(), g_redraw=0
│
└─ Có nút:
    ├─ MAIN    → handle_main()
    │   ├─ UP/DOWN → Chọn mục
    │   ├─ SEL[RUN]    → App_Run() → sau đó g_clear=1
    │   ├─ SEL[PID]    → ST_PID
    │   ├─ SEL[SPEED]  → ST_SPEED
    │   ├─ SEL[SENSORS]→ ST_SENSORS
    │   └─ SEL[OPTIONS]→ ST_OPTIONS
    │
    ├─ PID    → handle_pid()
    ├─ SPEED  → handle_speed()
    ├─ SENSORS→ handle_sensors()
    │   ├─ SEL[Calibrate]    → App_Calibrate()
    │   ├─ SEL[View Values]  → App_ViewSensors()
    │   └─ SEL[View Readings]→ App_ViewReadings()
    │
    └─ OPTIONS→ handle_options()
```

## 8.3. Luồng Calibrate

```
App_Calibrate()
│
├─ g_smin[i]=1023, g_smax[i]=0
├─ Hiển thị "CALIBRATE" + "Quay phai..."
│
├─ MotorLeft=+150, MotorRight=-150 (quay phải)
├─ for n=0..149:
│   ├─ delay(10ms)
│   ├─ Kiểm tra BACK → abort
│   ├─ Đọc ADC → cập nhật min/max
│   └─ LED toggle mỗi 10 lần
│
├─ Hiển thị "Quay trai..."
├─ MotorLeft=-150, MotorRight=+150 (quay trái)
├─ for n=0..149:
│   ├─ delay(10ms)
│   ├─ Kiểm tra BACK → abort
│   ├─ Đọc ADC → cập nhật min/max
│   └─ LED toggle mỗi 10 lần
│
├─ Motor_Stop()
├─ Xác định màu line (AutoDetectColor)
├─ Lưu calibration vào EEPROM
└─ Hiển thị "CALIB DONE!" hoặc "CALIB ABORTED"
```

## 8.4. Luồng RUN (SCAN + RUN)

```
App_Run()
│
├─ Xác định g_dark_line
├─ PID_Init() với g_kp, g_ki, g_kd
├─ PID_SetLimits(-g_spd_max, +g_spd_max)
├─ Sensor_ResetState()
├─ Motor_ResetSlew()
│
├─╌╌╌╌╌╌╌╌╌╌╌╌╌╌ PHASE 1: SCAN ╌╌╌╌╌╌╌╌╌╌╌╌╌╌
├─ Vẽ màn hình SCAN với các thông số PID
├─ while(1):
│   ├─ KEY_BACK → Motor_Stop(), return
│   ├─ KEY_SEL → break (sang RUN)
│   ├─ Mỗi 5ms → Đọc sensor, PID, base=0, motor SCAN_TEST_PWM_MAX=80
│   └─ Mỗi 100ms → Cập nhật OLED (pos, P, I, D, spd)
│
├─╌╌╌╌╌╌╌╌╌╌╌╌╌╌ PHASE 2: RUN ╌╌╌╌╌╌╌╌╌╌╌╌╌╌
├─ PID_Reset(), lost=0, turn_ticks=0
├─ Vẽ màn hình RUNNING
├─ while(1):
│   ├─ KEY_BACK → break
│   ├─ Mỗi 5ms:
│   │   ├─ Đọc sensor calibrated
│   │   │
│   │   ├─ Phát hiện vạch đích? → Dừng, return
│   │   │
│   │   ├─ Mất line? (Sensor_OnLine == 0)
│   │   │   ├─ lost++, PID_Reset()
│   │   │   ├─ Quay theo hướng vị trí cuối
│   │   │   └─ lost >= g_lost_time? → Hiển thị "SEARCH LINE"
│   │   │
│   │   ├─ Có line:
│   │   │   ├─ lost=0
│   │   │   ├─ Phát hiện ngã ba
│   │   │   ├─ Đang rẽ? (turn_ticks > 0)
│   │   │   │   └─ Rẽ theo MODE, turn_ticks--
│   │   │   ├─ Junction mới?
│   │   │   │   ├─ PID_Reset()
│   │   │   │   └─ Đúng MODE? → turn_ticks=40, continue
│   │   │   └─ PID bình thường:
│   │   │       ├─ pos = Sensor_GetPosition()
│   │   │       ├─ correction = PID_Compute(error)
│   │   │       ├─ slow = abs(pos)×55/1000 (giảm tốc góc)
│   │   │       ├─ base = g_spd_base - slow
│   │   │       ├─ spd_l = clamp(base - correction)
│   │   │       ├─ spd_r = clamp(base + correction)
│   │   │       └─ Motor_Left/Right + Motor_Update()
│   │   │
│   │   └─ Mỗi 100ms → Cập nhật OLED
│   │
└─── Motor_Stop()
```

## 8.5. Luồng xử lý mất line

```
Sensor_OnLine() == 0 (mất line)
│
├─ lost++
├─ if (lost == 1): PID_Reset()
├─ pos = Sensor_GetLastPosition()
├─ if pos < 0 (mất bên trái):
│   ├─ Motor_Left(-g_spd_turn)  → quay phải
│   └─ Motor_Right(+g_spd_turn)
├─ else (mất bên phải):
│   ├─ Motor_Left(+g_spd_turn)  → quay trái
│   └─ Motor_Right(-g_spd_turn)
├─ Motor_Update()
│
└─ if lost >= g_lost_time_x5ms:
    └─ Hiển thị "SEARCH LINE" (vẫn tiếp tục quay tìm)
```

## 8.6. Luồng xử lý ngã ba

```
Sensor_DetectJunction() != JUNCTION_NONE
│
├─ if turn_ticks > 0 (đang rẽ):
│   ├─ turn_ticks--
│   ├─ if MODE_LEFT: Motor(-turn/2, +turn)
│   └─ if MODE_RIGHT: Motor(+turn, -turn/2)
│
├─ else (junction mới):
│   ├─ PID_Reset()
│   ├─ if MODE_LEFT && (LEFT || CROSS):
│   │   └─ turn_ticks = 40 (200ms)
│   ├─ if MODE_RIGHT && (RIGHT || CROSS):
│   │   └─ turn_ticks = 40 (200ms)
│   └─ MODE_STRAIGHT → đi thẳng (reset PID tránh overshoot)
│
└─ Cập nhật OLED hiển thị loại junction
```

---

# 9. HƯỚNG DẪN SỬ DỤNG

## 9.1. Lần đầu sử dụng

### Bước 1: Nạp firmware
```bash
make flash
# hoặc: avrdude -c usbasp -p m32 -U flash:w:robot.hex:i
```

### Bước 2: Cấp nguồn
- Bật nguồn cho L298N (6-12V)
- Đảm bảo ATmega32 có nguồn 5V
- LED Power sáng, LED Status tắt

### Bước 3: Calibrate cảm biến
1. Vào **4.SENSORS → 1.Calibrate**
2. Robot tự quay phải 1.5s, quay trái 1.5s
3. Kết thúc: "CALIB DONE! Saved to EEPROM"
4. **Lưu ý:** Đặt robot trên line trước khi calibrate

### Bước 4: Cài đặt màu line
1. Vào **5.OPTIONS → Color**
2. Chọn: **Dark** (line đen) hoặc **Light** (line trắng) hoặc **Auto** (tự động)

### Bước 5: Chạy thử
1. Vào **1.RUN ROBOT**
2. **SCAN phase:** Xem PID realtime, nhấn **SEL** để chạy
3. **RUN phase:** Robot chạy theo line, nhấn **BACK** để dừng

## 9.2. Cài đặt PID

Vào **2.PID TUNING**:
1. Chọn Kp/Ki/Kd bằng **UP/DOWN**
2. Nhấn **SEL** để vào chế độ sửa
3. Nhấn **SEL** để chuyển digit: trăm → chục → đơn vị → thập phân
4. Nhấn **UP/DOWN** để tăng/giảm digit
5. Nhấn **BACK** để thoát chế độ sửa
6. Nhấn **BACK** để về MAIN MENU

**Mẹo chỉnh PID:**
| Hiện tượng | Giải pháp |
|------------|-----------|
| Xe rung lắc quá mức | Giảm Kp hoặc tăng Kd |
| Xe phản ứng chậm | Tăng Kp |
| Xe bị lệch line (error tích tụ) | Tăng Ki (bắt đầu từ 5-10) |
| Xe overshoot ở góc cua | Tăng Kd |

## 9.3. Cài đặt tốc độ

Vào **3.SPEED SET**:
- **Max:** PWM tối đa (giới hạn trên cùng)
- **Base:** PWM nền khi chạy (tốc độ cơ bản)
- **Turn:** PWM khi rẽ / quay tìm line

**Mẹo:**
| Line | Base gợi ý | Max gợi ý |
|------|-------------|------------|
| Thẳng, rộng | 120-160 | 180-255 |
| Nhiều góc cua | 80-110 | 150-190 |
| Đường hẹp, ngoặt | 60-90 | 120-150 |

## 9.4. Tùy chọn

Vào **5.OPTIONS**:

| Tùy chọn | Cài đặt | Mô tả |
|----------|---------|-------|
| Color | Dark/Light/Auto | Màu line |
| Mode | Straight/Left/Right | Hướng rẽ ở ngã ba |
| Lost | 5-1000ms | Thời gian chờ mất line (mặc định 100ms) |
| Finish | ON/OFF | Bật/tắt phát hiện vạch đích |
| Save Config | - | Lưu toàn bộ cấu hình vào EEPROM |

## 9.5. Xem cảm biến

Vào **4.SENSORS**:

### View Values
Xem giá trị min/max sau calibrate.

### View Readings (2 chế độ)
- **Mode 0:** Raw ADC (0-1023) + B/W indicator
- **Mode 1:** Calibrated (0-1000) + B/W indicator
- Nhấn **SEL** để chuyển mode
- Cột D: 1 = trên line, 0 = trên nền

## 9.6. Lưu cấu hình

Sau khi chỉnh PID/Speed/Options, vào **5.OPTIONS → Save Config** để lưu vào EEPROM.

**Lưu ý:** Cấu hình chỉ được lưu vĩnh viễn khi dùng Save Config. Chỉnh PID/Speed mà không Save thì khi reset robot sẽ dùng lại giá trị cũ.

## 9.7. Xử lý sự cố

| Sự cố | Nguyên nhân | Giải pháp |
|-------|-------------|-----------|
| Không lên nguồn | Mất kết nối, nguồn yếu | Kiểm tra nguồn 5V, cáp nạp |
| OLED không hiển thị | I2C lỗi, địa chỉ sai | Kiểm tra dây SDA/SCL, địa chỉ 0x3C |
| Motor không quay | Nguồn L298N yếu, dead zone | Tăng nguồn, tăng DEF_DEAD_ZONE |
| Mất line liên tục | Calibrate sai, threshold | Calibrate lại, chọn đúng màu line |
| Xe rung lắc | PID sai | Giảm Kp, tăng Kd |
| Không phát hiện ngã ba | Ngưỡng JUNC quá cao | Giảm JUNC_OUTER, JUNC_INNER |
| Phát hiện vạch đích sai | Ngưỡng FINISH quá thấp | Tăng FINISH_THRESHOLD |
| Config không lưu | EEPROM lỗi | Dùng Save Config, kiểm tra checksum |

## 9.8. Tổng kết nút bấm

### MAIN MENU
| Nút | Chức năng |
|-----|-----------|
| UP/DOWN | Di chuyển con trỏ |
| SELECT | Vào mục |
| BACK | (Không) |

### Submenu (PID/SPEED/SENSORS/OPTIONS)
| Nút | Chức năng |
|-----|-----------|
| UP/DOWN | Chọn mục / Tăng giảm giá trị |
| SELECT | Vào sửa / Xác nhận |
| BACK | Về MAIN |

### SCAN Phase
| Nút | Chức năng |
|-----|-----------|
| SELECT | Chuyển sang RUN |
| BACK | Dừng, về MAIN |

### RUN Phase
| Nút | Chức năng |
|-----|-----------|
| BACK | Dừng motor, về MAIN |

### View Readings
| Nút | Chức năng |
|-----|-----------|
| SELECT | Chuyển mode (Raw/Calibrated) |
| BACK | Về menu SENSORS |

---

# PHỤ LỤC

## A. Các hằng số quan trọng cần điều chỉnh

Để tinh chỉnh robot cho line cụ thể, các hằng số sau trong `robot.h` và `sensor.c` thường cần điều chỉnh:

| File | Hằng số | Mục đích |
|------|---------|----------|
| robot.h | `DEF_KP`, `DEF_KI`, `DEF_KD` | Hệ số PID mặc định |
| robot.h | `DEF_SPD_BASE` | Tốc độ nền |
| robot.h | `DEF_SPD_TURN` | Tốc độ rẽ |
| robot.h | `DEF_LOST_TIME` | Timeout mất line |
| robot.h | `DEF_DEAD_ZONE` | Bù dead zone motor |
| sensor.c | `LINE_THRESHOLD` | Ngưỡng phát hiện line |
| sensor.c | `FINISH_THRESHOLD` | Ngưỡng vạch đích |
| sensor.c | `JUNC_OUTER` | Ngưỡng sensor ngoài (ngã ba) |
| sensor.c | `JUNC_INNER` | Ngưỡng sensor trong (ngã ba) |
| sensor.c | `FINISH_DEBOUNCE` | Số lần xác nhận vạch đích |

## B. Hướng dẫn mô phỏng Proteus

1. Đặt `CALIB_PROTEUS = 1` trong `robot.h`
2. Biên dịch lại: `make clean && make`
3. Trong Proteus: nạp file `robot.hex` vào ATmega32
4. Kết nối:
   - PA0-PA4 → 5 điện trở quang (LDR) hoặc nguồn điều khiển
   - PB0-PB7, PD2-PD6 → L298N + LED + nút nhấn
   - PC0-SCL, PC1-SDA → OLED SSD1306 (I2C Debugger)
5. Chạy mô phỏng

## C. Tăng hiệu suất PID

1. **Bắt đầu với:** Kp=0.30, Ki=0, Kd=0.80
2. **Tăng Kd** nếu xe rung lắc (bắt đầu từ 0.50, tăng dần)
3. **Tăng Kp** nếu xe phản ứng chậm (0.30 → 0.50 → 0.70...)
4. **Thêm Ki** nếu xe lệch line liên tục (0.01 → 0.05 → 0.10)
5. **Công thức kinh nghiệm:**
   - Line thẳng dài: Kp=0.3-0.5, Ki=0-0.05, Kd=0.5-1.0
   - Line nhiều góc cua: Kp=0.4-0.7, Ki=0, Kd=1.0-2.0
   - Line ngoặt gấp: Kp=0.6-1.0, Ki=0, Kd=1.5-3.0

---

*Tài liệu được tạo từ mã nguồn firmware xe dò line ATmega32 @ 16MHz, chuẩn C89/C90.*
*Ngày tạo: 12/06/2026*