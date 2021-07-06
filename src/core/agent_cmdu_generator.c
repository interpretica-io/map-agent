/*
 * agent_tlv_generator.c - tlv building function
 *
 * Copyright (C) 2020 IOPSYS Software Solutions AB. All rights reserved.
 *
 * Author: jakob.olsson@iopsys.eu
 *
 */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <arpa/inet.h>
#include <sys/ioctl.h>
#include <net/if_arp.h>
#include <pthread.h>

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

#include <timer_impl.h>
#include <cmdu.h>
#include <1905_tlvs.h>
#include <map22.h>
#include <i1905_wsc.h>
#include <map_module22.h>

#include <uci.h>

#include "map_module.h"
#include "utils.h"
#include "debug.h"
#include "liblist.h"
#include "steer_rules.h"
#include "config.h"
#include "comm.h"
#include "msgqueue.h"
#include "worker.h"
#include "agent.h"

#include "agent_tlv_generator.h"
#include "agent_cmdu_generator.h"


static void buildcmdu_cb(struct ubus_request *req,
			  int type, struct blob_attr *msg)
{
	struct cmdu_buff **buff = (struct cmdu_buff *) req->priv;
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
	int len;

	if (!msg)
		return;

	blobmsg_parse(ev_attr, 2, tb, blob_data(msg), blob_len(msg));

	if (!tb[0] || !tb[1])
		return;

	cmdu_type = blobmsg_get_u32(tb[0]);
	data = blobmsg_get_string(tb[1]);
	if (!data)
		return;

	dbg("|%s:%d| type = %u data = %s \n", __func__, __LINE__,
			cmdu_type, data);

	b_len = (strlen(data)/2);

	tlv = (uint8_t *) calloc(1, b_len);
	if (!tlv)
		return;

	strtob(data, b_len, tlv);

	*buff = cmdu_alloc_custom(cmdu_type, &mid, NULL, origin,
			tlv, b_len);
	free(tlv);
}

struct cmdu_buff *buildcmdu(struct agent *a, uint16_t msg_type)
{
	struct blob_buf b = { 0 };
	int ret = 0;
	uint32_t id;
	struct cmdu_buff *buff = NULL;

	dbg("|%s:%d| Entry\n", __func__, __LINE__);

	memset(&b, 0, sizeof(struct blob_buf));
	blob_buf_init(&b, 0);

	blobmsg_add_u32(&b, "type", (uint32_t)msg_type);

	if (ubus_lookup_id(a->ubus_ctx, "ieee1905", &id)) {
		dbg("|%s:%d| not present ieee1905", __func__, __LINE__);
		goto out;
	}

	ret = ubus_invoke(a->ubus_ctx, id, "buildcmdu",
			b.head, buildcmdu_cb,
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

struct cmdu_buff *agent_gen_ap_autoconfig_search(struct agent *a,
		struct wifi_radio_element *radio, uint8_t profile)
{
	struct cmdu_buff *frm = NULL;
	struct tlv *t;
	int ret = 0;
	uint8_t band = 0;
	uint16_t mid = 0;
	uint8_t origin[6] = {0x01, 0x80, 0xc2, 0x00, 0x00, 0x13};

	frm = cmdu_alloc_simple(CMDU_TYPE_AP_AUTOCONFIGURATION_SEARCH, &mid);
	if (!frm) {
		dbg("%s: -ENOMEM\n", __func__);
		return NULL;
	}

	CMDU_SET_RELAY_MCAST(frm->cdata);

	ret = agent_gen_al_mac(a, frm, a->almac);
	if (ret)
		goto out;

	ret = agent_gen_searched_role(a, frm, IEEE80211_ROLE_REGISTRAR);
	if (ret)
		goto out;

	band = wifi_band_to_ieee1905band(radio->band);
	trace("radio band = %d, band = %d\n", radio->band, band);

	ret = agent_gen_autoconf_freq_band(a, frm, band);
	if (ret)
		goto out;

	ret = agent_gen_supported_service(a, frm, SUPPORTED_SERVICE_MULTIAP_AGENT);
	if (ret)
		goto out;

	ret = agent_gen_searched_service(a, frm, SEARCHED_SERVICE_MULTIAP_CONTROLLER);
	if (ret)
		goto out;

	ret = agent_gen_map_profile(a, frm, MULTIAP_PROFILE_2);
	if (ret)
		goto out;

	memcpy(frm->origin, origin, 6);
	cmdu_put_eom(frm);

	dbg("%s:%d: radio = %s\n", __func__, __LINE__, radio->name);
	return frm;
out:
	cmdu_free(frm);
	return NULL;
}

struct cmdu_buff *agent_gen_ap_autoconfig_wsc(struct agent *a, struct cmdu_buff *rx_cmdu,
		struct wifi_radio_element *radio, uint16_t mid)
{
	trace("agent: %s: --->\n", __func__);
	struct cmdu_buff *frm = NULL;
	struct tlv *t;
	int ret = 0;
	uint8_t band = 0;

	frm = cmdu_alloc_simple(CMDU_TYPE_AP_AUTOCONFIGURATION_WSC, &mid);
	if (!frm) {
		dbg("%s: -ENOMEM\n", __func__);
		return NULL;
	}

	memcpy(frm->origin, rx_cmdu->origin, 6);

	ret = agent_gen_ap_radio_basic_cap(a, frm, radio);
	if (ret)
		goto out;

	ret = agent_gen_profile2_ap_cap(a, frm);
	if (ret)
		goto out;

	ret = agent_gen_ap_radio_adv_cap(a, frm, radio);
	if (ret)
		goto out;

	ret = agent_gen_wsc(a, frm, radio);
	if (ret)
		goto out;

	trace("build ap autoconfig wsc!\n");
	cmdu_put_eom(frm);

	return frm;
out:
	cmdu_free(frm);
	return NULL;
}

struct cmdu_buff *agent_gen_ap_metrics_response(struct agent *a,
		struct cmdu_buff *rec_cmdu)
{
	return NULL;
//	int i, j;
//	int tlv_index = 0;
//	uint8_t *tmp;
//	struct cmdu_cstruct *cmdu;
//
//	cmdu = calloc(1, sizeof(struct cmdu_cstruct));
//	if (!cmdu) {
//		dbg("Out of memory.!\n");
//		return NULL;
//	}
//
//	cmdu->message_type = CMDU_AP_METRICS_RESPONSE;
//	memcpy(cmdu->origin, rec_cmdu->origin, 6);
//	strncpy(cmdu->intf_name, rec_cmdu->intf_name, IFNAMESIZE - 1);
//	cmdu->message_id = rec_cmdu->message_id;
//
//	/* Calculate number of TLVs required for the response
//	 * based on the received CMDU
//	 */
//	for (i = 0; i < rec_cmdu->num_tlvs; i++) {
//		tmp = (uint8_t *)rec_cmdu->tlvs[i];
//
//		switch (*tmp) {
//		case MAP_TLV_AP_RADIO_IDENTIFIER:
//			{
//				int radio_index;
//				struct tlv_ap_radio_identifier *p =
//					(struct tlv_ap_radio_identifier *)tmp;
//
//				radio_index = get_radio_index(a, p->radio_id);
//				if (radio_index != -1) {
//// #ifdef PROFILE2
//					/* Radio Metrics TLV */
//					cmdu->num_tlvs++;
//// #endif
//				}
//				break;
//			}
//
//		case MAP_TLV_AP_METRIC_QUERY:
//			{
//				struct tlv_ap_metric_query *p =
//					(struct tlv_ap_metric_query *)tmp;
//
//				for (j = 0; j < p->bssid_nr; j++) {
//					int num_sta = 0;
//					struct sta *s;
//					uint8_t bssid[6] = { 0 };
//					struct netif_fh *fh;
//
//					memcpy(bssid, p->ap_metric_query_bssid[j].bssid, 6);
//					fh = wifi_get_netif_by_bssid(a, bssid);
//					if (!fh)
//						continue;
//
//					/* AP Metrics TLV */
//					cmdu->num_tlvs++;
//// #ifdef PROFILE2
//					/* AP Extended Metrics TLV */
//					cmdu->num_tlvs++;
//// #endif
//
//					list_for_each_entry(s, &fh->stalist, list)
//						num_sta++;
//
//					if (fh->cfg->include_sta_stats) {
//						/* Associated STA Traffic Stats TLV */
//						cmdu->num_tlvs += num_sta;
//					}
//
//					if (fh->cfg->include_sta_metric) {
//						/* Associated STA Link Metrics TLV */
//						cmdu->num_tlvs += num_sta;
//
//// #ifdef PROFILE2
//						/* Associated STA Extended Link Metrics TLV */
//						cmdu->num_tlvs += num_sta;
//// #endif
//					}
//
//				}
//				break;
//			}
//
//		default:
//			dbg("Unsupported tlv in cmdu:%s\n",
//					map_stringify_cmdu_type(rec_cmdu->message_type));
//			break;
//		}
//	}
//
//	cmdu->tlvs = (uint8_t **)calloc(cmdu->num_tlvs, sizeof(uint8_t *));
//	if (!cmdu->tlvs) {
//		cmdu->num_tlvs = 0;
//		goto error;
//	}
//
//	/* Process response based on received CMDU */
//	for (i = 0; i < rec_cmdu->num_tlvs; i++) {
//		tmp = (uint8_t *)rec_cmdu->tlvs[i];
//
//		switch (*tmp) {
//		case MAP_TLV_AP_RADIO_IDENTIFIER:
//			{
//				int radio_index;
//				struct tlv_radio_metrics *p1;
//				struct tlv_ap_radio_identifier *p =
//					(struct tlv_ap_radio_identifier *)tmp;
//
//				radio_index = get_radio_index(a, p->radio_id);
//				if (radio_index != -1) {
//// #ifdef PROFILE2
//					/* Radio Metrics TLV */
//					p1 = agent_gen_radio_metrics(a,
//							radio_index);
//					if (!p1)
//						goto error;
//
//					cmdu->tlvs[tlv_index++] = (uint8_t *)p1;
//// #endif
//				}
//				break;
//			}
//
//		case MAP_TLV_AP_METRIC_QUERY:
//			{
//				struct wifi_radio_element *radio;
//				struct wifi_bss_element *bss;
//				struct tlv_ap_metrics *p2;
//				struct tlv_ap_ext_metrics *p3;
//				struct tlv_ap_metric_query *p =
//					(struct tlv_ap_metric_query *)tmp;
//
//				for (j = 0; j < p->bssid_nr; j++) {
//					int radio_index;
//					int bss_index;
//					struct sta *s;
//					struct netif_fh *fh;
//
//					bss_index = get_radio_and_bss_index(a,
//							p->ap_metric_query_bssid[j].bssid,
//							&radio_index);
//
//					if (bss_index == -1)
//						continue;
//
//					radio = a->radios + radio_index;
//					bss = radio->bsslist + bss_index;
//					/* AP Metrics TLV */
//					p2 = agent_gen_ap_metrics(a,
//							radio_index, bss_index);
//					if (!p2)
//						goto error;
//
//					cmdu->tlvs[tlv_index++] = (uint8_t *)p2;
//// #ifdef PROFILE2
//					/* AP Extended Metrics TLV */
//					p3 = agent_gen_ap_ext_metrics(a,
//							radio_index, bss_index);
//					if (!p3)
//						goto error;
//
//					cmdu->tlvs[tlv_index++] = (uint8_t *)p3;
//// #endif
//
//					fh = wifi_get_netif_by_bssid(a, bss->bssid);
//					if (fh == NULL)
//						continue;
//
//					list_for_each_entry(s, &fh->stalist, list) {
//						if (fh->cfg->include_sta_stats) {
//							/* Associated STA Traffic Stats TLV */
//							struct tlv_assoc_sta_traffic_stats *p4;
//
//							p4 = agent_gen_assoc_sta_traffic_stats(a, s);
//							if (!p4)
//								goto error;
//
//							cmdu->tlvs[tlv_index++] = (uint8_t *)p4;
//						}
//
//						if (fh->cfg->include_sta_metric) {
//							struct tlv_assoc_sta_link_metrics *p5;
//							struct tlv_assoc_sta_ext_link_metric *p6;
//
//							p5 = agent_gen_assoc_sta_link_metrics(a, s, bss->bssid);
//							if (!p5)
//								goto error;
//
//							cmdu->tlvs[tlv_index++] = (uint8_t *)p5;
//
//// #ifdef PROFILE2
//							p6 = agent_gen_assoc_sta_ext_link_metric(a, s, bss->bssid);
//							if (!p6)
//								goto error;
//
//							cmdu->tlvs[tlv_index++] = (uint8_t *)p6;
//// #endif
//						}
//
//					}
//				}
//				break;
//			}
//		}
//	}
//
//	/* if tlv_index is zero,
//	 * means no valid data is found
//	 * free the allocated memory for tlvs
//	 */
//	if (tlv_index == 0)
//		goto error;
//
//	return cmdu;
//
//error:
//	map_free_cmdu(cmdu);
//	return NULL;
}

struct cmdu_buff *agent_gen_assoc_sta_metric_response_per_intf(
		struct agent *a, char *ifname)
{
	return NULL;
//	int i;
//	int tlv_index = 0;
//	struct cmdu_cstruct *cmdu;
//	struct wifi_radio_element *radio;
//	struct wifi_bss_element *bss;
//
//	cmdu = calloc(1, sizeof(struct cmdu_cstruct));
//	if (!cmdu)
//		return NULL;
//
//	cmdu->message_type = CMDU_ASSOC_STA_LINK_METRICS_RESPONSE;
//	memcpy(cmdu->origin, a->cntlr_almac, 6);
//	/* TODO/FIXME: interface name
//	 * hardcoded: br-lan
//	 */
//	strncpy(cmdu->intf_name, "br-lan", IFNAMESIZE - 1);
//
//	radio = wifi_ifname_to_radio_element(a, ifname);
//	if (!radio)
//		goto error;
//
//	/* Calculate number of TLVs required for the response
//	 */
//	for (i = 0; i < radio->num_bss; i++) {
//		struct netif_fh *fh;
//		int num_sta = 0;
//		struct sta *s;
//
//		bss = radio->bsslist + i;
//		fh = wifi_get_netif_by_bssid(a, bss->bssid);
//		if (!fh)
//			continue;
//
//		list_for_each_entry(s, &fh->stalist, list)
//			num_sta++;
//
//		/* Associated STA Link Metrics TLV */
//		cmdu->num_tlvs += num_sta;
//// #ifdef PROFILE2
//		/* Associated STA Extended Link Metrics TLV */
//		cmdu->num_tlvs += num_sta;
//// #endif
//	}
//
//	cmdu->tlvs = (uint8_t **)calloc(cmdu->num_tlvs, sizeof(uint8_t *));
//	if (!cmdu->tlvs) {
//		cmdu->num_tlvs = 0;
//		goto error;
//	}
//
//	for (i = 0; i < radio->num_bss; i++) {
//		struct sta *s;
//		struct netif_fh *fh;
//
//		bss = radio->bsslist + i;
//		fh = wifi_get_netif_by_bssid(a, bss->bssid);
//		if (!fh)
//			continue;
//
//		list_for_each_entry(s, &fh->stalist, list) {
//			struct tlv_assoc_sta_link_metrics *p1;
//			struct tlv_assoc_sta_ext_link_metric *p2;
//
//			p1 = agent_gen_assoc_sta_link_metrics(a, s, bss->bssid);
//			if (!p1)
//				goto error;
//
//			cmdu->tlvs[tlv_index++] = (uint8_t *)p1;
//
//// #ifdef PROFILE2
//			p2 = agent_gen_assoc_sta_ext_link_metric(a, s, bss->bssid);
//			if (!p2)
//				goto error;
//
//			cmdu->tlvs[tlv_index++] = (uint8_t *)p2;
//// #endif
//		}
//
//	}
//
//	return cmdu;
//
//error:
//	map_free_cmdu(cmdu);
//
//	return NULL;
}

struct cmdu_buff *agent_gen_assoc_sta_metric_response(
		struct agent *a, struct cmdu_buff *rec_cmdu)
{
	return NULL;
//	struct cmdu_cstruct *cmdu;
//	struct tlv_sta_mac *query;
//	struct netif_fh *fh;
//	struct sta *s;
//	struct tlv_assoc_sta_link_metrics *p1;
//	struct tlv_assoc_sta_ext_link_metric *p2;
//	struct tlv_error_code *p3;
//	uint8_t *tmp;
//	uint8_t reason_code;
//	int tlv_index = 0;
//	bool is_sta_found = false;
//
//	if (!rec_cmdu)
//		return NULL;
//
//	cmdu = calloc(1, sizeof(struct cmdu_cstruct));
//	if (!cmdu) {
//		fprintf(stderr, "failed to malloc cmdu\n");
//		return NULL;
//	}
//
//	cmdu->message_type = CMDU_ASSOC_STA_LINK_METRICS_RESPONSE;
//	memcpy(cmdu->origin, rec_cmdu->origin, 6);
//	strncpy(cmdu->intf_name, rec_cmdu->intf_name, IFNAMESIZE - 1);
//	cmdu->message_id = rec_cmdu->message_id;
//
//	if (!rec_cmdu->num_tlvs || (rec_cmdu->num_tlvs > 1))
//		goto error;
//
//	tmp = (uint8_t *)rec_cmdu->tlvs[0];
//	if (*tmp != MAP_TLV_STA_MAC_ADDRESS)
//		goto error;
//
//	query = (struct tlv_sta_mac *)tmp;
//	list_for_each_entry(fh, &a->fhlist, list) {
//		list_for_each_entry(s, &fh->stalist, list) {
//			if (hwaddr_equal(query->addr, s->macaddr)) {
//				is_sta_found = true;
//				break;
//			}
//		}
//		if (is_sta_found)
//			break;
//	}
//
//	/* Associated STA Link Metrics TLV */
//	cmdu->num_tlvs = 1;
//	if (is_sta_found) {
//// #ifdef PROFILE2
//		/* Associated STA Extended Link Metrics TLV */
//		cmdu->num_tlvs++;
//// #endif
//	} else
//		cmdu->num_tlvs++; /* Error Code TLV*/
//
//	cmdu->tlvs = (uint8_t **)calloc(cmdu->num_tlvs, sizeof(uint8_t *));
//	if (!cmdu->tlvs) {
//		cmdu->num_tlvs = 0;
//		goto error;
//	}
//
//	if (is_sta_found) {
//		/* Associated STA Link Metrics TLV */
//		p1 = agent_gen_assoc_sta_link_metrics(a, s, fh->bssid);
//		if (!p1)
//			goto error;
//
//		cmdu->tlvs[tlv_index++] = (uint8_t *)p1;
//
//// #ifdef PROFILE2
//		/* Associated STA Extended Link Metrics TLV */
//		p2 = agent_gen_assoc_sta_ext_link_metric(a, s, fh->bssid);
//		if (!p2)
//			goto error;
//
//		cmdu->tlvs[tlv_index++] = (uint8_t *)p2;
//// #endif
//
//	} else {
//		/* Associated STA Link Metrics TLV */
//		p1 = calloc(1, sizeof(*p1));
//		if (!p1)
//			goto error;
//
//		p1->tlv_type = MAP_TLV_ASSOCIATED_STA_LINK_METRICS;
//		memcpy(p1->addr, query->addr, 6);
//		/* Reported BSS for STA */
//		p1->bssid_nr = 0;
//
//		cmdu->tlvs[tlv_index++] = (uint8_t *)p1;
//
//		/* Error Code TLV */
//		reason_code = 0x02;	/* STA not associated with any BSS */
//		p3 = agent_gen_tlv_error_code(a, NULL, query->addr, reason_code);
//		if (!p3)
//			goto error;
//
//		cmdu->tlvs[tlv_index++] = (uint8_t *)p3;
//	}
//
//	return cmdu;
//
//error:
//	map_free_cmdu(cmdu);
//
//	return NULL;
}

struct cmdu_buff *agent_gen_beacon_metrics_query(struct agent *a,
			uint8_t *agent_mac, uint8_t *sta_addr, uint8_t opclass,
			uint8_t channel, uint8_t *bssid,
			uint8_t reporting_detail, char *ssid,
			uint8_t num_report, struct sta_channel_report *report,
			uint8_t num_element, uint8_t *element)
{
	struct cmdu_buff *frm = NULL;
	int ret = 0;
	uint16_t mid = 0;

	trace("agent: %s: --->\n", __func__);

	if (!agent_mac || !sta_addr || !bssid)
		return NULL;

	frm = cmdu_alloc_simple(CMDU_BEACON_METRICS_QUERY, &mid);
	if (!frm) {
		dbg("%s: -ENOMEM\n", __func__);
		return NULL;
	}

	/* Beacon metrics query TLV */
	ret = agent_gen_tlv_beacon_metrics_query(a, frm,
			sta_addr, opclass, channel, bssid,
			reporting_detail, ssid, num_report,
			report, num_element, element);

	if (ret)
		goto fail;

	/* destination agent */
	memcpy(frm->origin, agent_mac, 6);

	cmdu_put_eom(frm);

	return frm;
fail:
	cmdu_free(frm);
	return NULL;
}

struct cmdu_buff *agent_gen_cmdu_beacon_metrics_resp(struct agent *a,
			uint8_t *sta_addr, uint8_t report_elems_nr,
			uint8_t *report_elem, uint16_t elem_len)
{
	struct cmdu_buff *frm = NULL;
	uint8_t *tlv = NULL;
	uint16_t mid = 0;
	uint8_t origin[6] = { 0 };
	uint32_t t_len = 0;

	/* Since no excess allocation (1500 octets in cmdu_alloc_simple)
	 * and cmdu_put_tlv is not used - one must specify the exact size.
	 * I.e. must manually add +3: +1 for type and +2 for length.
	 */
	t_len = sizeof(struct tlv_beacon_metrics_resp) + elem_len + 3;

	tlv = (uint8_t *) calloc(1, t_len);

	if (!tlv)
		return NULL;

	if (agent_gen_tlv_beacon_metrics_resp(
					a, tlv, sta_addr,
					report_elems_nr,
					report_elem,
					elem_len))
		return NULL;

	frm = cmdu_alloc_custom(CMDU_BEACON_METRICS_RESPONSE,
				&mid, NULL, origin, tlv, t_len);

	if (!frm) {
		dbg("%s: -ENOMEM\n", __func__);
		goto out;
	}

	/* destination controller */
	memcpy(frm->origin, a->cntlr_almac, 6);

	cmdu_put_eom(frm);
out:
	if (tlv)
		free(tlv);
	return frm;
}

struct cmdu_buff *agent_gen_tunneled_msg(struct agent *a, uint8_t protocol,
		uint8_t *sta, int frame_len, uint8_t *frame_body)
{
	return NULL;
//	struct cmdu_cstruct *cmdu;
//	struct tlv_source_info *p1;
//	struct tlv_tunnel_msg_type *p2;
//	struct tlv_tunneled *p3;
//	int tlv_index = 0;
//
//	/* TODO: check profile type
//	 * return NULL,in case of PROFILE-1
//	 * #ifdef PROFILE1
//	 * return NULL;
//	 * #endif
//	 */
//
//	if (!sta && !frame_body)
//		return NULL;
//
//	cmdu = calloc(1, sizeof(struct cmdu_cstruct));
//	if (!cmdu)
//		return NULL;
//
//	cmdu->message_type = CMDU_TUNNELED;
//	memcpy(cmdu->origin, a->cntlr_almac, 6);
//	/* TODO/FIXME: interface name
//	 * hardcoded: br-lan
//	 */
//	strncpy(cmdu->intf_name, "br-lan", IFNAMESIZE - 1);
//
//	cmdu->num_tlvs = 3;
//	cmdu->tlvs = (uint8_t **)calloc(cmdu->num_tlvs,
//			sizeof(uint8_t *));
//	if (!cmdu->tlvs) {
//		cmdu->num_tlvs = 0;
//		goto error;
//	}
//
//	/* Source Info TLV */
//	p1 = agent_gen_source_info(a, sta);
//	if (!p1)
//		goto error;
//
//	cmdu->tlvs[tlv_index++] = (uint8_t *)p1;
//
//	/* Tunneled message type TLV */
//	p2 = agent_gen_tunnel_msg_type(a, protocol);
//	if (!p2)
//		goto error;
//
//	cmdu->tlvs[tlv_index++] = (uint8_t *)p2;
//
//	/* Tunneled TLV */
//	p3 = agent_gen_tunneled(a, frame_len, frame_body);
//	if (!p3)
//		goto error;
//
//	cmdu->tlvs[tlv_index++] = (uint8_t *)p3;
//
//	return cmdu;
//
//error:
//	map_free_cmdu(cmdu);
//
//	return NULL;
}


struct cmdu_buff *agent_gen_vendor_specific_cmdu(struct agent *a,
		uint8_t *origin, uint8_t depth)
{
	return NULL;
//	struct tlv_vendor_specific *p;
//	struct cmdu_cstruct *cmdu;
//	int tlv_index = 0;
//
//	cmdu = calloc(1, sizeof(struct cmdu_cstruct));
//	if (!cmdu)
//		return NULL;
//
//	cmdu->message_type = CMDU_TYPE_VENDOR_SPECIFIC;
//	memcpy(cmdu->origin, origin, 6);
//	strncpy(cmdu->intf_name, a->cfg.al_bridge, IFNAMESIZE - 1);
//
//	p = agent_gen_vendor_specific_tlv(a, depth);
//	if (!p)
//		goto error;
//
//	cmdu->num_tlvs++;
//	cmdu->tlvs = (uint8_t **)calloc(cmdu->num_tlvs,
//			sizeof(uint8_t *));
//	cmdu->tlvs[tlv_index++] = (uint8_t *)p;
//	return cmdu;
//error:
//	map_free_cmdu(cmdu);
//	return NULL;
}

struct cmdu_buff *agent_gen_ch_scan_response(struct agent *a,
		struct cmdu_buff *cmdu)
{
	trace("%s --->\n", __func__);
	return NULL;
//	struct wifi_radio_element *radio = a->radios;
//	uint16_t tlv_index = 0;
//	uint32_t i, j, k, m;
//	int radio_index, opclass_index, channel_index;
//	struct cmdu_cstruct *cmdu_data = NULL; /* The response cmdu */
//	struct tlv_timestamp *p; /* Timestamp TLV */
//	struct tlv_ch_scan_res *p1; /* Channel Scan Response TLV */
//	uint8_t query_channel; /* The current channel from the request TLV */
//	uint8_t *tmp = NULL; /* The received TLV */
//
//	tmp = cmdu->tlvs[0];
//	if (*tmp != MAP_TLV_CHANNEL_SCAN_REQ) {
//		dbg("Wrong received TLV type!\n");
//		return NULL;
//	}
//	struct tlv_ch_scan_req *query = (struct tlv_ch_scan_req *)tmp;
//
//	/* Allocate the cmdu */
//	cmdu_data = (struct cmdu_cstruct *)calloc(1, sizeof(struct cmdu_cstruct));
//	if (!cmdu_data) {
//		dbg("Out of memory!\n");
//		return NULL;
//	}
//
//	/* Define the cmdu */
//	cmdu_data->message_type = CMDU_CHANNEL_SCAN_REPORT;
//	cmdu_data->message_id = cmdu->message_id;
//	strcpy(cmdu_data->intf_name, cmdu->intf_name);
//	memcpy(cmdu_data->origin, cmdu->origin, 6);
//	cmdu_data->num_tlvs = 1; // timestamp tlv
//	for (m = 0; m < query->nbr_radios; m++) {
//		if (query->radio_data[m].nbr_op_class == 0 || query->radio_data[m].op_class_data->nbr_ch == 0) { // all_ch_scan
//			radio_index = wifi_get_radio_index_by_mac(a, query->radio_data[m].radio_id);
//			for (i = 0; i < radio[radio_index].scanlist->num_opclass_scanned; i++) {
//				if (radio[radio_index].scanlist->opclass_scanlist[i].bandwidth == 20) {
//					for (j = 0; j < radio[radio_index].scanlist->opclass_scanlist[i].num_channels_scanned; j++)
//						cmdu_data->num_tlvs++;
//				}
//			}
//		} else // specified channels
//			cmdu_data->num_tlvs += query->radio_data[m].op_class_data->nbr_ch; // ch scan res tlvs
//	}
//	trace("Number of tlvs: %d\n", cmdu_data->num_tlvs);
//
//	// Allocate the TLVs
//	cmdu_data->tlvs = (uint8_t **)calloc(cmdu_data->num_tlvs, sizeof(uint8_t *));
//	if (!cmdu_data->tlvs) {
//		goto error;
//	}
//	// Define the TLVs
//	/* Timestamp */
//	p = agent_gen_timestamp_tlv(a);
//	if (!p)
//		goto error;
//	cmdu_data->tlvs[tlv_index++] = (uint8_t *)p;
//	trace("|%s:%d| Added %s\n", __func__, __LINE__, map_stringify_tlv_type(*cmdu_data->tlvs[tlv_index-1]));
//
//	/* Channel scan result */
//	for (m = 0; m < query->nbr_radios; m++) {
//		// dbg("\tMID: %d Radio_id in %d iteration:
//		//		" MACFMT "\n", cmdu->message_id, m, MAC2STR(query->radio_data[m].radio_id));
//		radio_index = wifi_get_radio_index_by_mac(a, query->radio_data[m].radio_id);
//		/* Success scan */
//		if (a->status_code == CH_SCAN_STATUS_SUCCESS) {
//			/* All channels scan */
//			if (query->radio_data[m].nbr_op_class == 0 || query->radio_data[m].op_class_data->nbr_ch == 0) {
//				for (i = 0; i < radio[radio_index].scanlist->num_opclass_scanned; i++) {
//					if (radio[radio_index].scanlist->opclass_scanlist[i].bandwidth == 20) {
//						for (j = 0; j < radio[radio_index].scanlist->opclass_scanlist[i].num_channels_scanned; j++) {
//							opclass_index = i;
//							channel_index = j;
//							p1 = agent_gen_ch_scan_respons_tlv(a, radio_index, opclass_index, channel_index);
//							if (!p1)
//								goto error;
//							cmdu_data->tlvs[tlv_index++] = (uint8_t *)p1;
//							trace("|%s:%d| Added %s for channel %d\n", __func__, __LINE__, map_stringify_tlv_type(*cmdu_data->tlvs[tlv_index-1]),
//									radio[radio_index].scanlist->opclass_scanlist[i].channel_scanlist[j].channel);
//						}
//					}
//				}
//			/* Specified channels */
//			} else {
//				for (k = 0; k < query->radio_data[m].op_class_data->nbr_ch; k++) {
//					query_channel = query->radio_data[m].op_class_data->ch[k];
//					for (i = 0; i < radio[radio_index].scanlist->num_opclass_scanned; i++) {
//						for (j = 0; j < radio[radio_index].scanlist->opclass_scanlist[i].num_channels_scanned; j++) {
//							if (radio[radio_index].scanlist->opclass_scanlist[i].channel_scanlist[j].channel == query_channel) {
//								opclass_index = i;
//								channel_index = j;
//								p1 = agent_gen_ch_scan_respons_tlv(a, radio_index, opclass_index, channel_index);
//								if (!p1)
//									goto error;
//								cmdu_data->tlvs[tlv_index++] = (uint8_t *)p1;
//								trace("|%s:%d| Added %s for channel %d\n", __func__, __LINE__, map_stringify_tlv_type(*cmdu_data->tlvs[tlv_index-1]),
//										radio[radio_index].scanlist->opclass_scanlist[i].channel_scanlist[j].channel);
//								goto found;
//							}
//						}
//					}
//found:
//					continue;
//				}
//			}
//		/* Non-success scan */
//		} else {
//			for (k = 0; k < query->radio_data[m].op_class_data->nbr_ch; k++) {
//				query_channel = query->radio_data[m].op_class_data->ch[k];
//				p1 = agent_gen_non_success_ch_scan_respons_tlv(a, radio_index, 0, query_channel);
//				if (!p1)
//					goto error;
//				cmdu_data->tlvs[tlv_index++] = (uint8_t *)p1;
//				trace("|%s:%d| Added %s for channel %d\n", __func__, __LINE__, map_stringify_tlv_type(*cmdu_data->tlvs[tlv_index-1]),
//						query_channel);
//			}
//		}
//	}
//	return cmdu_data;
//error:
//	dbg("|%s:%d| out of memory!\n", __func__, __LINE__);
//	map_free_cmdu(cmdu_data);
//	return NULL;
}

struct cmdu_buff *agent_gen_bk_caps_response(struct agent *a,
		struct cmdu_buff *cmdu)
{
	return NULL;
//	struct cmdu_cstruct *cmdu_data;
//	struct tlv_backhaul_sta_radio_cap *p;
//	uint16_t tlv_index = 0;
//	uint32_t i;
//
//	// Allocate the cmdu
//	cmdu_data = (struct cmdu_cstruct *)calloc(1,
//			sizeof(struct cmdu_cstruct));
//	if (!cmdu_data) {
//		dbg("Out of memory!\n");
//		return NULL;
//	}
//	// Define the cmdu
//	cmdu_data->message_type = CMDU_BACKHAUL_STA_CAPABILITY_REPORT;
//	cmdu_data->message_id = cmdu->message_id;
//	strcpy(cmdu_data->intf_name, cmdu->intf_name);
//	memcpy(cmdu_data->origin, cmdu->origin, 6);
//	cmdu_data->num_tlvs = a->num_radios;
//	trace("Number of tlvs: %d\n", cmdu_data->num_tlvs);
//
//	// Allocate the TLVs
//	cmdu_data->tlvs = (uint8_t **)calloc(cmdu_data->num_tlvs, sizeof(uint8_t *));
//	if (!cmdu_data->tlvs)
//		goto error;
//
//	// Define the TLVs
//	for (i = 0; i < a->num_radios; i++) {
//		/* Backhaul STA radio capabilities TLV */
//		p = agent_gen_bk_sta_radio_cap_tlv(a, i);
//		if (!p)
//			goto error;
//
//		cmdu_data->tlvs[tlv_index++] = (uint8_t *)p;
//		trace("|%s:%d| Added %s\n", __func__, __LINE__,
//				map_stringify_tlv_type(*cmdu_data->tlvs[tlv_index-1]));
//	}
//	return cmdu_data;
//error:
//	map_free_cmdu(cmdu_data);
//	return NULL;
}

struct cmdu_buff *agent_gen_topology_notification(struct agent *agent,
		uint8_t *mac, uint8_t *bssid, uint8_t assoc_event)
{

	struct cmdu_buff *frm = NULL;
	struct tlv *t;
	int ret = 0;
	uint8_t band = 0;
	uint16_t mid = 0;
	uint8_t origin[6] = {0x01, 0x80, 0xc2, 0x00, 0x00, 0x13};

	frm = cmdu_alloc_simple(CMDU_TYPE_TOPOLOGY_NOTIFICATION, &mid);
	if (!frm) {
		dbg("%s: -ENOMEM\n", __func__);
		return NULL;
	}

	CMDU_SET_RELAY_MCAST(frm->cdata);

	ret = agent_gen_al_mac(agent, frm, agent->almac);
	if (ret)
		goto out;

	/* Client Association Event TLV */
	ret = agent_gen_client_assoc_event_tlv(agent, frm, mac, bssid,
			assoc_event);
	if (ret)
		goto out;

	memcpy(frm->origin, origin, 6);
	cmdu_put_eom(frm);
	return frm;
out:
	cmdu_free(frm);
	return NULL;
}

struct cmdu_buff *agent_gen_client_disassoc(struct agent *a,
		uint8_t *mac, uint8_t *bssid)
{
	return NULL;
//	struct cmdu_cstruct *cmdu_data;
//	struct tlv_sta_mac *p;
//	struct tlv_reason_code *p1;
//	struct tlv_assoc_sta_traffic_stats *p2;
//	uint16_t tlv_index = 0;
//
//	// Allocate the cmdu
//	cmdu_data = (struct cmdu_cstruct *)calloc(1,
//			sizeof(struct cmdu_cstruct));
//	if (!cmdu_data) {
//		dbg("Out of memory!\n");
//		return NULL;
//	}
//	// Define the cmdu
//	cmdu_data->message_type = CMDU_CLIENT_DISASSOCIATION_STATS;
//	strcpy(cmdu_data->intf_name, a->cfg.al_bridge);
//	memcpy(cmdu_data->origin, a->cntlr_almac, 6);
//	cmdu_data->num_tlvs = 3;
//	trace("Number of tlvs: %d\n", cmdu_data->num_tlvs);
//
//	// Allocate the TLVs
//	cmdu_data->tlvs = (uint8_t **)calloc(cmdu_data->num_tlvs, sizeof(uint8_t *));
//	if (!cmdu_data->tlvs)
//		goto error;
//
//	// Define the TLVs
//	/* STA MAC Address TLV */
//	p = agent_gen_sta_mac_tlv(a, mac);
//	if (!p)
//		goto error;
//	cmdu_data->tlvs[tlv_index++] = (uint8_t *)p;
//	trace("|%s:%d| Added %s\n", __func__, __LINE__,
//			map_stringify_tlv_type(*cmdu_data->tlvs[tlv_index-1]));
//	/* Reason Code TLV */
//	p1 = agent_gen_reason_code_tlv(a);
//	if (!p1)
//		goto error;
//	cmdu_data->tlvs[tlv_index++] = (uint8_t *)p1;
//	trace("|%s:%d| Added %s\n", __func__, __LINE__,
//			map_stringify_tlv_type(*cmdu_data->tlvs[tlv_index-1]));
//	/* Associated STA Traffic Stats TLV */
//	p2 = agent_gen_assoc_sta_traffic_stats_tlv(a, mac);
//	if (!p2)
//		goto error;
//	cmdu_data->tlvs[tlv_index++] = (uint8_t *)p2;
//	trace("|%s:%d| Added %s\n", __func__, __LINE__,
//			map_stringify_tlv_type(*cmdu_data->tlvs[tlv_index-1]));
//	return cmdu_data;
//
//error:
//	map_free_cmdu(cmdu_data);
//	return NULL;
}

struct cmdu_buff *agent_gen_topology_response(struct agent *a, uint8_t *origin,
	uint16_t mid)
{
	struct cmdu_buff *resp, *ext;
	int ret;

	/* query i1905d base CMDU */
	resp = buildcmdu(a, CMDU_TYPE_TOPOLOGY_RESPONSE);
	if (!resp) {
		dbg("No response from stack when generating 0x%04x\n",
				CMDU_TYPE_TOPOLOGY_RESPONSE);
		return NULL;
	}

	ext = cmdu_realloc(resp, 1500);
	if (!ext)
		goto error;

	resp = ext;

	/* Supported Service */
	ret = agent_gen_supported_service(a, resp,
			SUPPORTED_SERVICE_MULTIAP_AGENT);
	if (ret)
		goto error;

	/* AP Operational BSS */
	ret = agent_gen_ap_oper_bss_tlv(a, resp);
	if (ret)
		goto error;

	/* Associated Clients */
	ret = agent_gen_assoc_client_tlv(a, resp);
	if (ret)
		goto error;

	/* Multi-AP profile */
	ret = agent_gen_map_profile(a, resp, MULTIAP_PROFILE_2);
	if (ret)
		goto error;

	cmdu_set_mid(resp, mid);
	memcpy(resp->origin, origin, 6);
	cmdu_put_eom(resp);
	return resp;
error:
	cmdu_free(resp);
	return NULL;
}

struct cmdu_buff *agent_gen_cmdu_1905_ack(
		struct agent *a, struct cmdu_buff *rx_cmdu,
		struct sta_error_response *sta_resp, uint32_t sta_count)
{
	trace("agent: %s: --->\n", __func__);
	struct cmdu_buff *frm = NULL;
	uint16_t mid;
	int j;

	frm = cmdu_alloc_simple(CMDU_1905_ACK, &mid);
	if (!frm) {
		dbg("%s: -ENOMEM\n", __func__);
		return NULL;
	}

	memcpy(frm->origin, rx_cmdu->origin, 6);

	/* Error Code TLV 17.2.36 */
	for (j = 0; j < sta_count; j++) {
		if (agent_gen_tlv_error_code(a, frm,
				sta_resp[j].sta_mac, sta_resp[j].response))
			continue;

	}

	cmdu_put_eom(frm);
	return frm;
}
struct cmdu_buff *agent_gen_cmdu_backhaul_steer_resp(struct agent *a,
		uint8_t *target_bssid, uint8_t *macaddr, uint16_t mid)
{
	trace("agent: %s: --->\n", __func__);
	struct cmdu_buff *frm = NULL;
	struct tlv *t;
	int ret = 0;
	uint8_t band = 0;

	frm = cmdu_alloc_simple(CMDU_BACKHAUL_STEER_RESPONSE, &mid);
	if (!frm) {
		dbg("%s: -ENOMEM\n", __func__);
		return NULL;
	}

	ret = agent_gen_tlv_backhaul_steer_resp(a, frm, target_bssid, macaddr);
	if (ret)
		goto out;

	cmdu_put_eom(frm);

	return frm;
out:
	cmdu_free(frm);
	return NULL;
}

