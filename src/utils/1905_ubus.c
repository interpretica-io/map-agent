/*
 * 1905_ubus.c - implements ieee1905 ubus interface functions
 *
 * Copyright (C) 2020 IOPSYS Software Solutions AB. All rights reserved.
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

#include <map_module.h>
#include <map2.h>

#include "utils.h"
#include "debug.h"

static void ieee1905_ubus_buildcmdu_cb(struct ubus_request *req,
			  int type, struct blob_attr *msg)
{
	struct cmdu_buff **buff = (struct cmdu_buff **) req->priv;
	struct blob_attr *tb[2];
	static const struct blobmsg_policy ev_attr[2] = {
		[0] = { .name = "type", .type = BLOBMSG_TYPE_INT32 },
		[1] = { .name = "data", .type = BLOBMSG_TYPE_STRING }
	};
	uint16_t cmdu_type = 0, mid = 0;
	char *data;
	uint8_t origin[6] = { 0 };
	uint8_t *tlv;
	uint32_t b_len;

	if (!msg)
		return;

	blobmsg_parse(ev_attr, 2, tb, blob_data(msg), blob_len(msg));

	if (!tb[0] || !tb[1])
		return;

	cmdu_type = blobmsg_get_u32(tb[0]);
	data = blobmsg_get_string(tb[1]);
	if (!data)
		return;

	dbg("|%s:%d| type = %u data = %s\n", __func__, __LINE__,
			cmdu_type, data);

	b_len = (strlen(data)/2) - 3;

	tlv = (uint8_t *) calloc(1, b_len);
	if (!tlv)
		return;

	strtob(data, b_len, tlv);

	*buff = cmdu_alloc_custom(cmdu_type, &mid, NULL, origin,
			tlv, b_len);
	free(tlv);
}

struct cmdu_buff *ieee1905_ubus_buildcmdu(struct ubus_context *ubus_ctx,
			  uint16_t msg_type)
{
	struct blob_buf b = { 0 };
	int ret = 0;
	uint32_t id;
	struct cmdu_buff *buff = NULL;

	dbg("|%s:%d| Entry\n", __func__, __LINE__);

	memset(&b, 0, sizeof(struct blob_buf));
	blob_buf_init(&b, 0);

	blobmsg_add_u32(&b, "type", (uint32_t)msg_type);

	if (ubus_lookup_id(ubus_ctx, "ieee1905", &id)) {
		dbg("|%s:%d| not present ieee1905", __func__, __LINE__);
		goto out;
	}

	/* TODO: move to utils/1905_ubus.c */
	ret = ubus_invoke(ubus_ctx, id, "buildcmdu",
			b.head, ieee1905_ubus_buildcmdu_cb,
			&buff, 5000);
	if (ret) {
		dbg("|%s:%d| ubus call failed for |ieee1905 buildcmdu|",
					__func__, __LINE__);
		goto out;
	}
out:
	blob_buf_free(&b);
	return buff;
}

static void ieee1905_ubus_send_cmdu_cb(struct ubus_request *req,
			  int type, struct blob_attr *msg)
{
	struct json_object *jobj = NULL;
	struct json_object *tmp;
	uint16_t *mid;
	char *str;

	if (!msg || !req->priv) {
		err("%s: Message recieved is NULL\n", __func__);
		return;
	}

	mid = (uint16_t *)req->priv;

	trace("[%s] mid: %d\n", __func__, *mid);

	str = (char *)blobmsg_format_json_indent(msg, true, -1);

	if (str) {
		jobj = json_tokener_parse(str);
		free(str);
	}

	if (jobj == NULL)
		return;

	if (json_object_object_get_ex(jobj, "mid", &tmp)) {
		*mid = json_object_get_int(tmp);
		dbg("[%s:%d] agent map-mid:%d\n", __func__, __LINE__, *mid);
	}

	json_object_put(jobj);
}

int ieee1905_ubus_send_cmdu(struct ubus_context *ubus_ctx,
			  struct cmdu_buff *cmdu, uint16_t *msgid)
{
	struct blob_buf bb = {};
	char dst_addr[18] = {};
	uint32_t id;
	int ret;

	ret = ubus_lookup_id(ubus_ctx, "ieee1905", &id);
	if (ret != UBUS_STATUS_OK)
		goto out;

	blob_buf_init(&bb, 0);

	blobmsg_add_u32(&bb, "type", cmdu_get_type(cmdu));

	hwaddr_ntoa(cmdu->origin, dst_addr);

	blobmsg_add_string(&bb, "dst", dst_addr);
	blobmsg_add_u32(&bb, "mid", (uint32_t)cmdu_get_mid(cmdu));

	trace("|%s:%d|cmdu:%d|egress:%s|dst:%s|mid:%u|datalen:%u|\n",
		  __func__, __LINE__,
		  cmdu_get_type(cmdu),
		  "TODO", dst_addr, cmdu_get_mid(cmdu), cmdu->datalen);

	if (cmdu->datalen) {
		char *tlv_str = NULL;
		uint16_t len = 0;

		//char tlv_str[1500] = {0};

		len = (cmdu->datalen * 2) + 1;

		tlv_str = (char *)calloc(1, len);
		if (!tlv_str)
			goto out;
		btostr(cmdu->data, cmdu->datalen, tlv_str);

		tlv_str[len-1] = '\0';

		blobmsg_add_string(&bb, "data", tlv_str);
		trace("|%s:%d|data:%s|\n", __func__, __LINE__, tlv_str);
		free(tlv_str);
	}

	ret = ubus_invoke(ubus_ctx, id, "cmdu", bb.head,
			ieee1905_ubus_send_cmdu_cb, msgid, 2 * 1000);
	blob_buf_free(&bb);

	if (ret) {
		trace("[%s:%d] ubus call failed for |ieee1905 send| rc: %d\n",
					__func__, __LINE__, ret);
		goto out;
	}

	trace("|%s:%d| msgid = %d\n", __func__, __LINE__, *msgid);

out:
	trace("%s ret %d\n", __func__, ret);
	return ret;
}
