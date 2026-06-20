# THÔNG TIN PHẦN CỨNG & MÔI TRƯỜNG XE DÒ LINE

## 1. Vi điều khiển (MCU)

* MCU: ATmega32
* Xung nhịp: 16MHz
* Framework: (không dùng framework - code thuần C89/C90)
* Compiler: avr-gcc
* Optimization level: ?
* Điện áp MCU: 5V
* Brown-out enable: ?
* Fuse bits: ?

---

## 2. Driver động cơ

* Driver: L298N
* Loại điều khiển: PWM + DIR
* PWM Frequency: ~7.8kHz
* PWM mode: Fast PWM 8-bit, non-inverting

  * Timer0: Fast PWM 8-bit (WGM00|WGM01), non-inverting (COM01), prescaler 8 (CS01)
  * Timer1: Fast PWM 8-bit (WGM10|WGM12), non-inverting (COM1A1), prescaler 8 (CS11)
* Prescaler: 8
* Brake mode: ?
* Coast mode: Cả 2 chân IN cùng LOW -> motor coast (tự do)
* Driver cooling: ?
* Có tụ lọc nguồn gần driver: Có (100µF theo DOCUMENTATION)
* Có diode bảo vệ:có 1n589

---

## 3. Động cơ

* Loại motor: DC gear motor
* Encoder: Không
* Tỉ số truyền: 1:48
* Điện áp hoạt động: 5V
* Tốc độ không tải: 208 RPM @5V
* Mô-men xoắn cực đại: ≥ 800 gf·cm
* PWM nhỏ nhất để motor quay: 40 (DEF_DEAD_ZONE = 40)
* Kích thước motor: 64 × 19 × 22.6mm
* Trọng lượng: ~27g
* Đường kính bánh xe: 65mm
* Bề rộng lốp: 26–27mm
* Khoảng cách tâm 2 bánh: 126mm
* Loại bánh xe: ?
* Chất liệu lốp: ?
* Motor trái/phải có lệch tốc độ: ?
* Có hiện tượng bánh trượt: ?
* Tốc độ tối đa đang dùng (PWM): 190 (DEF_SPD_MAX)
* Base speed hiện tại: 125 (DEF_SPD_BASE)
* Turn speed hiện tại: 95 (DEF_SPD_TURN)

---

## 4. Nguồn điện

* Nguồn: 2 pin 18650
* Điện áp danh định: 7.4V
* Điện áp đầy pin: 8.4V
* Có buck converter: ?
* Điện áp cấp cho MCU: 5V (từ L298N regulator hoặc buck riêng)
* Điện áp cấp cho motor: 7.4V (trực tiếp từ pin)
* Dòng xả pin: 2 viên pin xả 10A mắc nối tiếp
* Có tụ chống sụt áp: Có (100µF và 100nF theo DOCUMENTATION)
* Không có đo điện áp pin trong code: Đúng

### Thông tin còn thiếu:

* Dung lượng pin: ?
* Loại pin: 18650
* Pin cũ hay mới: ?
* Điện áp khi robot chạy tải nặng: ?

---

## 5. Cảm biến line

* Loại: Module 5 sensor IR (TCRT5000 hoặc tương đương)
* Số lượng sensor: 5
* Khoảng cách sensor:

  * Center ↔ Inner: 20mm
  * Inner ↔ Outer: 22mm
* Khoảng cách sensor đến trục bánh: 155mm
* Calibration Min: 16–35
* Calibration Max: 821–881
* Bề rộng line: 30mm

### Thông tin đã xác định từ code:

* Tên module sensor: TCRT5000 (hoặc tương đương)
* Analog hay digital: Analog (ADC 10-bit)
* Tần số đọc sensor: Mỗi 5ms (200Hz) trong control loop
* Chiều cao sensor tới mặt sân: ?
* Có normalize giá trị: Có (scale về 0-1000 qua Sensor_ReadCalibrated)
* Có lọc nhiễu: Có (LPF exponential, SENSOR_LPF_SHIFT=2)
* Cách tính position: Weighted average (trọng số khoảng cách thực tế)
* Weighted average hay binary: Weighted average
  * Trọng số: L2=0, L1=524, C=1000, R1=1476, R2=2000
  * Kết quả: -1000..+1000 (0 = giữa)
* Giá trị sensor thực tế trên nền trắng: ?
* Giá trị sensor thực tế trên line đen: ?
* Có hiện tượng nhiễu ánh sáng: ?
* Có shield chống nhiễu: ?

---

## 6. Map chân phần cứng

### Motor

* PWM Motor trái: PB3 (OC0 - Timer0)
* DIR Motor trái: PB0 (IN1), PB1 (IN2)
* PWM Motor phải: PD5 (OC1A - Timer1)
* DIR Motor phải: PD4 (IN3), PD6 (IN4)
* EN driver: (không dùng - không có chân EN trong code)

### Sensor (ADC - PORTA)

* SENSOR L2: PA0 (ADC0)
* SENSOR L1: PA1 (ADC1)
* SENSOR C: PA2 (ADC2)
* SENSOR R1: PA3 (ADC3)
* SENSOR R2: PA4 (ADC4)

### OLED / I2C (PORTC)

* SDA: PC1
* SCL: PC0

### UART

* TX: (không dùng)
* RX: (không dùng)

### LED

* LED Power: PD2
* LED Status: PD3

### Nút nhấn (PORTB, pull-up nội bộ)

* BTN_UP: PB5
* BTN_DOWN: PB4
* BTN_SEL: PB6
* BTN_BACK: PB7

### Thông tin còn thiếu:

* Full pin map toàn bộ hệ thống: Đã điền
* Pin dùng interrupt: Timer2 (CTC) - PD7? (OC2)
* Pin dùng ADC: PA0-PA4 (5 sensor)
* Timer đang dùng cho từng chức năng:
  * Timer0: PWM motor trái (Fast PWM 8-bit, prescaler 8)
  * Timer1: PWM motor phải (Fast PWM 8-bit, prescaler 8)
  * Timer2: SysTick 1ms (CTC, prescaler 64, OCR2=249)

---

## 7. Timing hệ thống

* Control loop period: 5ms
* Control frequency: 200Hz
* Timer tick:

  * Timer2 CTC
  * Prescaler 64
  * OCR2 = 249
* SysTick: 1ms

### Thông tin đã xác định:

* Thời gian đọc sensor: ?
* Thời gian update OLED: Mỗi 100ms (OLED_RUN_PERIOD_MS)
* Có dùng delay(): Không (dùng SysTick_Elapsed non-blocking)
* Loop jitter: ?
* CPU usage ước lượng: ?

---

## 8. PID & điều khiển

### PID hiện tại (từ robot.h, pid.c)

* Kp: 0.45 (DEF_KP = 45 x100)
* Ki: 0 (DEF_KI = 0 - hiện tại không dùng integral)
* Kd: 1.20 (DEF_KD = 120 x100)
* Output limit: -255 đến +255 (mặc định PID), có thể đặt lại trong App_Run
  * Scan mode: -SCAN_TEST_PWM_MAX=80 đến +80
  * Run mode: -g_spd_max đến +g_spd_max
* Integral limit: 20000 (PID_INTEGRAL_MAX)
* Derivative filter: LPF shift 2 (PID_D_FILTER_SHIFT=2)
  * d_filt += (derr - d_filt) >> 2

### Logic điều khiển

* Dynamic speed: Có (base = g_spd_base - corner_slow_factor)
* Dead-zone compensation: Có (motor_map: map tuyến tính)
* PWM mapping: Tuyến tính: PWM = DEAD + (255-DEAD) * |input| / 255
* Slew-rate limit: Có
  * Cùng hướng: MOTOR_SLEW_STEP = 8
  * Đổi hướng: MOTOR_REV_SLEW_STEP = 5
* Acceleration control: Có (thông qua slew rate)
* Corner slow-down: Có (g_corner_slow = 55)
  * slow = abs_pos * corner_slow / 1000 (giới hạn 0..corner_slow)
  * base = g_spd_base - slow

### Công thức PID

* P = (kp_x100 * error) / 100
* I = (ki_x100 * integral) / 100
* D = (kd_x100 * d_filt) / 100
* output = P + I + D
* Anti-windup: conditional integration (chỉ tích phân khi output chưa bão hòa)
* Công thức tính derivative: d_filt += ((error - last_error) - d_filt) >> PID_D_FILTER_SHIFT
* Position calculation: Weighted average với trọng số khoảng cách

### Thông tin còn thiếu:

* Có adaptive PID: Không (PID tĩnh, system parameters cố định)
* Có feedforward: Không
* Có smoothing: Có (derivative filter LPF)

---

## 9. Junction / Ngã rẽ

### Logic hiện tại

* Mode:

  * MODE_STRAIGHT
  * MODE_LEFT
  * MODE_RIGHT

### Junction detect

* g_junc_outer = 360
* g_junc_inner = 300
* Pattern: L2 > outer && L1 > inner -> LEFT
* Pattern: R2 > outer && R1 > inner -> RIGHT
* Pattern: cả 2 -> CROSS
* Loại trừ finish line (tất cả sensor > finish_threshold)

### Turning

* Open-loop turning (không feedback từ sensor)
* turn_ticks = 40
* Turn duration = 200ms (40 × 5ms)
* Khi rẽ trái: motor trái = -(turn/2), motor phải = +turn
* Khi rẽ phải: motor trái = +turn, motor phải = -(turn/2)

### Finish detect

* finish_threshold = 650
* debounce = 3 lần (FINISH_DEBOUNCE)
* Tất cả 5 sensor đều > threshold -> finish

### Lost line

* timeout = 100ms (g_lost_time_x5ms = 20 × 5ms)
* search mode: quay tại chỗ (dùng g_last_position để quyết định hướng)
  * pos < 0 -> quay phải (tìm line về bên trái)
  * pos >= 0 -> quay trái (tìm line về bên phải)

### Thông tin còn thiếu:

* Tốc độ khi quay: g_spd_turn = 95 (quay tìm line) / 47 (motor trong khi rẽ)
* Điều kiện thoát turning: turn_ticks đếm xuống 0 (cố định)
* Có kiểm tra line sau khi quay: Không (open-loop)
* Có detect overshoot: ?
* Có timeout khi turning: Không (cố định turn_ticks)
* Pattern detect hiện tại: L2+L1 (trái), R2+R1 (phải), cả 4 (cross)
* Map sân thực tế: ?

---

## 10. Môi trường chạy

### Sân

* Line đen nền trắng
* Có:

  * Đoạn thẳng dài
  * Cua 90°
  * Cua 135°
  * Chữ U
  * Ngã rẽ

* Chất liệu sân: băng keo điện đen
* Độ phản quang: ?
* Ánh sáng môi trường: ?
* Có bóng đổ: ?
* Có line bị mờ: ?
* Độ rộng cua nhỏ nhất: ?
* Khoảng cách giữa các junction: ?

---

## 11. Hành vi & lỗi hiện tại

### Đã từng gặp

* Rung sau dead-zone compensation
* Oscillation khi cua
* Sensor đọc kiểu:

  * 852 852 49 852 852

### Thông tin còn thiếu:

* Video chạy thực tế: ?
* Serial log: ?
* PWM thực tế khi rung: ?
* Xe lệch trái hay phải: ?
* Tốc độ mất line: ?
* Góc cua gây lỗi nhiều nhất: ?
* Có hiện tượng rung cơ khí: ?
* Có slip bánh: ?
* Có reset MCU: ?
* Driver có nóng: ?

---

## 12. File firmware

* File chính: main.c, app.c, menu.c, motor.c, sensor.c, pid.c, oled.c, eeprom.c
* Header: robot.h
* Tài liệu: DOCUMENTATION.md, update.md
* Không có Makefile / build script trong source (dùng avr-gcc trực tiếp hoặc IDE)

---

## 13. Dữ liệu debug nên bổ sung

### Sensor log

Ví dụ:
pos=0.82 err=-0.12 L=120 R=180

### Video cần có

* Chạy thẳng
* Cua 90°
* Chữ U
* Junction
* Mất line

### Nên đo thêm

* Điện áp pin khi tải
* Dòng motor
* PWM khi mất line
* Thời gian recovery

---

## DANH SÁCH THÔNG SỐ KHÔNG XÁC ĐỊNH (ĐỂ TRỐNG - CẦN ĐO/ KIỂM TRA THỰC TẾ)

### 1. MCU
- [ ] Optimization level (không có Makefile)
- [ ] Brown-out enable
- [ ] Fuse bits

### 2. Driver động cơ
- [ ] Brake mode
- [ ] Driver cooling
- [ ] Có diode bảo vệ

### 3. Động cơ
- [ ] Loại bánh xe
- [ ] Chất liệu lốp
- [ ] Motor trái/phải có lệch tốc độ
- [ ] Có hiện tượng bánh trượt

### 4. Nguồn điện
- [ ] Có buck converter
- [ ] Dung lượng pin
- [ ] Pin cũ hay mới
- [ ] Điện áp khi robot chạy tải nặng

### 5. Cảm biến line
- [ ] Chiều cao sensor tới mặt sân
- [ ] Giá trị sensor thực tế trên nền trắng
- [ ] Giá trị sensor thực tế trên line đen
- [ ] Có hiện tượng nhiễu ánh sáng
- [ ] Có shield chống nhiễu

### 6. Timing hệ thống
- [ ] Thời gian đọc sensor (ADC synchronous)
- [ ] Thời gian update OLED (I2C)
- [ ] Loop jitter
- [ ] CPU usage ước lượng

### 8. PID
- [ ] Không có thông số nào để trống (đã điền đầy đủ từ code)

### 9. Junction
- [ ] Có detect overshoot
- [ ] Có timeout khi turning
- [ ] Map sân thực tế

### 10. Môi trường chạy
- [ ] Độ phản quang
- [ ] Ánh sáng môi trường
- [ ] Có bóng đổ
- [ ] Có line bị mờ
- [ ] Độ rộng cua nhỏ nhất
- [ ] Khoảng cách giữa các junction

### 11. Hành vi & lỗi
- [ ] Video chạy thực tế
- [ ] Serial log
- [ ] PWM thực tế khi rung
- [ ] Xe lệch trái hay phải
- [ ] Tốc độ mất line
- [ ] Góc cua gây lỗi nhiều nhất
- [ ] Có hiện tượng rung cơ khí
- [ ] Có slip bánh
- [ ] Có reset MCU
- [ ] Driver có nóng