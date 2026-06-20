/* =========================================================================
 * ROBOT.H - HEADER TONG HOP CHO XE DO LINE
 * Vi dieu khien: ATmega32 @ 16MHz
 * Chuan: C89/C90
 * ========================================================================= */
#ifndef ROBOT_H
#define ROBOT_H

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#include <avr/io.h>
#include <stdint.h>

/* =========================================================================
 * CHAN DONG CO L298N
 * Timer0 OC0 (PB3) -> Motor Trai
 * Timer1 OC1A (PD5) -> Motor Phai
 * ========================================================================= */
#define MOTOR_LEFT_DDR    DDRB
#define MOTOR_LEFT_PORT   PORTB
#define MOTOR_LEFT_IN1    PB0
#define MOTOR_LEFT_IN2    PB1
#define MOTOR_LEFT_PWM    PB3   /* OC0 */

#define MOTOR_RIGHT_DDR   DDRD
#define MOTOR_RIGHT_PORT  PORTD
#define MOTOR_RIGHT_IN3   PD4
#define MOTOR_RIGHT_IN4   PD6
#define MOTOR_RIGHT_PWM   PD5   /* OC1A */

/* =========================================================================
 * CAM BIEN HONG NGOAI 5 MAT (ADC0-ADC4 / PA0-PA4)
 * Layout: [L2][L1][C][R1][R2]
 * ========================================================================= */
#define SENSOR_COUNT  5
#define SENSOR_L2     0
#define SENSOR_L1     1
#define SENSOR_C      2
#define SENSOR_R1     3
#define SENSOR_R2     4

/* =========================================================================
 * NUT NHAN (PORTB, pull-up noi bo) - Nhan = LOW
 * ========================================================================= */
#define BTN_DDR   DDRB
#define BTN_PORT  PORTB
#define BTN_PIN   PINB
#define BTN_UP    PB5
#define BTN_DOWN  PB4
#define BTN_SEL   PB6
#define BTN_BACK  PB7

/* =========================================================================
 * LED BAO TRANG THAI (PORTD)
 * ========================================================================= */
#define LED_DDR     DDRD
#define LED_PORT    PORTD
#define LED_POWER   PD2
#define LED_STATUS  PD3

#define LED_POWER_ON()      (LED_PORT |=  (1 << LED_POWER))
#define LED_POWER_OFF()     (LED_PORT &= ~(1 << LED_POWER))
#define LED_STATUS_ON()     (LED_PORT |=  (1 << LED_STATUS))
#define LED_STATUS_OFF()    (LED_PORT &= ~(1 << LED_STATUS))
#define LED_STATUS_TOGGLE() (LED_PORT ^=  (1 << LED_STATUS))

/* =========================================================================
 * HANG SO CHUNG
 * ========================================================================= */
#define KEY_NONE  0
#define KEY_UP    1
#define KEY_DOWN  2
#define KEY_SEL   3
#define KEY_BACK  4

#define COLOR_DARK   0
#define COLOR_LIGHT  1
#define COLOR_AUTO   2

#define MODE_STRAIGHT  0
#define MODE_LEFT      1
#define MODE_RIGHT     2

/* =========================================================================
 * GIA TRI MAC DINH
 * He so PID luu dang x10: Kp=15.5 -> DEF_KP=155
 * ========================================================================= */
#define DEF_KP              45U   /* Kp = 0.45 */
#define DEF_KI               0U   /* Ki = 0.0  */
#define DEF_KD             120U   /* Kd = 1.20 */
#define DEF_SPD_MAX        190U   /* PWM toi da */
#define DEF_SPD_BASE       125U   /* Toc do nen */
#define DEF_SPD_TURN        95U   /* Toc do quay / recovery */
#define DEF_DEAD_ZONE       40U   /* PWM toi thieu de motor quay (do thuc te: ~40) */
#define DEF_CORNER_SLOW     55U   /* Giam toc khi vao cua (Corner Slow) */
#define DEF_TURN_TICKS      40U   /* Thoi gian re: 40 x 5ms = 200ms */
#define DEF_LOST_TIME       20U   /* x5ms = 100ms */
#define DEF_COLOR_MODE      COLOR_DARK  /* Mac dinh: do line den tren nen trang */
#define DEF_LINE_THRESHOLD  180U  /* Nguong phat hien line */
#define DEF_JUNC_OUTER      360U  /* Nguong phat hien nga ba (sensor ngoai) */
#define DEF_JUNC_INNER      300U  /* Nguong phat hien nga ba (sensor trong) */
#define DEF_FINISH_THRESH   650U  /* Nguong phat hien vach dich */

/* =========================================================================
 * REAL-TIME SCHEDULING / CONTROL
 * ========================================================================= */
#define CONTROL_PERIOD_MS      5U
#define OLED_RUN_PERIOD_MS   100U
#define LED_RUN_PERIOD_MS    100U
#define MOTOR_SLEW_STEP        8
#define MOTOR_REV_SLEW_STEP    5
#define PID_D_FILTER_SHIFT     2
#define SENSOR_LPF_SHIFT       2
#define CORNER_SLOW_ERR      360
#define SCAN_TEST_PWM_MAX     80

/* =========================================================================
 * THAM SO CALIBRATE MAU CHO PROTEUS
 * Dat CALIB_PROTEUS = 1 de dung gia tri cung, = 0 de calibrate thuc te
 *
 * Gia tri mau: line toi (dark) tren nen sang
 *   smin: doc ADC khi sensor tren line toi (gia tri thap)
 *   smax: doc ADC khi sensor tren nen sang (gia tri cao)
 * ========================================================================= */
#define CALIB_PROTEUS   0     /* Doi thanh 1 khi mo phong Proteus */

#define PROTO_SMIN_0    20U
#define PROTO_SMIN_1    20U
#define PROTO_SMIN_2    20U
#define PROTO_SMIN_3    20U
#define PROTO_SMIN_4    20U

#define PROTO_SMAX_0    870U
#define PROTO_SMAX_1    870U
#define PROTO_SMAX_2    870U
#define PROTO_SMAX_3    870U
#define PROTO_SMAX_4    870U

/* =========================================================================
 * THAM SO CALIBRATE THUC TE
 * ========================================================================= */
#define CALIB_SPEED    150U
#define CALIB_CYCLES   150U   /* 150 x 10ms = 1.5s moi chieu */

/* =========================================================================
 * DIA CHI EEPROM
 * Layout (byte):
 *   0x00      : Magic byte (= EE_MAGIC_VAL)
 *   0x01      : Reserved = 0x00 (on dinh checksum)
 *   0x02-0x03 : Kp x10
 *   0x04-0x05 : Ki x10
 *   0x06-0x07 : Kd x10
 *   0x08-0x09 : Speed max
 *   0x0A-0x0B : Speed base
 *   0x0C-0x0D : Speed turn
 *   0x0E      : Color mode
 *   0x0F      : Line mode
 *   0x10      : Lost time x5ms
 *   0x11      : Finish detect enable
 *   0x12-0x1B : Cal min[5]  (5 x 2 byte)
 *   0x1C-0x25 : Cal max[5]  (5 x 2 byte)
 *   0x26      : Checksum XOR (CŨ)
 *   0x27      : Dead zone (Min PWM)
 *   0x28      : Corner slow
 *   0x29      : Turn ticks
 *   0x2A      : Line threshold
 *   0x2B      : Junction outer
 *   0x2C      : Junction inner
 *   0x2D      : Finish threshold
 *   0x2E      : Checksum XOR (MOI)
 * ========================================================================= */
#define EE_MAGIC_ADDR      0x00
#define EE_KP              0x02
#define EE_KI              0x04
#define EE_KD              0x06
#define EE_SPD_MAX         0x08
#define EE_SPD_BASE        0x0A
#define EE_SPD_TURN        0x0C
#define EE_COLOR_MODE      0x0E
#define EE_LINE_MODE       0x0F
#define EE_LOST_TIME       0x10
#define EE_FINISH_EN       0x11
#define EE_CAL_MIN_BASE    0x12
#define EE_CAL_MAX_BASE    0x1C
#define EE_CHECKSUM_OLD    0x26
#define EE_DEAD_ZONE       0x27
#define EE_CORNER_SLOW     0x28
#define EE_TURN_TICKS      0x29
#define EE_LINE_THRESHOLD  0x2A
#define EE_JUNC_OUTER      0x2B
#define EE_JUNC_INNER      0x2C
#define EE_FINISH_THRESH   0x2D
#define EE_CHECKSUM        0x2E
#define EE_MAGIC_VAL       0xAB

/* =========================================================================
 * PID
 * ========================================================================= */
#define PID_INTEGRAL_MAX  20000L

/* Scale position input cho PID: position range [-1000..+1000] duoc thu nho
 * xuong [-400..+400] de tranh saturation som.
 * P_max = Kp*0.45 * 400 / 100 = 180 < 190 (PID output limit).
 * Gia tri 40L = 40% cua 1000. */
#define POSITION_SCALE_DOWN  400L

typedef struct {
    uint32_t kp_x100;
    uint32_t ki_x100;
    uint32_t kd_x100;
    int16_t  last_error;
    int16_t  d_filt;
    int32_t  integral;
    int16_t  out_min;
    int16_t  out_max;
    uint8_t  initialized;
} PID_t;

/* =========================================================================
 * JUNCTION
 * ========================================================================= */
#define JUNCTION_NONE   0
#define JUNCTION_LEFT   1
#define JUNCTION_RIGHT  2
#define JUNCTION_CROSS  3

/* =========================================================================
 * TIEN ICH MACRO
 * ========================================================================= */
#define CLAMP(x, lo, hi)  ((x) < (lo) ? (lo) : ((x) > (hi) ? (hi) : (x)))

/* =========================================================================
 * MOTOR
 * ========================================================================= */
void    Motor_Init(void);
void    Motor_Left(int16_t speed);
void    Motor_Right(int16_t speed);
void    Motor_Stop(void);
void    Motor_Update(void);
void    Motor_ResetSlew(void);

/* =========================================================================
 * SENSOR
 * ========================================================================= */
void    Sensor_Init(void);
void    Sensor_ReadRaw(uint16_t *values);
void    Sensor_ReadCalibrated(uint16_t *values, uint16_t *min_v, uint16_t *max_v);
int16_t Sensor_GetPosition(uint16_t *cal, uint8_t is_dark_line);
uint8_t Sensor_OnLine(uint16_t *cal, uint8_t is_dark_line);
uint8_t Sensor_DetectJunction(uint16_t *cal, uint8_t is_dark_line);
uint8_t Sensor_AutoDetectColor(uint16_t *min_v, uint16_t *max_v);
uint8_t Sensor_DetectFinishLine(uint16_t *cal, uint8_t is_dark_line);
uint8_t Sensor_GetState(void);
void    Sensor_ResetState(void);
int16_t Sensor_GetLastPosition(void);
uint16_t Sensor_AdaptiveThreshold(uint16_t *cal, uint8_t is_dark_line);
void    Sensor_PrintValues(uint16_t *cal, uint8_t is_dark_line);

/* =========================================================================
 * PID
 * ========================================================================= */
void    PID_Init(PID_t *p, uint32_t kp, uint32_t ki, uint32_t kd);
int16_t PID_Compute(PID_t *p, int16_t error);
void    PID_Reset(PID_t *p);
void    PID_SetTunings(PID_t *p, uint32_t kp, uint32_t ki, uint32_t kd);
void    PID_SetLimits(PID_t *p, int16_t mn, int16_t mx);

/* =========================================================================
 * EEPROM
 * ========================================================================= */
uint8_t EEPROM_Verify(void);
uint8_t EEPROM_CalculateChecksum(void);
void    EEPROM_SaveCalibration(uint16_t *min_v, uint16_t *max_v);
void    EEPROM_LoadCalibration(uint16_t *min_v, uint16_t *max_v);
void    EEPROM_SaveAll(uint32_t kp, uint32_t ki, uint32_t kd,
                       uint16_t spd_max, uint16_t spd_base, uint16_t spd_turn,
                       uint8_t color_mode, uint8_t line_mode,
                       uint8_t lost_time, uint8_t finish_en,
                       uint16_t *min_v, uint16_t *max_v);
uint8_t EEPROM_LoadAll(uint32_t *kp, uint32_t *ki, uint32_t *kd,
                       uint16_t *spd_max, uint16_t *spd_base, uint16_t *spd_turn,
                       uint8_t *color_mode, uint8_t *line_mode,
                       uint8_t *lost_time, uint8_t *finish_en,
                       uint16_t *min_v, uint16_t *max_v);

/* =========================================================================
 * OLED
 * ========================================================================= */
void OLED_Init(void);
void OLED_Clear(void);
void OLED_Cursor(uint8_t page, uint8_t col);
void OLED_Str(uint8_t page, uint8_t col, const char *s);
void OLED_Bar(uint8_t page, uint8_t col, uint8_t pct);

/* =========================================================================
 * BIEN TOAN CUC (dinh nghia trong app.c, dung chung voi menu.c)
 * ========================================================================= */
extern uint32_t g_kp, g_ki, g_kd;
extern uint16_t g_spd_max, g_spd_base, g_spd_turn;
extern uint8_t  g_color_mode, g_dark_line, g_line_mode;
extern uint8_t  g_lost_time_x5ms, g_finish_detect;
extern uint8_t  g_dead_zone, g_corner_slow, g_turn_ticks;
extern uint16_t g_line_threshold, g_junc_outer, g_junc_inner, g_finish_threshold;
extern uint16_t g_smin[SENSOR_COUNT];
extern uint16_t g_smax[SENSOR_COUNT];

/* =========================================================================
 * TIEN ICH CHUOI
 * ========================================================================= */
void    u16_to_str(uint16_t n, char *buf, uint8_t pad);
void    f_to_str(uint32_t nx100, char *buf);

/* =========================================================================
 * NUT NHAN
 * ========================================================================= */
uint8_t btn_pressed(uint8_t pin);
uint8_t get_btn(void);

/* =========================================================================
 * SYSTEM TICK
 * ========================================================================= */
void     SysTick_Init(void);
uint32_t SysTick_Millis(void);
uint8_t  SysTick_Elapsed(uint32_t *stamp, uint16_t period_ms);

/* =========================================================================
 * APP
 * ========================================================================= */
void App_Calibrate(void);
void App_ViewSensors(void);
void App_ViewReadings(void);
void App_Run(void);
void App_EepromSave(void);
void App_EepromLoad(void);

/* =========================================================================
 * MENU (FSM)
 * ========================================================================= */
void Menu_Init(void);
void Menu_Loop(void);

#endif /* ROBOT_H */