/*
 * agent_ubus.c - provides 'agent' object
 *
 * Copyright (C) 2020 IOPSYS Software Solutions AB. All rights reserved.
 *
 * Author: anjan.chanda@iopsys.eu
 *
 */

#include <stdio.h>
#include <libubox/blobmsg.h>
#include <libubox/blobmsg_json.h>
#include <libubox/uloop.h>
#include <libubox/ustream.h>
#include <libubox/utils.h>
#include <libubus.h>
#include <uci.h>

#include <easy/easy.h>
#include <wifi.h>
#include "utils.h"
#include "debug.h"
#include "agent_ubus.h"
#include "config.h"
#include "comm.h"
#include "msgqueue.h"
#include "worker.h"
#include "agent.h"

/* steer policy */
enum {
	STEER_POLICY_IFNAME,
	STEER_POLICY_RULE,     /* "rssi","load","capacity","user","custom" */
	STEER_POLICY_ORDER,    /* "strict","auto"; {default = "auto"} */
	_STEER_POLICY_MAX,
};

static const struct blobmsg_policy steer_policy_params[_STEER_POLICY_MAX] = {
	[STEER_POLICY_IFNAME] = { .name = "vif", .type = BLOBMSG_TYPE_STRING },
	[STEER_POLICY_RULE] = { .name = "rule", .type = BLOBMSG_TYPE_STRING },
	[STEER_POLICY_ORDER] = { .name = "order", .type = BLOBMSG_TYPE_STRING },
};

/* steer */
enum {
	STEER_IFNAME,
	STEER_TYPE,     /* opportunity or  mandate */
	STEER_STA,      /* STA to be steered */
	STEER_TO_BSS,   /* array of desired target BSSes */
	STEER_OPTIME,   /* steer opportunity time window (in seconds) */
	_STEER_MAX,
};

static const struct blobmsg_policy steer_params[_STEER_MAX] = {
	[STEER_IFNAME] = { .name = "vif", .type = BLOBMSG_TYPE_STRING },
	[STEER_TYPE] = { .name = "type", .type = BLOBMSG_TYPE_STRING },
	[STEER_STA] = { .name = "sta", .type = BLOBMSG_TYPE_STRING },
	[STEER_TO_BSS] = { .name = "to_bss", .type = BLOBMSG_TYPE_ARRAY },
	[STEER_OPTIME] = { .name = "optime", .type = BLOBMSG_TYPE_INT32 },
};

/* assoc_control (timed blocking of STA association) */
enum {
	ASSOC_CONTROL_IFNAME,
	ASSOC_CONTROL_STA,     /* control assoc for this STA */
	ASSOC_CONTROL_ENABLE,  /* enable or disable */
	ASSOC_CONTROL_TIME,    /* till how long (in seconds) */
	_ASSOC_CONTROL_MAX,
};

static const struct blobmsg_policy assoc_control_params[_ASSOC_CONTROL_MAX] = {
	[ASSOC_CONTROL_IFNAME] = { .name = "vif", .type = BLOBMSG_TYPE_STRING },
	[ASSOC_CONTROL_STA] = { .name = "sta", .type = BLOBMSG_TYPE_STRING },
	[ASSOC_CONTROL_ENABLE] = { .name = "enable", .type = BLOBMSG_TYPE_BOOL },
	[ASSOC_CONTROL_TIME] = { .name = "time", .type = BLOBMSG_TYPE_INT32 },
};

/* cmd (f.e. from controller) */
enum {
	CMD_ID,
	CMD_DATA,
	_CMD_MAX,
};

static const struct blobmsg_policy cmd_params[_CMD_MAX] = {
	[CMD_ID] = { .name = "id", .type = BLOBMSG_TYPE_INT32 },
	[CMD_DATA] = { .name = "data", .type = BLOBMSG_TYPE_STRING },
};

static int steer_policy(struct ubus_context *ctx, struct ubus_object *obj,
		      struct ubus_request_data *req, const char *method,
		      struct blob_attr *msg)
{
	struct blob_attr *tb[_STEER_POLICY_MAX];
	char ifname[16] = {0};
	char order[16] = {0};
	int ord = 0;	/* TODO: STEER_POLICY_ORDER_AUTO; */

	blobmsg_parse(steer_policy_params, _STEER_POLICY_MAX, tb,
		blob_data(msg), blob_len(msg));

	if (!(tb[STEER_POLICY_IFNAME])) {
		dbg("%s(): ifname not specified!\n", __func__);
		return UBUS_STATUS_INVALID_ARGUMENT;
	}
	memset(ifname, '\0', sizeof(ifname));
	strncpy(ifname, blobmsg_data(tb[STEER_POLICY_IFNAME]),
			sizeof(ifname) - 1);

	if ((tb[STEER_POLICY_ORDER])) {
		strncpy(order, blobmsg_data(tb[STEER_POLICY_ORDER]),
				sizeof(order)-1);
		if (!strncmp(order, "strict", 6))
			ord = 1;	/* TODO: STEER_POLICY_ORDER_STRICT; */
	}

	if (!(tb[STEER_POLICY_RULE])) {
		dbg("%s(): Steer rule not specified!\n", __func__);
		/* TODO:
		 * dump current rules
		 */
	} else {
		/* TODO:
		 * validate rules ...
		 */
	}

	/* TODO: steer rules */
	/* if (wifiagent_update_steer_policy(ifname, policy) != 0) {
	 *	return UBUS_STATUS_UNKNOWN_ERROR;
	 * }
	 */

	return UBUS_STATUS_OK;
}

static int assoc_control(struct ubus_context *ctx, struct ubus_object *obj,
		      struct ubus_request_data *req, const char *method,
		      struct blob_attr *msg)
{
	struct blob_attr *tb[_ASSOC_CONTROL_MAX];
	unsigned char sta_macaddr[6] = {0};
	char ifname[16] = {0};
	unsigned int time = 0;
	char sta[18] = {0};
	int enable = 1;

	blobmsg_parse(assoc_control_params, _ASSOC_CONTROL_MAX,
			tb, blob_data(msg), blob_len(msg));

	if (!(tb[ASSOC_CONTROL_IFNAME])) {
		dbg("%s(): ifname not specified!\n", __func__);
		return UBUS_STATUS_INVALID_ARGUMENT;
	}
	memset(ifname, '\0', sizeof(ifname));
	strncpy(ifname, blobmsg_data(tb[ASSOC_CONTROL_IFNAME]),
			sizeof(ifname) - 1);

	if (!(tb[ASSOC_CONTROL_STA])) {
		dbg("%s(): STA not specified!\n", __func__);
		return UBUS_STATUS_INVALID_ARGUMENT;
	}
	strncpy(sta, blobmsg_data(tb[ASSOC_CONTROL_STA]), sizeof(sta)-1);
	if (hwaddr_aton(sta, sta_macaddr) == NULL) {
		dbg("%s(): Invalid sta address. Use 00:10:22:..\n",
				__func__);
		return UBUS_STATUS_INVALID_ARGUMENT;
	}

	if (tb[ASSOC_CONTROL_ENABLE])
		enable = blobmsg_get_bool(tb[ASSOC_CONTROL_ENABLE]);

	if (tb[ASSOC_CONTROL_TIME])
		time = blobmsg_get_u32(tb[ASSOC_CONTROL_TIME]);

	if (wifiagent_assoc_control_sta(ifname, sta_macaddr, enable, time) != 0)
		return UBUS_STATUS_UNKNOWN_ERROR;

	return UBUS_STATUS_OK;
}

static int steer(struct ubus_context *ctx, struct ubus_object *obj,
		struct ubus_request_data *req, const char *method,
		struct blob_attr *msg)
{
	unsigned char sta_macaddr[6] = {0};
	unsigned char bss_macaddr[6] = {0};
	unsigned char bsslist[72] = {0};
	struct blob_attr *tb[_STEER_MAX];
	struct blob_attr *attr;
	char ifname[16] = {0};
	char type[12] = {0};
	int steer_type = STA_STEER_MANDATE; /* default is mandate */
	unsigned int optime = 0;
	char sta[18] = {0};
	char bss[18] = {0};
	int i = 0;
	int rem;

	blobmsg_parse(steer_params, _STEER_MAX, tb, blob_data(msg),
			blob_len(msg));
	if (!(tb[STEER_IFNAME])) {
		dbg("%s(): ifname not specified!\n", __func__);
		return UBUS_STATUS_INVALID_ARGUMENT;
	}
	memset(ifname, '\0', sizeof(ifname));
	strncpy(ifname, blobmsg_data(tb[STEER_IFNAME]), sizeof(ifname)-1);

	if (!(tb[STEER_STA])) {
		dbg("%s(): STA's macaddress not specified!\n", __func__);
		return UBUS_STATUS_INVALID_ARGUMENT;
	}
	strncpy(sta, blobmsg_data(tb[STEER_STA]), sizeof(sta)-1);
	if (hwaddr_aton(sta, sta_macaddr) == NULL) {
		dbg("%s(): Invalid address. Use 00:10:22:..\n", __func__);
		return UBUS_STATUS_INVALID_ARGUMENT;
	}

	if (tb[STEER_TYPE]) {
		snprintf(type, 12, "%s", (char *)blobmsg_data(tb[STEER_TYPE]));
		if (!strncasecmp(type, "opportunity", 11))
			steer_type = STA_STEER_OPPORTUNITY;
	}

	if (steer_type == STA_STEER_OPPORTUNITY) {
		if (!tb[STEER_OPTIME]) {
			dbg("%s(): 'optime' not specified for steer " \
					"opportunity\n", __func__);
			return UBUS_STATUS_INVALID_ARGUMENT;
		}
		optime = blobmsg_get_u32(tb[STEER_OPTIME]);
	}

	if (tb[STEER_TO_BSS]) {
		blobmsg_for_each_attr(attr, tb[STEER_TO_BSS], rem) {
			if (blobmsg_type(attr) != BLOBMSG_TYPE_STRING)
				continue;

			strncpy(bss, blobmsg_data(attr), sizeof(bss)-1);
			if (hwaddr_aton(bss, bss_macaddr) == NULL) {
				dbg("%s(): Invalid Bss address. " \
						"Use 00:10:22:..\n", __func__);
				return UBUS_STATUS_INVALID_ARGUMENT;
			}
			memcpy(&bsslist[i*6], bss_macaddr, 6);
			if (++i > 9)
				break;
		}
	}

#ifdef DEBUG
	{
		int l;

		for (l = 0; l < i; l++)
			dbg("bsslist[%d] = %02x:%02x:%02x:%02x:%02x:%02x\n",
				l,
				bsslist[0 + l*6], bsslist[1 + l*6],
				bsslist[2 + l*6], bsslist[3 + l*6],
				bsslist[4 + l*6], bsslist[5 + l*6]);
	}
#endif

	if (wifiagent_steer_sta(ctx, ifname, sta_macaddr, i, bsslist, optime) != 0)
		return UBUS_STATUS_UNKNOWN_ERROR;

	return UBUS_STATUS_OK;
}

static int cmd(struct ubus_context *ctx, struct ubus_object *obj,
		      struct ubus_request_data *req, const char *method,
		      struct blob_attr *msg)
{
	struct blob_attr *tb[_CMD_MAX];
	int cmd_id = 0;
	char cmd_data[512] = {0};
	int len = 0;

	dbg("Agent: received '%s'\n", __func__);
	blobmsg_parse(cmd_params, _CMD_MAX, tb, blob_data(msg), blob_len(msg));

	if (!(tb[CMD_ID])) {
		dbg("%s(): ID not specified!\n", __func__);
		return UBUS_STATUS_INVALID_ARGUMENT;
	}
	cmd_id = blobmsg_get_u32(tb[CMD_ID]);

	if (tb[CMD_DATA]) {
		len = blobmsg_data_len(tb[CMD_DATA]);
		memcpy(cmd_data, blobmsg_data(tb[CMD_DATA]),
					blobmsg_data_len(tb[CMD_DATA]));
	}

	dbg("Agent: received CMD-%d with len = %d\n", cmd_id, len);
	if (wifiagent_process_cmd(ctx, req, cmd_id, cmd_data, len) != 0)
		return UBUS_STATUS_UNKNOWN_ERROR;

	dbg("Agent: CMD returned OK\n");
	return UBUS_STATUS_OK;
}

static int cmd_async(struct ubus_context *ctx, struct ubus_object *obj,
		      struct ubus_request_data *req, const char *method,
		      struct blob_attr *msg)
{
	struct blob_attr *tb[_CMD_MAX];
	int cmd_id = 0;
	char cmd_data[512] = {0};
	int len = 0;

	dbg("Agent: received '%s'\n", __func__);
	blobmsg_parse(cmd_params, _CMD_MAX, tb, blob_data(msg), blob_len(msg));

	if (!(tb[CMD_ID])) {
		dbg("%s(): ID not specified!\n", __func__);
		return UBUS_STATUS_INVALID_ARGUMENT;
	}
	cmd_id = blobmsg_get_u32(tb[CMD_ID]);

	if (tb[CMD_DATA]) {
		len = blobmsg_data_len(tb[CMD_DATA]);
		memcpy(cmd_data, blobmsg_data(tb[CMD_DATA]),
					blobmsg_data_len(tb[CMD_DATA]));
	}

	dbg("Agent: received CMD-%d with len = %d\n", cmd_id, len);

	if (wifiagent_process_cmd_async(ctx, req, cmd_id, cmd_data, len) != 0)
		return UBUS_STATUS_UNKNOWN_ERROR;

	dbg("Agent: CMD async returned OK\n");
	return UBUS_STATUS_OK;
}

static int agent_status(struct ubus_context *ctx, struct ubus_object *obj,
		struct ubus_request_data *req, const char *method,
		struct blob_attr *msg)
{
	return wifiagent_get_status(ctx, req);
}


struct ubus_method wifiagent_methods[] = {
	UBUS_METHOD("steer_policy", steer_policy, steer_policy_params),
	UBUS_METHOD("steer", steer, steer_params),
	UBUS_METHOD("assoc_control", assoc_control, assoc_control_params),
	UBUS_METHOD("cmd", cmd, cmd_params),
	UBUS_METHOD("cmd_async", cmd_async, cmd_params),
	UBUS_METHOD_NOARG("status", agent_status),
};

struct ubus_object_type wifiagent_type =
	UBUS_OBJECT_TYPE("map.agent", wifiagent_methods);

struct ubus_object wifiagent_object = {
	.name = "map.agent",
	.type = &wifiagent_type,
	.methods = wifiagent_methods,
	.n_methods = ARRAY_SIZE(wifiagent_methods),
};

#ifdef NOTIFY_EVENTS
void wifiagent_notify_event(struct agent *a, void *ev_type, void *ev_data)
{
	struct blob_buf b;

	memset(&b, 0, sizeof(struct blob_buf));
	blob_buf_init(&b, 0);
	if (ev_data)
		blobmsg_add_json_from_string(&b, (char *)ev_data);

	ubus_send_event(a->ubus_ctx, (char *)ev_type, b.head);
	blob_buf_free(&b);
}
#endif
