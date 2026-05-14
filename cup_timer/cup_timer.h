/*
 * 
 * Cup Noodle Timer Application
 *
 */

#ifndef CUP_TIMER_H
#define CUP_TIMER_H

/*
 *  Event Flag Definitions for Timer Task
 */
#define TIMER_SW1_ON		0x01
#define TIMER_SW1_OFF		0x02
#define TIMER_PUSH1_ON		0x04
#define TIMER_BASE_TIME		0x08

/*
 *  Event Flag Definitions for LED4 Blink Task
 */
#define BLINK_ACTIVE		0x01
#define BLINK_TIMEOUT		0x02
#define BLINK_BLINK			0x04
#define BLINK_OFF			0x08

/*
 *  Task Priority Definitions
 */
#define TIMER_TASK_PRIORITY		10
#define BLINK_TASK_PRIORITY		11

/*
 *  Stack Size
 */
#define STACK_SIZE			4096

/*
 *  Time Constants
 */
#define LED4_BLINK_INTERVAL	250		/* 250ms */
#define ACT_BLINK_TIME		4		/* 4 state transitions = 1.0 second */
#define TIMEOUT_BLINK		60		/* 60 state transitions = 15.0 seconds */

/*
 *  Function Prototypes
 */
#ifndef TOPPERS_MACRO_ONLY

extern void timer_task(intptr_t exinf);
extern void blink_task(intptr_t exinf);
extern void led1_blink_handler(intptr_t exinf);
extern void led4_blink_time_handler(intptr_t exinf);
extern void sw_scan_handler(intptr_t exinf);
extern void base_time_handler(intptr_t exinf);

#endif /* TOPPERS_MACRO_ONLY */

#endif /* CUP_TIMER_H */
