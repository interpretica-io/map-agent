/*
 * agent_map.c - implements MAP2 CMDUs handling
 *
 * Copyright (C) 2019 IOPSYS Software Solutions AB. All rights reserved.
 *
 * Author: anjan.chanda@iopsys.eu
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


#define for_each_tlv(e, _buf, _len)					  \
for ((e) = (struct tlv *)(_buf);					  \
	(e)->len && (_buf) + (_len) - (uint8_t *)(e) - 3 - (e)->len >= 0; \
		(e) = (struct tlv *)(_buf + 3 + (e)->len))

struct tlv {
	uint8_t type;
	uint16_t len;
	uint8_t value[];
} __attribute__ ((packed));


typedef int (*map_cmdu_handler_t)(void *agent, uint16_t mid, uint8_t *tlvs,
								int len);



typedef int (*map_cmdu_sendfunc_t)(void *agent, uint8_t *dest,
					uint16_t mid, uint8_t *tlvs, int len);


int send_topology_notification(void *agent, uint8_t *dest, uint16_t mid,
						uint8_t *tlvs, int len)
{
	return 0;
}

int send_topology_query(void *agent, uint8_t *dest, uint16_t mid,
						uint8_t *tlvs, int len)
{
	return 0;
}

int send_topology_response(void *agent, uint8_t *dest, uint16_t mid,
						uint8_t *tlvs, int len)
{
	return 0;
}

int send_ap_autoconfig_search(void *agent, uint8_t *dest, uint16_t mid,
						uint8_t *tlvs, int len)
{
	return 0;
}

int send_ap_autoconfig_response(void *agent, uint8_t *dest, uint16_t mid,
						uint8_t *tlvs, int len)
{
	return 0;
}

int send_ap_autoconfig_wsc(void *agent, uint8_t *dest, uint16_t mid,
						uint8_t *tlvs, int len)
{
	return 0;
}

int send_1905_ack(void *agent, uint8_t *dest, uint16_t mid,
						uint8_t *tlvs, int len)
{
	return 0;
}

int send_ap_caps_report(void *agent, uint8_t *dest, uint16_t mid,
						uint8_t *tlvs, int len)
{
	return 0;
}

int send_channel_pref_report(void *agent, uint8_t *dest, uint16_t mid,
						uint8_t *tlvs, int len)
{
	return 0;
}

int send_channel_sel_response(void *agent, uint8_t *dest, uint16_t mid,
						uint8_t *tlvs, int len)
{
	return 0;
}

int send_oper_channel_report(void *agent, uint8_t *dest, uint16_t mid,
						uint8_t *tlvs, int len)
{
	return 0;
}

int send_sta_caps_report(void *agent, uint8_t *dest, uint16_t mid,
						uint8_t *tlvs, int len)
{
	return 0;
}

int send_ap_metrics_response(void *agent, uint8_t *dest, uint16_t mid,
						uint8_t *tlvs, int len)
{
	return 0;
}

int send_sta_link_metrics_response(void *agent, uint8_t *dest, uint16_t mid,
						uint8_t *tlvs, int len)
{
	return 0;
}

int send_unassoc_sta_link_metrics_response(void *agent, uint8_t *dest,
					uint16_t mid, uint8_t *tlvs, int len)
{
	return 0;
}

int send_beacon_metrics_response(void *agent, uint8_t *dest, uint16_t mid,
						uint8_t *tlvs, int len)
{
	return 0;
}

int send_sta_steer_complete(void *agent, uint8_t *dest, uint16_t mid,
						uint8_t *tlvs, int len)
{
	return 0;
}

int send_backhaul_sta_steer_response(void *agent, uint8_t *dest, uint16_t mid,
						uint8_t *tlvs, int len)
{
	return 0;
}

int send_channel_scan_report(void *agent, uint8_t *dest, uint16_t mid,
						uint8_t *tlvs, int len)
{
	return 0;
}

int send_sta_disassoc_stats(void *agent, uint8_t *dest, uint16_t mid,
						uint8_t *tlvs, int len)
{
	return 0;
}

int send_assoc_status_notification(void *agent, uint8_t *dest, uint16_t mid,
						uint8_t *tlvs, int len)
{
	return 0;
}

int send_tunneled_message(void *agent, uint8_t *dest, uint16_t mid,
						uint8_t *tlvs, int len)
{
	return 0;
}

int send_backhaul_sta_caps_report(void *agent, uint8_t *dest, uint16_t mid,
						uint8_t *tlvs, int len)
{
	return 0;
}

int send_failed_connection_msg(void *agent, uint8_t *dest, uint16_t mid,
						uint8_t *tlvs, int len)
{
	return 0;
}

static const map_cmdu_sendfunc_t i1905txftable[] = {
	[0x01] = send_topology_notification,
	[0x02] = send_topology_query,
	[0x03] = send_topology_response,
	[0x07] = send_ap_autoconfig_search,
	[0x08] = send_ap_autoconfig_response,
	[0x09] = send_ap_autoconfig_wsc,
};

static const map_cmdu_sendfunc_t agent_maptxftable[] = {
	[0x00] = send_1905_ack,
	[0x02] = send_ap_caps_report,
	[0x05] = send_channel_pref_report,
	[0x07] = send_channel_sel_response,
	[0x08] = send_oper_channel_report,
	[0x0a] = send_sta_caps_report,
	[0x0c] = send_ap_metrics_response,
	[0x0e] = send_sta_link_metrics_response,
	[0x10] = send_unassoc_sta_link_metrics_response,
	[0x12] = send_beacon_metrics_response,
	[0x17] = send_sta_steer_complete,
	[0x1a] = send_backhaul_sta_steer_response,
	[0x1c] = send_channel_scan_report,
	[0x22] = send_sta_disassoc_stats,
	[0x25] = send_assoc_status_notification,
	[0x26] = send_tunneled_message,
	[0x28] = send_backhaul_sta_caps_report,
	[0x33] = send_failed_connection_msg,
};

int handle_topology_notification(void *agent, uint16_t mid, uint8_t *tlvs, int len)
{
	return 0;
}

int handle_topology_query(void *agent, uint16_t mid, uint8_t *tlvs, int len)
{
	return 0;
}

int handle_topology_response(void *agent, uint16_t mid, uint8_t *tlvs, int len)
{
	return 0;
}

int handle_ap_autoconfig_search(void *agent, uint16_t mid, uint8_t *tlvs, int len)
{
	return 0;
}

int handle_ap_autoconfig_response(void *agent, uint16_t mid, uint8_t *tlvs, int len)
{
	return 0;
}

int handle_ap_autoconfig_wsc(void *agent, uint16_t mid, uint8_t *tlvs, int len)
{
	return 0;
}



int handle_1905_ack(void *agent, uint16_t mid, uint8_t *tlvs, int len)
{

	return 0;
}

int handle_ap_caps_query(void *agent, uint16_t mid, uint8_t *tlvs, int len)
{
	return 0;
}

int handle_map_policy_config(void *agent, uint16_t mid, uint8_t *tlvs, int len)
{
	struct tlv *t;

	trace("%s: --->\n", __func__);

	for_each_tlv(t, tlvs, len) {
		fprintf(stderr, "type = 0x%02x\n", t->type);

		switch(t->type) {
		case 0x89 /* MAP_TLV_STEERING_POLICY */:
			{
				//struct tlv_0x89 *a = tlv_get_struct(0x89, t);

				//free(a);
			}
			break;

		case 0x8a /* MAP_TLV_METRIC_REPORTING_POLICY */:
			{
			}
			break;

		case 0xb5 /* MAP_TLV_DEFAULT_8021Q_SETTINGS_TLV */:
			{
			}
			break;

		case 0xb6 /* MAP_TLV_TRAFFIC_SEPARATION_POLICY_TLV */:
			{
			}
			break;

		case 0xa4 /* MAP_TLV_CHANNEL_SCAN_REPORTING_POLICY_TLV */:
			{
			}
			break;

		case 0xc4 /* MAP_TLV_UNSUCCESS_ASSOCIATION_POLICY_TLV */:
			{
			}
			break;

		case 0xd0 /* MAP_TLV_BACKHAUL_BSS_CONFIG_TLV */:
			{
			}
			break;

		default:
			break;
		}
	}


	/* update core structs in agent */
	//TODO

	return 0;
}

int handle_channel_pref_query(void *agent, uint16_t mid, uint8_t *tlvs, int len)
{
	return 0;
}

int handle_channel_sel_request(void *agent, uint16_t mid, uint8_t *tlvs, int len)
{
	return 0;
}

int handle_sta_caps_query(void *agent, uint16_t mid, uint8_t *tlvs, int len)
{
	return 0;
}

int handle_ap_metrics_query(void *agent, uint16_t mid, uint8_t *tlvs, int len)
{
	return 0;
}

int handle_sta_link_metrics_query(void *agent, uint16_t mid, uint8_t *tlvs, int len)
{
	return 0;
}

int handle_unassoc_sta_link_metrics_query(void *agent, uint16_t mid,
							uint8_t *tlvs, int len)
{
	return 0;
}

int handle_unassoc_sta_link_metrics_response(void *agent, uint16_t mid,
							uint8_t *tlvs, int len)
{
	return 0;
}

int handle_beacon_metrics_query(void *agent, uint16_t mid, uint8_t *tlvs, int len)
{
	return 0;
}

int handle_beacon_metrics_response(void *agent, uint16_t mid, uint8_t *tlvs,
								int len)
{
	return 0;
}

int handle_combined_infra_metrics(void *agent, uint16_t mid, uint8_t *tlvs,
								int len)
{
	return 0;
}

int handle_sta_steer_request(void *agent, uint16_t mid, uint8_t *tlvs, int len)
{
	return 0;
}

int handle_sta_steer_btm_report(void *agent, uint16_t mid, uint8_t *tlvs, int len)
{
	return 0;
}

int handle_sta_assoc_control_request(void *agent, uint16_t mid, uint8_t *tlvs,
								int len)
{
	return 0;
}

int handle_hld_message(void *agent, uint16_t mid, uint8_t *tlvs, int len)
{
	return 0;
}

int handle_backhaul_sta_steer_request(void *agent, uint16_t mid, uint8_t *tlvs,
								int len)
{
	return 0;
}

int handle_channel_scan_request(void *agent, uint16_t mid, uint8_t *tlvs, int len)
{
	return 0;
}

int handle_cac_request(void *agent, uint16_t mid, uint8_t *tlvs, int len)
{
	return 0;
}

int handle_cac_stop(void *agent, uint16_t mid, uint8_t *tlvs, int len)
{
	return 0;
}

int handle_error_response(void *agent, uint16_t mid, uint8_t *tlvs, int len)
{
	return 0;
}

int handle_backhaul_sta_caps_query(void *agent, uint16_t mid, uint8_t *tlvs, int len)
{
	return 0;
}

/* Cmdu handlers commented out in the following two tables should be
 * handled in the controller.
 * Agent must implement the send cmdu functions corresponding to the
 * same.
 */

#define CMDU_TYPE_1905_START	0x0001
#define CMDU_TYPE_1905_END	0x0009

static const map_cmdu_handler_t i1905ftable[] = {
	[0x01] = handle_topology_notification,
	[0x02] = handle_topology_query,
	[0x03] = handle_topology_response,
	/* hole */
	[0x07] = handle_ap_autoconfig_search,
	/* [0x08] = handle_ap_autoconfig_response, */
	[0x09] = handle_ap_autoconfig_wsc,
};


#define CMDU_TYPE_MAP_START	0x8000
#define CMDU_TYPE_MAP_END	0x8033

static const map_cmdu_handler_t agent_mapftable[] = {
	[0x00] = handle_1905_ack,
	[0x01] = handle_ap_caps_query,
	/* [0x02] = handle_ap_caps_report, */
	[0x03] = handle_map_policy_config,
	[0x04] = handle_channel_pref_query,
	/* [0x05] = handle_channel_pref_report, */
	[0x06] = handle_channel_sel_request,
	/* [0x07] = handle_channel_sel_response, */
	/* [0x08] = handle_oper_channel_report, */
	[0x09] = handle_sta_caps_query,
	/* [0x0a] = handle_sta_caps_report, */
	[0x0b] = handle_ap_metrics_query,
	/* [0x0c] = handle_ap_metrics_response, */
	[0x0d] = handle_sta_link_metrics_query,
	/* [0x0e] = handle_sta_link_metrics_response, */
	[0x0f] = handle_unassoc_sta_link_metrics_query,
	[0x10] = handle_unassoc_sta_link_metrics_response,
	[0x11] = handle_beacon_metrics_query,
	[0x12] = handle_beacon_metrics_response,
	[0x13] = handle_combined_infra_metrics,
	[0x14] = handle_sta_steer_request,
	[0x15] = handle_sta_steer_btm_report,
	[0x16] = handle_sta_assoc_control_request,
	/* [0x17] = handle_sta_steer_complete, */
	[0x18] = handle_hld_message,
	[0x19] = handle_backhaul_sta_steer_request,
	/* [0x1a] = handle_backhaul_sta_steer_response, */
	[0x1b] = handle_channel_scan_request,
	/* [0x1c] = handle_channel_scan_report, */
	/* hole */
	[0x20] = handle_cac_request,
	[0x21] = handle_cac_stop,
	/* [0x22] = handle_sta_disassoc_stats, */
	/* hole */
	[0x24] = handle_error_response,
	/* [0x25] = handle_assoc_status_notification, */
	/* [0x26] = handle_tunneled_message, */
	[0x27] = handle_backhaul_sta_caps_query,
	/* [0x28] = handle_backhaul_sta_caps_report, */
	/* hole */
	/* [0x33] = handle_failed_connection_msg, */
};


const char *tlv_friendlyname[] = {
	"supported_service",
	"searched_service",
	"ap_radio_id",
	"ap_oper_bss",
	"assoc_clients",
	"ap_caps",
	"ap_radio_basic_caps",
	"ap_caps_ht",
	"ap_caps_vht",
	"ap_caps_he",
	"steer_policy",
	"metric_report_policy",
	"channel_preference",
	"radio_oper_restriction",
	"tx_power_limit",
	"channel_sel_response",
	"oper_channel_report",
	"sta_info",
	"sta_caps_report",
	"sta_assoc_event",
	"ap_metric_query",
	"ap_metrics",
	"sta_macaddr",
	"sta_link_metrics",
	"unassoc_sta_link_metrics_query",
	"unassoc_sta_link_metrics_response",
	"beacon_metrics_query",
	"beacon_metrics_response",
	"steer_request",
	"steer_btm_report",
	"sta_assoc_control",
	"backhaul_steer_request",
	"backhaul_steer_response",
	"hld",
	"assoc_sta_stats",
	"error_code",
	"channel_scan_report_policy",
	"channel_scan_caps",
	"channel_scan_request",
	"channel_scan_result",
	"timestamp",
	"cac_request",
	"cac_stop",
	"cac_done_report",
	"cac_status_report",
	"cac_caps",
	"map_profile",
	"profile2_ap_caps",
	"default_8021q",
	"traffic_separation_policy",
	"profile2_error_code",
	"ap_radio_caps_advanced",
	"assoc_status_notification",
	"source_info",
	"tunneled_message",
	"tunneled",
	"profile2_steer_request",
	"unsuccessful_assoc_policy",
	"metric_collection_int",
	"radio_metrics",
	"ap_metrics_ext",
	"assoc_sta_link_metrics_ext",
	"status_code",
	"reason_code",
	"backhaul_sta_radio_caps",
	"backhaul_bss_config",
};


bool is_cmdu_for_us(struct agent *a, uint8_t type)
{
	// TODO: handle only cmdu types relevant for module's role/profile.
	//
	// Since map-plugin now sends cmdu events, agent must filter out cmdus
	// that it is not supposed to handle.
	// When map-plugin directly call's map-module's 'cmd', then the
	// additonal cmdu type validation/filtering it does becomes useful. In
	// the latter case, agent doesn't need to do additonal checks for valid
	// cmdu types.

	// until then, the following should be okay..

	if (type >= CMDU_TYPE_1905_START && type <= CMDU_TYPE_MAP_START) {
		if (i1905ftable[type])
			return true;
	} else if (type >= CMDU_TYPE_MAP_START && type <= CMDU_TYPE_MAP_END) {
		if (agent_mapftable[type - CMDU_TYPE_MAP_START])
			return true;
	}

	return false;
}

int agent_handle_map_cmd(struct agent *a, char *data, int len)
{
	uint8_t tlvbuf[len];

	trace("%s(): CMD_MAP_CMDU <<<<<<<<<\n", __func__);

	fprintf(stderr, "Len = %d  Data: '%s'\n", len, data);

	strtob(data, (len - 1) / 2, tlvbuf);

	//TODO

	return 0;
}

int agent_handle_map_event(struct agent *a, uint16_t cmdutype, uint16_t mid,
							uint8_t *tlvs, int len)
{
	const map_cmdu_handler_t *f;
	int idx;
	int ret = -1;

	trace("%s: ---> cmdu = %d\n", __func__, cmdutype);

	if (cmdutype >= CMDU_TYPE_MAP_START) {
		idx = cmdutype - CMDU_TYPE_MAP_START;
		f = agent_mapftable;
	} else {
		idx = cmdutype;
		f = i1905ftable;
	}

	if (f[idx]) {
		ret = f[idx](a, mid, tlvs, len);
	}

	//TODO: check ret

	return ret;
}
