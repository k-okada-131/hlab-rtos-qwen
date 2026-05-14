#ifndef CUP_TIMER_H
#define CUP_TIMER_H

#define DEFAULT_PRIORITY    10
#define LED4_BLINK_PRIORITY 11
#define STACK_SIZE          4096

#define SW_SCAN_INTERVAL    10
#define LED1_BLINK_INTERVAL 1000
#define LED4_BLINK_INTERVAL 250
#define BASE_TIME_INTERVAL  1000

#define ACT_BLINK_TIME      4
#define TIMEOUT_BLINK       60

#define TIMER_SW1_ON        0x01
#define TIMER_SW1_OFF       0x02
#define TIMER_PUSH1_ON      0x04
#define TIMER_BASE_TIME     0x08

#define BLINK_ACTIVE        0x01
#define BLINK_TIMEOUT       0x02
#define BLINK_OFF           0x08
#define BLINK_BLINK         0x04

#ifndef TOPPERS_MACRO_ONLY
extern void timer_task(intptr_t exinf);
extern void led4_blink_task(intptr_t exinf);
extern void led1_blink_handler(intptr_t exinf);
extern void led4_blink_time_handler(intptr_t exinf);
extern void sw_scan_handler(intptr_t exinf);
extern void base_time_handler(intptr_t exinf);
extern void timer_init(intptr_t exinf);
#endif /* TOPPERS_MACRO_ONLY */

#endif /* CUP_TIMER_H */
