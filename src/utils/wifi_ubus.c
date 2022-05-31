/*
 * wifi_ubus.c - wifimngr ubus interface
 *
 * Copyright (C) 2022 IOPSYS Software Solutions AB. All rights reserved.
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
#include "../wifidefs.h"
#include <map_module.h>
#include <map2.h>

#include "utils.h"
#include "debug.h"

int wifi_ubus_scan_radio_req(struct ubus_context *ubus_ctx, const char *radio,
			     const char *ssid, int channel, int opclass)
{
	struct blob_buf bb = {};
	char name[256] = {};
	uint32_t id;
	int ret;

	trace("[%s] %s ssid %s channel %d opclass %d\n", radio, __func__,
	      ssid?:"*", channel, opclass);

	/* Get id from radio name */
	snprintf(name, sizeof(name), "wifi.radio.%s", radio);
        ret = ubus_lookup_id(ubus_ctx, name, &id);
        if (ret != UBUS_STATUS_OK)
		goto out;

	blob_buf_init(&bb, 0);
	/* Add ssid if requested */
	if (ssid)
		blobmsg_add_string(&bb, "ssid", ssid);
	if (channel)
		blobmsg_add_u32(&bb, "channel", channel);
	if (opclass)
		blobmsg_add_u32(&bb, "opclass", opclass);

	ret = ubus_invoke(ubus_ctx, id, "scan", bb.head, NULL, NULL, 3 * 1000);
	blob_buf_free(&bb);

out:
	trace("[%s] %s ret %d\n", radio, __func__, ret);
	return ret;
}

int wifi_ubus_ap_set_state(struct ubus_context *ubus_ctx, const char *ifname, bool up)
{
	struct blob_buf bb = {};
	char name[256] = {};
	uint32_t id;
	int ret;

	trace("[%s] %s %s", ifname, __func__, up ? "up" : "down");

	snprintf(name, sizeof(name), "wifi.ap.%s", ifname);
        ret = ubus_lookup_id(ubus_ctx, name, &id);
        if (ret != UBUS_STATUS_OK)
		goto out;

	blob_buf_init(&bb, 0);
	ret = ubus_invoke(ubus_ctx, id, up ? "up" : "down",
			  bb.head, NULL, NULL, 2 * 1000);
	blob_buf_free(&bb);

out:
	trace("[%s] %s ret %d\n", ifname, __func__, ret);
	return ret;
}

int wifi_ubus_start_cac(struct ubus_context *ubus_ctx, const char *radio, struct wifi_cac_entry *cac_entry)
{
	struct blob_buf bb = {};
	char name[256] = {};
	uint32_t id;
	int ret;

	trace("[%s] %s %d/%d method %d\n", radio, __func__, cac_entry->channel,
	    cac_entry->bw, cac_entry->method);

	/* Get id from radio name */
	snprintf(name, sizeof(name), "wifi.radio.%s", radio);
	ret = ubus_lookup_id(ubus_ctx, name, &id);
	if (ret != UBUS_STATUS_OK)
		goto out;

	/* Setup required params */
	blob_buf_init(&bb, 0);
	blobmsg_add_u32(&bb, "channel", cac_entry->channel);
	blobmsg_add_u32(&bb, "bandwidth", cac_entry->bw);
	blobmsg_add_u32(&bb, "method", cac_entry->method);

	ret = ubus_invoke(ubus_ctx, id, "start_cac", bb.head, NULL, NULL, 3 * 1000);
	blob_buf_free(&bb);

out:
	trace("[%s] %s ret %d\n", radio, __func__, ret);
	return ret;
}

int wifi_ubus_stop_cac(struct ubus_context *ubus_ctx, const char *radio)
{
	struct blob_buf bb = {};
	char name[256] = {};
	uint32_t id;
	int ret;

	trace("[%s] %s\n", radio, __func__);

	/* Get id from radio name */
	snprintf(name, sizeof(name), "wifi.radio.%s", radio);
	ret = ubus_lookup_id(ubus_ctx, name, &id);
	if (ret != UBUS_STATUS_OK)
		goto out;

	blob_buf_init(&bb, 0);
	ret = ubus_invoke(ubus_ctx, id, "stop_cac", bb.head, NULL, NULL, 3 * 1000);
	blob_buf_free(&bb);

out:
	trace("[%s] %s ret %d\n", radio, __func__, ret);
	return ret;
}

int wifi_ubus_del_neighbor(struct ubus_context *ubus_ctx, const char *ifname, uint8_t *bssid)
{
	struct blob_buf bb = {};
	char bssidstr[18] = {};
	char name[256] = {};
	uint32_t id;
	int ret;

	hwaddr_ntoa(bssid, bssidstr);
	trace("[%s] %s %s\n", ifname, __func__, bssidstr);

	/* Get id from ap name */
	snprintf(name, sizeof(name), "wifi.ap.%s", ifname);
	ret = ubus_lookup_id(ubus_ctx, name, &id);
	if (ret != UBUS_STATUS_OK)
		goto out;

	blob_buf_init(&bb, 0);
	blobmsg_add_string(&bb, "bssid", bssidstr);
	ret = ubus_invoke(ubus_ctx, id, "del_neighbor", bb.head,
			  NULL, NULL, 2 * 1000);
	blob_buf_free(&bb);

out:
	trace("[%s] %s ret %d\n", ifname, __func__, ret);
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
	int ret = 0;

	hwaddr_ntoa(nbr->bssid, bssidstr);
	snprintf(bssid_infostr, sizeof(bssid_infostr), "%u", nbr->bssid_info);

	trace("[%s]: %s %s channel %d bssidinfo %s\n",
	      ifname, __func__, bssidstr, nbr->channel, bssid_infostr);

	/* Get id from ap name */
	snprintf(name, sizeof(name), "wifi.ap.%s", ifname);
	ret = ubus_lookup_id(ubus_ctx, name, &id);
	if (ret != UBUS_STATUS_OK)
		goto out;

	blob_buf_init(&bb, 0);
	blobmsg_add_string(&bb, "bssid", bssidstr);
	blobmsg_add_u32(&bb, "channel", nbr->channel);
	blobmsg_add_string(&bb, "bssid_info", bssid_infostr);
	blobmsg_add_u32(&bb, "reg", nbr->reg);
	blobmsg_add_u32(&bb, "phy", nbr->phy);
	ret = ubus_invoke(ubus_ctx, id, "add_neighbor", bb.head,
			  NULL, NULL, 2 * 1000);
	blob_buf_free(&bb);

out:
	trace("[%s] %s ret %d\n", ifname, __func__, ret);
	return ret;
}

struct list_neighbor_ctx {
	struct nbr *nbr;
	int num;
	int max;
	int status;
};

static void wifi_ubus_list_neighbor_cb(struct ubus_request *req,
				       int type,
				       struct blob_attr *msg)
{
	struct list_neighbor_ctx *ctx = req->priv;
        static const struct blobmsg_policy list_neighbor_policy[] = {
                [0] = { .name = "neighbors", .type = BLOBMSG_TYPE_ARRAY },
	};
	struct blob_attr *tb[ARRAY_SIZE(list_neighbor_policy)];
	struct blob_attr *cur;
	struct nbr *nbr;
	int num, rem;

	ctx->num = 0;
	num = 0;

	blobmsg_parse(list_neighbor_policy, ARRAY_SIZE(list_neighbor_policy),
		      tb, blob_data(msg), blob_len(msg));

	if (!tb[0]) {
		ctx->status = -1;
		return;
	}

	blobmsg_for_each_attr(cur, tb[0], rem) {
		static const struct blobmsg_policy neighbor_policy[] = {
			[0] = { .name = "bssid", .type = BLOBMSG_TYPE_STRING },
			[1] = { .name = "bss_info", .type = BLOBMSG_TYPE_INT32 },
			[2] = { .name = "regulatory", .type = BLOBMSG_TYPE_INT32 },
			[3] = { .name = "channel", .type = BLOBMSG_TYPE_INT32 },
			[4] = { .name = "phy", .type = BLOBMSG_TYPE_INT32 },
		};
		struct blob_attr *neighbor_tb[ARRAY_SIZE(neighbor_policy)];

		if (WARN_ON(num >= ctx->max))
			break;

		blobmsg_parse(neighbor_policy, ARRAY_SIZE(neighbor_policy), neighbor_tb,
			      blobmsg_data(cur), blobmsg_data_len(cur));

		if (!neighbor_tb[0] || !neighbor_tb[1] || !neighbor_tb[2] || !neighbor_tb[3] || !neighbor_tb[4])
			continue;

		nbr = &ctx->nbr[num];

		hwaddr_aton(blobmsg_get_string(neighbor_tb[0]), nbr->bssid);
		nbr->bssid_info = blobmsg_get_u32(neighbor_tb[1]);
		nbr->reg = blobmsg_get_u32(neighbor_tb[2]);
		nbr->channel = blobmsg_get_u32(neighbor_tb[3]);
		nbr->phy = blobmsg_get_u32(neighbor_tb[4]);

		num++;
	}

	ctx->status = 0;
	ctx->num = num;
}

int wifi_ubus_list_neighbor(struct ubus_context *ubus_ctx, const char *ifname,
			    struct nbr *nbr, int *nbr_num)
{
	struct blob_buf bb = {};
	struct list_neighbor_ctx ctx = {
		.nbr = nbr,
		.max = *nbr_num,
		.num = 0,
		.status = -1,
	};
	char name[256] = {};
	uint32_t id;
	int ret;

	trace("[%s]: %s\n", ifname, __func__);

	/* Get id from ap name */
	snprintf(name, sizeof(name), "wifi.ap.%s", ifname);
	ret = ubus_lookup_id(ubus_ctx, name, &id);
	if (ret != UBUS_STATUS_OK)
		goto out;

	blob_buf_init(&bb, 0);
	ret = ubus_invoke(ubus_ctx, id, "list_neighbor", bb.head,
			  wifi_ubus_list_neighbor_cb, &ctx, 2 * 1000);
	blob_buf_free(&bb);

	if (ctx.status)
		ret = ctx.status;

	*nbr_num = ctx.num;
out:
	trace("[%s]: %s ret %d num %d\n", ifname, __func__, ret, *nbr_num);
	return ret;
}

static int wifi_ubus_monitor_add_del(struct ubus_context *ubus_ctx, const char *ifname,
				     uint8_t *macaddr, bool add)
{
	struct blob_buf bb = {};
	char macaddrstr[18] = {};
	char name[256] = {};
	uint32_t id;
	int ret;

	hwaddr_ntoa(macaddr, macaddrstr);
	trace("[%s] %s %s %s\n", ifname, __func__, macaddrstr, add ? "add" : "del");

	/* Get id from ap name */
	snprintf(name, sizeof(name), "wifi.ap.%s", ifname);
	ret = ubus_lookup_id(ubus_ctx, name, &id);
	if (ret != UBUS_STATUS_OK)
		goto out;

	blob_buf_init(&bb, 0);
	blobmsg_add_string(&bb, "sta", macaddrstr);
	ret = ubus_invoke(ubus_ctx, id, add ? "monitor_add" : "monitor_del",
			  bb.head, NULL, NULL, 2 * 1000);
	blob_buf_free(&bb);

out:
	trace("[%s] %s ret %d\n", ifname, __func__, ret);
	return ret;
}

int wifi_ubus_monitor_add(struct ubus_context *ubus_ctx, const char *ifname, uint8_t *macaddr)
{
	return wifi_ubus_monitor_add_del(ubus_ctx, ifname, macaddr, true);
}

int wifi_ubus_monitor_del(struct ubus_context *ubus_ctx, const char *ifname, uint8_t *macaddr)
{
	return wifi_ubus_monitor_add_del(ubus_ctx, ifname, macaddr, false);
}

struct monitor_get_ctx {
	struct wifi_monsta *monsta;
	int status;
};

static void wifi_ubus_monitor_get_cb(struct ubus_request *req,
				     int type,
				     struct blob_attr *msg)
{
	struct monitor_get_ctx *ctx = req->priv;
        static const struct blobmsg_policy monitor_get_policy[] = {
                [0] = { .name = "sta", .type = BLOBMSG_TYPE_TABLE },
	};
	struct blob_attr *tb[ARRAY_SIZE(monitor_get_policy)];
	static const struct blobmsg_policy attr_policy[] = {
		[0] = { .name = "macaddr", .type = BLOBMSG_TYPE_STRING },
		[1] = { .name = "seen", .type = BLOBMSG_TYPE_INT32 },
		[2] = { .name = "rssi_avg", .type = BLOBMSG_TYPE_INT32 },
		[3] = { .name = "rssi", .type = BLOBMSG_TYPE_ARRAY },
	};
	struct blob_attr *attr_data[ARRAY_SIZE(attr_policy)];
	static struct blobmsg_policy rssi_policy[] = {
		{ .type = BLOBMSG_TYPE_INT32 },
		{ .type = BLOBMSG_TYPE_INT32 },
		{ .type = BLOBMSG_TYPE_INT32 },
		{ .type = BLOBMSG_TYPE_INT32 },
	};
	struct blob_attr *rssi[ARRAY_SIZE(rssi_policy)];
	struct wifi_monsta *monsta;

	blobmsg_parse(monitor_get_policy, ARRAY_SIZE(monitor_get_policy),
		      tb, blob_data(msg), blob_len(msg));

	if (!tb[0]) {
		ctx->status = -1;
		return;
	}

	blobmsg_parse(attr_policy, ARRAY_SIZE(attr_policy),
		      attr_data, blobmsg_data(tb[0]), blobmsg_data_len(tb[0]));

	if (!attr_data[0] || !attr_data[1] || !attr_data[2] || !attr_data[3]) {
		ctx->status = -1;
		return;
	}

	monsta = ctx->monsta;

	hwaddr_aton(blobmsg_get_string(attr_data[0]), monsta->macaddr);
	monsta->last_seen = blobmsg_get_u32(attr_data[1]);
	monsta->rssi_avg = blobmsg_get_u32(attr_data[2]);

	blobmsg_parse_array(rssi_policy, ARRAY_SIZE(rssi_policy), rssi,
			    blobmsg_data(attr_data[3]), blobmsg_data_len(attr_data[3]));

	if (!rssi[0] || !rssi[1] || !rssi[2] || !rssi[3]) {
		ctx->status = -1;
		return;
	}

	monsta->rssi[0] = blobmsg_get_u32(rssi[0]);
	monsta->rssi[1] = blobmsg_get_u32(rssi[1]);
	monsta->rssi[2] = blobmsg_get_u32(rssi[2]);
	monsta->rssi[3] = blobmsg_get_u32(rssi[3]);

	ctx->status = 0;
}

int wifi_ubus_monitor_get(struct ubus_context *ubus_ctx, const char *ifname,
			  uint8_t *macaddr, struct wifi_monsta *monsta)
{
	struct blob_buf bb = {};
	struct monitor_get_ctx ctx = {
		.monsta = monsta,
		.status = -1,
	};
	char macaddrstr[18] = {};
	char name[256] = {};
	uint32_t id;
	int ret;

	hwaddr_ntoa(macaddr, macaddrstr);
	trace("[%s] %s %s %s\n", ifname, __func__, macaddrstr);

	/* Get id from ap name */
	snprintf(name, sizeof(name), "wifi.ap.%s", ifname);
	ret = ubus_lookup_id(ubus_ctx, name, &id);
	if (ret != UBUS_STATUS_OK)
		goto out;

	blob_buf_init(&bb, 0);
	blobmsg_add_string(&bb, "sta", macaddrstr);
	ret = ubus_invoke(ubus_ctx, id, "monitor_get", bb.head,
			  wifi_ubus_monitor_get_cb, &ctx, 2 * 1000);
	blob_buf_free(&bb);

	if (ctx.status)
		ret = ctx.status;

out:
	trace("[%s] %s ret %d\n", ifname, __func__, ret);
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

	/* preference = 0 - only when not supported by HW */
	if (!pref && score)
		pref = 1;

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

	trace("[%s] %s (max %d)\n", ctx->radio, __func__, ctx->max);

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

		trace("[%s] %s %u txpower %u bandwidth %u\n", ctx->radio, __func__, blobmsg_get_u32(attr_data[0]),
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
			trace("[%s] %s chan %u score %u (%u) dfs %u dfs_state %s\n",
			      ctx->radio,
			      __func__,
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

	trace("[%s] %s, max %d\n", radio, __func__, *num);
	*num = 0;

	/* Get id from radio name */
	snprintf(name, sizeof(name), "wifi.radio.%s", radio);
	ret = ubus_lookup_id(ubus_ctx, name, &id);
	if (ret != UBUS_STATUS_OK)
		goto out;

	blob_buf_init(&bb, 0);
	ret = ubus_invoke(ubus_ctx, id, "opclass_preferences", bb.head,
			  wifi_ubus_opclass_preferences_cb, &ctx,
			  2 * 1000);

	blob_buf_free(&bb);

out:
	trace("[%s] %s ret %d num %d\n", radio, __func__, ret, *num);
	return ret;
}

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

	trace("[%s] %s\n", radio, __func__);

	/* Get id from radio name */
	snprintf(name, sizeof(name), "wifi.radio.%s", radio);
	ret = ubus_lookup_id(ubus_ctx, name, &id);
	if (ret != UBUS_STATUS_OK)
		goto out;

	blob_buf_init(&bb, 0);
	ret = ubus_invoke(ubus_ctx, id, "status", bb.head,
			  wifi_ubus_radio_status_cb, &ctx,
			  2 * 1000);
	blob_buf_free(&bb);

	if (ctx.status)
		ret = ctx.status;

out:
	trace("[%s] %s ret %d ctx status %d\n", radio, __func__, ret);
	return ret;
}

int wifi_ubus_disconnect_sta(struct ubus_context *ubus_ctx, const char *ifname,
			     uint8_t *macaddr, uint16_t reason)
{
	struct blob_buf bb = {};
	char name[256] = {};
	char macstr[18] = {};
	uint32_t id;
	int ret;

	snprintf(macstr, sizeof(macstr), MACFMT, MAC2STR(macaddr));
	trace("[%s] %s " MACFMT "\n", ifname, __func__, macstr);

	/* Get id from ap name */
	snprintf(name, sizeof(name), "wifi.ap.%s", ifname);
	ret = ubus_lookup_id(ubus_ctx, name, &id);
	if (ret != UBUS_STATUS_OK)
		goto out;

	blob_buf_init(&bb, 0);
	/* Setup required params */
	blobmsg_add_string(&bb, "sta", macstr);
	blobmsg_add_u32(&bb, "reason", reason);

	ret = ubus_invoke(ubus_ctx, id, "disconnect", bb.head, NULL, NULL, 1 * 1000);
	blob_buf_free(&bb);

out:
	trace("[%s] %s ret %d\n", ifname, __func__, ret);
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

	/* Get id from ap name */
	snprintf(name, sizeof(name), "wifi.ap.%s", ifname);
	ret = ubus_lookup_id(ubus_ctx, name, &id);
	if (ret != UBUS_STATUS_OK)
		goto out;

	/* Setup required params */
	blob_buf_init(&bb, 0);
	t = blobmsg_open_array(&bb, "client");
	blobmsg_add_string(&bb, "", macstr);
	blobmsg_close_array(&bb, t);
	blobmsg_add_u32(&bb, "enable", enable);

	ret = ubus_invoke(ubus_ctx, id, "assoc_control", bb.head, NULL, NULL, 1 * 1000);
	blob_buf_free(&bb);

out:
	trace("[%s] %s ret %d\n", ifname, __func__, ret);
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
	trace("[%s] %s sta %s\n", name, __func__, macstr);

	snprintf(name, sizeof(name), "wifi.ap.%s", ifname);
	ret = ubus_lookup_id(ubus_ctx, name, &id);
	if (ret != UBUS_STATUS_OK)
		goto out;

	blob_buf_init(&bb, 0);
	blobmsg_add_string(&bb, "client", macstr);
	blobmsg_add_u32(&bb, "mode", mode);
	blobmsg_add_u32(&bb, "disassoc_tmo", disassoc_tmo);
	blobmsg_add_u32(&bb, "bssterm_dur", bssterm_dur);

	ret = ubus_invoke(ubus_ctx, id, "request_btm", bb.head,
			  NULL, NULL, 2 * 1000);
	blob_buf_free(&bb);

out:
	trace("[%s] %s ret %d\n", ifname, __func__, ret);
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
	trace("[%s] %s %s\n", ifname, __func__, macstr);

	snprintf(name, sizeof(name), "wifi.ap.%s", ifname);
	ret = ubus_lookup_id(ubus_ctx, name, &id);
	if (ret != UBUS_STATUS_OK)
		goto out;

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

out:
	trace("[%s] %s ret %d\n", ifname, __func__, ret);
	return ret;
}

int wifi_ubus_add_vendor_ie(struct ubus_context *ubus_ctx, const char *ifname, int mgmt,
			    char *oui, char *data)
{
	struct blob_buf bb = {};
	char name[256] = {};
	uint32_t id;
	int ret;

	trace("[%s] %s\n", ifname, __func__);

	/* Get id from ap name */
	snprintf(name, sizeof(name), "wifi.ap.%s", ifname);
	ret = ubus_lookup_id(ubus_ctx, name, &id);
	if (ret != UBUS_STATUS_OK)
		goto out;

	/* Setup required params */
	blob_buf_init(&bb, 0);
	blobmsg_add_u32(&bb, "mgmt", mgmt);
	blobmsg_add_string(&bb, "oui", oui);
	blobmsg_add_string(&bb, "data", data);

	ret = ubus_invoke(ubus_ctx, id, "add_vendor_ie", bb.head, NULL, NULL, 1 * 1000);
	blob_buf_free(&bb);

out:
	trace("[%s] %s ret %d\n", ifname, __func__, ret);
	return ret;
}

int wifi_ubus_del_vendor_ie(struct ubus_context *ubus_ctx, const char *ifname, int mgmt,
			    char *oui, char *data)
{
	struct blob_buf bb = {};
	char name[256] = {};
	uint32_t id;
	int ret;

	trace("[%s] %s\n", ifname, __func__);

	/* Get id from ap name */
	snprintf(name, sizeof(name), "wifi.ap.%s", ifname);
	ret = ubus_lookup_id(ubus_ctx, name, &id);
	if (ret != UBUS_STATUS_OK)
		goto out;

	/* Setup required params */
	blob_buf_init(&bb, 0);
	blobmsg_add_u32(&bb, "mgmt", mgmt);
	blobmsg_add_string(&bb, "oui", oui);
	if (data)
		blobmsg_add_string(&bb, "data", data);

	ret = ubus_invoke(ubus_ctx, id, "del_vendor_ie", bb.head, NULL, NULL, 1 * 1000);
	blob_buf_free(&bb);

out:
	trace("[%s] %s ret %d\n", ifname, __func__, ret);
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

	trace("[%s] %s\n", ifname, __func__);

	/* Get id from backhaul name */
	snprintf(name, sizeof(name), "wifi.backhaul.%s", ifname);
	ret = ubus_lookup_id(ubus_ctx, name, &id);
	if (ret != UBUS_STATUS_OK)
		goto out;

	blob_buf_init(&bb, 0);
	ret = ubus_invoke(ubus_ctx, id, "4addr", bb.head,
			  wifi_ubus_get_4addr_cb, &ctx, 1 * 1000);
	blob_buf_free(&bb);

	if (ret || ctx.status)
		goto out;

	*enable = ctx.enable;

out:
	trace("[%s] %s ret %d enable %d\n", ifname, __func__, ret, *enable);
	return ret;
}

int wifi_ubus_set_4addr(struct ubus_context *ubus_ctx, const char *ifname, bool enable)
{
	struct blob_buf bb = {};
	char name[256] = {};
	uint32_t id;
	int ret;

	trace("[%s] %s %d\n", ifname, __func__, enable);

	/* Get id from backhaul name */
	snprintf(name, sizeof(name), "wifi.backhaul.%s", ifname);
	ret = ubus_lookup_id(ubus_ctx, name, &id);
	if (ret != UBUS_STATUS_OK)
		goto out;

	blob_buf_init(&bb, 0);
	blobmsg_add_u32(&bb, "enable", enable);

	ret = ubus_invoke(ubus_ctx, id, "4addr", bb.head, NULL, NULL, 1 * 1000);
	blob_buf_free(&bb);

out:
	trace("[%s] %s ret %d\n", ifname, __func__, ret);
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

	trace("[%s] %s\n", ifname, __func__);

	/* Get id from radio name */
	snprintf(name, sizeof(name), "wifi.ap.%s", ifname);
	ret = ubus_lookup_id(ubus_ctx, name, &id);
	if (ret != UBUS_STATUS_OK)
		goto out;

	blob_buf_init(&bb, 0);
	ret = ubus_invoke(ubus_ctx, id, "status", bb.head,
			  wifi_ubus_ap_status_cb, &ctx,
			  2 * 1000);
	blob_buf_free(&bb);

	if (ctx.status)
		ret = ctx.status;

out:
	trace("[%s] %s ret %d\n", ifname, __func__, ret);
	return ret;
}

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

		if (WARN_ON(num >= ctx->max))
			break;

		blobmsg_parse(bss_policy, ARRAY_SIZE(bss_policy), bss_tb,
			      blobmsg_data(cur), blobmsg_data_len(cur));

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

	trace("[%s] %s\n", radio, __func__);

	/* Get id from radio name */
	snprintf(name, sizeof(name), "wifi.radio.%s", radio);
	ret = ubus_lookup_id(ubus_ctx, name, &id);
	if (ret != UBUS_STATUS_OK)
		goto out;

	blob_buf_init(&bb, 0);
	ret = ubus_invoke(ubus_ctx, id, "scanresults", bb.head,
			  wifi_ubus_radio_scanresults_cb, &ctx,
			  2 * 1000);
	blob_buf_free(&bb);

	if (ctx.status)
		ret = ctx.status;

	*num = ctx.num;

out:
	trace("[%s] %s ret %d num %d max %d\n", radio, __func__, ret, *num, ctx.max);
	return ret;
}

int wifi_ubus_chan_switch(struct ubus_context *ubus_ctx, const char *ifname,
			  int channel, int bandwidth, int count)
{
	struct blob_buf bb = {};
	char name[256] = {};
	uint32_t id;
	int ret;

	trace("[%s] %s chan %d bw %d\n", ifname, __func__, channel, bandwidth);

	snprintf(name, sizeof(name), "wifi.ap.%s", ifname);
	ret = ubus_lookup_id(ubus_ctx, name, &id);
	if (ret != UBUS_STATUS_OK)
		goto out;

	blob_buf_init(&bb, 0);

	blobmsg_add_u32(&bb, "freq", c2f(channel));
	blobmsg_add_u32(&bb, "bw", bandwidth);
	blobmsg_add_u32(&bb, "count", count);
	ret = ubus_invoke(ubus_ctx, id, "chan_switch", bb.head,
			  NULL, NULL, 2 * 1000);
	blob_buf_free(&bb);

out:
	trace("[%s] %s ret %d\n", ifname, __func__, ret);
	return ret;
}

struct ap_assoclist_ctx {
	const char *ifname;
	uint8_t *sta;
	int num;
	int max;
	int status;
};

static void wifi_ubus_ap_assoclist_cb(struct ubus_request *req,
				      int type,
				      struct blob_attr *msg)
{
	struct ap_assoclist_ctx *ctx = req->priv;
	static const struct blobmsg_policy assoclist_policy[] = {
		[0] = { .name="assoclist", .type = BLOBMSG_TYPE_ARRAY },
	};
	struct blob_attr *tb[ARRAY_SIZE(assoclist_policy)];
	struct blob_attr *cur;
	int num = 0;
	int rem;

	blobmsg_parse(assoclist_policy, ARRAY_SIZE(assoclist_policy),
		      tb, blob_data(msg), blob_len(msg));

	if (!tb[0]) {
		ctx->status = -1;
		return;
	}

	blobmsg_for_each_attr(cur, tb[0], rem) {
		static const struct blobmsg_policy attr_policy[] = {
			[0] = { .name = "macaddr", .type = BLOBMSG_TYPE_STRING},
		};
		struct blob_attr *attr_data[ARRAY_SIZE(attr_policy)];

		blobmsg_parse(attr_policy, ARRAY_SIZE(attr_policy),
			      attr_data, blobmsg_data(cur), blobmsg_data_len(cur));

		if (!attr_data[0])
			continue;

		if (WARN_ON(num >= ctx->max))
			break;

		hwaddr_aton(blobmsg_get_string(attr_data[0]), &ctx->sta[num * 6]);
		num++;
	}

	ctx->num = num;
	ctx->status = 0;
}

int wifi_ubus_ap_assoclist(struct ubus_context *ubus_ctx, const char *ifname,
			   uint8_t *sta, int *num)
{
	struct blob_buf bb = { 0 };
	char name[256] = {};
	struct ap_assoclist_ctx ctx = {
		.ifname = ifname,
		.sta = sta,
		.num = 0,
		.max = *num,
		.status = -1
	};
	uint32_t id;
	int ret;

	trace("[%s] %s\n", ifname, __func__);

	snprintf(name, sizeof(name), "wifi.ap.%s", ifname);
	ret = ubus_lookup_id(ubus_ctx, name, &id);
	if (ret != UBUS_STATUS_OK)
		goto out;

	blob_buf_init(&bb, 0);
	ret = ubus_invoke(ubus_ctx, id, "assoclist", bb.head,
			  wifi_ubus_ap_assoclist_cb, &ctx, 2 * 1000);
	blob_buf_free(&bb);

	*num = ctx.num;
out:
	trace("[%s] %s ret %d num %d\n", ifname, __func__, ret, *num);
	return ret;
}

int wifi_ubus_request_neighbor(struct ubus_context *ubus_ctx, const char *ifname,
			       struct wifi_request_neighbor_param *param)
{
	char client_macstr[18] = { 0 };
	char bssid_macstr[18] = { 0 };
	struct blob_buf bb = { 0 };
	char objname[32] = {0};
	char ssid_str[33] = {0};
	uint32_t id;
	uint8_t *pos;
	int i, j, ret = -1;

	trace("[%s]: %s\n", ifname, __func__);

	blob_buf_init(&bb, 0);

	if (!param->sta_addr)
		goto out;

	snprintf(objname, 31, "wifi.ap.%s", ifname);
	ret = ubus_lookup_id(ubus_ctx, objname, &id);
	if (ret != UBUS_STATUS_OK)
		goto out;

	hwaddr_ntoa(param->sta_addr, client_macstr);
	blobmsg_add_string(&bb, "client", client_macstr);

	if (param->opclass)
		blobmsg_add_u32(&bb, "opclass", param->opclass);

	if (param->channel)
		blobmsg_add_u32(&bb, "channel", param->channel);

	if (param->bssid) {
		hwaddr_ntoa(param->bssid, bssid_macstr);
		blobmsg_add_string(&bb, "bssid", bssid_macstr);
	}

	/* TODO: revisit */
	/* Set mode to PASSIVE/100ms explicitly */
	blobmsg_add_string(&bb, "mode", "passive");
	blobmsg_add_u32(&bb, "duration", 100);

	if (param->reporting_detail)
		blobmsg_add_u32(&bb, "reporting_detail", param->reporting_detail);

	if (param->ssid_len && param->ssid) {
		if (param->ssid_len > 32) {
			trace("[%s:%d] ssid too long\n", __func__, __LINE__);
			goto out;
		}
		snprintf(ssid_str, 33, "%s", param->ssid);
		blobmsg_add_string(&bb, "ssid", ssid_str);
	}

	/* If the value of the Number of AP Channel Reports field (h)
	 * in the query is greater than zero and the value of the
	 * Channel Number field in the query is 255, then h AP Channel
	 * Report subelements shall be included in the 802.11 Beacon
	 * request, each containing the specified Operating Class and
	 * Channel List.
	 */
	if (param->num_report && param->channel == 255) {
		void *aa, *t, *b;

		dbg("|%s:%d| adding AP Channel Reports\n",
				__func__, __LINE__);

		aa = blobmsg_open_array(&bb, "channel_report");
		pos = param->report;
		for (i = 0; i < param->num_report; i++) {
			struct ap_channel_report *rep =
					(struct ap_channel_report *) pos;

			t = blobmsg_open_table(&bb, "");
			blobmsg_add_u32(&bb, "opclass", rep->opclass);
			b = blobmsg_open_array(&bb, "channels");
			for (j = 0; j < (rep->len - 1); j++)
				blobmsg_add_u32(&bb, NULL, rep->channel[j]);
			blobmsg_close_array(&bb, b);
			blobmsg_close_table(&bb, t);
			pos += 1 + rep->len;
		}
		blobmsg_close_array(&bb, aa);
	}

	if (param->num_element) {
		void *c;

		dbg("|%s:%d| adding Element IDs\n",
				__func__, __LINE__);

		c = blobmsg_open_array(&bb, "request_element");
		pos = param->element;
		for (i = 0; i < param->num_element; i++) {
			blobmsg_add_u32(&bb, NULL, *pos);
			pos += 1;
		}
		blobmsg_close_array(&bb, c);
	}

	dbg("|%s:%d| ubus call request_neighbor on %s\n",
		__func__, __LINE__, ifname);

	ret = ubus_invoke(ubus_ctx, id, "request_neighbor", bb.head,
		NULL, NULL, 2 * 1000);

	if (ret) {
		trace("[%s:%d] ubus call failed for %s send, ret = %d\n",
			__func__, __LINE__, objname, ret);
		goto out;
	}

out:
	blob_buf_free(&bb);

	trace("[%s]: %s ret %d\n", ifname, __func__, ret);
	return ret;
}
