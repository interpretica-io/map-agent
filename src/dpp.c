/*
 * Copyright (C) 2023 IOPSYS Software Solutions AB. All rights reserved.
 */
#if (EASYMESH_VERSION > 2)
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <arpa/inet.h>
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <ctype.h>

#include <sys/stat.h>
#include <json-c/json.h>
#include <libubox/blobmsg.h>
#include <libubox/blobmsg_json.h>
#include <libubox/uloop.h>
#include <libubox/ustream.h>
#include <libubox/utils.h>
#include <libubus.h>
#include <sys/ioctl.h>
#include <net/if_arp.h>

#include <linux/if_bridge.h>
#include <netlink/socket.h>

#include <netinet/in.h>
#include <net/if.h>

#include <easy/easy.h>
#include <cmdu.h>
#include <1905_tlvs.h>
#include "wifi.h"

#include <i1905_wsc.h>

#include <uci.h>
#include <map_module.h>
#include <easymesh.h>
#include <dirent.h>

#include <openssl/err.h>
#include <openssl/bn.h>
#include <openssl/evp.h>
#include <openssl/x509.h>
#include <openssl/ec.h>

#ifdef USE_LIBDPP
#include <dpp_api.h>
#endif
#include "timer.h"
#include "utils/1905_ubus.h"
#include "utils/utils.h"
#include "utils/debug.h"
#include "utils/dpp_sock.h"
#include "utils/keygen.h"
#include "utils/liblist.h"
#include "steer_rules.h"

#include "dpp.h"

#include "config.h"
#include "nl.h"
#include "agent.h"
#include "agent_ubus.h"
#include "agent_ubus_dbg.h"
#include "agent_map.h"
#include "cmdu_extension.h"
#include "agent_cmdu.h"
#include "agent_tlv.h"
#include "backhaul.h"
#include "backhaul_blacklist.h"

char *str2hex(char *cstr, int len, char *hexstr)
{
	int i, j;

	for (i = 0, j = 0; i < len; ++i, j += 2)
		sprintf(hexstr + j, "%02x", cstr[i] & 0xff);

	return hexstr;
}

char *agent_get_backhaul_hex(struct agent *a, enum wifi_band band,
			   char *encryption, char *hex_ssid, char *hex_key)
{
	struct netif_ap *ap;
	char *ifname = NULL;

	list_for_each_entry(ap, &a->aplist, list) {
		char *ssid;
		char *key;

		if (!ap->cfg || !(ap->cfg->multi_ap & 0x01))
			continue;

		if (ap->cfg->band != band)
			continue;

		ssid = ap->cfg->ssid;
		key = ap->cfg->key;

		str2hex(ssid, strlen(ssid), hex_ssid);
		str2hex(key, strlen(key), hex_key);
		strncpy(encryption, ap->cfg->encryption, 31);
		ifname = (char *)ap->cfg->name;
		break;
	}

	return ifname;
}

const char *dpp_frame_type2str(uint8_t type)
{
	if (type == DPP_PA_AUTHENTICATION_REQ)
		return "Authentication Request";
	else if (type == DPP_PA_AUTHENTICATION_RESP)
		return "Authentication Response";
	else if (type == DPP_PA_AUTHENTICATION_CONF)
		return "Authentication Confirm";
	else if (type == DPP_PA_PEER_DISCOVERY_REQ)
		return "Peer Discovery Request";
	else if (type == DPP_PA_PEER_DISCOVERY_RESP)
		return "Peer Discovery Response";
	else if (type == DPP_PA_PKEX_V1_EXCHANGE_REQ)
		return "PKEX Version 1 Exchange Request";
	else if (type == DPP_PA_PKEX_EXCHANGE_RESP)
		return "PKEX Exchange Response";
	else if (type == DPP_PA_PKEX_COMMIT_REVEAL_REQ)
		return "PKEX Commit-Reveal Request";
	else if (type == DPP_PA_PKEX_COMMIT_REVEAL_RESP)
		return "PKEX Commit-Reveal Response";
	else if (type == DPP_PA_CONFIGURATION_RESULT)
		return "Configuration Result";
	else if (type == DPP_PA_CONNECTION_STATUS_RESULT)
		return "Connection Status Result";
	else if (type == DPP_PA_PRESENCE_ANNOUNCEMENT)
		return "Presence Announcement";
	else if (type == DPP_PA_RECONFIG_ANNOUNCEMENT)
		return "Reconfiguration Announcement";
	else if (type == DPP_PA_RECONFIG_AUTH_REQ)
		return "Reconfiguration Authentication Request";
	else if (type == DPP_PA_RECONFIG_AUTH_RESP)
		return "Reconfiguration Authentication Response";
	else if (type == DPP_PA_RECONFIG_AUTH_CONF)
		return "Reconfiguration Authentication Confirm";
	else if (type == DPP_PA_PKEX_EXCHANGE_REQ)
		return "PKEX Exchange Request";
	else if (type == 0x13)
		return "Push Button Presence Announcement";
	else if (type == 0x14)
		return "Push Button Presence Announcement Response";
	else if (type == 0x15)
		return "Private Peer Introduction Query";
	else if (type == 0x16)
		return "Private Peer Introduction Notify";
	else if (type == 0x17)
		return "Private Peer Introduction Update";
	return "Unknown";
}

/* PROXY AGENT MODE FUNC */
void dpp_sta_event_handler(void *agent, struct blob_attr *msg)
{
	struct agent *a = (struct agent *)agent;
	char ifname[16] = {0}, event[16] = {0};
	struct blob_attr *tb[3];
	static const struct blobmsg_policy ev_attr[3] = {
		[0] = { .name = "ifname", .type = BLOBMSG_TYPE_STRING },
		[1] = { .name = "event", .type = BLOBMSG_TYPE_STRING },
		[2] = { .name = "data", .type = BLOBMSG_TYPE_TABLE },
	};
	struct netif_ap *ap;

	blobmsg_parse(ev_attr, 3, tb, blob_data(msg), blob_len(msg));

	if (!tb[0] || !tb[1] || !tb[2])
		return;

	strncpy(ifname,	blobmsg_data(tb[0]), sizeof(ifname) - 1);
	strncpy(event, blobmsg_data(tb[1]), sizeof(event) - 1);

	ap = get_netif_by_name(a, ifname);
	if (!ap)
		return;

	if (ap->cfg->multi_ap == 0x01)
		return;

	if (!strcmp(event, "action")) {
		struct blob_attr *data[2];
		static const struct blobmsg_policy data_attr[2] = {
			[0] = { .name = "macaddr", .type = BLOBMSG_TYPE_STRING },
			[1] = { .name = "raw", .type = BLOBMSG_TYPE_STRING },
		};
		char mac_str[18] = {0};
		uint8_t enrollee[6] = {0};
		char *framestr;
		uint8_t *frame;
		int framelen = 0;

		blobmsg_parse(data_attr, 2, data, blobmsg_data(tb[2]),
				blobmsg_data_len(tb[2]));

		if (!data[0] || !data[1])
			return;

		strncpy(mac_str, blobmsg_data(data[0]), sizeof(mac_str) - 1);

		if (!hwaddr_aton(mac_str, enrollee))
			return;

		framestr = (char *)blobmsg_data(data[1]);

		framelen = strlen(framestr);
		framelen = framelen / 2;
		frame = calloc(framelen, sizeof(uint8_t));
		if (!frame)
			return;

		if (!strtob(framestr, framelen, frame)) {
			free(frame);
			return;
		}
#if 0
		if (*frame == 0x04) {
			uint8_t *ptr = frame;

			ptr++;

			if (FRAME_IS_DPP_PUB_AF(ptr)) {
				struct cmdu_buff *cmdu;
				int frametype;

				ptr += 6; /* PA Type + oui + oui type + crypto suite */

				warn("|%s:%d| received DPP action frame!\n",
					__func__, __LINE__);


				frametype = dpp_get_pub_af_type(frame + 1, framelen - 1);
				if (frametype == 255)
					goto out;

				dppf = dpp_enrollee_get_frame(a, e, frametype);
				if (dppf && !timestamp_expired(&dppf->time, 500) &&
				    framelen == dppf->len && !memcmp(dppf->data, frame, framelen)) {
					warn("|%s:%d| identical frame handled withing last 500ms from enrolle:"MACFMT" dropping frame type:%d\n",
					     __func__, __LINE__, MAC2STR(enrollee), frametype);
					goto out;
				}

				ptr++; /* frame type */
				if (frametype == DPP_PA_PRESENCE_ANNOUNCEMENT) {
					uint16_t attrlen = 0;
					uint8_t *pos;

					pos = dpp_get_attr(ptr,
							framelen - labs(ptr - frame),
							DPP_ATTR_R_BOOTSTRAP_KEY_HASH,
							&attrlen);
					if (pos) {
						struct dpp_chirp *c;

						c = dpp_chirp_get(a, pos);
						if (!c) {
							dbg("|%s:%d| matching chrip not found, allocate\n",
							    __func__, __LINE__);
							c = dpp_chirp_alloc(a, pos);
							if (!c) {
								dbg("|%s:%d| Failed to allocate chirp\n",
								    __func__, __LINE__);
								goto out;
							}
						}

						e->chirp = c;
						if (c->auth_req && c->chirp_fd.fd > 0) {
							struct dpp_frame *auth_req = c->auth_req;

							socket_send_dpp_tcp_message(c->chirp_fd.fd,
								auth_req->data,
								auth_req->len);
							warn("|%s:%d| already have assoc req frame!\n", __func__, __LINE__);
							goto out;
						}

					}
				}

				ptr += 5;

				if (e->chirp) {
					cmdu = agent_gen_proxied_encap_dpp(a,
							enrollee,
							frametype,
							framelen - 1, frame + 1,
							32,
							e->chirp->hash);

					if (cmdu) {
						agent_send_cmdu(a, cmdu);
						cmdu_free(cmdu);
					}
				}
				dpp_enrollee_add_frame(a, e, frametype, framelen, frame);
			} else if (FRAME_IS_DPP_GAS_FRAME(ptr)) {
				struct cmdu_buff *cmdu;
				int frametype;


				ptr++;

				frametype = dpp_get_gas_frame_type(frame + 1, framelen - 1);
				if (frametype == 255)
					goto out;

				if (e->chirp) {
					cmdu = agent_gen_proxied_encap_dpp(a,
							enrollee,
							frametype,
							framelen - 1, frame + 1,
							32,
							e->chirp->hash);
					if (cmdu) {
						agent_send_cmdu(a, cmdu);
						cmdu_free(cmdu);
					}
				}

				dpp_enrollee_add_frame(a, e, frametype, framelen, frame);
			}
		}
#endif
		free(frame);
	}
}

static unsigned char hexdigit2int(unsigned char xd)
{
	if (xd <= '9')
		return xd - '0';
	xd = tolower(xd);
	if (xd == 'a')
		return 10;
	if (xd == 'b')
		return 11;
	if (xd == 'c')
		return 12;
	if (xd == 'd')
		return 13;
	if (xd == 'e')
		return 14;
	if (xd == 'f')
		return 15;
  	return 0;
}

int hexstr2str(const char *hexstr, int buflen, char *buf)
{
	const char *src = hexstr;
	char *dst = buf;
	int i = 0;

	while (*src != '\0' && buflen > i) {
		const unsigned char high = hexdigit2int(*src++);
		const unsigned char low  = hexdigit2int(*src++);
		*dst++ = (high << 4) | low;
		i++;
	}

	*dst = '\0';
	return 0;
}

#if 0
int dpp_get_keys(struct agent *a)
{
	struct dpp_context_wifi *dpp = &a->dpp_ctx;
	struct blob_buf keys = { 0 };
	struct blob_attr *key;
	int rem;
	int rc = -1;
	static const struct blobmsg_policy attr[] = {
		[0] = { .name = "keys", .type = BLOBMSG_TYPE_ARRAY },
	};
	struct blob_attr *tb[ARRAY_SIZE(attr)];

	blob_buf_init(&keys, 0);

	if (!blobmsg_add_json_from_file(&keys, DPP_KEY_FILE)) {
		warn("Failed to parse %s\n", DPP_KEY_FILE);
		goto out;
	}

	blobmsg_parse(attr, ARRAY_SIZE(attr), tb, blob_data(keys.head), blob_len(keys.head));
	if (!tb[0])
		goto out;

	blobmsg_for_each_attr(key, tb[0], rem) {
		static const struct blobmsg_policy uri_attr[4] = {
			[0] = { .name = "type", .type = BLOBMSG_TYPE_STRING },
			[1] = { .name = "key", .type = BLOBMSG_TYPE_STRING },
		};
		struct blob_attr *tb1[ARRAY_SIZE(uri_attr)];
		char *key_str;
		char *type;
		uint8_t *key_buf;
		int len;

		blobmsg_parse(uri_attr, ARRAY_SIZE(uri_attr), tb1, blobmsg_data(key), blob_len(key));
		if (!tb1[0] || !tb1[1])
			continue;

		type = blobmsg_data(tb1[0]);
		if (!type)
			continue;

		key_str = blobmsg_data(tb1[1]);
		if (!key_str)
			continue;

		len = strlen(key_str) / 2;

		key_buf = calloc(1, len);
		if (!key_buf)
			continue;

		strtob(key_str, len, key_buf);

		if (!strcmp(type, "ec_priv")) {
			dpp->ec_len = len;
			dpp->ec_key = key_buf;
		} else
			free(key_buf);
	}

out:
	blob_buf_free(&keys);
	return rc;
}

int dpp_append_key_file(struct agent *a, uint8_t *key, int key_len, char *type)
{
	struct json_object *key_json, *arr, *val, *new;
	int rv, len, i;
	char *key_str;

	key_str = calloc(1, (key_len * 2) + 1);
	if (!key_str)
		return -1;

	btostr(key, key_len, key_str);

	key_json = json_object_from_file(DPP_KEY_FILE);
	if (!key_json) {
		warn("|%s:%d| failed to read json:%s error:%s. "\
		     "Try to generate new\n", __func__, __LINE__, DPP_KEY_FILE,
		     json_util_get_last_err());

		key_json = json_object_new_object();
		if (!key_json)
			goto out;

		arr = json_object_new_array();
		if (!arr)
			goto out_uri;

		json_object_object_add(key_json, "keys", arr);
	}

	rv = json_object_object_get_ex(key_json, "keys", &arr);
	if (!rv || !arr)
		goto out_uri;

	if (!json_object_is_type(arr, json_type_array)) {
		warn("|%s:%d| file:%s is not expected format\n", __func__,
		     __LINE__, DPP_KEY_FILE);
		goto out_uri;
	}

	len = json_object_array_length(key_json);
	for (i = 0; i < len; i++) {
		struct json_object *t;
		const char *p;

		t = json_object_array_get_idx(arr, i);
		if (!t) {
			warn("|%s:%d| couldn't get entry:%d from uri array",
			     __func__, __LINE__, i);
			continue;
		}

		p = json_get_string(t, "type");
		if (strncmp(p, type, 32)) /* arbitrary length */
			continue;

		/* hash already exists in file */
		/* TODO: possibly type has changed? */
		goto out;
	}

	new = json_object_new_object();
	if (!new)
		goto out_uri;

	val = json_object_new_string(key_str);
	if (!val) {
		json_object_put(new);
		goto out_uri;
	}

	json_object_object_add(new, "key", val);

	val = json_object_new_string(type);
	if (!val) {
		json_object_put(new);
		goto out_uri;
	}

	json_object_object_add(new, "type", val);
	json_object_array_add(arr, new);
	json_object_to_file(DPP_KEY_FILE, key_json);
out_uri:
	json_object_put(key_json);
out:
	free(key_str);
	return 0;
}

int dpp_gen_keypair(struct agent *a)
{
	struct dpp_context_wifi *dpp = &a->dpp_ctx;
	int rc;

	rc = ec_gen_keypair(&dpp->ec_key, &dpp->ec_len);
	if (rc < 0)
		return rc;

	dpp_append_key_file(a, dpp->ec_key, dpp->ec_len, "ec_priv");

	return 0;
}
#endif

void dpp_send_event(struct agent *a)
{
	char data[128] = { 0 };

	snprintf(data, sizeof(data), "{"\
			"\"event\":\"dpp\","\
			"\"data\": {"\
				"\"status\":\"%s\","\
				"\"reason\":\"%s\","\
			"}"\
		"}", "success", "completed");

	agent_notify_event(a, "map.agent", data);
}

int dpp_frame_handler(void *dpp, uint8_t *smac, enum dpp_event ev,
		      uint8_t *frame, size_t framelen)
{
	int frametype = 0;
	struct agent *a;

	dbg("%s: ----->\n", __func__);

	a = dpp_get_ctx_private_data(dpp);
	if (!a) {
		err("%s: Error no private data!\n", __func__);
		return -1;
	}

	dbg("%s: DPP_EVENT: event = %d smac = " MACFMT", frame = %p, len = %zu\n",
		__func__, ev, MAC2STR(smac), frame, framelen);

	switch (ev) {
	case DPP_EVENT_TX_FRAME: {
		struct cmdu_buff *cmdu;

		if (!smac) {
			err("%s: Error: smac = NULL\n", __func__);
			return -1;
		}

		if (!frame) {
			err("%s: Error: frame = NULL\n", __func__);
			return -1;
		}

		if (!framelen) {
			err("%s: Err: framelen = 0\n", __func__);
			return -1;
		}

		frametype = dpp_get_frame_type(frame + 1, framelen - 1);
		if (frametype == 255) {
			err("%s: Invalid frame type!\n", __func__);
			return -1;
		}

		cmdu = agent_gen_direct_encap_dpp(a, a->cfg.cntlr_almac,
							frame,
							framelen);
		if (cmdu) {
			agent_send_cmdu(a, cmdu);
			cmdu_free(cmdu);
		}

		break;
	}
	case DPP_EVENT_AUTHENTICATED: {
		if (!smac) {
			err("%s: Error: smac = NULL\n", __func__);
			return -1;
		}

		void *e = dpp_sm_create_event(dpp, smac, DPP_EVENT_TRIGGER, 0, NULL);

		if (e) {
			dpp_trigger(dpp, smac, e);
			dpp_sm_free_event(e);
		}
		break;
	}
	case DPP_EVENT_TIMEOUT:
		break;
	case DPP_EVENT_BOOTSTRAPPING:
		break;
	case DPP_EVENT_PROVISIONED: {
		struct dpp_peer *peer = a->own_peer;
		int i;

		dbg("DPP: PROVISIONED!\n");

		for (i = 0; i < peer->e_req.num_bsta; i++) {
			enum wifi_band band = dpp_chan_list_to_band(peer->e_req.blist[i].chan_list);
			int bandnum = 0;
			struct dpp_config_obj *conf;
			struct netif_bk *bk;
			struct wifi_radio_element *radio;

			if (band == BAND_2)
				bandnum = 2;
			if (band == BAND_5)
				bandnum = 5;
			if (band == BAND_6)
				bandnum = 6;

			dbg("DPP: Trying to find creds for band:%d\n", bandnum);

			conf = dpp_config_obj_get_netrole(peer, DPP_NETROLE_MAP_BH_STA, i);
			if (!conf) {
				err("DPP: Did not find conf obj for netrole %s\n",
					dpp_netrole_str(DPP_NETROLE_MAP_BH_STA));
				continue;
			}

			dpp_handle_config_obj(peer, conf);
			bk = find_bkhaul_by_band(a, band);
			if (!bk)
				continue;

			wifi_apply_iface_cfg(bk->ifname, dpp_akm_str(conf->akm),
					     (char *)conf->ssid,
					     (char *)conf->passphrase);
			bk->cfg->onboarded = true;

			radio = wifi_ifname_to_radio_element(a, bk->ifname);
			if (!radio)
				continue;

			radio->onboarded = 1;
			uci_set_wireless_interface_option("mapagent", "radio", "device",
					radio->name, "onboarded", "1");
		}
		agent_exec_platform_scripts("bsta_to_wireless");
		dpp_send_event(a);
		break;
	}
	default:
		break;
	}

	return 0;
}

void dpp_legacy_timeout_cb(atimer_t *t)
{
	trace("%s: --->\n", __func__);
	struct agent *a = container_of(t, struct agent, dpp_legacy_timeout);
	int i;

	for (i = 0; i < a->num_radios; i++) {
		struct wifi_radio_element *re;
		uint16_t mid;
		struct cmdu_buff *cmdu;
		int ret;

		re = &a->radios[i];

		if (re->state != AUTOCFG_ACTIVE)
			continue;

		cmdu = agent_gen_ap_autoconfig_wsc(a, a->cntlr_almac, re);
		if (!cmdu)
			continue;

		ret = CMDU_HOOK(a, cmdu_get_type(cmdu), cmdu_get_mid(cmdu),
				cmdu->origin, cmdu->cdata, cmdu_size(cmdu),
				CMDU_PRE_TX);
		if (ret != CMDU_DROP) {
			mid = agent_send_cmdu(a, cmdu);
			if (mid) {
				re->wsc_mid = mid;
				trace("assigned radio mid %d %d\n", re->wsc_mid, mid);
			}
		} else {
			warn("[%s]: cmdu 0x%04X dropped by extension before Tx\n",
				__func__, cmdu_get_type(cmdu));
		}

		cmdu_free(cmdu);
	}
}
#endif

#endif
