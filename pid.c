/* =========================================================================
 * PID.C - BO DIEU KHIEN PID
 * output = Kp*e + Ki*sum(e) + Kd*(e - e_prev)
 * He so luu dang x10 de tranh float (VD: Kp=15.5 -> kp_x10=155)
 * Chuan: C89/C90
 * ========================================================================= */
#include "robot.h"

void PID_Init(PID_t *p, uint32_t kp, uint32_t ki, uint32_t kd) {
    p->kp_x100    = kp;
    p->ki_x100    = ki;
    p->kd_x100    = kd;
    p->last_error = 0;
    p->d_filt     = 0;
    p->integral   = 0;
    p->out_min    = -255;
    p->out_max    =  255;
    p->initialized = 0;
}

int16_t PID_Compute(PID_t *p, int16_t error) {
    int16_t derr;
    int32_t P, I, D, out;
    int32_t new_integral;
    int32_t out_no_i;

    P = ((int32_t)p->kp_x100 * error) / 100;

    if (!p->initialized) {
        p->last_error = error;
        p->d_filt = 0;
        p->initialized = 1;
    }

    derr = (int16_t)(error - p->last_error);
    p->d_filt = (int16_t)(p->d_filt + ((derr - p->d_filt) >> PID_D_FILTER_SHIFT));
    D = ((int32_t)p->kd_x100 * p->d_filt) / 100;

    out_no_i = P + D;

    /* Anti-windup: chi tich phan khi output chua bao hoa
     * hoac error nguoc dau voi output (dang giam dan ve 0).
     * Khi output bao hoa va error cung dau, giu nguyen integral. */
    if ((out_no_i > p->out_max && error > 0) ||
        (out_no_i < p->out_min && error < 0)) {
        /* Output da bao hoa boi P+D, khong tich phan them */
        I = ((int32_t)p->ki_x100 * p->integral) / 100;
        out = out_no_i + I;
    } else {
        /* Tich phan binh thuong, co clamp */
        new_integral = CLAMP(p->integral + error,
                             -PID_INTEGRAL_MAX, PID_INTEGRAL_MAX);
        p->integral = new_integral;
        I = ((int32_t)p->ki_x100 * new_integral) / 100;
        out = out_no_i + I;
    }

    out = CLAMP(out, (int32_t)p->out_min, (int32_t)p->out_max);

    p->last_error = error;
    return (int16_t)out;
}

void PID_Reset(PID_t *p) {
    p->last_error = 0;
    p->d_filt     = 0;
    p->integral   = 0;
    p->initialized = 0;
}

void PID_SetTunings(PID_t *p, uint32_t kp, uint32_t ki, uint32_t kd) {
    p->kp_x100 = kp;
    p->ki_x100 = ki;
    p->kd_x100 = kd;
}

void PID_SetLimits(PID_t *p, int16_t mn, int16_t mx) {
    p->out_min = mn;
    p->out_max = mx;
}
