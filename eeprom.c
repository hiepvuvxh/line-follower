/* =========================================================================
 * EEPROM_UTILS.C - TIEN ICH EEPROM VOI CHECKSUM VA CALIBRATION
 * Chuan: C89/C90
 * ========================================================================= */
#include "robot.h"
#include <avr/eeprom.h>

/* =========================================================================
 * NOI BO: doc/ghi phan calibration
 * ========================================================================= */
static void calib_write(uint16_t *min_v, uint16_t *max_v) {
    uint8_t  i;
    uint16_t addr;

    addr = EE_CAL_MIN_BASE;
    for (i = 0; i < SENSOR_COUNT; i++, addr += 2) {
        eeprom_update_word((uint16_t *)addr, min_v[i]);
    }
    addr = EE_CAL_MAX_BASE;
    for (i = 0; i < SENSOR_COUNT; i++, addr += 2) {
        eeprom_update_word((uint16_t *)addr, max_v[i]);
    }
}

static void calib_read(uint16_t *min_v, uint16_t *max_v) {
    uint8_t  i;
    uint16_t addr;

    addr = EE_CAL_MIN_BASE;
    for (i = 0; i < SENSOR_COUNT; i++, addr += 2) {
        min_v[i] = eeprom_read_word((uint16_t *)addr);
    }
    addr = EE_CAL_MAX_BASE;
    for (i = 0; i < SENSOR_COUNT; i++, addr += 2) {
        max_v[i] = eeprom_read_word((uint16_t *)addr);
    }
}

/* =========================================================================
 * NOI BO: doc/ghi thong so mo rong (dead_zone, corner_slow, turn_ticks,
 *          line_threshold, junc_outer, junc_inner, finish_threshold)
 * ========================================================================= */
static void extra_write(void) {
    eeprom_update_byte((uint8_t *)EE_DEAD_ZONE,      g_dead_zone);
    eeprom_update_byte((uint8_t *)EE_CORNER_SLOW,     g_corner_slow);
    eeprom_update_byte((uint8_t *)EE_TURN_TICKS,      g_turn_ticks);
    eeprom_update_word((uint16_t *)EE_LINE_THRESHOLD, g_line_threshold);
    eeprom_update_word((uint16_t *)EE_JUNC_OUTER,     g_junc_outer);
    eeprom_update_word((uint16_t *)EE_JUNC_INNER,     g_junc_inner);
    eeprom_update_word((uint16_t *)EE_FINISH_THRESH,  g_finish_threshold);
}

static void extra_read(void) {
    g_dead_zone       = eeprom_read_byte((uint8_t *)EE_DEAD_ZONE);
    g_corner_slow      = eeprom_read_byte((uint8_t *)EE_CORNER_SLOW);
    g_turn_ticks       = eeprom_read_byte((uint8_t *)EE_TURN_TICKS);
    g_line_threshold   = eeprom_read_word((uint16_t *)EE_LINE_THRESHOLD);
    g_junc_outer       = eeprom_read_word((uint16_t *)EE_JUNC_OUTER);
    g_junc_inner       = eeprom_read_word((uint16_t *)EE_JUNC_INNER);
    g_finish_threshold = eeprom_read_word((uint16_t *)EE_FINISH_THRESH);
}

/* =========================================================================
 * CHECKSUM XOR tren toan bo vung du lieu (0x00 den EE_CHECKSUM-1)
 * ========================================================================= */
uint8_t EEPROM_CalculateChecksum(void) {
    uint8_t  cs = 0;
    uint16_t i;
    for (i = 0; i < EE_CHECKSUM; i++) {
        cs ^= eeprom_read_byte((uint8_t *)i);
    }
    return cs;
}

/* Kiem tra magic byte va checksum */
uint8_t EEPROM_Verify(void) {
    if (eeprom_read_byte((uint8_t *)EE_MAGIC_ADDR) != EE_MAGIC_VAL) return 0;
    return (eeprom_read_byte((uint8_t *)EE_CHECKSUM)
            == EEPROM_CalculateChecksum()) ? 1 : 0;
}

/* =========================================================================
 * Luu chi phan calibration (min/max sensor).
 * Goi sau khi calibrate xong, KHONG luu PID/SPEED/OPTIONS.
 * ========================================================================= */
void EEPROM_SaveCalibration(uint16_t *min_v, uint16_t *max_v) {
    /* Dam bao magic byte ton tai truoc khi tinh checksum */
    eeprom_update_byte((uint8_t *)EE_MAGIC_ADDR, EE_MAGIC_VAL);
    eeprom_update_byte((uint8_t *)0x01, 0x00); /* byte dem on dinh */
    /* Luu PID/SPEED/OPTIONS de tranh doc ra gia tri rac */
    eeprom_update_word((uint16_t *)EE_KP,        (uint16_t)g_kp);
    eeprom_update_word((uint16_t *)EE_KI,        (uint16_t)g_ki);
    eeprom_update_word((uint16_t *)EE_KD,        (uint16_t)g_kd);
    eeprom_update_word((uint16_t *)EE_SPD_MAX,   g_spd_max);
    eeprom_update_word((uint16_t *)EE_SPD_BASE,  g_spd_base);
    eeprom_update_word((uint16_t *)EE_SPD_TURN,  g_spd_turn);
    eeprom_update_byte((uint8_t *)EE_COLOR_MODE, g_color_mode);
    eeprom_update_byte((uint8_t *)EE_LINE_MODE,  g_line_mode);
    eeprom_update_byte((uint8_t *)EE_LOST_TIME,  g_lost_time_x5ms);
    eeprom_update_byte((uint8_t *)EE_FINISH_EN,  g_finish_detect);
    extra_write();
    calib_write(min_v, max_v);
    eeprom_update_byte((uint8_t *)EE_CHECKSUM, EEPROM_CalculateChecksum());
}

void EEPROM_LoadCalibration(uint16_t *min_v, uint16_t *max_v) {
    calib_read(min_v, max_v);
}

/* =========================================================================
 * Luu TAT CA cau hinh (PID + SPEED + OPTIONS + Calibration + EXTRA).
 * Chi goi khi user nhan "Save Config".
 * ========================================================================= */
void EEPROM_SaveAll(uint32_t kp, uint32_t ki, uint32_t kd,
                    uint16_t spd_max, uint16_t spd_base, uint16_t spd_turn,
                    uint8_t color_mode, uint8_t line_mode,
                    uint8_t lost_time, uint8_t finish_en,
                    uint16_t *min_v, uint16_t *max_v) {
    eeprom_update_byte((uint8_t *)EE_MAGIC_ADDR, EE_MAGIC_VAL);
    eeprom_update_byte((uint8_t *)0x01, 0x00);
    eeprom_update_word((uint16_t *)EE_KP,        (uint16_t)kp);
    eeprom_update_word((uint16_t *)EE_KI,        (uint16_t)ki);
    eeprom_update_word((uint16_t *)EE_KD,        (uint16_t)kd);
    eeprom_update_word((uint16_t *)EE_SPD_MAX,   spd_max);
    eeprom_update_word((uint16_t *)EE_SPD_BASE,  spd_base);
    eeprom_update_word((uint16_t *)EE_SPD_TURN,  spd_turn);
    eeprom_update_byte((uint8_t *)EE_COLOR_MODE, color_mode);
    eeprom_update_byte((uint8_t *)EE_LINE_MODE,  line_mode);
    eeprom_update_byte((uint8_t *)EE_LOST_TIME,  lost_time);
    eeprom_update_byte((uint8_t *)EE_FINISH_EN,  finish_en);
    extra_write();
    calib_write(min_v, max_v);
    eeprom_update_byte((uint8_t *)EE_CHECKSUM, EEPROM_CalculateChecksum());
}

/* Load TAT CA cau hinh. Tra ve 1 neu hop le, 0 neu EEPROM chua co du lieu. */
uint8_t EEPROM_LoadAll(uint32_t *kp, uint32_t *ki, uint32_t *kd,
                       uint16_t *spd_max, uint16_t *spd_base, uint16_t *spd_turn,
                       uint8_t *color_mode, uint8_t *line_mode,
                       uint8_t *lost_time, uint8_t *finish_en,
                       uint16_t *min_v, uint16_t *max_v) {
    if (!EEPROM_Verify()) return 0;

    *kp         = eeprom_read_word((uint16_t *)EE_KP);
    *ki         = eeprom_read_word((uint16_t *)EE_KI);
    *kd         = eeprom_read_word((uint16_t *)EE_KD);
    *spd_max    = eeprom_read_word((uint16_t *)EE_SPD_MAX);
    *spd_base   = eeprom_read_word((uint16_t *)EE_SPD_BASE);
    *spd_turn   = eeprom_read_word((uint16_t *)EE_SPD_TURN);
    *color_mode = eeprom_read_byte((uint8_t *)EE_COLOR_MODE);
    *line_mode  = eeprom_read_byte((uint8_t *)EE_LINE_MODE);
    *lost_time  = eeprom_read_byte((uint8_t *)EE_LOST_TIME);
    *finish_en  = eeprom_read_byte((uint8_t *)EE_FINISH_EN);
    extra_read();
    calib_read(min_v, max_v);
    return 1;
}