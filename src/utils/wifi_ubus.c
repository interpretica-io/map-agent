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

#include <cmdu.h>

#include <easy/easy.h>
#include "../wifidefs.h"
#include <map_module.h>
#include <map2.h>

#include "utils/utils.h"
#include "utils/debug.h"

int wifi_ubus_scan_radio_req(struct ubus_context *ubus_ctx, const char *radio, const char *ssid)
{
	struct blob_buf bb = {};
	char name[256] = {};
	uint32_t id;
	int status;
	int ret;

	trace("[%s] scan request\n", radio);

	blob_buf_init(&bb, 0);

	/* Get id from radio name */
	snprintf(name, sizeof(name), "wifi.radio.%s", radio);
        status = ubus_lookup_id(ubus_ctx, name, &id);
        if (status != UBUS_STATUS_OK)
		return -1;

	/* Add ssid if requested */
	if (ssid)
		blobmsg_add_string(&bb, "ssid", ssid);

	ret = ubus_invoke(ubus_ctx, id, "scan", bb.head, NULL, NULL, 3 * 1000);
	if (ret)
		dbg("scan (radio %s ssid %s) failed (ret = %d)\n", radio, ssid?: "any", ret);

	blob_buf_free(&bb);
	return ret;
}

int wifi_ubus_ap_set_state(struct ubus_context *ubus_ctx, const char *ifname, bool up)
{
	struct blob_buf bb = {};
	char name[256] = {};
	uint32_t id;
	int status;
	int ret;

	trace("[%s] ap set state %s", ifname, up ? "up" : "down");

	snprintf(name, sizeof(name), "wifi.ap.%s", ifname);
        status = ubus_lookup_id(ubus_ctx, name, &id);
        if (status != UBUS_STATUS_OK)
		return -1;

	blob_buf_init(&bb, 0);
	ret = ubus_invoke(ubus_ctx, id, up ? "up" : "down",
			  bb.head, NULL, NULL, 2 * 1000);
	blob_buf_free(&bb);

	return ret;
}

int wifi_ubus_start_cac(struct ubus_context *ubus_ctx, const char *radio, struct wifi_cac_entry *cac_entry)
{
	struct blob_buf bb = {};
	char name[256] = {};
	uint32_t id;
	int status;
	int ret;

	dbg("[%s] start_cac %d/%d method %d\n", radio, cac_entry->channel,
	    cac_entry->bw, cac_entry->method);

	blob_buf_init(&bb, 0);

	/* Get id from radio name */
	snprintf(name, sizeof(name), "wifi.radio.%s", radio);
	status = ubus_lookup_id(ubus_ctx, name, &id);
	if (status != UBUS_STATUS_OK)
		return -1;

	/* Setup required params */
	blobmsg_add_u32(&bb, "channel", cac_entry->channel);
	blobmsg_add_u32(&bb, "bandwidth", cac_entry->bw);
	blobmsg_add_u32(&bb, "method", cac_entry->method);

	ret = ubus_invoke(ubus_ctx, id, "start_cac", bb.head, NULL, NULL, 3 * 1000);
	if (ret)
		warn("[%s] start_cac %d/%d method %d failed\n", radio,
		     cac_entry->channel, cac_entry->bw, cac_entry->method);

	blob_buf_free(&bb);

	return ret;
}

int wifi_ubus_stop_cac(struct ubus_context *ubus_ctx, const char *radio)
{
	struct blob_buf bb = {};
	char name[256] = {};
	uint32_t id;
	int status;
	int ret;

	dbg("[%s] stop_cac\n", radio);

	blob_buf_init(&bb, 0);

	/* Get id from radio name */
	snprintf(name, sizeof(name), "wifi.radio.%s", radio);
	status = ubus_lookup_id(ubus_ctx, name, &id);
	if (status != UBUS_STATUS_OK)
		return -1;

	ret = ubus_invoke(ubus_ctx, id, "stop_cac", bb.head, NULL, NULL, 3 * 1000);
	if (ret)
		warn("[%s] stop_cac failed\n", radio);

	blob_buf_free(&bb);

	return ret;
}

int wifi_ubus_del_neighbor(struct ubus_context *ubus_ctx, const char *ifname, uint8_t *bssid)
{
	struct blob_buf bb = {};
	char bssidstr[18] = {};
	char name[256] = {};
	uint32_t id;
	int status;
	int ret = 0;

	hwaddr_ntoa(bssid, bssidstr);
	trace("[%s] del neighbor %s\n", ifname, bssidstr);

	/* Get id from ap name */
	snprintf(name, sizeof(name), "wifi.ap.%s", ifname);
	status = ubus_lookup_id(ubus_ctx, name, &id);
	if (status != UBUS_STATUS_OK)
		return -1;

	blob_buf_init(&bb, 0);
	blobmsg_add_string(&bb, "bssid", bssidstr);
	ret = ubus_invoke(ubus_ctx, id, "del_neighbor", bb.head,
			  NULL, NULL, 2 * 1000);
	blob_buf_free(&bb);

	trace("[%s] del neighbor %s ret %d\n", ifname, bssidstr, ret);
	return ret;
}

int wifi_ubus_add_neighbor(struct ubus_context *ubus_ctx, const char *ifname,
			   struct nbr *nbr)
{
	struct blob_buf bb = {};
	char bssidstr[18] = {};
	char bssid_infostr[12] = {};
	char name[256] = {};
	uint32_t id;
	int status;
	int ret = 0;

	hwaddr_ntoa(nbr->bssid, bssidstr);
	snprintf(bssid_infostr, sizeof(bssid_infostr), "%u", nbr->bssid_info);

	trace("[%s]: add neighbor %s channel %d bssidinfo %s\n",
	      ifname, bssidstr, nbr->channel, bssid_infostr);

	/* Get id from ap name */
	snprintf(name, sizeof(name), "wifi.ap.%s", ifname);
	status = ubus_lookup_id(ubus_ctx, name, &id);
	if (status != UBUS_STATUS_OK)
		return -1;

	blob_buf_init(&bb, 0);
	blobmsg_add_string(&bb, "bssid", bssidstr);
	blobmsg_add_u32(&bb, "channel", nbr->channel);
	blobmsg_add_string(&bb, "bssid_info", bssid_infostr);
	blobmsg_add_u32(&bb, "reg", nbr->reg);
	blobmsg_add_u32(&bb, "phy", nbr->phy);
	ret = ubus_invoke(ubus_ctx, id, "add_neighbor", bb.head,
			  NULL, NULL, 2 * 1000);
	blob_buf_free(&bb);

	trace("[%s] add neighbor %s ret %d\n", ifname, bssidstr, ret);
	return ret;
}

/* opclass preferences context */
struct opclass_preferences_ctx
{
	const char *radio;
	struct wifi_opclass_supported_element *opclass;
	int *num;
	int max;
};

static uint8_t opclass_preferences_recalc_score(uint32_t score)
{
	uint8_t pref;

	/* Unknown/not supported */
	if (score == 255)
		pref = 15;
	else if (score > 100)
		pref = 15;
	else
		pref = (score * 15) / 100;

	return pref;
}

static void wifi_ubus_opclass_preferences_cb(struct ubus_request *req,
					     int type,
					     struct blob_attr *msg)
{
	struct opclass_preferences_ctx *ctx = req->priv;
        static const struct blobmsg_policy pref_opclass_policy[] = {
                [0] = { .name = "pref_opclass", .type = BLOBMSG_TYPE_ARRAY },
	};
	struct blob_attr *tb[ARRAY_SIZE(pref_opclass_policy)];
	struct blob_attr *pref_opclass;
	struct blob_attr *cur;
	int len;
	int rem;
	int i, j;

	trace("[%s] opclass preferences cb (max %d)\n", ctx->radio, ctx->max);

	/* Prepare result buffer */
	memset(ctx->opclass, 0, sizeof(*ctx->opclass) * ctx->max);
	*(ctx->num) = 0;

	blobmsg_parse(pref_opclass_policy, ARRAY_SIZE(pref_opclass_policy), tb, blob_data(msg), blob_len(msg));
	pref_opclass = tb[0];
	if (!pref_opclass)
		return;

	len = blobmsg_check_array(pref_opclass, BLOBMSG_TYPE_TABLE);
	if (len > ctx->max)
		return;

	i = 0;
	j = 0;

	blobmsg_for_each_attr(cur, pref_opclass, rem) {
		static const struct blobmsg_policy attr_policy[] = {
			[0] = { .name = "opclass", .type = BLOBMSG_TYPE_INT32 },
			[1] = { .name = "bandwidth", .type = BLOBMSG_TYPE_INT32 },
			[2] = { .name = "txpower", .type = BLOBMSG_TYPE_INT32 },
			[3] = { .name = "channels", .type = BLOBMSG_TYPE_ARRAY },
		};
		struct blob_attr *attr_data[ARRAY_SIZE(attr_policy)];
		struct blob_attr *cur_chan;
		int rem_chan;

		if (blobmsg_type(cur) != BLOBMSG_TYPE_TABLE)
			continue;

		blobmsg_parse(attr_policy, ARRAY_SIZE(attr_policy),
			      attr_data, blobmsg_data(cur), blobmsg_data_len(cur));

		if (!attr_data[0] || !attr_data[1] || !attr_data[2] || !attr_data[3])
			continue;

		if (WARN_ON(i >= len))
			break;

		trace("[%s] opclass %u txpower %u bandwidth %u\n", ctx->radio, blobmsg_get_u32(attr_data[0]),
		      blobmsg_get_u32(attr_data[2]), blobmsg_get_u32(attr_data[1]));

		ctx->opclass[i].id = (uint8_t) blobmsg_get_u32(attr_data[0]);
		ctx->opclass[i].bandwidth = blobmsg_get_u32(attr_data[1]);;
		ctx->opclass[i].max_txpower = (uint8_t) blobmsg_get_u32(attr_data[2]);

		j = 0;

		blobmsg_for_each_attr(cur_chan, attr_data[3], rem_chan) {
			static const struct blobmsg_policy chan_policy[] = {
				[0] = { .name = "channel", .type = BLOBMSG_TYPE_INT32 },
				[1] = { .name = "score", .type = BLOBMSG_TYPE_INT32 },
				[2] = { .name = "dfs", .type = BLOBMSG_TYPE_INT32 },
				[3] = { .name = "dfs_state", .type = BLOBMSG_TYPE_STRING },
				[4] = { .name = "cac_time", .type = BLOBMSG_TYPE_INT32 },
				[5] = { .name = "nop_time", .type = BLOBMSG_TYPE_INT32 },
			};
			struct blob_attr *chan_data[ARRAY_SIZE(chan_policy)];
			uint8_t score;

			if (blobmsg_type(cur_chan) != BLOBMSG_TYPE_TABLE)
				continue;

			if (WARN_ON(j >= ARRAY_SIZE(ctx->opclass[i].supp_chanlist)))
				break;

			blobmsg_parse(chan_policy, ARRAY_SIZE(chan_policy),
				      chan_data, blobmsg_data(cur_chan), blobmsg_data_len(cur_chan));

			if (!chan_data[0] ||  !chan_data[1] || ! chan_data[2])
				continue;

			score = opclass_preferences_recalc_score(blobmsg_get_u32(chan_data[1]));
			trace("[%s] opclass chan %u score %u (%u) dfs %u dfs_state %s\n",
			      ctx->radio,
			      chan_data[0] ? blobmsg_get_u32(chan_data[0]) : 0,
			      chan_data[1] ? blobmsg_get_u32(chan_data[1]) : 0,
			      score,
			      chan_data[2] ? blobmsg_get_u32(chan_data[2]) : 0,
			      chan_data[3] ? blobmsg_get_string(chan_data[3]) : "none");

			ctx->opclass[i].supp_chanlist[j].channel = (uint8_t) blobmsg_get_u32(chan_data[0]);
			ctx->opclass[i].supp_chanlist[j].pref = score;
			ctx->opclass[i].supp_chanlist[j].dfs = (uint8_t) blobmsg_get_u32(chan_data[2]);

			if (chan_data[3])
				strncpy(ctx->opclass[i].supp_chanlist[j].dfs_state,
					blobmsg_get_string(chan_data[3]),
					sizeof(ctx->opclass[i].supp_chanlist[j].dfs_state));
			if (chan_data[4])
				ctx->opclass[i].supp_chanlist[j].cac_time = blobmsg_get_u32(chan_data[4]);
			if (chan_data[5])
				ctx->opclass[i].supp_chanlist[j].nop_time = blobmsg_get_u32(chan_data[5]);

			j++;
		}

		ctx->opclass[i].num_supported_channels = j;
		i++;
	}

	*(ctx->num) = i;
}

int wifi_ubus_opclass_preferences(struct ubus_context *ubus_ctx, const char *radio,
				  struct wifi_opclass_supported_element *opclass,
				  int *num)
{
	struct opclass_preferences_ctx ctx = {
			.radio = radio,
			.opclass = opclass,
			.max = *num,
			.num = num,
	};
	struct blob_buf bb = {};
	char name[256] = {};
	uint32_t id;
	int ret;

	trace("[%s] opclass preferences, max %d\n", radio, *num);
	*num = 0;

	blob_buf_init(&bb, 0);

	/* Get id from radio name */
	snprintf(name, sizeof(name), "wifi.radio.%s", radio);
	ret = ubus_lookup_id(ubus_ctx, name, &id);
	if (ret != UBUS_STATUS_OK)
		return -1;

	ret = ubus_invoke(ubus_ctx, id, "opclass_preferences", bb.head,
			  wifi_ubus_opclass_preferences_cb, &ctx,
			  2 * 1000);

	blob_buf_free(&bb);

	trace("[%s] opclass preferences ret %d num %d\n", radio, ret, *num);
	return ret;
}

#if 0
int wifi_ubus_assoclist(struct ubus_context *ubus_ctx, struct netif_fh *fh)
{
	struct blob_buf bb = {};
	int ret;

	blob_buf_init(&bb, 0);
	/* blobmsg_add_string(&bb, "vif", fh->name); */
	dbg("Calling 'assoclist' for ap = %s\n", fh->name);
	ret = ubus_invoke(ubus_ctx, fh->wifi, "assoclist", bb.head,
					list_stas, fh, 2 * 1000);
	if (ret) {
		dbg("Failed to get assoclist (ret = %d)\n", ret);
		blob_buf_free(&bb);
		return -1;
	}
	blob_buf_free(&bb);
	return 0;
}
#endif

struct radio_status_ctx {
	const char *radio;
	struct wifi_radio_status *radio_status;
	int status;
};

static void wifi_ubus_radio_status_cb(struct ubus_request *req,
				      int type,
				      struct blob_attr *msg)
{
	struct radio_status_ctx *ctx = req->priv;
        static const struct blobmsg_policy radio_status_policy[] = {
                [0] = { .name = "opclass", .type = BLOBMSG_TYPE_INT32 },
                [1] = { .name = "channel", .type = BLOBMSG_TYPE_INT32 },
                [2] = { .name = "bandwidth", .type = BLOBMSG_TYPE_INT32 },
		/* TODO add more fields if required */
	};
	struct blob_attr *tb[ARRAY_SIZE(radio_status_policy)];

	blobmsg_parse(radio_status_policy, ARRAY_SIZE(radio_status_policy),
		      tb, blob_data(msg), blob_len(msg));

	if (!tb[0] || !tb[1] || !tb[2]) {
		ctx->status = -1;
		return;
	}

	ctx->radio_status->opclass = blobmsg_get_u32(tb[0]);
	ctx->radio_status->channel = blobmsg_get_u32(tb[1]);
	ctx->radio_status->bandwidth = blobmsg_get_u32(tb[2]);

	ctx->status = 0;
}

int wifi_ubus_radio_status(struct ubus_context *ubus_ctx, const char *radio,
			   struct wifi_radio_status *radio_status)
{
	struct radio_status_ctx ctx = {
			.radio = radio,
			.radio_status = radio_status,
	};
	struct blob_buf bb = {};
	char name[256] = {};
	uint32_t id;
	int ret;

	trace("[%s] radio status\n", radio);

	/* Get id from radio name */
	snprintf(name, sizeof(name), "wifi.radio.%s", radio);
	ret = ubus_lookup_id(ubus_ctx, name, &id);
	if (ret != UBUS_STATUS_OK)
		return -1;

	blob_buf_init(&bb, 0);
	ret = ubus_invoke(ubus_ctx, id, "status", bb.head,
			  wifi_ubus_radio_status_cb, &ctx,
			  2 * 1000);
	blob_buf_free(&bb);

	trace("[%s] radio status ret %d ctx status %d\n", radio, ret, ctx.status);
	if (ctx.status)
		ret = ctx.status;

	return ret;
}

#if 0
int _wifi_ubus_radio_scanresults(struct ubus_context *ubus_ctx, const char *radio,
			   struct wifi_radio_element *radio_element)
{
	struct blob_buf bb = {};
	char name[256] = {};
	uint32_t id;
	int ret;

	if (!radio || !strlen(radio))
		return -1;

	trace("[%s] radio scanresults\n", radio);

	/* Get id from radio name */
	snprintf(name, sizeof(name), "wifi.radio.%s", radio);
	id = ubus_get_object(ubus_ctx, name);
	if (id == WIFI_OBJECT_INVALID)
		return -1;

	blob_buf_init(&bb, 0);
	ret = ubus_invoke(ubus_ctx, id, "scanresults", bb.head,
			  parse_scanresults, radio_element,
			  2 * 1000);
	blob_buf_free(&bb);

	return ret;
}
#endif

int wifi_ubus_disconnect_sta(struct ubus_context *ubus_ctx, const char *ifname,
			     uint8_t *macaddr, uint16_t reason)
{
	struct blob_buf bb = {};
	char name[256] = {};
	char macstr[18] = {};
	uint32_t id;
	int ret;

	snprintf(macstr, sizeof(macstr), MACFMT, MAC2STR(macaddr));
	trace("[%s] disconnect sta " MACFMT "\n", ifname, macstr);

	blob_buf_init(&bb, 0);

	/* Get id from ap name */
	snprintf(name, sizeof(name), "wifi.ap.%s", ifname);
	ret = ubus_lookup_id(ubus_ctx, name, &id);
	if (ret != UBUS_STATUS_OK)
		return -1;

	/* Setup required params */
	blobmsg_add_string(&bb, "sta", macstr);
	blobmsg_add_u32(&bb, "reason", reason);

	ret = ubus_invoke(ubus_ctx, id, "disconnect", bb.head, NULL, NULL, 1 * 1000);
	blob_buf_free(&bb);

	return ret;
}

int wifi_ubus_assoc_control(struct ubus_context *ubus_ctx, const char *ifname,
			    uint8_t *macaddr, int enable)
{
	struct blob_buf bb = {};
	char name[256] = {};
	char macstr[18] = {};
	uint32_t id;
	int ret;
	void *t;

	snprintf(macstr, sizeof(macstr), MACFMT, MAC2STR(macaddr));
	trace("[%s] restrict sta " MACFMT " %s\n", ifname, macstr, enable ? "enable" : "disable");

	blob_buf_init(&bb, 0);

	/* Get id from ap name */
	snprintf(name, sizeof(name), "wifi.ap.%s", ifname);
	ret = ubus_lookup_id(ubus_ctx, name, &id);
	if (ret != UBUS_STATUS_OK)
		return -1;

	/* Setup required params */
	t = blobmsg_open_array(&bb, "client");
	blobmsg_add_string(&bb, "", macstr);
	blobmsg_close_array(&bb, t);
	blobmsg_add_u32(&bb, "enable", enable);

	ret = ubus_invoke(ubus_ctx, id, "assoc_control", bb.head, NULL, NULL, 1 * 1000);
	blob_buf_free(&bb);

	return ret;
}


int wifi_ubus_request_btm(struct ubus_context *ubus_ctx, const char *ifname, uint8_t *macaddr,
			  uint8_t mode, uint32_t disassoc_tmo, uint32_t bssterm_dur)
{
	struct blob_buf bb = {};
	char name[256] = {};
	char macstr[18] = {};
	uint32_t id;
	int ret;

	snprintf(macstr, sizeof(macstr), MACFMT, MAC2STR(macaddr));
	trace("[%s] sta %s request btm\n", name, macstr);

	snprintf(name, sizeof(name), "wifi.ap.%s", ifname);
	ret = ubus_lookup_id(ubus_ctx, name, &id);
	if (ret != UBUS_STATUS_OK)
		return -1;

	blob_buf_init(&bb, 0);
	blobmsg_add_string(&bb, "client", macstr);
	blobmsg_add_u32(&bb, "mode", mode);
	blobmsg_add_u32(&bb, "disassoc_tmo", disassoc_tmo);
	blobmsg_add_u32(&bb, "bssterm_dur", bssterm_dur);

	ret = ubus_invoke(ubus_ctx, id, "request_btm", bb.head,
			  NULL, NULL, 2 * 1000);
	blob_buf_free(&bb);

	return ret;
}

int wifi_ubus_request_transition(struct ubus_context *ubus_ctx, const char *ifname, uint8_t *macaddr,
				 uint8_t bss_num, uint8_t *bss, int timeout)
{
	struct blob_buf bb = {};
	char name[256] = {};
	char macstr[18] = {};
	uint8_t *bssid;
	uint32_t id;
	int ret;
	void *t;
	int i;

	snprintf(macstr, sizeof(macstr), MACFMT, MAC2STR(macaddr));
	trace("[%s] sta %s request transition\n", ifname, macstr);

	snprintf(name, sizeof(name), "wifi.ap.%s", ifname);
	ret = ubus_lookup_id(ubus_ctx, name, &id);
	if (ret != UBUS_STATUS_OK)
		return -1;

	blob_buf_init(&bb, 0);
	blobmsg_add_string(&bb, "client", macstr);
	t = blobmsg_open_array(&bb, "bssid");
	for (i = 0; i < bss_num; i++) {
		bssid = &bss[i * 6];
		snprintf(macstr, sizeof(macstr), MACFMT, MAC2STR(bssid));
		blobmsg_add_string(&bb, "", macstr);
	}
	blobmsg_close_array(&bb, t);
	blobmsg_add_u32(&bb, "timeout", timeout);

	ret = ubus_invoke(ubus_ctx, id, "request_transition", bb.head,
			  NULL, NULL, 2 * 1000);
	blob_buf_free(&bb);

	return ret;
}

int wifi_ubus_add_vendor_ie(struct ubus_context *ubus_ctx, const char *ifname, int mgmt,
			    char *oui, char *data)
{
	struct blob_buf bb = {};
	char name[256] = {};
	uint32_t id;
	int ret;

	trace("[%s] add venddor ie\n", ifname);

	/* Get id from ap name */
	snprintf(name, sizeof(name), "wifi.ap.%s", ifname);
	ret = ubus_lookup_id(ubus_ctx, name, &id);
	if (ret != UBUS_STATUS_OK)
		return -1;

	/* Setup required params */
	blob_buf_init(&bb, 0);
	blobmsg_add_u32(&bb, "mgmt", mgmt);
	blobmsg_add_string(&bb, "oui", oui);
	blobmsg_add_string(&bb, "data", data);

	ret = ubus_invoke(ubus_ctx, id, "add_vendor_ie", bb.head, NULL, NULL, 1 * 1000);
	blob_buf_free(&bb);

	return ret;
}

int wifi_ubus_del_vendor_ie(struct ubus_context *ubus_ctx, const char *ifname, int mgmt,
			    char *oui, char *data)
{
	struct blob_buf bb = {};
	char name[256] = {};
	uint32_t id;
	int ret;

	trace("[%s] del venddor ie\n", ifname);


	/* Get id from ap name */
	snprintf(name, sizeof(name), "wifi.ap.%s", ifname);
	ret = ubus_lookup_id(ubus_ctx, name, &id);
	if (ret != UBUS_STATUS_OK)
		return -1;

	/* Setup required params */
	blob_buf_init(&bb, 0);
	blobmsg_add_u32(&bb, "mgmt", mgmt);
	blobmsg_add_string(&bb, "oui", oui);
	if (data)
		blobmsg_add_string(&bb, "data", data);

	ret = ubus_invoke(ubus_ctx, id, "del_vendor_ie", bb.head, NULL, NULL, 1 * 1000);
	blob_buf_free(&bb);

	return ret;
}

struct sta_4addr_ctx {
	bool enable;
	int status;
};

static void wifi_ubus_get_4addr_cb(struct ubus_request *req,
				   int type,
				   struct blob_attr *msg)
{
	struct sta_4addr_ctx *ctx = req->priv;
        static const struct blobmsg_policy sta_4addr_policy[] = {
                [0] = { .name = "status", .type = BLOBMSG_TYPE_INT32 },
	};
	struct blob_attr *tb[ARRAY_SIZE(sta_4addr_policy)];

	blobmsg_parse(sta_4addr_policy, ARRAY_SIZE(sta_4addr_policy),
		      tb, blob_data(msg), blob_len(msg));

	if (!tb[0]) {
		ctx->status = -1;
		return;
	}

	ctx->enable = blobmsg_get_u32(tb[0]);
	ctx->status = 0;
}

int wifi_ubus_get_4addr(struct ubus_context *ubus_ctx, const char *ifname, bool *enable)
{
	struct blob_buf bb = {};
	char name[256] = {};
	uint32_t id;
	struct sta_4addr_ctx ctx = {};
	int ret;

	trace("[%s] get 4addr\n", ifname);

	/* Get id from backhaul name */
	snprintf(name, sizeof(name), "wifi.backhaul.%s", ifname);
	ret = ubus_lookup_id(ubus_ctx, name, &id);
	if (ret != UBUS_STATUS_OK)
		return -1;

	blob_buf_init(&bb, 0);
	ret = ubus_invoke(ubus_ctx, id, "4addr", bb.head,
			  wifi_ubus_get_4addr_cb, &ctx, 1 * 1000);
	blob_buf_free(&bb);

	if (ret || ctx.status)
		return -1;

	*enable = ctx.enable;
	return ret;
}

int wifi_ubus_set_4addr(struct ubus_context *ubus_ctx, const char *ifname, bool enable)
{
	struct blob_buf bb = {};
	char name[256] = {};
	uint32_t id;
	int ret;

	trace("[%s] set 4addr %d\n", ifname, enable);

	/* Get id from backhaul name */
	snprintf(name, sizeof(name), "wifi.backhaul.%s", ifname);
	ret = ubus_lookup_id(ubus_ctx, name, &id);
	if (ret != UBUS_STATUS_OK)
		return -1;

	blob_buf_init(&bb, 0);
	blobmsg_add_u32(&bb, "enable", enable);

	ret = ubus_invoke(ubus_ctx, id, "4addr", bb.head, NULL, NULL, 1 * 1000);
	blob_buf_free(&bb);

	return ret;
}

struct ap_status_ctx {
	const char *ifname;
	struct wifi_ap_status *ap_status;
	int status;
};

static void wifi_ubus_ap_status_cb(struct ubus_request *req,
				   int type,
				   struct blob_attr *msg)
{
	struct ap_status_ctx *ctx = req->priv;
        static const struct blobmsg_policy ap_status_policy[] = {
                [0] = { .name = "channel", .type = BLOBMSG_TYPE_INT32 },
                [1] = { .name = "bssid", .type = BLOBMSG_TYPE_STRING },
                [2] = { .name = "ssid", .type = BLOBMSG_TYPE_STRING },
                [3] = { .name = "utilization", .type = BLOBMSG_TYPE_INT32 },
		/* TODO add more fields if required */
	};
	struct blob_attr *tb[ARRAY_SIZE(ap_status_policy)];

	blobmsg_parse(ap_status_policy, ARRAY_SIZE(ap_status_policy),
		      tb, blob_data(msg), blob_len(msg));

	if (!tb[0] || !tb[1] || !tb[2]) {
		ctx->status = -1;
		return;
	}

	/* Copy required data to ctx here */
	ctx->ap_status->channel = blobmsg_get_u32(tb[0]);
	strncpy((char *) &ctx->ap_status->ssid[0], blobmsg_get_string(tb[2]), sizeof(ctx->ap_status->ssid));
	if (hwaddr_aton(blobmsg_get_string(tb[1]), ctx->ap_status->bssid) == NULL) {
		ctx->status = -1;
		return;
	}

	if (tb[3])
		ctx->ap_status->utilization = blobmsg_get_u32(tb[3]);

	ctx->status = 0;
}

int wifi_ubus_ap_status(struct ubus_context *ubus_ctx, const char *ifname,
			struct wifi_ap_status *ap_status)
{
	struct ap_status_ctx ctx = {
		.ifname = ifname,
		.ap_status = ap_status,
		.status = -1,
	};
	struct blob_buf bb = {};
	char name[256] = {};
	uint32_t id;
	int ret;

	trace("[%s] ap status\n", ifname);

	/* Get id from radio name */
	snprintf(name, sizeof(name), "wifi.ap.%s", ifname);
	ret = ubus_lookup_id(ubus_ctx, name, &id);
	if (ret != UBUS_STATUS_OK)
		return -1;

	blob_buf_init(&bb, 0);
	ret = ubus_invoke(ubus_ctx, id, "status", bb.head,
			  wifi_ubus_ap_status_cb, &ctx,
			  2 * 1000);
	blob_buf_free(&bb);

	trace("[%s] ap status ret %d ctx status %d\n", ifname, ret, ctx.status);
	if (ctx.status)
		ret = ctx.status;

	return ret;
}

#if 0
struct radio_scanresults_ctx {
	const char *radio;
	struct wifi_bss *bss;
	int num;
	int max;
	int status;
};

static void wifi_ubus_radio_scanresults_cb(struct ubus_request *req,
					   int type,
					   struct blob_attr *msg)
{
	struct wifi_bss *bss;
	struct radio_scanresults_ctx *ctx = req->priv;
        static const struct blobmsg_policy radio_scanresults_policy[] = {
                [0] = { .name = "accesspoints", .type = BLOBMSG_TYPE_ARRAY },
	};
	struct blob_attr *tb[ARRAY_SIZE(radio_scanresults_policy)];
	struct blob_attr *cur;
	int rem, num;

	blobmsg_parse(radio_scanresults_policy, ARRAY_SIZE(radio_scanresults_policy),
		      tb, blob_data(msg), blob_len(msg));

	num = 0;
	ctx->num = 0;

	if (!tb[0]) {
		ctx->status = -1;
		return;
	}

	blobmsg_for_each_attr(cur, tb[0], rem) {
                static const struct blobmsg_policy bss_policy[] = {
                        [0] = { .name = "ssid", .type = BLOBMSG_TYPE_STRING },
                        [1] = { .name = "bssid", .type = BLOBMSG_TYPE_STRING },
                        [2] = { .name = "channel", .type = BLOBMSG_TYPE_INT32 },
                        [3] = { .name = "bandwidth", .type = BLOBMSG_TYPE_INT32 },
                        [4] = { .name = "rssi", .type = BLOBMSG_TYPE_INT32 },
                        [5] = { .name = "load_stas", .type = BLOBMSG_TYPE_INT32 },
                        [6] = { .name = "load_utilization", .type = BLOBMSG_TYPE_INT32 }
                };
                struct blob_attr *bss_tb[ARRAY_SIZE(bss_policy)];

		if (num >= ctx->max)
			break;

		blobmsg_parse(bss_policy, ARRAY_SIZE(bss_policy), bss_tb,
			      blob_data(cur), blob_len(cur));

		if (!bss_tb[0] || !bss_tb[1] || !bss_tb[2] || !bss_tb[3] || !bss_tb[4] || !bss_tb[5] || !bss_tb[6])
			continue;

		bss = &ctx->bss[num];

		strncpy((char *) bss->ssid, blobmsg_get_string(bss_tb[0]), sizeof(bss->ssid));
		hwaddr_aton(blobmsg_get_string(bss_tb[1]), bss->bssid);
		bss->channel = blobmsg_get_u32(bss_tb[2]);

		switch (blobmsg_get_u32(bss_tb[3])) {
		case 20:
			bss->curr_bw = BW20;
			break;
		case 40:
			bss->curr_bw = BW40;
			break;
		case 80:
			bss->curr_bw = BW80;
			break;
		case 160:
			bss->curr_bw = BW160;
			break;
		case 8080:
			bss->curr_bw = BW8080;
			break;
		default:
			bss->curr_bw = BW20;
			break;
		}
		bss->rssi = blobmsg_get_u32(bss_tb[4]);
		bss->load.sta_count = blobmsg_get_u32(bss_tb[5]);
		bss->load.utilization = blobmsg_get_u32(bss_tb[6]);

		num++;
	}

	ctx->num = num;
	ctx->status = 0;
}

int wifi_ubus_radio_scanresults(struct ubus_context *ubus_ctx, const char *radio,
				struct wifi_bss *bss, int *num)
{
	struct radio_scanresults_ctx ctx = {
		.radio = radio,
		.bss = bss,
		.num = 0,
		.max = *num,
		.status = -1,
	};
	struct blob_buf bb = {};
	char name[256] = {};
	uint32_t id;
	int ret;

	trace("[%s] radio scanresults\n", radio);

	/* Get id from radio name */
	snprintf(name, sizeof(name), "wifi.radio.%s", radio);
	id = ubus_get_object(ubus_ctx, name);
	if (id == WIFI_OBJECT_INVALID)
		return -1;

	blob_buf_init(&bb, 0);
	ret = ubus_invoke(ubus_ctx, id, "scanresults", bb.head,
			  wifi_ubus_radio_scanresults_cb, &ctx,
			  2 * 1000);
	blob_buf_free(&bb);

	trace("[%s] radio scanresults ret %d ctx status %d num %d (%d)\n",
	      radio, ret, ctx.status, ctx.num, ctx.max);

	if (ctx.status)
		ret = ctx.status;

	*num = ctx.num;

	return ret;
}
#endif
