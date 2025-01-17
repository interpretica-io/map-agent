#ifndef TIMER_IMPL_H
#define TIMER_IMPL_H

#include <libubox/uloop.h>
#include <sys/time.h>

#define ATIMER_T	1

struct atimer {
	/* uloop timer implementation */
	struct uloop_timeout t;
	struct timeval expires;
};

typedef struct atimer atimer_t;


#endif /* TIMER_IMPL_H */
