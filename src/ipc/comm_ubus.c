/*
 * comm_ubus.h
 * Ubus implementation of the comm interface
 *
 * Copyright (C) 2020 IOPSYS Software Solutions AB. All rights reserved.
 *
 * Author: anjan.chanda@iopsys.eu
 *
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <arpa/inet.h>
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include <json-c/json.h>
#include <libubox/blobmsg.h>
#include <libubox/blobmsg_json.h>
#include <libubox/uloop.h>
#include <libubox/ustream.h>
#include <libubox/utils.h>
#include <libubus.h>

#include "utils.h"
#include "debug.h"
#include "comm.h"

typedef uint32_t ubus_object_t;

struct comm_ubus_private {
	struct ubus_context *ctx;
	const char *ubus_socket;
};

static void comm_ubus_msg_resphandler(struct ubus_request *req, int type,
						struct blob_attr *msg)
{
#define CMD_RESP_MAX_SIZE		(3 * 1024)
	const struct blobmsg_policy cmd_params[2] = {
		[0] = { .name = "id", .type = BLOBMSG_TYPE_INT32 },
		[1] = { .name = "cmd_resp", .type = BLOBMSG_TYPE_STRING },
	};
	struct CMD_struct *cmdj = (struct CMD_struct *)req->priv;

	trace("<=== Response for cmd (%p)\n", cmdj);
	if (cmdj && cmdj->resp) {
		struct blob_attr *tb[2];
		int len = 0;
		char res[CMD_RESP_MAX_SIZE] = {0};


		dbg("CMD_Resphandler: (&cmd = %p , CMD = %s)\n", cmdj,
						CMDSTRING(cmdj->id));

		blobmsg_parse(cmd_params, 2, tb, blob_data(msg), blob_len(msg));
		if ((tb[0])) {
			int resp_id;

			resp_id = blobmsg_get_u32(tb[0]);
			if (resp_id != cmdj->id) {
				dbg("CMD_Resphandler: CMD mismatch (%d, %d)\n",
							cmdj->id, resp_id);
				return;
			}
		}

		if (tb[1]) {
			len = blobmsg_len(tb[1]);
			memcpy(res, blobmsg_get_string(tb[1]), len);
		}

		/* dump(res, len, "Response Buf"); */
		cmdj->resp(cmdj->self, res, len, cmdj->cookie);
	}
}

static void comm_ubus_msg_donehandler(struct ubus_request *req, int ret)
{
	struct CMD_struct *cmdj;

	cmdj = (struct CMD_struct *)req->priv;
	if (!cmdj)
		return;

	/* free cmd */
	trace("CMD_Donehandler: Free cmd = %p\n", cmdj);
	if (cmdj->ipc)
		free(cmdj->ipc);

	free(cmdj);
}

int comm_ubus_send_msg(void *handle, void *dest, struct CMD_struct *cmd)
{
	struct comm_ubus_private *priv = (struct comm_ubus_private *)handle;
	struct blob_buf bb = {};
	int ret;

	blob_buf_init(&bb, 0);
	blobmsg_add_u32(&bb, "id", cmd->id);
	if (cmd->data)
		blobmsg_add_string(&bb, "data", cmd->data);

	ret = ubus_invoke(priv->ctx, (ubus_object_t)(uintptr_t)dest,
				"cmd", bb.head,
				comm_ubus_msg_resphandler,
				cmd, cmd->timeout * 1000);
	if (ret)
		warn("CMD %s failed (ret = %s)\n", CMDSTRING(cmd->id),
						ubus_strerror(ret));

	blob_buf_free(&bb);
	return ret;
}

int comm_ubus_send_msg_async(void *handle, void *dest, struct CMD_struct *cmd)
{
	struct comm_ubus_private *priv = (struct comm_ubus_private *)handle;
	struct ubus_request *ureq;
	struct blob_buf bb = {};
	int ret;

	ureq = calloc(1, sizeof(struct ubus_request));
	if (!ureq)
		return -1;

	cmd->ipc = ureq;      /* setup ipc context */

	blob_buf_init(&bb, 0);
	blobmsg_add_u32(&bb, "id", cmd->id);
	if (cmd->data)
		blobmsg_add_string(&bb, "data", cmd->data);

	ret = ubus_invoke_async(priv->ctx,
				(ubus_object_t)(uintptr_t)dest, "cmdi",
				bb.head, ureq);
	if (ret) {
		warn("CMD %s failed (ret = %s)\n",
				CMDSTRING(cmd->id), ubus_strerror(ret));
	}

	ureq->priv = calloc(1, sizeof(struct CMD_struct));
	if (!ureq->priv) {
		free(ureq);
		cmd->ipc = NULL;
		return -1;
	}
	memcpy(ureq->priv, cmd, sizeof(struct CMD_struct));

	ureq->data_cb = comm_ubus_msg_resphandler;
	ureq->complete_cb = comm_ubus_msg_donehandler;
	ubus_complete_request_async(priv->ctx, ureq);

	blob_buf_free(&bb);

	return ret;
}

int comm_ubus_create(void **handle)
{
	struct comm_ubus_private *c;

	c = calloc(1, sizeof(struct comm_ubus_private));
	if (!c)
		return -1;

	c->ctx = ubus_connect(NULL);
	if (!c->ctx) {
		free(c);
		return -1;
	}

	*handle = c;
	return 0;
}

int comm_ubus_destroy(void *handle)
{
	struct comm_ubus_private *priv = (struct comm_ubus_private *)handle;

	ubus_free(priv->ctx);
	free(priv);

	return 0;
}

const struct comm_interface comm_iface = {
	.create = comm_ubus_create,
	.destroy = comm_ubus_destroy,
	.send_msg = comm_ubus_send_msg,
	.send_msg_async = comm_ubus_send_msg_async,
};
