/*
 * comm_impl.c
 * Communication interface between controller and agents.
 *
 * Copyright (C) 2020 IOPSYS Software Solutions AB. All rights reserved.
 *
 * Author: anjan.chanda@iopsys.eu
 *
 */

#include <string.h>
#include <alloca.h>
#include <pthread.h>

#include <libubox/list.h>
#include "debug.h"
#include "comm.h"

int _comm_cmd(void *comm, void *self, void *dest,
		int cmd, void *data, int len,
		void (*response)(void *self, void *resp, int rlen, void *cookie),
		void *cookie, int is_async)
{
#define CMD_TIMEOUT	8  /* in secs */
	int ret = -1;
	struct CMD_struct *cmdi;

	if (cmd <= CMD_UNDEFINED || cmd > CMD_MAX) {
		warn("Cntlr: Unknown CMD '%d'\n", cmd);
		return ret;
	}

	cmdi = alloca(sizeof(struct CMD_struct));
	if (!cmdi) {
		warn("oom: alloc CMD failed!\n");
		return ret;
	}
	memset(cmdi, 0, sizeof(*cmdi));
	cmdi->id = cmd;
	cmdi->len = len;
	cmdi->data = data;
	cmdi->timeout = CMD_TIMEOUT;
	cmdi->resp = response;
	cmdi->self = self;
	cmdi->cookie = cookie;
	cmdi->ipc = NULL;
	trace_cmd("Sending CMD %s  (&cmd = %p,  dest = %p) --->\n",
					CMDSTRING(cmd), &cmdi, dest);

	ret = is_async ?
			comm_send_msg_async(comm, dest, cmdi) :
			comm_send_msg(comm, dest, cmdi);

	return ret;
}
