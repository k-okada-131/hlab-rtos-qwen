#include <kernel.h>
#include "kernel_cfg.h"
#include <t_syslog.h>
#include <t_stdlib.h>
#include "device.h"
#include "cup_timer.h"

Inline void
svc_perror(const char *file, int_t line, const char *expr, ER ercd)
{
    if (ercd < 0) {
        t_perror(LOG_ERROR, file, line, expr, ercd);
    }
}

#define SVC_PERROR(expr)    svc_perror(__FILE__, __LINE__, #expr, (expr))

static unsigned int timeout;
static unsigned char sw1_state;
static unsigned char push1_state;
static unsigned char timer_active;

void
timer_init(intptr_t exinf)
{
    timeout = 0;
    sw1_state = OFF;
    push1_state = OFF;
    timer_active = OFF;
    led_out(0);
}

void
timer_task(intptr_t exinf)
{
    FLGPTN flgptn;

    for (;;) {
        wai_flg(FLG_TIMER, TIMER_SW1_ON | TIMER_SW1_OFF | TIMER_PUSH1_ON | TIMER_BASE_TIME, TWF_ORW, &flgptn);

        if ((flgptn & TIMER_SW1_ON) == TIMER_SW1_ON) {
            timeout = 30;
            timer_active = ON;
            syslog(LOG_NOTICE, "timer_task: SW1 ON, timeout = %d", timeout);
        }

        if ((flgptn & TIMER_SW1_OFF) == TIMER_SW1_OFF) {
            timer_active = OFF;
            timeout = 0;
            set_led4_state(OFF);
            SVC_PERROR(iset_flg(FLG_BLINK, BLINK_OFF));
            syslog(LOG_NOTICE, "timer_task: SW1 OFF");
        }

        if ((flgptn & TIMER_PUSH1_ON) == TIMER_PUSH1_ON) {
            if (timer_active == ON) {
                timeout += 30;
                set_led2_state(ON);
                syslog(LOG_NOTICE, "timer_task: PUSH1 ON, timeout = %d", timeout);
            }
        }

        if ((flgptn & TIMER_BASE_TIME) == TIMER_BASE_TIME) {
            if (timer_active == ON) {
                if (get_push1_state() == OFF) {
                    set_led2_state(OFF);
                }

                if (timeout > 0) {
                    timeout--;
                    syslog(LOG_NOTICE, "timer_task: timeout = %d", timeout);

                    if (timeout == 0) {
                        timer_active = OFF;
                        SVC_PERROR(iset_flg(FLG_BLINK, BLINK_TIMEOUT));
                        syslog(LOG_NOTICE, "timer_task: timeout reached");
                    }
                    else if ((timeout % 10) == 0) {
                        SVC_PERROR(iset_flg(FLG_BLINK, BLINK_ACTIVE));
                        syslog(LOG_NOTICE, "timer_task: 10s interval blink");
                    }
                }
            }
        }
    }
}

void
led4_blink_task(intptr_t exinf)
{
    FLGPTN flgptn;
    unsigned int bcount;
    unsigned char led_state;

    bcount = 0;
    led_state = OFF;

    for (;;) {
        wai_flg(FLG_BLINK, BLINK_ACTIVE | BLINK_TIMEOUT | BLINK_OFF | BLINK_BLINK, TWF_ORW, &flgptn);

        if ((flgptn & BLINK_OFF) == BLINK_OFF) {
            bcount = 0;
            set_led4_state(OFF);
            led_state = OFF;
            syslog(LOG_NOTICE, "led4_blink_task: BLINK_OFF");
        }

        if ((flgptn & BLINK_TIMEOUT) == BLINK_TIMEOUT) {
            bcount = TIMEOUT_BLINK;
            led_state = OFF;
            syslog(LOG_NOTICE, "led4_blink_task: BLINK_TIMEOUT, bcount = %d", bcount);
        }

        if ((flgptn & BLINK_ACTIVE) == BLINK_ACTIVE) {
            bcount = ACT_BLINK_TIME;
            led_state = OFF;
            syslog(LOG_NOTICE, "led4_blink_task: BLINK_ACTIVE, bcount = %d", bcount);
        }

        if ((flgptn & BLINK_BLINK) == BLINK_BLINK) {
            if (bcount > 0) {
                bcount--;
                if (led_state == OFF) {
                    set_led4_state(ON);
                    led_state = ON;
                }
                else {
                    set_led4_state(OFF);
                    led_state = OFF;
                }
                syslog(LOG_NOTICE, "led4_blink_task: blink, bcount = %d", bcount);
            }
        }
    }
}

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

void
led4_blink_time_handler(intptr_t exinf)
{
    SVC_PERROR(iset_flg(FLG_BLINK, BLINK_BLINK));
}

void
sw_scan_handler(intptr_t exinf)
{
    unsigned char current_sw1;
    unsigned char current_push1;
    FLGPTN flgptn = 0;

    current_sw1 = get_sw1_state();
    current_push1 = get_push1_state();

    if (sw1_state != current_sw1) {
        if (current_sw1 == ON) {
            flgptn |= TIMER_SW1_ON;
        }
        else {
            flgptn |= TIMER_SW1_OFF;
        }
        sw1_state = current_sw1;
    }

    if (push1_state != current_push1) {
        if (current_push1 == ON) {
            flgptn |= TIMER_PUSH1_ON;
        }
        push1_state = current_push1;
    }

    if (flgptn != 0) {
        SVC_PERROR(iset_flg(FLG_TIMER, flgptn));
    }
}

void
base_time_handler(intptr_t exinf)
{
    SVC_PERROR(iset_flg(FLG_TIMER, TIMER_BASE_TIME));
}
