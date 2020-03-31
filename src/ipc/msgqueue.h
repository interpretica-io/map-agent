/*
 * msgqueue.h
 * Simple message queue header file
 *
 * Copyright (C) 2019 IOPSYS Software Solutions AB. All rights reserved.
 *
 * Author: anjan.chanda@iopsys.eu
 *
 */

#ifndef MSGQUEUE_H
#define MSGQUEUE_H

/* shared msg queue */
struct msg_queue {
	struct list_head mq;
	pthread_mutex_t lock;
	pthread_cond_t empty;
};

extern int mq_init(struct msg_queue *q);
extern int mq_destroy(struct msg_queue *q);
extern void mq_flush(struct msg_queue *q);
extern struct msg *mq_alloc_msg(int sizeof_ipc);
extern void mq_free_msg(struct msg *m);

#define msg_ipc(__m)	__m->msg.ipc

extern void mq_wait_for_msg(struct msg_queue *q);
extern void mq_signal_msg(struct msg_queue *q);
extern void mq_enqueue_msg(struct msg_queue *q, struct msg *m);
extern struct msg *mq_dequeue_msg(struct msg_queue *q);

#endif /* MSGQUEUE_H */
