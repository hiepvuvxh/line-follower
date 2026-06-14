/* =========================================================================
 * MAIN.C - FIRMWARE XE DO LINE - ATmega32 @ 16MHz
 * Chuan: C89/C90
 * ========================================================================= */
#include "robot.h"
#include <avr/interrupt.h>

int main(void) {
    /* Khoi tao LED */
    LED_DDR  |= (1 << LED_POWER) | (1 << LED_STATUS);
    LED_POWER_ON();
    LED_STATUS_OFF();

    SysTick_Init();
    sei();

    /* Khoi tao ngoai vi */
    OLED_Init();
    Motor_Init();
    Sensor_Init();

    /* Nut nhan: INPUT + pull-up noi bo */
    BTN_DDR  &= ~((1 << BTN_UP) | (1 << BTN_DOWN) | (1 << BTN_SEL) | (1 << BTN_BACK));
    BTN_PORT |=  ((1 << BTN_UP) | (1 << BTN_DOWN) | (1 << BTN_SEL) | (1 << BTN_BACK));

    /* Load cau hinh tu EEPROM (neu co) */
    App_EepromLoad();

    Menu_Init();

    while (1) {
        Menu_Loop();
    }

    return 0;
}
