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

#include <map1905/map2.h>
#include <map1905/maputils.h>

#include <easy/easy.h>
#include <wifi.h>
#include "utils.h"
#include "debug.h"
#include "config.h"
#include "map_module.h"
#include "comm.h"
#include "msgqueue.h"
#include "worker.h"
#include "agent.h"
#include "agent_map.h"
#include "agent_ubus.h"

#define OBJECT_INVALID	((uint32_t)-1)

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

enum {
	CFG_POLICY_AGENT,
	CFG_POLICY_BSSID,
	__CFG_POLICY_MAX,
};

static const struct blobmsg_policy config_policy_params[__CFG_POLICY_MAX] = {
	[CFG_POLICY_AGENT] = { .name = "agent", .type = BLOBMSG_TYPE_STRING },
	[CFG_POLICY_BSSID] = { .name = "bssid", .type = BLOBMSG_TYPE_STRING },
};

enum {
	SEARCH_POLICY_AGENT,
	SEARCH_POLICY_EGRESS,
	__SEARCH_POLICY_MAX,
};

static const struct blobmsg_policy search_policy_params[__SEARCH_POLICY_MAX] = {
	[SEARCH_POLICY_AGENT] = { .name = "agent", .type = BLOBMSG_TYPE_STRING },
	[SEARCH_POLICY_EGRESS] = { .name = "egress", .type = BLOBMSG_TYPE_STRING }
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

static int agent_config_ap(struct ubus_context *ctx, struct ubus_object *obj,
			struct ubus_request_data *req, const char *method,
			struct blob_attr *msg)
{
	struct agent *a = container_of(obj, struct agent, obj);
	struct blob_attr *tb[__CFG_POLICY_MAX];
	char agent[18] = {0}, bssidstr[18] = {0};
	struct wifi_radio_element *radio, *found = NULL;
	uint8_t hwaddr[6] = {0}, bssid[6] = {0};
	int i;

	blobmsg_parse(config_policy_params, __CFG_POLICY_MAX, tb,
			blob_data(msg), blob_len(msg));

	if (!tb[CFG_POLICY_AGENT] || !tb[CFG_POLICY_BSSID]) {
		fprintf(stderr, "STA Capability Query: provide BSSID " \
				"address in format 11:22:33...\n");
		return UBUS_STATUS_INVALID_ARGUMENT;
	}

	strncpy(agent, blobmsg_data(tb[CFG_POLICY_AGENT]), sizeof(agent) - 1);
	if (!hwaddr_aton(agent, hwaddr))
		return UBUS_STATUS_UNKNOWN_ERROR;

	strncpy(bssidstr, blobmsg_data(tb[CFG_POLICY_BSSID]),
			sizeof(bssidstr) - 1);
	if (!hwaddr_aton(bssidstr, bssid))
		return UBUS_STATUS_UNKNOWN_ERROR;

	for (i = 0; i < a->num_radios; i++) {
		radio = a->radios + i;

		if (memcmp(radio->macaddr, bssid, 6))
			continue;
		found = radio;
	}
	if (!found)
		return UBUS_STATUS_UNKNOWN_ERROR;

	build_ap_autoconfig_wsc(a, hwaddr, radio, i);

	return 0;
}


static int agent_ap_search(struct ubus_context *ctx, struct ubus_object *obj,
			struct ubus_request_data *req, const char *method,
			struct blob_attr *msg)
{
	struct agent *a = container_of(obj, struct agent, obj);
	struct blob_attr *tb[__SEARCH_POLICY_MAX];
	struct cmdu_cstruct *cmdu;
	struct tlv_supp_service *p = NULL;
	struct tlv_searched_service *p1;
	struct tlv_map_profile *p2;
	int i, tlv_index = 0;

	blobmsg_parse(config_policy_params, __SEARCH_POLICY_MAX, tb,
			blob_data(msg), blob_len(msg));

	// TODO: ff:ff:ff:ff:ff:ff = send to all agents
	cmdu = (struct cmdu_cstruct *)calloc(1,	sizeof(struct cmdu_cstruct));
	if (!cmdu) {
		fprintf(stderr, "failed to malloc cmdu\n");
		return UBUS_STATUS_UNKNOWN_ERROR;
	}

	if (tb[SEARCH_POLICY_AGENT]) {
		char agent[18] = {0};

		strncpy(agent, blobmsg_data(tb[SEARCH_POLICY_AGENT]),
				sizeof(agent) - 1);
		if (!hwaddr_aton(agent, cmdu->origin))
			return UBUS_STATUS_UNKNOWN_ERROR;
	}

	if (tb[SEARCH_POLICY_EGRESS])
		strncpy(cmdu->intf_name, blobmsg_data(tb[SEARCH_POLICY_EGRESS]),
				sizeof(cmdu->intf_name) - 1);
	else
		strncpy(cmdu->intf_name, "br-lan", sizeof(cmdu->intf_name) - 1);

	cmdu->message_type = CMDU_TYPE_AP_AUTOCONFIGURATION_SEARCH;

	p = calloc(1, sizeof(struct tlv_supp_service));
	if (!p)
		goto fail_cmdu;

	cmdu->num_tlvs++;
	p->tlv_type = MAP_TLV_SUPPORTED_SERVICE;
	p->supported_services_list = 1;
	p->supported_services = calloc(p->supported_services_list,
			sizeof(*p->supported_services));
	if (!p->supported_services)
		goto fail_p;

	for (i = 0; i < p->supported_services_list; i++)
		p->supported_services[i].service = SUPPORTED_SERVICE_MULTIAP_AGENT;

	p1 = calloc(1, sizeof(struct tlv_searched_service));
	if (!p1)
		goto fail_p;

	cmdu->num_tlvs++;
	p1->tlv_type = MAP_TLV_SEARCHED_SERVICE;
	p1->searched_services_list = 1;
	p1->service = calloc(p1->searched_services_list, sizeof(*p1->service));
	if (!p1->service)
		goto fail_p1;

	for (i = 0; i < p->supported_services_list; i++)
		p->supported_services[i].service = SEARCHED_SERVICE_MULTIAP_CONTROLLER;

	p2 = calloc(1, sizeof(struct tlv_map_profile));
	if (!p2)
		goto fail_p1;

	cmdu->num_tlvs++;
	p2->tlv_type = MAP_TLV_MULTIAP_PROFILE;
	p2->profile = 0x02;

	cmdu->tlvs = (uint8_t **)calloc(cmdu->num_tlvs,
			sizeof(uint8_t *));

	if (!cmdu->tlvs)
		goto fail_p2;

	cmdu->tlvs[tlv_index++] = (uint8_t *)p;
	cmdu->tlvs[tlv_index++] = (uint8_t *)p1;
	cmdu->tlvs[tlv_index++] = (uint8_t *)p2;

	agent_send_cmdu(a, cmdu);
	map_free_cmdu(cmdu);
	return 0;

fail_p2:
	map_free_tlv_cstruct((uint8_t *) p2);
fail_p1:
	map_free_tlv_cstruct((uint8_t *) p1);
fail_p:
	map_free_tlv_cstruct((uint8_t *) p);
fail_cmdu:
	free(cmdu);
	return UBUS_STATUS_UNKNOWN_ERROR;
}

int agent_publish_object(struct agent *a, const char *objname)
{
	struct ubus_object *obj;
	struct ubus_object_type *obj_type;
	struct ubus_method *obj_methods;
	struct ubus_method m[8] = {
		UBUS_METHOD("ap_search", agent_ap_search, search_policy_params),
		UBUS_METHOD("config_ap", agent_config_ap, config_policy_params),
		UBUS_METHOD("steer_policy", steer_policy, steer_policy_params),
		UBUS_METHOD("steer", steer, steer_params),
		UBUS_METHOD("assoc_control", assoc_control,
				assoc_control_params),
		UBUS_METHOD("cmd", cmd, cmd_params),
		UBUS_METHOD("cmd_async", cmd_async, cmd_params),
		UBUS_METHOD_NOARG("status", agent_status),
	};
	int num_methods = ARRAY_SIZE(m);
	int ret;
#define agent_sign	"f6dfa346957f45cb8d82dc6b77e2df61"
	uint8_t agent_sig[16];
	char data[2 * sizeof(struct map_module) + 1] = {0};
	uint32_t map_id;
	struct blob_buf bb = {};
	struct map_module mm = {
		.role = MAP_ROLE_AGENT,
		.profile = MAP_PROFILE_2,
	};
	const char *map_plugin = "map.1905";

	obj = &a->obj;
	memset(obj, 0, sizeof(*obj));

	obj_type = calloc(1, sizeof(struct ubus_object_type));
	if (!obj_type)
		return -1;

	obj_methods = calloc(num_methods, sizeof(struct ubus_method));
	if (!obj_methods) {
		free(obj_type);
		return -1;
	}

	obj->name = objname;
	memcpy(obj_methods, m, num_methods * sizeof(struct ubus_method));
	obj->methods = obj_methods;
	obj->n_methods = num_methods;

	obj_type->name = obj->name;
	obj_type->n_methods = obj->n_methods;
	obj_type->methods = obj->methods;
	obj->type = obj_type;

	ret = ubus_add_object(a->ubus_ctx, obj);
	if (ret) {
		err("Failed to add '%s' err = %s\n",
				objname, ubus_strerror(ret));
		free(obj_methods);
		free(obj_type);
		return ret;
	}

	info("Published '%s' object\n", objname);

	strtob(agent_sign, strlen(agent_sign) / 2, agent_sig);
	memcpy(&mm.sign, agent_sig, 16);

	/* register with 1905-map plugin */
	ret = ubus_lookup_id(a->ubus_ctx, map_plugin, &map_id);
	if (ret) {
		/* TODO: if map plugin is not installed, retry
		 * after some time.
		 */
		dbg("plugin '%s' lookup failed. %s\n", map_plugin,
						ubus_strerror(ret));
		return ret;
	}

	blob_buf_init(&bb, 0);
	blobmsg_add_u32(&bb, "module", obj->id);
	btostr((unsigned char *)&mm, sizeof(struct map_module), data);
	blobmsg_add_string(&bb, "data", data);
	ret = ubus_invoke(a->ubus_ctx, map_id, "register", bb.head, NULL, 0,
			3000);
	if (ret) {
		warn("Failed to 'register' with %s (err = %s)\n",
				map_plugin, ubus_strerror(ret));
	}

	blob_buf_free(&bb);

	return ret;
}

void agent_remove_object(struct agent *a)
{
	if (a->ubus_ctx && a->obj.id != OBJECT_INVALID) {
		ubus_remove_object(a->ubus_ctx, &a->obj);
		free(a->obj.type);
		free((void *) a->obj.methods);
	}
}

/*
struct ubus_method wifiagent_methods[] = {
	UBUS_METHOD("config_ap", agent_config_ap, config_ap_params),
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
*/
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
