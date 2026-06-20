/* =========================================================================
 * MOTOR.C - DIEU KHIEN DONG CO L298N - ATmega32
 * Timer0 OC0/PB3  -> Motor Trai  (~7.8 kHz PWM)
 * Timer1 OC1A/PD5 -> Motor Phai  (~7.8 kHz PWM)
 * Chuan: C89/C90
 *
 * Dead zone compensation:
 *   Map tuyen tinh input [-255..+255] -> output thuc te,
 *   tranh vung PWM thap (< DEF_DEAD_ZONE) ma motor khong quay.
 *   Cong thuc: output = DEAD + (255-DEAD)*|input|/255
 * ========================================================================= */
#include "robot.h"

static int16_t g_left_target = 0;
static int16_t g_right_target = 0;
static int16_t g_left_actual = 0;
static int16_t g_right_actual = 0;

/* Map dead zone cho PID output -> PWM thuc te
 * Dau vao: speed (-255..255)
 * Dau ra:  PWM da bu dead zone, cung huong
 *
 * Nguyen tac: Neu |speed| <= dead_zone, output = dead_zone (toi thieu de quay).
 *             Neu |speed| >  dead_zone, output = speed (tuyen tinh, khong meo).
 *             speed = 0 -> output = 0 (stop).
 * Khong dung cong thuc cu (abs*(255-dead)/255 + dead) vi gay step nhay 0->dead. */
static int16_t motor_map(int16_t speed) {
    int16_t abs_val;
    int16_t pwm;

    if (speed == 0) return 0;
    if (speed > 0) {
        abs_val = speed;
    } else {
        abs_val = -speed;
    }

    /* Neu abs_val trong vung dead zone, output = dead_zone (toi thieu de quay) */
    if (abs_val <= (int16_t)g_dead_zone) {
        pwm = (int16_t)g_dead_zone;
    } else {
        /* Ngoai vung dead zone: tuyen tinh, khong bien doi */
        pwm = abs_val;
    }

    /* Tra ve cung huong */
    if (speed > 0) {
        return pwm;
    } else {
        return -pwm;
    }
}

static int16_t motor_slew(int16_t actual, int16_t target) {
    int16_t step;
    int16_t diff;

    if ((actual > 0 && target < 0) || (actual < 0 && target > 0)) {
        step = MOTOR_REV_SLEW_STEP;
    } else {
        step = MOTOR_SLEW_STEP;
    }

    diff = (int16_t)(target - actual);
    if (diff > step) return (int16_t)(actual + step);
    if (diff < -step) return (int16_t)(actual - step);
    return target;
}

static void motor_apply_left(int16_t speed) {
    uint8_t pwm;

    speed = motor_map(CLAMP(speed, -255, 255));

    if (speed > 0) {
        MOTOR_LEFT_PORT |=  (1 << MOTOR_LEFT_IN1);
        MOTOR_LEFT_PORT &= ~(1 << MOTOR_LEFT_IN2);
        pwm = (uint8_t)speed;
    } else if (speed < 0) {
        MOTOR_LEFT_PORT &= ~(1 << MOTOR_LEFT_IN1);
        MOTOR_LEFT_PORT |=  (1 << MOTOR_LEFT_IN2);
        pwm = (uint8_t)(-speed);
    } else {
        /* BRAKE: IN1=IN2=1 thay vi coast (IN1=IN2=0) de dung xe nhanh hon */
        MOTOR_LEFT_PORT |= (1 << MOTOR_LEFT_IN1) | (1 << MOTOR_LEFT_IN2);
        pwm = 0;
    }
    OCR0 = pwm;
}

static void motor_apply_right(int16_t speed) {
    uint8_t pwm;

    speed = motor_map(CLAMP(speed, -255, 255));

    if (speed > 0) {
        MOTOR_RIGHT_PORT |=  (1 << MOTOR_RIGHT_IN3);
        MOTOR_RIGHT_PORT &= ~(1 << MOTOR_RIGHT_IN4);
        pwm = (uint8_t)speed;
    } else if (speed < 0) {
        MOTOR_RIGHT_PORT &= ~(1 << MOTOR_RIGHT_IN3);
        MOTOR_RIGHT_PORT |=  (1 << MOTOR_RIGHT_IN4);
        pwm = (uint8_t)(-speed);
    } else {
        /* BRAKE: IN3=IN4=1 thay vi coast (IN3=IN4=0) de dung xe nhanh hon */
        MOTOR_RIGHT_PORT |= (1 << MOTOR_RIGHT_IN3) | (1 << MOTOR_RIGHT_IN4);
        pwm = 0;
    }
    OCR1A = pwm;
}

void Motor_Init(void) {
    MOTOR_LEFT_DDR  |= (1 << MOTOR_LEFT_IN1)  | (1 << MOTOR_LEFT_IN2)
                     | (1 << MOTOR_LEFT_PWM);
    MOTOR_RIGHT_DDR |= (1 << MOTOR_RIGHT_IN3) | (1 << MOTOR_RIGHT_IN4)
                     | (1 << MOTOR_RIGHT_PWM);

    /* Timer0: Fast PWM 8-bit, non-inverting, prescaler 8
     * f_PWM = 16MHz / (8*256) ~ 7.8 kHz */
    TCCR0 = (1 << WGM00) | (1 << WGM01) | (1 << COM01)
          | (1 << CS01);
    OCR0  = 0;

    /* Timer1: Fast PWM 8-bit (WGM=0101), non-inverting kenh A, prescaler 8 */
    TCCR1A = (1 << WGM10) | (1 << COM1A1);
    TCCR1B = (1 << WGM12) | (1 << CS11);
    OCR1A  = 0;

    Motor_ResetSlew();
    Motor_Stop();
}

void Motor_Left(int16_t speed) {
    g_left_target = CLAMP(speed, -255, 255);
}

void Motor_Right(int16_t speed) {
    g_right_target = CLAMP(speed, -255, 255);
}

void Motor_Stop(void) {
    g_left_target = 0;
    g_right_target = 0;
    g_left_actual = 0;
    g_right_actual = 0;
    motor_apply_left(0);
    motor_apply_right(0);
}

void Motor_Update(void) {
    g_left_actual = motor_slew(g_left_actual, g_left_target);
    g_right_actual = motor_slew(g_right_actual, g_right_target);
    motor_apply_left(g_left_actual);
    motor_apply_right(g_right_actual);
}

void Motor_ResetSlew(void) {
    g_left_target = 0;
    g_right_target = 0;
    g_left_actual = 0;
    g_right_actual = 0;
    motor_apply_left(0);
    motor_apply_right(0);
}
