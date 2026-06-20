/* =========================================================================
 * APP.C - LOGIC UNG DUNG: CALIBRATE, RUN, VIEW SENSORS
 * Chuan: C89/C90
 * ========================================================================= */
#include "robot.h"
#include <avr/interrupt.h>

/* Chu ky LED nhap nhay khi chay (vong lap x5ms ~ 100ms) */
#define RUN_LED_PERIOD   20U
/* Chu ky cap nhat man hinh khi chay (vong lap x5ms ~ 100ms) */
#define RUN_DISP_PERIOD  20U

/* =========================================================================
 * BIEN TOAN CUC (chia se voi menu.c)
 * ========================================================================= */
uint32_t g_kp   = DEF_KP;
uint32_t g_ki   = DEF_KI;
uint32_t g_kd   = DEF_KD;

uint16_t g_spd_max  = DEF_SPD_MAX;
uint16_t g_spd_base = DEF_SPD_BASE;
uint16_t g_spd_turn = DEF_SPD_TURN;

uint8_t  g_color_mode     = DEF_COLOR_MODE;
uint8_t  g_dark_line      = 1;
uint8_t  g_line_mode      = MODE_STRAIGHT;
uint8_t  g_lost_time_x5ms = DEF_LOST_TIME;
uint8_t  g_finish_detect  = 1;

/* Thong so mo rong - co the dieu chinh qua menu */
uint8_t  g_dead_zone       = DEF_DEAD_ZONE;
uint8_t  g_corner_slow     = DEF_CORNER_SLOW;
uint8_t  g_turn_ticks      = DEF_TURN_TICKS;
uint16_t g_line_threshold  = DEF_LINE_THRESHOLD;
uint16_t g_junc_outer      = DEF_JUNC_OUTER;
uint16_t g_junc_inner      = DEF_JUNC_INNER;
uint16_t g_finish_threshold = DEF_FINISH_THRESH;

/* Gia tri calibrate mac dinh: chua calibrate */
uint16_t g_smin[SENSOR_COUNT] = {1023, 1023, 1023, 1023, 1023};
uint16_t g_smax[SENSOR_COUNT] = {0, 0, 0, 0, 0};

static volatile uint32_t g_ms_ticks = 0;

ISR(TIMER2_COMP_vect) {
    g_ms_ticks++;
}

void SysTick_Init(void) {
    TCCR2 = (1 << WGM21) | (1 << CS22);
    OCR2 = 249;
    TIMSK |= (1 << OCIE2);
}

uint32_t SysTick_Millis(void) {
    uint32_t now;
    uint8_t sreg;

    sreg = SREG;
    cli();
    now = g_ms_ticks;
    SREG = sreg;
    return now;
}

uint8_t SysTick_Elapsed(uint32_t *stamp, uint16_t period_ms) {
    uint32_t now;

    now = SysTick_Millis();
    if ((uint32_t)(now - *stamp) >= period_ms) {
        *stamp = now;
        return 1;
    }
    return 0;
}

/* =========================================================================
 * TIEN ICH CHUOI
 * ========================================================================= */

/* Chuyen uint16_t thanh chuoi, padding space ben phai
 * VD: u16_to_str(42, buf, 4) -> "42  " */
void u16_to_str(uint16_t n, char *buf, uint8_t pad) {
    char    rev[6];
    uint8_t rlen = 0;
    uint8_t len  = 0;

    if (n == 0) {
        rev[rlen++] = '0';
    } else {
        while (n > 0) {
            rev[rlen++] = (char)('0' + (uint8_t)(n % 10));
            n /= 10;
        }
    }
    while (rlen > 0) { buf[len++] = rev[--rlen]; }
    while (len < pad) { buf[len++] = ' '; }
    buf[len] = '\0';
}

/* Chuyen gia tri x10 thanh chuoi thap phan 1 chu so
 * VD: f_to_str(155, buf) -> "15.5  " (6 ky tu + null)
 * buf phai co it nhat 8 byte */
void f_to_str(uint32_t nx100, char *buf) {
    uint8_t len = 0;
    uint8_t ip; /* integer part */

    ip = (uint8_t)(nx100 / 100);
    buf[len++] = (char)('0' + (ip / 10));
    buf[len++] = (char)('0' + (ip % 10));
    buf[len++] = '.';
    buf[len++] = (char)('0' + (uint8_t)((nx100 / 10) % 10));
    buf[len++] = (char)('0' + (uint8_t)(nx100 % 10));
    buf[len]   = '\0';
    while (len < 7) { buf[len++] = ' '; }
    buf[7] = '\0';
}

/* =========================================================================
 * NUT NHAN
 * ========================================================================= */

/* Kiem tra nhanh (khong debounce) - dung trong loop chay robot */
uint8_t btn_pressed(uint8_t pin) {
    return !(BTN_PIN & (1 << pin));
}

/* Doc nut nhan co debounce va cho nha - dung trong menu */
uint8_t get_btn(void) {
    static uint8_t last_raw = KEY_NONE;
    static uint8_t stable = KEY_NONE;
    static uint8_t reported = 0;
    static uint32_t t_change = 0;
    uint8_t raw;

    raw = KEY_NONE;
    if (!(BTN_PIN & (1 << BTN_UP))) {
        raw = KEY_UP;
    } else if (!(BTN_PIN & (1 << BTN_DOWN))) {
        raw = KEY_DOWN;
    } else if (!(BTN_PIN & (1 << BTN_SEL))) {
        raw = KEY_SEL;
    } else if (!(BTN_PIN & (1 << BTN_BACK))) {
        raw = KEY_BACK;
    }

    if (raw != last_raw) {
        last_raw = raw;
        t_change = SysTick_Millis();
    }

    if ((uint32_t)(SysTick_Millis() - t_change) >= 20U && raw != stable) {
        stable = raw;
        if (stable == KEY_NONE) {
            reported = 0;
        }
    }

    if (stable != KEY_NONE && !reported) {
        reported = 1;
        return stable;
    }
    return KEY_NONE;
}

/* =========================================================================
 * EEPROM SAVE / LOAD
 * Luu y: App_EepromSave() chi duoc goi khi user nhan "Save Config" trong menu.
 *        App_Calibrate() KHONG tu dong luu toan bo config, chi luu calibration.
 * ========================================================================= */
void App_EepromSave(void) {
    EEPROM_SaveAll(g_kp, g_ki, g_kd,
                   g_spd_max, g_spd_base, g_spd_turn,
                   g_color_mode, g_line_mode,
                   g_lost_time_x5ms, g_finish_detect,
                   g_smin, g_smax);
}

void App_EepromLoad(void) {
    uint8_t ok;

#if CALIB_PROTEUS
    /* --- CHE DO PROTEUS: dung gia tri calibrate cung --- */
    g_kp              = DEF_KP;
    g_ki              = DEF_KI;
    g_kd              = DEF_KD;
    g_spd_max         = DEF_SPD_MAX;
    g_spd_base        = DEF_SPD_BASE;
    g_spd_turn        = DEF_SPD_TURN;
    g_color_mode      = DEF_COLOR_MODE;
    g_line_mode       = MODE_STRAIGHT;
    g_lost_time_x5ms  = DEF_LOST_TIME;
    g_finish_detect   = 1;
    g_dead_zone       = DEF_DEAD_ZONE;
    g_corner_slow     = DEF_CORNER_SLOW;
    g_turn_ticks      = DEF_TURN_TICKS;
    g_line_threshold  = DEF_LINE_THRESHOLD;
    g_junc_outer      = DEF_JUNC_OUTER;
    g_junc_inner      = DEF_JUNC_INNER;
    g_finish_threshold = DEF_FINISH_THRESH;
    g_smin[0] = PROTO_SMIN_0; g_smin[1] = PROTO_SMIN_1;
    g_smin[2] = PROTO_SMIN_2; g_smin[3] = PROTO_SMIN_3;
    g_smin[4] = PROTO_SMIN_4;
    g_smax[0] = PROTO_SMAX_0; g_smax[1] = PROTO_SMAX_1;
    g_smax[2] = PROTO_SMAX_2; g_smax[3] = PROTO_SMAX_3;
    g_smax[4] = PROTO_SMAX_4;
    g_dark_line = 1; /* line toi */
    return;
#endif

    ok = EEPROM_LoadAll(&g_kp, &g_ki, &g_kd,
                        &g_spd_max, &g_spd_base, &g_spd_turn,
                        &g_color_mode, &g_line_mode,
                        &g_lost_time_x5ms, &g_finish_detect,
                        g_smin, g_smax);

    if (!ok) {
        /* EEPROM chua co du lieu hop le: giu gia tri mac dinh */
        g_kp              = DEF_KP;
        g_ki              = DEF_KI;
        g_kd              = DEF_KD;
        g_spd_max         = DEF_SPD_MAX;
        g_spd_base        = DEF_SPD_BASE;
        g_spd_turn        = DEF_SPD_TURN;
        g_color_mode      = DEF_COLOR_MODE;
        g_line_mode       = MODE_STRAIGHT;
        g_lost_time_x5ms  = DEF_LOST_TIME;
        g_finish_detect   = 1;
        g_dead_zone       = DEF_DEAD_ZONE;
        g_corner_slow     = DEF_CORNER_SLOW;
        g_turn_ticks      = DEF_TURN_TICKS;
        g_line_threshold  = DEF_LINE_THRESHOLD;
        g_junc_outer      = DEF_JUNC_OUTER;
        g_junc_inner      = DEF_JUNC_INNER;
        g_finish_threshold = DEF_FINISH_THRESH;
    }

    /* Xac dinh mau line sau khi load */
    if (g_color_mode == COLOR_AUTO) {
        g_dark_line = Sensor_AutoDetectColor(g_smin, g_smax);
    } else {
        g_dark_line = (g_color_mode == COLOR_DARK) ? 1 : 0;
    }
}

/* =========================================================================
 * CALIBRATE SENSOR
 * Robot quay phai 1.5s roi quay trai 1.5s, ghi min/max sensor.
 * Sau khi xong: luu calibration vao EEPROM (chi phan min/max sensor).
 * Cac thong so PID/SPEED/OPTIONS chi luu khi user nhan "Save Config".
 * ========================================================================= */
void App_Calibrate(void) {
    uint16_t raw[SENSOR_COUNT];
    uint16_t n, i;
    uint8_t  aborted = 0;
    uint32_t stamp;

    LED_STATUS_ON();

    for (i = 0; i < SENSOR_COUNT; i++) {
        g_smin[i] = 1023;
        g_smax[i] = 0;
    }

    OLED_Clear();
    OLED_Str(0, 10, "-- CALIBRATE --");
    OLED_Str(2,  0, "Quay phai...");
    OLED_Str(7,  0, "[BACK] dung");

    Motor_Left( (int16_t)CALIB_SPEED);
    Motor_Right(-(int16_t)CALIB_SPEED);
    stamp = SysTick_Millis();

    for (n = 0; n < CALIB_CYCLES && !aborted; n++) {
        while (!SysTick_Elapsed(&stamp, 10U)) {
            if (get_btn() == KEY_BACK) { aborted = 1; break; }
            Motor_Update();
        }
        if (aborted) { break; }
        if (n % 10 == 0) { LED_STATUS_TOGGLE(); }
        Sensor_ReadRaw(raw);
        for (i = 0; i < SENSOR_COUNT; i++) {
            if (raw[i] < g_smin[i]) g_smin[i] = raw[i];
            if (raw[i] > g_smax[i]) g_smax[i] = raw[i];
        }
    }

    if (!aborted) {
        OLED_Str(2, 0, "Quay trai...  ");
        Motor_Left(-(int16_t)CALIB_SPEED);
        Motor_Right( (int16_t)CALIB_SPEED);
        stamp = SysTick_Millis();

        for (n = 0; n < CALIB_CYCLES && !aborted; n++) {
            while (!SysTick_Elapsed(&stamp, 10U)) {
                if (get_btn() == KEY_BACK) { aborted = 1; break; }
                Motor_Update();
            }
            if (aborted) { break; }
            if (n % 10 == 0) { LED_STATUS_TOGGLE(); }
            Sensor_ReadRaw(raw);
            for (i = 0; i < SENSOR_COUNT; i++) {
                if (raw[i] < g_smin[i]) g_smin[i] = raw[i];
                if (raw[i] > g_smax[i]) g_smax[i] = raw[i];
            }
        }
    }

    Motor_Stop();
    LED_STATUS_ON();

    /* Xac dinh mau line tu du lieu calibrate moi */
    if (g_color_mode == COLOR_AUTO) {
        g_dark_line = Sensor_AutoDetectColor(g_smin, g_smax);
    } else {
        g_dark_line = (g_color_mode == COLOR_DARK) ? 1 : 0;
    }

    /* Chi luu phan calibration (min/max sensor) vao EEPROM */
    EEPROM_SaveCalibration(g_smin, g_smax);

    OLED_Clear();
    if (aborted) {
        OLED_Str(3, 15, "CALIB ABORTED");
    } else {
        OLED_Str(2, 20, "CALIB DONE!");
        OLED_Str(4, 10, "Saved to EEPROM");
    }
    stamp = SysTick_Millis();
    while ((uint32_t)(SysTick_Millis() - stamp) < 800U) {
        if (get_btn() == KEY_BACK) { break; }
    }
}

/* =========================================================================
 * VIEW VALUES - HIEN THI MIN/MAX CALIBRATION
 * BACK: thoat
 * ========================================================================= */
void App_ViewSensors(void) {
    uint8_t  i, btn;
    char     buf[6];

    OLED_Clear();
    OLED_Str(0, 30, "-- VIEW VALUES --");

    /* Header: can theo cot data */
    OLED_Str(1, 0,  "S");
    OLED_Str(1, 48, "Min");
    OLED_Str(1, 84, "Max");
    for (i = 0; i < SENSOR_COUNT; i++) {
        /* Cot A: "0:"  o col 0 */
        u16_to_str(i, buf, 1);
        OLED_Str(2 + i, 0, buf);
        OLED_Str(2 + i, 12, ":");

        /* Cot B: Min  o col 48 */
        u16_to_str(g_smin[i], buf, 4);
        OLED_Str(2 + i, 48, buf);

        /* Cot C: Max  o col 84 */
        u16_to_str(g_smax[i], buf, 4);
        OLED_Str(2 + i, 84, buf);
    }
    OLED_Str(7, 20, "[BACK] thoat");

    while (1) {
        btn = get_btn();
        if (btn == KEY_BACK) { break; }
    }
}

/* =========================================================================
 * VIEW READINGS - GIA TRI ANALOG + B/W INDICATOR
 * SEL: chuyen giua Raw (0-1023) va Calibrated (0-1000)
 * BACK: thoat
 * ========================================================================= */
void App_ViewReadings(void) {
    uint16_t raw[SENSOR_COUNT];
    uint16_t cal[SENSOR_COUNT];
    uint16_t old_val[SENSOR_COUNT];
    uint8_t  i, mode, btn, first_draw;
    char     buf[6];
    uint8_t  on_line;
    uint32_t stamp;

    for (i = 0; i < SENSOR_COUNT; i++) { old_val[i] = 0xFFFF; }
    mode       = 0;
    first_draw = 1;

    OLED_Clear();
    OLED_Str(0, 20, "-- READINGS --");
    stamp = SysTick_Millis();

    while (1) {
        btn = get_btn();
        if (btn == KEY_BACK) { break; }
        if (btn == KEY_SEL) {
            mode = !mode;
            first_draw = 1;
            for (i = 0; i < SENSOR_COUNT; i++) { old_val[i] = 0xFFFF; }
            OLED_Clear();
            OLED_Str(0, 20, "-- READINGS --");
        }
        if (!SysTick_Elapsed(&stamp, 50U)) {
            continue;
        }

        if (mode == 0) {
            /* Mode 0: Raw ADC (0-1023) + B/W */
            Sensor_ReadRaw(raw);
            if (first_draw) {
                OLED_Str(1, 0,  "S");
                OLED_Str(1, 48, "Raw");
                OLED_Str(1, 84, "D");
                for (i = 0; i < SENSOR_COUNT; i++) {
                    u16_to_str(i, buf, 1);
                    OLED_Str(2 + i, 0, buf);
                    OLED_Str(2 + i, 12, ":");
                }
                first_draw = 0;
            }
            for (i = 0; i < SENSOR_COUNT; i++) {
                if (raw[i] != old_val[i]) {
                    u16_to_str(raw[i], buf, 4);
                    OLED_Str(2 + i, 48, buf);

                    /* Xac dinh B/W: so voi LINE_THRESHOLD */
                    /* Can tinh calibrated + sensor_val de biet trang thai */
                    Sensor_ReadCalibrated(cal, g_smin, g_smax);
                    if (g_dark_line) {
                        on_line = raw[i] < (uint16_t)((g_smin[i] + g_smax[i]) / 2)
                                  ? 1 : 0;
                    } else {
                        on_line = raw[i] > (uint16_t)((g_smin[i] + g_smax[i]) / 2)
                                  ? 1 : 0;
                    }
                    OLED_Str(2 + i, 84, on_line ? "1" : "0");
                    old_val[i] = raw[i];
                }
            }
        } else {
            /* Mode 1: Calibrated (0-1000) + B/W dung LINE_THRESHOLD */
            Sensor_ReadCalibrated(cal, g_smin, g_smax);
            if (first_draw) {
                OLED_Str(1, 0,  "S");
                OLED_Str(1, 48, "Cal");
                OLED_Str(1, 84, "D");
                for (i = 0; i < SENSOR_COUNT; i++) {
                    u16_to_str(i, buf, 1);
                    OLED_Str(2 + i, 0, buf);
                    OLED_Str(2 + i, 12, ":");
                }
                first_draw = 0;
            }
            for (i = 0; i < SENSOR_COUNT; i++) {
                if (cal[i] != old_val[i]) {
                    u16_to_str(cal[i], buf, 4);
                    OLED_Str(2 + i, 48, buf);

                    /* Dung sensor_val(cal[i], g_dark_line) so LINE_THRESHOLD */
                    {
                        uint16_t sv = g_dark_line ? (uint16_t)(1000U - cal[i]) : cal[i];
                        OLED_Str(2 + i, 84, (sv > 200U) ? "1" : "0");
                    }
                    old_val[i] = cal[i];
                }
            }
        }
    }
}

/* =========================================================================
 * HELPER: Hien thi so co dau len OLED
 * ========================================================================= */
static void disp_signed(uint8_t page, uint8_t col, int16_t val, uint8_t w) {
    char buf[8];
    if (val < 0) { buf[0] = '-'; u16_to_str((uint16_t)(-val), buf + 1, w); }
    else         { buf[0] = '+'; u16_to_str((uint16_t)val,    buf + 1, w); }
    OLED_Str(page, col, buf);
}

/* =========================================================================
 * APP_RUN - CHAY ROBOT VOI 2 GIAI DOAN
 *
 * Giai doan 1 - SCAN (xe dung yen, hien thi thong so PID realtime):
 *   SEL  -> chuyen sang giai doan 2 (chay that)
 *   BACK -> thoat ve menu
 *
 * Giai doan 2 - RUN (xe chay that):
 *   BACK -> dung robot va thoat
 *
 * Luu y: g_kp/ki/kd/spd_* la bien toan cuc, duoc doc truc tiep.
 *        Moi lan vao App_Run(), PID duoc khoi tao lai voi gia tri hien tai.
 * ========================================================================= */
void App_Run(void) {
    PID_t    pid;
    uint16_t cal[SENSOR_COUNT];
    int16_t  pos, correction, spd_l, spd_r;
    int16_t  abs_pos;
    int16_t  slow;
    int16_t  base;
    int16_t  dP;
    int16_t  dI;
    int16_t  dD;
    char     buf[8];
    uint16_t lost     = 0;
    uint8_t  junction = JUNCTION_NONE;
    uint8_t  btn;
    uint8_t  on_line;
    uint8_t  turn_ticks = 0;
    uint32_t t_control;
    uint32_t t_oled;
    uint32_t t_led;

    /* Bien luu gia tri cu de chi update OLED khi thay doi */
    int16_t  old_pos   = 32767;
    int16_t  old_spd_l = 32767;
    int16_t  old_spd_r = 32767;
    uint8_t  old_junc  = 0xFF;

    LED_STATUS_ON();

    /* Xac dinh mau line */
    if (g_color_mode == COLOR_AUTO) {
        g_dark_line = Sensor_AutoDetectColor(g_smin, g_smax);
    } else {
        g_dark_line = (g_color_mode == COLOR_DARK) ? 1 : 0;
    }

    /* Khoi tao PID voi thong so hien tai (g_kp/ki/kd co the da chinh qua menu) */
    PID_Init(&pid, g_kp, g_ki, g_kd);
    PID_SetLimits(&pid, -(int16_t)g_spd_max, (int16_t)g_spd_max);
    Sensor_ResetState();
    Motor_ResetSlew();
    Motor_Stop();

    /* -----------------------------------------------------------------------
     * GIAI DOAN 1: SCAN - xe dung yen, hien thi thong so va PID realtime
     * ----------------------------------------------------------------------- */
    OLED_Clear();

    /* Dong tham so co dinh - chi ve 1 lan */
    OLED_Str(0, 0, "Kp:"); f_to_str(g_kp, buf); OLED_Str(0, 18, buf);
    OLED_Str(0, 60, "Ki:"); f_to_str(g_ki, buf); OLED_Str(0, 78, buf);
    OLED_Str(1, 0, "Kd:"); f_to_str(g_kd, buf); OLED_Str(1, 18, buf);
    OLED_Str(1, 60, "Col:"); OLED_Str(1, 84, g_dark_line ? "Drk" : "Lgt");
    OLED_Str(2, 0, "Bas:"); u16_to_str(g_spd_base, buf, 3); OLED_Str(2, 24, buf);
    OLED_Str(2, 54, "Trn:"); u16_to_str(g_spd_turn, buf, 3); OLED_Str(2, 78, buf);

    /* Nhan cac truong dong */
    OLED_Str(3, 0, "Pos:      P:    ");
    OLED_Str(4, 0, "I:        D:    ");
    OLED_Str(5, 0, "L:        R:    ");
    OLED_Str(7, 0, "[SEL]Run [B]Quit");

    t_control = SysTick_Millis();
    t_oled = t_control;
    t_led = t_control;

    while (1) {
        btn = get_btn();
        if (btn == KEY_BACK) { Motor_Stop(); return; }
        if (btn == KEY_SEL)  { break; }

        if (SysTick_Elapsed(&t_led, LED_RUN_PERIOD_MS)) {
            LED_STATUS_TOGGLE();
        }
        if (!SysTick_Elapsed(&t_control, CONTROL_PERIOD_MS)) {
            continue;
        }
        Sensor_ReadCalibrated(cal, g_smin, g_smax);
        pos = Sensor_OnLine(cal, g_dark_line)
              ? Sensor_GetPosition(cal, g_dark_line) : 0;

        correction = PID_Compute(&pid, pos);
        spd_l = CLAMP((int16_t)(0 - correction),
                      -(int16_t)SCAN_TEST_PWM_MAX, (int16_t)SCAN_TEST_PWM_MAX);
        spd_r = CLAMP((int16_t)(0 + correction),
                      -(int16_t)SCAN_TEST_PWM_MAX, (int16_t)SCAN_TEST_PWM_MAX);

        Motor_Left(spd_l);
        Motor_Right(spd_r);
        Motor_Update();

        if (SysTick_Elapsed(&t_oled, OLED_RUN_PERIOD_MS)) {
            if (pos != old_pos) {
                disp_signed(3, 24, pos, 4); old_pos = pos;
            }
            dP = (int16_t)(((int32_t)pid.kp_x100 * pos) / 100);
            dI = (int16_t)CLAMP(
                ((int32_t)pid.ki_x100 * pid.integral) / 100, -32767L, 32767L);
            dD = (int16_t)(((int32_t)pid.kd_x100 * pid.d_filt) / 100);
            disp_signed(3, 72, dP, 4);
            disp_signed(4, 12, dI, 4);
            disp_signed(4, 72, dD, 4);
            if (spd_l != old_spd_l) {
                disp_signed(5, 12, spd_l, 3); old_spd_l = spd_l;
            }
            if (spd_r != old_spd_r) {
                disp_signed(5, 72, spd_r, 3); old_spd_r = spd_r;
            }
        }
    }

    /* -----------------------------------------------------------------------
     * GIAI DOAN 2: RUN - xe chay that
     * ----------------------------------------------------------------------- */
    PID_Reset(&pid);
    lost      = 0;
    turn_ticks = 0;
    old_pos   = 32767;
    old_spd_l = 32767;
    old_spd_r = 32767;
    old_junc  = 0xFF;

    OLED_Clear();
    OLED_Str(0, 20, "-- RUNNING --");
    OLED_Str(1, 0, "Pos:          ");
    OLED_Str(2, 0, "L:      R:    ");
    OLED_Str(3, 0, "             ");
    OLED_Str(7, 0, "[BACK] dung  ");

    t_control = SysTick_Millis();
    t_oled = t_control;
    t_led = t_control;

    while (1) {
        btn = get_btn();
        if (btn == KEY_BACK) { break; }

        if (SysTick_Elapsed(&t_led, LED_RUN_PERIOD_MS)) {
            LED_STATUS_TOGGLE();
        }
        if (!SysTick_Elapsed(&t_control, CONTROL_PERIOD_MS)) {
            continue;
        }

        Sensor_ReadCalibrated(cal, g_smin, g_smax);
        on_line = Sensor_OnLine(cal, g_dark_line);

        /* Kiem tra vach dich */
        if (g_finish_detect && Sensor_DetectFinishLine(cal, g_dark_line)) {
            Motor_Stop();
            LED_STATUS_OFF();
            OLED_Clear();
            OLED_Str(2, 20, "FINISH LINE!");
            OLED_Str(4, 30, "DETECTED");
            return;
        }

        /* Xu ly mat line */
        if (!on_line) {
            lost++;
            PID_Reset(&pid);
            pos = Sensor_GetLastPosition();
            /* Neu last_position = 0 (xe giua line truoc khi mat hoac chua thay line),
             * quet trai phai de tim line thay vi chi quay 1 huong */
            if (pos == 0) {
                /* Dung parity cua lost de luan phien quet trai/phai */
                if (lost & 1U) {
                    Motor_Left(-(int16_t)g_spd_turn);
                    Motor_Right((int16_t)g_spd_turn);
                } else {
                    Motor_Left((int16_t)g_spd_turn);
                    Motor_Right(-(int16_t)g_spd_turn);
                }
                /* Sau 1/2 thoi gian lost, dao chieu quet */
                if (lost > ((uint16_t)g_lost_time_x5ms / 2U)) {
                    lost = 0; /* Reset de quet huong nguoc lai */
                }
            } else if (pos < 0) {
                Motor_Left(-(int16_t)g_spd_turn);
                Motor_Right((int16_t)g_spd_turn);
            } else {
                Motor_Left((int16_t)g_spd_turn);
                Motor_Right(-(int16_t)g_spd_turn);
            }
            Motor_Update();
            if (lost >= (uint16_t)g_lost_time_x5ms &&
                SysTick_Elapsed(&t_oled, OLED_RUN_PERIOD_MS)) {
                OLED_Str(3, 0, "SEARCH LINE ");
            }
            continue;
        }
        lost = 0;

        /* Xu ly nga ba - Reset PID truoc moi junction tranh integral windup */
        junction = Sensor_DetectJunction(cal, g_dark_line);
        if (turn_ticks > 0) {
            turn_ticks--;
            if (g_line_mode == MODE_LEFT) {
                Motor_Left(-(int16_t)(g_spd_turn / 2U));
                Motor_Right((int16_t)g_spd_turn);
            } else {
                Motor_Left((int16_t)g_spd_turn);
                Motor_Right(-(int16_t)(g_spd_turn / 2U));
            }
            Motor_Update();
            continue;
        } else if (junction != JUNCTION_NONE) {
            PID_Reset(&pid);
            if (g_line_mode == MODE_LEFT &&
                (junction == JUNCTION_LEFT || junction == JUNCTION_CROSS)) {
                turn_ticks = g_turn_ticks;
                continue;
            }
            if (g_line_mode == MODE_RIGHT &&
                (junction == JUNCTION_RIGHT || junction == JUNCTION_CROSS)) {
                turn_ticks = g_turn_ticks;
                continue;
            }
            /* MODE_STRAIGHT: khong re, nhung da reset PID -> khong bi overshoot */
        }

        /* Tinh PID va dieu khien dong co
         * Scale position xuong de tranh PID saturation som.
         * Position [-1000..+1000] -> [-400..+400] */
        pos = (int16_t)((int32_t)Sensor_GetPosition(cal, g_dark_line) * POSITION_SCALE_DOWN / 1000L);
        correction = PID_Compute(&pid, pos);
        abs_pos = (pos < 0) ? (int16_t)(-pos) : pos;
        /* Corner slow: chi giam toc khi abs_pos vuot qua CORNER_SLOW_ERR (da scale xuong 400) */
        if (abs_pos > (int16_t)(CORNER_SLOW_ERR * POSITION_SCALE_DOWN / 1000L)) {
            slow = (int16_t)((int32_t)abs_pos * (int16_t)g_corner_slow / 1000L);
            slow = CLAMP(slow, 0, (int16_t)g_corner_slow);
        } else {
            slow = 0;
        }
        base = (int16_t)g_spd_base - slow;
        if (base < (int16_t)g_dead_zone + 20) {
            base = (int16_t)g_dead_zone + 20;
        }

        spd_l = CLAMP(base - correction,
                      -(int16_t)g_spd_max, (int16_t)g_spd_max);
        spd_r = CLAMP(base + correction,
                      -(int16_t)g_spd_max, (int16_t)g_spd_max);

        Motor_Left(spd_l);
        Motor_Right(spd_r);
        Motor_Update();

        /* Cap nhat OLED cham hon loop dieu khien de giam blocking I2C */
        if (SysTick_Elapsed(&t_oled, OLED_RUN_PERIOD_MS)) {
            if (pos != old_pos) {
                disp_signed(1, 24, pos, 5); old_pos = pos;
            }
            if (spd_l != old_spd_l) {
                disp_signed(2, 12, spd_l, 3); old_spd_l = spd_l;
            }
            if (spd_r != old_spd_r) {
                disp_signed(2, 66, spd_r, 3); old_spd_r = spd_r;
            }
            if (junction != old_junc) {
                if      (junction == JUNCTION_LEFT)  { OLED_Str(3, 0, "< JUNCTION   "); }
                else if (junction == JUNCTION_RIGHT) { OLED_Str(3, 0, "  JUNCTION > "); }
                else if (junction == JUNCTION_CROSS) { OLED_Str(3, 0, "< JUNCTION > "); }
                else                                 { OLED_Str(3, 0, "             "); }
                old_junc = junction;
            }
        }
    }

    Motor_Stop();
}