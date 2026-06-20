/* =========================================================================
 * SENSOR.C - CAM BIEN DO LINE 5 MAT - ATmega32 (IMPROVED VERSION)
 * ADC: AVCC ref, prescaler 128 (125 kHz), 10-bit
 * Chuan: C89/C90
 * 
 * THONG SO HE THONG:
 * - 5 cam bien: L2, L1, C, R1, R2
 * - Khoang cach: C-L1/R1 = 20mm, L1-L2/R1-R2 = 22mm
 * - Tong chieu rong mang sensor: 84mm
 * - Do rong line: 30mm
 * - Vach dich: 120mm
 * 
 * CAI TIEN:
 * - Bo loc trung binh cho ADC (giam nhieu)
 * - Trong so chinh xac theo khoang cach thuc te
 * - Debounce cho vach dich
 * - Xu ly mat line (nho vi tri cuoi)
 * - Nguong thich nghi
 * - State machine quan ly trang thai
 * - Nguong su dung bien toan cuc (dieu chinh qua menu)
 * ========================================================================= */
#include "robot.h"

/* ========================================================================= 
 * DINH NGHIA NGUONG CO DINH (khong the dieu chinh)
 * ========================================================================= */

/* So lan phat hien lien tuc de xac nhan vach dich (debounce) */
#define FINISH_DEBOUNCE   3U

/* So lan phat hien lien tuc de xac nhan nga ba (debounce) */
#define JUNCTION_DEBOUNCE  2U

/* Hysteresis cho Sensor_OnLine: on threshold cao, off threshold thap de tranh nhap nhay */
#define LINE_HYSTERESIS   30U


/* ========================================================================= 
 * BIEN TOAN CUC - QUAN LY TRANG THAI
 * ========================================================================= */

/* Trang thai robot */
typedef enum {
    STATE_NORMAL,       /* Dang chay binh thuong tren line */
    STATE_JUNCTION,     /* Phat hien nga ba */
    STATE_FINISH,       /* Phat hien vach dich */
    STATE_LOST          /* Mat line */
} SensorState_t;

static SensorState_t g_sensor_state = STATE_NORMAL;
static int16_t g_last_position = 0;           /* Vi tri line lan cuoi */
static uint8_t g_finish_counter = 0;          /* Dem so lan phat hien vach dich */
static uint8_t g_junction_cnt_left = 0;       /* Dem so lan phat hien re trai */
static uint8_t g_junction_cnt_right = 0;      /* Dem so lan phat hien re phai */
static uint8_t g_on_line_state = 0;           /* Trang thai hien tai co hysteresis */
static uint16_t g_raw_filt[SENSOR_COUNT];
static uint8_t g_filter_ready = 0;

/* ========================================================================= 
 * HAM DOC ADC VOI BO LOC TRUNG BINH
 * ========================================================================= */

static uint16_t adc_read_channel(uint8_t ch) {
    ADMUX = (ADMUX & 0xE0) | (ch & 0x1F);

    ADCSRA |= (1 << ADSC);
    while (ADCSRA & (1 << ADSC));
    (void)ADC; /* Bo mau dau sau khi doi MUX */

    ADCSRA |= (1 << ADSC);
    while (ADCSRA & (1 << ADSC));
    return ADC;
}

/* ========================================================================= 
 * HAM KHOI TAO
 * ========================================================================= */

void Sensor_Init(void) {
    ADMUX  = (1 << REFS0);  /* AVCC reference */
    ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0); /* prescaler 128: ~125 kHz */
    
    /* Dieu chinh comment dau file cho dung */
    /* ADC clock = 16MHz / 128 = 125kHz (trong spec 50-200kHz) */
    
    /* Dummy ADC read: cho mach analog on dinh (datasheet ATmega32) */
    ADCSRA |= (1 << ADSC);
    while (ADCSRA & (1 << ADSC));
    (void)ADC;

    /* Reset trang thai */
    g_sensor_state = STATE_NORMAL;
    g_last_position = 0;
    g_finish_counter = 0;
    g_filter_ready = 0;
}

/* ========================================================================= 
 * HAM DOC GIA TRI SENSOR
 * ========================================================================= */

void Sensor_ReadRaw(uint16_t *values) {
    uint8_t i;
    uint16_t raw;

    for (i = 0; i < SENSOR_COUNT; i++) {
        raw = adc_read_channel(i);
        if (!g_filter_ready) {
            g_raw_filt[i] = raw;
        } else if (raw > g_raw_filt[i]) {
            g_raw_filt[i] = (uint16_t)(g_raw_filt[i] +
                ((raw - g_raw_filt[i]) >> SENSOR_LPF_SHIFT));
        } else {
            g_raw_filt[i] = (uint16_t)(g_raw_filt[i] -
                ((g_raw_filt[i] - raw) >> SENSOR_LPF_SHIFT));
        }
        values[i] = g_raw_filt[i];
    }
    g_filter_ready = 1;
}

void Sensor_ReadCalibrated(uint16_t *values, uint16_t *min_v, uint16_t *max_v) {
    uint16_t raw[SENSOR_COUNT];
    int32_t  tmp;
    uint8_t  i;

    Sensor_ReadRaw(raw);
    for (i = 0; i < SENSOR_COUNT; i++) {
        if (max_v[i] > min_v[i]) {
            tmp = ((int32_t)raw[i] - (int32_t)min_v[i]) * 1000L
                / (int32_t)(max_v[i] - min_v[i]);
            if (tmp <    0) tmp =    0;
            if (tmp > 1000) tmp = 1000;
            values[i] = (uint16_t)tmp;
        } else {
            values[i] = 0;
        }
    }
}

/* ========================================================================= 
 * HAM TRO GIUP
 * ========================================================================= */

/* Lay gia tri theo muc do thay line.
 * Voi line den tren nen sang, ADC line thap hon nen: cal line gan 0,
 * nen phai dao lai de line = cao, nen = thap.
 */
static uint16_t sensor_val(uint16_t raw_cal, uint8_t is_dark) {
    return is_dark ? (uint16_t)(1000U - raw_cal) : raw_cal;
}

/* ========================================================================= 
 * TINH VI TRI LINE - SUA TRONG SO THEO KHOANG CACH THUC TE
 * ========================================================================= */

/* Tinh vi tri line theo trong so (ket qua: -2000 den +2000)
 * Am = lech trai, Duong = lech phai, 0 = giua
 * 
 * TRONG SO MOI (chinh xac theo khoang cach thuc te):
 * - Khoang cach thuc: L2=0mm, L1=22mm, C=42mm, R1=62mm, R2=84mm
 * - Chuan hoa ve thang 0-2000: 0, 524, 1000, 1476, 2000
 */
int16_t Sensor_GetPosition(uint16_t *cal, uint8_t is_dark_line) {
    /* TRONG SO MOI - chinh xac theo khoang cach thuc te */
    static const uint16_t W_OFFSET[SENSOR_COUNT] = {0, 524, 1000, 1476, 2000};
    uint32_t wsum  = 0;
    uint32_t total = 0;
    uint16_t v;
    uint8_t  i;
    int16_t position;

    for (i = 0; i < SENSOR_COUNT; i++) {
        v      = sensor_val(cal[i], is_dark_line);
        wsum  += (uint32_t)v * W_OFFSET[i];
        total += v;
    }
    
    if (total == 0) {
        /* MAT LINE - tra ve vi tri cuoi cung */
        g_sensor_state = STATE_LOST;
        return g_last_position;
    }
    
    position = (int16_t)(wsum / total) - 1000;
    
    /* Luu vi tri cuoi cung */
    g_last_position = position;
    
    /* Cap nhat trang thai */
    if (g_sensor_state == STATE_LOST) {
        g_sensor_state = STATE_NORMAL;
    }
    
    return position;
}

/* ========================================================================= 
 * PHAT HIEN LINE (dung nguong tu bien g_line_threshold)
 * ========================================================================= */

/* Kiem tra co sensor nao dang tren line khong
 * Co hysteresis de tranh nhap nhay khi o gan nguong:
 *   - Neu dang ON: can giam xuong duoi (g_line_threshold - LINE_HYSTERESIS) -> OFF
 *   - Neu dang OFF: can len tren g_line_threshold -> ON */
uint8_t Sensor_OnLine(uint16_t *cal, uint8_t is_dark_line) {
    uint8_t i;
    uint8_t any_above_on = 0;
    uint8_t any_above_off = 0;
    uint16_t on_thresh = g_line_threshold;
    uint16_t off_thresh = (g_line_threshold > LINE_HYSTERESIS)
                          ? (g_line_threshold - LINE_HYSTERESIS) : 0;

    for (i = 0; i < SENSOR_COUNT; i++) {
        uint16_t v = sensor_val(cal[i], is_dark_line);
        if (v > on_thresh)  any_above_on = 1;
        if (v > off_thresh) any_above_off = 1;
    }

    if (g_on_line_state) {
        /* Dang ON: chi OFF khi TAT CA sensor < off_thresh */
        if (!any_above_off) {
            g_on_line_state = 0;
        }
    } else {
        /* Dang OFF: chi ON khi CO IT NHAT 1 sensor > on_thresh */
        if (any_above_on) {
            g_on_line_state = 1;
        }
    }
    return g_on_line_state;
}

/* ========================================================================= 
 * PHAT HIEN NGA BA - LOGIC CAI TIEN (dung nguong tu bien g_junc_outer/g_junc_inner)
 * ========================================================================= */

/* Phat hien nga ba / giao lo */
uint8_t Sensor_DetectJunction(uint16_t *cal, uint8_t is_dark_line) {
    uint16_t vL2 = sensor_val(cal[SENSOR_L2], is_dark_line);
    uint16_t vL1 = sensor_val(cal[SENSOR_L1], is_dark_line);
    uint16_t vC  = sensor_val(cal[SENSOR_C],  is_dark_line);
    uint16_t vR1 = sensor_val(cal[SENSOR_R1], is_dark_line);
    uint16_t vR2 = sensor_val(cal[SENSOR_R2], is_dark_line);
    uint8_t left_branch;
    uint8_t right_branch;
    
    /* Loai tru vach dich truoc (tat ca sensor sang) */
    if (vC > g_finish_threshold && vL1 > g_finish_threshold && vL2 > g_finish_threshold
        && vR1 > g_finish_threshold && vR2 > g_finish_threshold) {
        return JUNCTION_NONE;
    }
    
    /* Kiem tra chi tiet: sensor_val cao = dang thay line */
    left_branch  = (uint8_t)(vL2 > g_junc_outer && vL1 > g_junc_inner);
    right_branch = (uint8_t)(vR2 > g_junc_outer && vR1 > g_junc_inner);
    
    /* Debounce cho junction: chi xac nhan khi phat hien lien tuc JUNCTION_DEBOUNCE lan */
    if (left_branch && right_branch) {
        g_junction_cnt_left++;
        g_junction_cnt_right++;
        if (g_junction_cnt_left >= JUNCTION_DEBOUNCE &&
            g_junction_cnt_right >= JUNCTION_DEBOUNCE) {
            g_junction_cnt_left = 0;
            g_junction_cnt_right = 0;
            g_sensor_state = STATE_JUNCTION;
            return JUNCTION_CROSS;
        }
    } else if (left_branch && !right_branch) {
        g_junction_cnt_left++;
        g_junction_cnt_right = 0;
        if (g_junction_cnt_left >= JUNCTION_DEBOUNCE) {
            g_junction_cnt_left = 0;
            g_sensor_state = STATE_JUNCTION;
            return JUNCTION_LEFT;
        }
    } else if (right_branch && !left_branch) {
        g_junction_cnt_right++;
        g_junction_cnt_left = 0;
        if (g_junction_cnt_right >= JUNCTION_DEBOUNCE) {
            g_junction_cnt_right = 0;
            g_sensor_state = STATE_JUNCTION;
            return JUNCTION_RIGHT;
        }
    } else {
        /* Khong phat hien nhanh nao: reset counter */
        g_junction_cnt_left = 0;
        g_junction_cnt_right = 0;
        if (g_sensor_state == STATE_JUNCTION) {
            g_sensor_state = STATE_NORMAL;
        }
    }
    return JUNCTION_NONE;
}

/* ========================================================================= 
 * PHAT HIEN VACH DICH - CO DEBOUNCE (dung nguong tu bien g_finish_threshold)
 * ========================================================================= */

uint8_t Sensor_DetectFinishLine(uint16_t *cal, uint8_t is_dark_line) {
    uint8_t i;
    uint8_t all_detected = 1;
    
    /* Kiem tra tat ca sensor */
    for (i = 0; i < SENSOR_COUNT; i++) {
        if (sensor_val(cal[i], is_dark_line) < g_finish_threshold) {
            all_detected = 0;
            break;
        }
    }
    
    if (all_detected) {
        /* Tang counter */
        g_finish_counter++;
        
        /* Neu phat hien du so lan -> xac nhan vach dich */
        if (g_finish_counter >= FINISH_DEBOUNCE) {
            g_sensor_state = STATE_FINISH;
            g_finish_counter = 0;  /* Reset counter de tranh signal hang */
            return 1;
        }
    } else {
        /* Reset counter neu khong phat hien */
        g_finish_counter = 0;
        if (g_sensor_state == STATE_FINISH) {
            g_sensor_state = STATE_NORMAL;
        }
    }
    
    return 0;
}

/* ========================================================================= 
 * HAM TU DONG PHAT HIEN MAU LINE
 * ========================================================================= */

/* Tu dong phat hien mau line dua tren du lieu calibrate
 * Neu nen sang co ADC cao hon line ro ret thi day la line toi.
 */
uint8_t Sensor_AutoDetectColor(uint16_t *min_v, uint16_t *max_v) {
    uint32_t sum_max = 0, sum_min = 0;
    uint8_t  i;
    
    for (i = 0; i < SENSOR_COUNT; i++) {
        sum_max += max_v[i];
        sum_min += min_v[i];
    }
    
    if (sum_max > sum_min + 200UL * SENSOR_COUNT) {
        return 1; /* dark line */
    }
    return 0;     /* light line */
}

/* ========================================================================= 
 * HAM QUAN LY TRANG THAI (MOI)
 * ========================================================================= */

/* Lay trang thai hien tai cua sensor */
uint8_t Sensor_GetState(void) {
    return (uint8_t)g_sensor_state;
}

/* Reset trang thai sensor */
void Sensor_ResetState(void) {
    g_sensor_state = STATE_NORMAL;
    g_finish_counter = 0;
    /* GIU LAI bo loc g_filter_ready de tranh giat khi bat dau chay.
     * Neu reset ve 0, can 2-3 mau de bo loc on dinh lai,
     * gay nhieu cho PID trong nhung chu ky dau tien.
     * Thay vao do, giu nguyen bo loc de lien tuc on dinh. */
}

/* Lay vi tri line lan cuoi (dung khi mat line) */
int16_t Sensor_GetLastPosition(void) {
    return g_last_position;
}

/* ========================================================================= 
 * HAM NGUONG THICH NGHI (ADVANCED - TUY CHON)
 * ========================================================================= */

/* Tu dong dieu chinh nguong LINE_THRESHOLD dua tren moi truong
 * Goi ham nay dinh ky trong vong lap chinh
 * Tra ve nguong moi (co the luu vao bien toan cuc neu can)
 */
uint16_t Sensor_AdaptiveThreshold(uint16_t *cal, uint8_t is_dark_line) {
    uint16_t max_val = 0;
    uint16_t min_val = 1000;
    uint16_t v;
    uint8_t i;
    
    /* Tim gia tri max va min trong cac sensor */
    for (i = 0; i < SENSOR_COUNT; i++) {
        v = sensor_val(cal[i], is_dark_line);
        if (v > max_val) max_val = v;
        if (v < min_val) min_val = v;
    }
    
    /* Nguong = trung binh cua max va min */
    return (uint16_t)((max_val + min_val) / 2);
}

/* ========================================================================= 
 * HAM DEBUG (TUY CHON)
 * ========================================================================= */

/* In gia tri tat ca sensor (dung cho debug qua UART/OLED) */
void Sensor_PrintValues(uint16_t *cal, uint8_t is_dark_line) {
    /* Ham nay can duoc implement voi UART hoac OLED
     * Vi du:
     * printf("L2:%d L1:%d C:%d R1:%d R2:%d\n",
     *        sensor_val(cal[0], is_dark_line),
     *        sensor_val(cal[1], is_dark_line),
     *        sensor_val(cal[2], is_dark_line),
     *        sensor_val(cal[3], is_dark_line),
     *        sensor_val(cal[4], is_dark_line));
     */
    (void)cal;           /* Tranh warning unused parameter */
    (void)is_dark_line;
}