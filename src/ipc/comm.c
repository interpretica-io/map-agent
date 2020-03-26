/*
 * comm.c - ipc utility constructs - msg_queue, worker thread etc.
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

//TODO: almost everything will be moved to utils

int mq_init(struct msg_queue *q)
{
	INIT_LIST_HEAD(&q->mq);
	pthread_mutex_init(&q->lock, NULL);
	pthread_cond_init(&q->empty, NULL);

	return 0;
}

int mq_destroy(struct msg_queue *q)
{
	pthread_mutex_destroy(&q->lock);
	pthread_cond_destroy(&q->empty);

	return 0;
}

void mq_flush(struct msg_queue *q)
{
	pthread_mutex_lock(&q->lock);
	list_flush(&q->mq, struct msg, list);
	//TODO: free msg.data
	pthread_mutex_unlock(&q->lock);
}

static int __mq_length(struct msg_queue *q)
{
	struct list_head *p;
	int count = 0;

	list_for_each(p, &q->mq)
		count++;

	return count;
}

void mq_free_msg(struct msg *m)
{
	if (m->msg.data)
		free(m->msg.data);

	free(m);
}

struct msg *mq_alloc_msg(int sizeof_ipc)
{
	struct msg *m;

	m = calloc(1, sizeof(struct msg) + sizeof_ipc);
	if (!m)
		return NULL;

	m->msg.ipc = sizeof_ipc ? (m + 1) : NULL;

	return m;
}

void mq_wait_for_msg(struct msg_queue *q)
{
	pthread_mutex_lock(&q->lock);
	while (list_empty(&q->mq))
		pthread_cond_wait(&q->empty, &q->lock);

	pthread_mutex_unlock(&q->lock);
}

void mq_signal_msg(struct msg_queue *q)
{
	pthread_mutex_lock(&q->lock);
	if (!list_empty(&q->mq))
		pthread_cond_signal(&q->empty);

	pthread_mutex_unlock(&q->lock);
}

void mq_enqueue_msg(struct msg_queue *q, struct msg *m)
{
	pthread_mutex_lock(&q->lock);
	list_add_tail(&m->list, &q->mq);
	loud("After enqueue msg (%p),  qlen =%d\n",
					m, __mq_length(q));
	pthread_mutex_unlock(&q->lock);
}

static struct msg *__mq_dequeue_msg(struct msg_queue *q)
{
	struct msg *m = NULL;

	m = list_first_entry(&q->mq, struct msg, list);
	if (m)
		list_del(&m->list);

	return m;
}

struct msg *mq_dequeue_msg(struct msg_queue *q)
{
	struct msg *m;

	pthread_mutex_lock(&q->lock);
	while (list_empty(&q->mq))
		pthread_cond_wait(&q->empty, &q->lock);

	m = __mq_dequeue_msg(q);
	loud("After dequeue msg (%p),  qlen =%d\n",
					m, __mq_length(q));

	pthread_mutex_unlock(&q->lock);

	return m;
}

void *worker_run(void *data)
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

