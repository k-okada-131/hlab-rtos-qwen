/*
 * 
 * Cup Noodle Timer Application
 *
 */

#include <kernel.h>
#include <t_syslog.h>
#include <t_stdlib.h>
#include "device.h"
#include "cup_timer.h"

/*
 *  Service Call Error Logging
 */
Inline void
svc_perror(const char *file, int_t line, const char *expr, ER ercd)
{
	if (ercd < 0) {
		t_perror(LOG_ERROR, file, line, expr, ercd);
	}
}

#define	SVC_PERROR(expr)	svc_perror(__FILE__, __LINE__, #expr, (expr))

/*
 *  Global Variables
 */
static unsigned int timeout_seconds = 0;
static unsigned int blink_count = 0;
static unsigned char timer_state = 0;
static unsigned char sw1_prev_state = OFF;
static unsigned char push1_prev_state = OFF;

/*
 *  Event Flag IDs
 */
#define FLG_TIMER	1
#define FLG_BLINK	2

/*
 *  Timer Task
 */
void
timer_task(intptr_t exinf)
{
	ER		ercd;
	FLGPTN	flgptn;

	syslog(LOG_NOTICE, "Timer task started");

	while (1) {
		ercd = wai_flg(FLG_TIMER, TIMER_SW1_ON | TIMER_SW1_OFF | TIMER_PUSH1_ON | TIMER_BASE_TIME, TWF_ORW, &flgptn);
		if (ercd < 0) {
			SVC_PERROR(wai_flg(FLG_TIMER, TIMER_SW1_ON | TIMER_SW1_OFF | TIMER_PUSH1_ON | TIMER_BASE_TIME, TWF_ORW, &flgptn));
			continue;
		}

		if (flgptn & TIMER_SW1_ON) {
			if (timer_state == 0) {
				timeout_seconds = 30;
				timer_state = 1;
				syslog(LOG_NOTICE, "Timer ON: timeout = %d sec", timeout_seconds);
			}
		}

		if (flgptn & TIMER_SW1_OFF) {
			if (timer_state == 1) {
				timer_state = 0;
				timeout_seconds = 0;
				ercd = set_flg(FLG_BLINK, BLINK_OFF);
				if (ercd < 0) {
					SVC_PERROR(set_flg(FLG_BLINK, BLINK_OFF));
				}
				set_led4_state(OFF);
				syslog(LOG_NOTICE, "Timer OFF");
			}
		}

		if (flgptn & TIMER_PUSH1_ON) {
			if (timer_state == 1) {
				timeout_seconds += 30;
				set_led2_state(ON);
				syslog(LOG_NOTICE, "PUSH1 ON: timeout extended to %d sec", timeout_seconds);
			}
		}

		if (flgptn & TIMER_BASE_TIME) {
			if (timer_state == 1) {
				if (timeout_seconds > 0) {
					timeout_seconds--;
					syslog(LOG_INFO, "Timer tick: %d sec remaining", timeout_seconds);

					if (timeout_seconds == 0) {
						timer_state = 0;
						ercd = set_flg(FLG_BLINK, BLINK_TIMEOUT);
						if (ercd < 0) {
							SVC_PERROR(set_flg(FLG_BLINK, BLINK_TIMEOUT));
						}
						syslog(LOG_NOTICE, "Timer timeout!");
					}
					else if ((timeout_seconds % 10) == 0) {
						ercd = set_flg(FLG_BLINK, BLINK_ACTIVE);
						if (ercd < 0) {
							SVC_PERROR(set_flg(FLG_BLINK, BLINK_ACTIVE));
						}
					}
				}
			}
		}
	}
}

/*
 *  LED4 Blink Task
 */
void
blink_task(intptr_t exinf)
{
	ER		ercd;
	FLGPTN	flgptn;
	unsigned char led4_on = OFF;

	syslog(LOG_NOTICE, "Blink task started");

	while (1) {
		ercd = wai_flg(FLG_BLINK, BLINK_ACTIVE | BLINK_TIMEOUT | BLINK_OFF | BLINK_BLINK, TWF_ORW, &flgptn);
		if (ercd < 0) {
			SVC_PERROR(wai_flg(FLG_BLINK, BLINK_ACTIVE | BLINK_TIMEOUT | BLINK_OFF | BLINK_BLINK, TWF_ORW, &flgptn));
			continue;
		}

		if (flgptn & BLINK_OFF) {
			blink_count = 0;
			set_led4_state(OFF);
			led4_on = OFF;
			syslog(LOG_INFO, "LED4 blink OFF");
		}

		if (flgptn & BLINK_ACTIVE) {
			blink_count = ACT_BLINK_TIME;
			led4_on = ON;
			set_led4_state(ON);
			syslog(LOG_INFO, "LED4 active blink start: %d counts", blink_count);
		}

		if (flgptn & BLINK_TIMEOUT) {
			blink_count = TIMEOUT_BLINK;
			led4_on = ON;
			set_led4_state(ON);
			syslog(LOG_INFO, "LED4 timeout blink start: %d counts", blink_count);
		}

		if (flgptn & BLINK_BLINK) {
			if (blink_count > 0) {
				blink_count--;
				if (led4_on == ON) {
					led4_on = OFF;
					set_led4_state(OFF);
				}
				else {
					led4_on = ON;
					set_led4_state(ON);
				}
				syslog(LOG_INFO, "LED4 toggle: %d counts remaining", blink_count);
			}
			else {
				set_led4_state(OFF);
				led4_on = OFF;
			}
		}
	}
}

/*
 *  LED1 Blink Handler (1 second period)
 */
void
led1_blink_handler(intptr_t exinf)
{
	static unsigned char led1_state = OFF;

	if (led1_state == OFF) {
		set_led1_state(ON);
		led1_state = ON;
	}
	else {
		set_led1_state(OFF);
		led1_state = OFF;
	}
}

/*
 *  LED4 Blink Time Handler (250ms period)
 */
void
led4_blink_time_handler(intptr_t exinf)
{
	ER	ercd;

	ercd = iset_flg(FLG_BLINK, BLINK_BLINK);
	if (ercd < 0) {
		SVC_PERROR(iset_flg(FLG_BLINK, BLINK_BLINK));
	}
}

/*
 *  Switch Scan Handler (10ms period)
 */
void
sw_scan_handler(intptr_t exinf)
{
	ER		ercd;
	unsigned char sw1_state;
	unsigned char push1_state;

	sw1_state = get_sw1_state();
	push1_state = get_push1_state();

	if (sw1_state != sw1_prev_state) {
		if (sw1_state == ON) {
			ercd = iset_flg(FLG_TIMER, TIMER_SW1_ON);
			if (ercd < 0) {
				SVC_PERROR(iset_flg(FLG_TIMER, TIMER_SW1_ON));
			}
		}
		else {
			ercd = iset_flg(FLG_TIMER, TIMER_SW1_OFF);
			if (ercd < 0) {
				SVC_PERROR(iset_flg(FLG_TIMER, TIMER_SW1_OFF));
			}
		}
		sw1_prev_state = sw1_state;
	}

	if (push1_state != push1_prev_state) {
		if (push1_state == ON) {
			ercd = iset_flg(FLG_TIMER, TIMER_PUSH1_ON);
			if (ercd < 0) {
				SVC_PERROR(iset_flg(FLG_TIMER, TIMER_PUSH1_ON));
			}
		}
		push1_prev_state = push1_state;
	}

	if (push1_state == OFF) {
		set_led2_state(OFF);
	}
}

/*
 *  Base Time Handler (1 second period)
 */
void
base_time_handler(intptr_t exinf)
{
	ER	ercd;

	ercd = iset_flg(FLG_TIMER, TIMER_BASE_TIME);
	if (ercd < 0) {
		SVC_PERROR(iset_flg(FLG_TIMER, TIMER_BASE_TIME));
	}
}
