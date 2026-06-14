/* =========================================================================
 * MENU.C - GIAO DIEN NGUOI DUNG (FSM)
 * Chuan: C89/C90
 *
 * Luu y quan trong:
 *   - Chinh sua PID/SPEED/OPTIONS thay doi truc tiep bien toan cuc (g_kp, v.v.)
 *   - Cac thay doi NAY SINH HIEU LUC NGAY khi vao App_Run()
 *   - Chi luu vao EEPROM khi user chon "Save Config" trong OPTIONS
 *
 * MENU LAYOUT:
 *   1. RUN ROBOT
 *   2. PID TUNING      -> Kp, Ki, Kd
 *   3. SPEED SET       -> Max Speed, Base Speed, Turn Speed, Min PWM, Slow Down
 *   4. THRESHOLD       -> On Line, Outer, Inner, Finish
 *   5. SENSORS         -> Calibrate, View Values, View Readings
 *   6. OPTIONS         -> Color, Mode, Finish, Turn Time, Lost Time, Save Config
 * ========================================================================= */
#include "robot.h"

/* Trang thai FSM */
#define ST_MAIN     0
#define ST_PID      1
#define ST_SPEED    2
#define ST_THRESH   3
#define ST_SENSORS  4
#define ST_OPTIONS  5

#define MAIN_ITEMS  6
#define PID_ITEMS   3
#define SPD_ITEMS   5
#define THR_ITEMS   4
#define SEN_ITEMS   3
#define OPT_ITEMS   6

/* Bien trang thai menu */
static uint8_t g_state    = ST_MAIN;
static uint8_t g_main_idx = 0;
static uint8_t g_sub_idx  = 0;
static uint8_t g_edit     = 0;
static uint8_t g_pid_digit = 0;
static uint8_t g_redraw   = 1;
static uint8_t g_clear    = 1;

/* =========================================================================
 * HELPER HIEN THI
 * ========================================================================= */
static const char *color_name(uint8_t mode) {
    if (mode == COLOR_DARK)  return "Dark ";
    if (mode == COLOR_LIGHT) return "Light";
    return "Auto ";
}

static const char *line_name(uint8_t mode) {
    if (mode == MODE_LEFT)  return "Left    ";
    if (mode == MODE_RIGHT) return "Right   ";
    return "Straight";
}

/* =========================================================================
 * RENDER UI
 * ========================================================================= */
static void render_pid_value(uint8_t row, uint8_t selected, uint32_t value,
                             uint8_t edit_active, uint8_t digit) {
    char buf[8];
    static const uint8_t DIGIT_COL[4] = {36, 42, 54, 60};
    uint8_t ir;

    (void)selected;

    f_to_str(value, buf);
    OLED_Str(row, 36, buf);

    /* Ve bar indicator digit dang chinh o hang ben duoi */
    if (edit_active) {
        ir = row + 1;
        OLED_Bar(ir, DIGIT_COL[digit], 85);
    }
}

static void render_ui(void) {
    char buf[8];
    if (g_clear) { OLED_Clear(); g_clear = 0; }

    switch (g_state) {

    case ST_MAIN:
        OLED_Str(0, 15, "-- MAIN MENU --");
        OLED_Str(1, 0, (g_main_idx == 0) ? "> 1.RUN ROBOT"     : "  1.RUN ROBOT");
        OLED_Str(2, 0, (g_main_idx == 1) ? "> 2.PID TUNING"    : "  2.PID TUNING");
        OLED_Str(3, 0, (g_main_idx == 2) ? "> 3.SPEED SET"     : "  3.SPEED SET");
        OLED_Str(4, 0, (g_main_idx == 3) ? "> 4.THRESHOLD"     : "  4.THRESHOLD");
        OLED_Str(5, 0, (g_main_idx == 4) ? "> 5.SENSORS"       : "  5.SENSORS");
        OLED_Str(6, 0, (g_main_idx == 5) ? "> 6.OPTIONS"       : "  6.OPTIONS");
        break;

    case ST_PID:
        OLED_Str(0, 10, "-- PID TUNING --");
        OLED_Str(2, 0, (g_sub_idx == 0) ? (g_edit ? ">>Kp:" : "> Kp:") : "  Kp:");
        render_pid_value(2, (g_sub_idx == 0), g_kp, g_edit, g_pid_digit);
        OLED_Str(4, 0, (g_sub_idx == 1) ? (g_edit ? ">>Ki:" : "> Ki:") : "  Ki:");
        render_pid_value(4, (g_sub_idx == 1), g_ki, g_edit, g_pid_digit);
        OLED_Str(6, 0, (g_sub_idx == 2) ? (g_edit ? ">>Kd:" : "> Kd:") : "  Kd:");
        render_pid_value(6, (g_sub_idx == 2), g_kd, g_edit, g_pid_digit);
        break;

    case ST_SPEED:
        OLED_Str(0, 10, "-- SPEED SET --");
        OLED_Str(1, 0, (g_sub_idx == 0) ? (g_edit ? ">>Max Speed :" : "> Max Speed :") : "  Max Speed :");
        u16_to_str(g_spd_max,  buf, 3); OLED_Str(1, 54, buf);
        OLED_Str(2, 0, (g_sub_idx == 1) ? (g_edit ? ">>Base Speed:" : "> Base Speed:") : "  Base Speed:");
        u16_to_str(g_spd_base, buf, 3); OLED_Str(2, 54, buf);
        OLED_Str(3, 0, (g_sub_idx == 2) ? (g_edit ? ">>Turn Speed:" : "> Turn Speed:") : "  Turn Speed:");
        u16_to_str(g_spd_turn, buf, 3); OLED_Str(3, 54, buf);
        OLED_Str(4, 0, (g_sub_idx == 3) ? (g_edit ? ">>Min PWM    :" : "> Min PWM    :") : "  Min PWM    :");
        u16_to_str((uint16_t)g_dead_zone, buf, 3); OLED_Str(4, 54, buf);
        OLED_Str(5, 0, (g_sub_idx == 4) ? (g_edit ? ">>Slow Down  :" : "> Slow Down  :") : "  Slow Down  :");
        u16_to_str((uint16_t)g_corner_slow, buf, 3); OLED_Str(5, 54, buf);
        break;

    case ST_THRESH:
        OLED_Str(0, 10, "-- THRESHOLD --");
        OLED_Str(2, 0, (g_sub_idx == 0) ? (g_edit ? ">>On Line  :" : "> On Line  :") : "  On Line  :");
        u16_to_str(g_line_threshold, buf, 3); OLED_Str(2, 54, buf);
        OLED_Str(3, 0, (g_sub_idx == 1) ? (g_edit ? ">>Outer    :" : "> Outer    :") : "  Outer    :");
        u16_to_str(g_junc_outer, buf, 3); OLED_Str(3, 54, buf);
        OLED_Str(4, 0, (g_sub_idx == 2) ? (g_edit ? ">>Inner    :" : "> Inner    :") : "  Inner    :");
        u16_to_str(g_junc_inner, buf, 3); OLED_Str(4, 54, buf);
        OLED_Str(5, 0, (g_sub_idx == 3) ? (g_edit ? ">>Finish   :" : "> Finish   :") : "  Finish   :");
        u16_to_str(g_finish_threshold, buf, 3); OLED_Str(5, 54, buf);
        break;

    case ST_SENSORS:
        OLED_Str(0, 10, "-- SENSORS --");
        OLED_Str(2, 0, (g_sub_idx == 0) ? "> 1.Calibrate"     : "  1.Calibrate");
        OLED_Str(4, 0, (g_sub_idx == 1) ? "> 2.View Values"   : "  2.View Values");
        OLED_Str(6, 0, (g_sub_idx == 2) ? "> 3.View Readings" : "  3.View Readings");
        break;

    case ST_OPTIONS:
        OLED_Str(0, 10, "-- OPTIONS --");
        OLED_Str(1, 0, (g_sub_idx == 0) ? "> Color   :" : "  Color   :");
        OLED_Str(1, 44, color_name(g_color_mode));
        OLED_Str(2, 0, (g_sub_idx == 1) ? "> Mode    :" : "  Mode    :");
        OLED_Str(2, 44, line_name(g_line_mode));
        OLED_Str(3, 0, (g_sub_idx == 2) ? "> Finish  :" : "  Finish  :");
        OLED_Str(3, 44, g_finish_detect ? "ON " : "OFF");
        OLED_Str(4, 0, (g_sub_idx == 3) ? (g_edit ? ">>Turn Time:" : "> Turn Time:") : "  Turn Time:");
        u16_to_str((uint16_t)g_turn_ticks * 5U, buf, 4);
        OLED_Str(4, 44, buf);
        OLED_Str(4, 68, "ms ");
        OLED_Str(5, 0, (g_sub_idx == 4) ? (g_edit ? ">>Lost Time:" : "> Lost Time:") : "  Lost Time:");
        u16_to_str((uint16_t)g_lost_time_x5ms * 5U, buf, 4);
        OLED_Str(5, 44, buf);
        OLED_Str(5, 68, "ms ");
        OLED_Str(7, 0, (g_sub_idx == 5) ? "> Save Config" : "  Save Config");
        break;

    default:
        break;
    }
}

/* =========================================================================
 * XU LY NUT NHAN THEO TRANG THAI
 * ========================================================================= */
static void handle_main(uint8_t btn) {
    if (btn == KEY_UP) {
        g_main_idx = (g_main_idx == 0) ? (MAIN_ITEMS - 1) : g_main_idx - 1;
    } else if (btn == KEY_DOWN) {
        g_main_idx = (g_main_idx == MAIN_ITEMS - 1) ? 0 : g_main_idx + 1;
    } else if (btn == KEY_SEL) {
        if (g_main_idx == 0) {
            App_Run();
            g_clear = 1;
        } else if (g_main_idx == 1) {
            g_state = ST_PID;     g_sub_idx = 0; g_edit = 0; g_pid_digit = 0; g_clear = 1;
        } else if (g_main_idx == 2) {
            g_state = ST_SPEED;   g_sub_idx = 0; g_edit = 0; g_clear = 1;
        } else if (g_main_idx == 3) {
            g_state = ST_THRESH;  g_sub_idx = 0; g_edit = 0; g_clear = 1;
        } else if (g_main_idx == 4) {
            g_state = ST_SENSORS; g_sub_idx = 0; g_clear = 1;
        } else {
            g_state = ST_OPTIONS; g_sub_idx = 0; g_edit = 0; g_clear = 1;
        }
    }
    g_redraw = 1;
}

static void handle_pid(uint8_t btn) {
    uint32_t *target;
    uint32_t delta;
    uint32_t new_val;

    if (btn == KEY_BACK) {
        if (g_edit) {
            g_edit = 0;
            g_pid_digit = 0;
            g_clear = 1;
        } else {
            g_state = ST_MAIN; g_clear = 1;
        }
    } else if (btn == KEY_SEL) {
        if (!g_edit) {
            g_edit = 1;
            g_pid_digit = 0;
        } else {
            g_pid_digit++;
            if (g_pid_digit > 3) {
                g_pid_digit = 0;
            }
            g_clear = 1;
        }
    } else if (btn == KEY_UP || btn == KEY_DOWN) {
        if (!g_edit) {
            if (btn == KEY_UP) { g_sub_idx = (g_sub_idx == 0) ? (PID_ITEMS-1) : g_sub_idx - 1; }
            else               { g_sub_idx = (g_sub_idx == PID_ITEMS-1) ? 0 : g_sub_idx + 1; }
            g_clear = 1;
        } else {
            if (g_pid_digit == 0) {
                delta = 1000U;
            } else if (g_pid_digit == 1) {
                delta = 100U;
            } else if (g_pid_digit == 2) {
                delta = 10U;
            } else {
                delta = 1U;
            }

            if (g_sub_idx == 0) {
                target = &g_kp;
            } else if (g_sub_idx == 1) {
                target = &g_ki;
            } else {
                target = &g_kd;
            }

            if (btn == KEY_UP) {
                new_val = (*target + delta);
                if (new_val <= 9999U) {
                    *target = new_val;
                }
            } else {
                if (*target >= delta) {
                    *target -= delta;
                }
            }
        }
    }
    g_redraw = 1;
}

static void handle_speed(uint8_t btn) {
    if (btn == KEY_BACK) {
        if (g_edit) { g_edit = 0; }
        else        { g_state = ST_MAIN; g_clear = 1; }
    } else if (btn == KEY_SEL) {
        g_edit = !g_edit;
    } else if (btn == KEY_UP || btn == KEY_DOWN) {
        if (!g_edit) {
            if (btn == KEY_UP) { g_sub_idx = (g_sub_idx == 0) ? (SPD_ITEMS-1) : g_sub_idx - 1; }
            else               { g_sub_idx = (g_sub_idx == SPD_ITEMS-1) ? 0 : g_sub_idx + 1; }
        } else {
            int16_t d = (btn == KEY_UP) ? 5 : -5;
            int16_t v;
            if (g_sub_idx == 0) {
                v = (int16_t)g_spd_max + d;
                if (v >= 0 && v <= 255) g_spd_max = (uint16_t)v;
            } else if (g_sub_idx == 1) {
                v = (int16_t)g_spd_base + d;
                if (v >= 0 && v <= 255) g_spd_base = (uint16_t)v;
            } else if (g_sub_idx == 2) {
                v = (int16_t)g_spd_turn + d;
                if (v >= 0 && v <= 255) g_spd_turn = (uint16_t)v;
            } else if (g_sub_idx == 3) {
                /* Min PWM (dead zone) */
                v = (int16_t)g_dead_zone + d;
                if (v >= 0 && v <= 100) g_dead_zone = (uint8_t)v;
            } else {
                /* Slow Down (corner slow) */
                v = (int16_t)g_corner_slow + d;
                if (v >= 0 && v <= 100) g_corner_slow = (uint8_t)v;
            }
        }
    }
    g_redraw = 1;
}

static void handle_threshold(uint8_t btn) {
    if (btn == KEY_BACK) {
        if (g_edit) { g_edit = 0; }
        else        { g_state = ST_MAIN; g_clear = 1; }
    } else if (btn == KEY_SEL) {
        g_edit = !g_edit;
    } else if (btn == KEY_UP || btn == KEY_DOWN) {
        if (!g_edit) {
            if (btn == KEY_UP) { g_sub_idx = (g_sub_idx == 0) ? (THR_ITEMS-1) : g_sub_idx - 1; }
            else               { g_sub_idx = (g_sub_idx == THR_ITEMS-1) ? 0 : g_sub_idx + 1; }
        } else {
            int16_t d = (btn == KEY_UP) ? 10 : -10;
            int16_t v;
            if (g_sub_idx == 0) {
                /* On Line threshold */
                v = (int16_t)g_line_threshold + d;
                if (v >= 10 && v <= 990) g_line_threshold = (uint16_t)v;
            } else if (g_sub_idx == 1) {
                /* Junction outer */
                v = (int16_t)g_junc_outer + d;
                if (v >= 10 && v <= 990) g_junc_outer = (uint16_t)v;
            } else if (g_sub_idx == 2) {
                /* Junction inner */
                v = (int16_t)g_junc_inner + d;
                if (v >= 10 && v <= 990) g_junc_inner = (uint16_t)v;
            } else {
                /* Finish threshold */
                v = (int16_t)g_finish_threshold + d;
                if (v >= 10 && v <= 990) g_finish_threshold = (uint16_t)v;
            }
        }
    }
    g_redraw = 1;
}

static void handle_sensors(uint8_t btn) {
    if (btn == KEY_BACK) {
        g_state = ST_MAIN; g_clear = 1;
    } else if (btn == KEY_UP || btn == KEY_DOWN) {
        if (btn == KEY_UP) { g_sub_idx = (g_sub_idx == 0) ? (SEN_ITEMS-1) : g_sub_idx - 1; }
        else               { g_sub_idx = (g_sub_idx == SEN_ITEMS-1) ? 0 : g_sub_idx + 1; }
    } else if (btn == KEY_SEL) {
        if (g_sub_idx == 0) {
            App_Calibrate();
        } else if (g_sub_idx == 1) {
            App_ViewSensors();
        } else {
            App_ViewReadings();
        }
        g_clear = 1;
    }
    g_redraw = 1;
}

static void handle_options(uint8_t btn) {
    if (btn == KEY_BACK) {
        if (g_edit) { g_edit = 0; }
        else        { g_state = ST_MAIN; g_clear = 1; }
    } else if (btn == KEY_UP || btn == KEY_DOWN) {
        if (!g_edit) {
            if (btn == KEY_UP) { g_sub_idx = (g_sub_idx == 0) ? (OPT_ITEMS-1) : g_sub_idx - 1; }
            else               { g_sub_idx = (g_sub_idx == OPT_ITEMS-1) ? 0 : g_sub_idx + 1; }
        } else if (g_sub_idx == 3) {
            /* Chinh turn time: buoc 1 (= 5ms), pham vi 10..200 */
            int16_t v = (int16_t)g_turn_ticks + ((btn == KEY_UP) ? 1 : -1);
            if (v >= 10 && v <= 200) g_turn_ticks = (uint8_t)v;
        } else if (g_sub_idx == 4) {
            /* Chinh lost time: buoc 1 (= 5ms), pham vi 1..200 */
            int16_t v = (int16_t)g_lost_time_x5ms + ((btn == KEY_UP) ? 1 : -1);
            if (v >= 1 && v <= 200) g_lost_time_x5ms = (uint8_t)v;
        }
    } else if (btn == KEY_SEL) {
        if (g_sub_idx == 0) {
            g_color_mode = (uint8_t)((g_color_mode + 1) % 3);
        } else if (g_sub_idx == 1) {
            g_line_mode = (uint8_t)((g_line_mode + 1) % 3);
        } else if (g_sub_idx == 2) {
            g_finish_detect = !g_finish_detect;
        } else if (g_sub_idx == 3) {
            g_edit = !g_edit;
        } else if (g_sub_idx == 4) {
            g_edit = !g_edit;
        } else if (g_sub_idx == 5) {
            /* Luu TAT CA cau hinh (PID + SPEED + THRESHOLD + OPTIONS + Calibration) vao EEPROM */
            App_EepromSave();
            OLED_Clear();
            OLED_Str(3, 15, "Config Saved!");
            g_clear = 1;
        }
    }
    g_redraw = 1;
}

/* =========================================================================
 * MENU_INIT / MENU_LOOP
 * ========================================================================= */
void Menu_Init(void) {
    g_state     = ST_MAIN;
    g_main_idx  = 0;
    g_sub_idx   = 0;
    g_edit      = 0;
    g_pid_digit = 0;
    g_redraw    = 1;
    g_clear     = 1;
}

void Menu_Loop(void) {
    uint8_t btn;
    static uint8_t led_cnt = 0;

    /* LED nhap nhay o main menu, sang lien tuc o sub-menu */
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

    switch (g_state) {
    case ST_MAIN:    handle_main(btn);    break;
    case ST_PID:     handle_pid(btn);     break;
    case ST_SPEED:   handle_speed(btn);   break;
    case ST_THRESH:  handle_threshold(btn); break;
    case ST_SENSORS: handle_sensors(btn); break;
    case ST_OPTIONS: handle_options(btn); break;
    default: break;
    }
}