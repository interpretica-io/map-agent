/*
 * worker.c - worker thread and pool utility functions
 *
 * Copyright (C) 2020 IOPSYS Software Solutions AB. All rights reserved.
 *
 * Author: anjan.chanda@iopsys.eu
 *
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include "liblist.h"
#include "utils.h"
#include "debug.h"
#include "comm.h"
#include "worker.h"

static void *worker_run(void *data)
{
	struct worker *w = (struct worker *)data;

	for (;;)
		w->func(w->data);

	return NULL;
}

int worker_init(struct worker *w)
{
	int ret;

	ret = pthread_create(&w->id, NULL, worker_run, w);
	if (ret)
		return -1;

	return 0;
}

void worker_exit(struct worker *w)
{
	pthread_cancel(w->id);
	pthread_join(w->id, NULL);
}
