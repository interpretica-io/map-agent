
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <arpa/inet.h>
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include "timer.h"

void timer_init(atimer_t *t, void (*function)(atimer_t *))
{
	struct uloop_timeout *ut = (struct uloop_timeout *)t;

	ut->cb = (uloop_timeout_handler)function;
}

int timer_set(atimer_t *t, uint32_t tmo_ms)
{
	struct uloop_timeout *ut = (struct uloop_timeout *)t;

	return uloop_timeout_set(ut, tmo_ms);
}

int timer_del(atimer_t *t)
{
	struct uloop_timeout *ut = (struct uloop_timeout *)t;

	return uloop_timeout_cancel(ut);
}

int timer_pending(atimer_t *t)
{
	int ret;

	struct uloop_timeout *ut = (struct uloop_timeout *)t;

	ret = uloop_timeout_remaining(ut);

	return (ret < 0) ? 0 : 1;
}

