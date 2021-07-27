/*
 * agent_map.c - implements MAP2 CMDUs handling
 *
 * Copyright (C) 2019 IOPSYS Software Solutions AB. All rights reserved.
 *
 * Author: anjan.chanda@iopsys.eu
 *
 */

#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <arpa/inet.h>
#include <sys/ioctl.h>
#include <net/if_arp.h>
#include <pthread.h>

#ifndef IFNAMSIZ
#define IFNAMSIZ 16
#endif

#define AGENT_WIFI_IFACE_MAX_NUM 8
#define BSTA_STEER_TIMEOUT (7 * 1000)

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

#include <uci.h>

#include <i1905_wsc.h>
#include <timer_impl.h>
#include <cmdu.h>
#include <1905_tlvs.h>
#include <map2.h>
#include <easy/easy.h>
#include <map_module.h>

//#include "map_module.h"
#include "utils.h"
#include "debug.h"
#include "liblist.h"
#include "steer_rules.h"
#include "config.h"
#include "agent.h"

#include "agent_cmdu.h"
#include "agent_tlv.h"

#include "agent_ubus.h"

#define UBUS_TIMEOUT            1000

/* TODO/FIXME: hardcoded 5 sec */
#define UTIL_THRESHOLD_TIMER	(5 * 1000)
#define RCPI_THRESHOLD_TIMER	(5 * 1000)

#define MAX_RADIO 20

struct channel_response {
	uint8_t radio_id[6];
	uint8_t response;
};

typedef int (*map_cmdu_handler_t)(void *agent, struct cmdu_buff *cmdu);
typedef int (*map_cmdu_sendfunc_t)(void *agent, struct cmdu_buff *cmdu);

uint16_t agent_send_cmdu(struct agent *a, struct cmdu_buff *cmdu);
int agent_transition_sta(struct agent *a, uint8_t *p, struct netif_fh *fh,
	int l, int m);

uint8_t *extract_tlv_by_type(struct cmdu_buff *cmdu, uint8_t tlv_type)
{
	return 0;

}

/* lookup netif struct by bssid */
static struct netif_fh *get_netif_by_bssid(struct agent *a, uint8_t *bssid)
{
	struct netif_fh *p;

	list_for_each_entry(p, &a->fhlist, list) {
		trace("bssid = " MACFMT " pbssid = " MACFMT "\n",
				MAC2STR(bssid), MAC2STR(p->bssid));
		if (!memcmp(bssid, p->bssid, 6))
			return p;
	}

	return NULL;
}

int send_topology_notification(void *agent, struct cmdu_buff *cmdu)
{
	return 0;
}

int send_topology_query(void *agent, struct cmdu_buff *cmdu)
{
	return 0;
}

int send_topology_response(void *agent, struct cmdu_buff *cmdu)
{
	return 0;
}

int send_ap_autoconfig_search(void *agent, struct cmdu_buff *cmdu)
{
	return 0;
}

int send_ap_autoconfig_response(void *agent, struct cmdu_buff *cmdu)
{
	return 0;
}

int send_ap_autoconfig_wsc(void *agent, struct cmdu_buff *cmdu)
{
	return 0;
}

int send_1905_ack(void *agent, struct cmdu_buff *cmdu)
{
	return 0;
}

int send_ap_caps_report(void *agent, struct cmdu_buff *cmdu)
{
	return 0;
}

int send_channel_pref_report(void *agent, struct cmdu_buff *cmdu)
{
	return 0;
}

int send_oper_channel_report(void *agent, struct cmdu_buff *rx_cmdu)
{
	trace("agent: %s: --->\n", __func__);
	return 0;
//	struct agent *a = (struct agent *) agent;
//	uint16_t tlv_index = 0;
//	uint32_t j;
//	struct cmdu_cstruct *cmdu_data;
//	int ret = 0;
//
//	cmdu_data = (struct cmdu_cstruct *)calloc(1,
//		sizeof(struct cmdu_cstruct));
//
//	if (!cmdu_data) {
//		fprintf(stderr, "Out of memory!\n");
//		return -1;
//	}
//
//	cmdu_data->message_type = CMDU_OPERATING_CHANNEL_REPORT;
//	memcpy(cmdu_data->origin, rx_cmdu->origin, 6);
//	cmdu_data->message_id = 10;
//	strcpy(cmdu_data->intf_name, rx_cmdu->intf_name);
//
//	cmdu_data->num_tlvs = 1 * a->num_radios; /* (Operating Channel report) */
//	cmdu_data->tlvs = (uint8_t **)calloc(cmdu_data->num_tlvs,
//				sizeof(uint8_t *));
//	if (!cmdu_data->tlvs) {
//		map_free_cmdu(cmdu_data);
//		return -1;
//	}
//
//	/* Operating Channel Report TLV 17.2.17 */
//	for (j = 0; j < a->num_radios; j++) {
//		struct tlv_oper_ch_report *p =
//		p = agent_gen_operate_channel_report(a, rx_cmdu, j);
//		if (!p)
//			continue;
//		cmdu_data->tlvs[tlv_index++] = (uint8_t *)p;
//	}
//
//	ret = agent_send_cmdu(a, cmdu_data);
//	map_free_cmdu(cmdu_data);
//
//	return ret;
}

int send_sta_steer_complete(void *agent, uint8_t *origin, const char *intf_name)
{
	trace("agent: %s: --->\n", __func__);
	return 0;
//	struct agent *a = (struct agent *) agent;
//	struct cmdu_cstruct *cmdu_data;
//	int ret = 0;
//
//	cmdu_data = (struct cmdu_cstruct *)calloc(1,
//			sizeof(struct cmdu_cstruct));
//	if (!cmdu_data) {
//		fprintf(stderr, "Out of memory!\n");
//		return -1;
//	}
//
//	cmdu_data->message_type = CMDU_STEERING_COMPLETED;
//	memcpy(cmdu_data->origin, origin, 6);
//	//cmdu_data->message_id = 19;
//	strcpy(cmdu_data->intf_name, intf_name);
//
//	cmdu_data->num_tlvs = 0; /* (No TLVs) */
//	if (a->is_sta_steer_start) {
//		/**
//		 * Here we are sending the steering completed message
//		 * so we need to reset all the values of the
//		 * steering opportunity
//		 */
//		a->is_sta_steer_start = 0;
//		a->sta_steerlist_count = 0;
//		memset(a->sta_steer_list, 0, sizeof(a->sta_steer_list));
//		/* stop the timer if it is running */
//		uloop_timeout_cancel(&a->sta_steer_req_timer);
//	}
//
//	agent_send_cmdu(a, cmdu_data);
//	map_free_cmdu(cmdu_data);
//	return ret;
}

int send_steer_btm_report(void *agent, uint8_t *origin, const char *intf_name,
		uint8_t *target_bssid, uint8_t *src_bssid,
		uint8_t *sta, uint8_t status_code)
{

	trace("agent: %s: --->\n", __func__);
	return 0;
//	struct agent *a = (struct agent *) agent;
//	uint16_t tlv_index = 0;
//	struct cmdu_cstruct *cmdu_data;
//	int ret = 0, all_complete = 1;
//
//	cmdu_data = (struct cmdu_cstruct *)calloc(1,
//			sizeof(struct cmdu_cstruct));
//
//	if (!cmdu_data) {
//		fprintf(stderr, "Out of memory!\n");
//		return -1;
//	}
//
//	cmdu_data->message_type = CMDU_CLIENT_STEERING_BTM_REPORT;
//	memcpy(cmdu_data->origin, origin, 6);
//	//cmdu_data->message_id = 15;
//	strcpy(cmdu_data->intf_name, intf_name);
//
//	cmdu_data->num_tlvs = 1; /* (Steering BTM report) */
//	cmdu_data->tlvs = (uint8_t **)calloc(cmdu_data->num_tlvs,
//			sizeof(uint8_t *));
//
//	if (!cmdu_data->tlvs) {
//		map_free_cmdu(cmdu_data);
//		return -1;
//	}
//
//	/* Clent Steering BTM Report TLV 17.2.30 */
//	struct tlv_steer_btm_report *p =
//	p = agent_gen_steer_btm_report(a, target_bssid,
//			src_bssid, sta, status_code);
//	if (!p) {
//		map_free_cmdu(cmdu_data);
//		return -1;
//	}
//
//	cmdu_data->tlvs[tlv_index++] = (uint8_t *)p;
//
//	ret = agent_send_cmdu(a, cmdu_data);
//	map_free_cmdu(cmdu_data);
//
//	trace("is_steer is %d steer count %d\n",
//			a->is_sta_steer_start, a->sta_steerlist_count);
//
//	/**
//	 * Check that the report is sent for a steering opportunity.
//	 * Here we store the status in the sta list and check
//	 * if the steering completed message can be sent
//	 */
//	if (a->is_sta_steer_start) {
//		int i;
//
//		/* iterate list of clients attempted to be steered */
//		for (i = 0; i < a->sta_steerlist_count; i++) {
//
//			/* mark all steered clients as completed */
//			ret = memcmp(sta, a->sta_steer_list[i].sta_mac, 6);
//			if (ret == 0)
//				a->sta_steer_list[i].complete = 1;
//		}
//
//		/**
//		 * Now we need to check if the steering completed
//		 * message can be sent
//		 */
//		for (i = 0; i < a->sta_steerlist_count; i++) {
//			if (a->sta_steer_list[i].complete != 1) {
//				all_complete = 0;
//				break;
//			}
//		}
//
//		if (all_complete) {
//			/* Here we need to send the steering completed CMDU */
//			send_sta_steer_complete(agent, origin, intf_name);
//		}
//	}
//
//	return ret;
}

int send_sta_caps_report(void *agent, struct cmdu_buff *cmdu)
{
	return 0;
}

int send_ap_metrics_response(void *agent, struct cmdu_buff *cmdu)
{
	return 0;
}

int send_sta_link_metrics_response(void *agent, struct cmdu_buff *cmdu)
{
	return 0;
}

int send_unassoc_sta_link_metrics_response(void *agent,
		struct cmdu_buff *cmdu)
{
	return 0;
}

int send_beacon_metrics_response(void *agent, uint8_t *sta_addr,
		uint8_t report_elems_nr, uint8_t *report_elem,
		uint16_t elem_len)
{
	struct cmdu_buff *response;
	struct agent *a = (struct agent *) agent;
	int ret = 0;

	trace("agent: %s: --->\n", __func__);

	response = agent_gen_cmdu_beacon_metrics_resp(a, sta_addr,
					report_elems_nr, report_elem, elem_len);

	if (!response)
		return -1;

	ret = agent_send_cmdu(a, response);
	cmdu_free(response);

	return ret;
}

int send_backhaul_sta_steer_response(void *agent, struct cmdu_buff *cmdu)
{
	return 0;
}

int send_channel_scan_report(void *agent, struct cmdu_buff *cmdu)
{
	return 0;
}

int send_sta_disassoc_stats(void *agent, struct cmdu_buff *cmdu)
{
	return 0;
}

int send_assoc_status_notification(void *agent, struct cmdu_buff *cmdu)
{
	return 0;
}

int send_tunneled_message(void *agent, struct cmdu_buff *cmdu)
{
	return 0;
}

int send_backhaul_sta_caps_report(void *agent, struct cmdu_buff *cmdu)
{
	return 0;
}

int send_failed_connection_msg(void *agent, struct cmdu_buff *cmdu)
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
	//[0x07] = send_channel_sel_response,
	[0x08] = send_oper_channel_report,
	[0x0a] = send_sta_caps_report,
	[0x0c] = send_ap_metrics_response,
	[0x0e] = send_sta_link_metrics_response,
	[0x10] = send_unassoc_sta_link_metrics_response,
	//[0x12] = send_beacon_metrics_response,
	//[0x15] = send_steer_btm_report,
	//[0x17] = send_sta_steer_complete,
	[0x1a] = send_backhaul_sta_steer_response,
	[0x1c] = send_channel_scan_report,
	[0x22] = send_sta_disassoc_stats,
	[0x25] = send_assoc_status_notification,
	[0x26] = send_tunneled_message,
	[0x28] = send_backhaul_sta_caps_report,
	[0x33] = send_failed_connection_msg,
};


int handle_topology_discovery(void *agent, struct cmdu_buff *cmdu)
{
	trace("%s: --->\n", __func__);
	struct agent *a = (struct agent *) agent;

	if (!memcmp(cmdu->origin, a->cntlr_almac, 6)) {
		if (!memcmp(a->cntlr_almac, a->almac, 6))
			a->depth = 0;
		else
			a->depth = 1;
	}

	dbg("|%s:%d| depth %d\n", __func__, __LINE__, a->depth);

	return 0;
}

int handle_topology_notification(void *agent, struct cmdu_buff *cmdu)
{
	trace("%s: --->\n", __func__);
	return 0;
}

int handle_topology_query(void *agent, struct cmdu_buff *cmdu)
{
	trace("%s: --->\n", __func__);
	struct cmdu_buff *resp;

	resp = agent_gen_topology_response(agent, cmdu->origin, cmdu_get_mid(cmdu));
	if (!resp)
		return -1;

	agent_send_cmdu(agent, resp);
	cmdu_free(resp);

	return 0;
}

int handle_topology_response(void *agent, struct cmdu_buff *cmdu)
{
	trace("%s: --->\n", __func__);
	return 0;
}


int handle_vendor_specific(void *agent, struct cmdu_buff *rx_cmdu)
{
	trace("%s: --->\n", __func__);
#if 0
	struct agent *a = (struct agent *) agent;
	struct tlv_vendor_specific *p;
	time_t now;
	uint8_t depth = 2;

	time(&now);
	p = extract_tlv_by_type(rec_cmdu, TLV_TYPE_VENDOR_SPECIFIC);
	if (!p)
		return -1;

	trace("|%s:%d| num_tlvs = %d, type = %02x, len = %04x%04x, value = %d\n", __func__, __LINE__, (uint8_t) p->m[0], (uint8_t)p->m[1], (uint16_t)p->m[2], p->m[3], (uint8_t)p->m[4]);

	depth = p->m[4];

	/* no action if it is not IOPSYS oui */
	if (memcmp(p->vendor_oui, "\x00\x22\x07", 3))
		return -1;

	trace("|%s:%d| iopsys vendor oui CMDU received %02x%02x%02x\n", __func__, __LINE__, p->vendor_oui[0], p->vendor_oui[1], p->vendor_oui[2]);

	/* no action if it is local rec_cmdu */
	if (!memcmp(a->almac, rec_cmdu->origin, 6))
		return -1;

	trace("|%s:%d| rec_cmdu->id = %d, rx_id = %d, tx_id = %d\n", __func__, __LINE__, rec_cmdu->message_id, a->loop_detection.rx_mid, a->loop_detection.tx_mid);
	if (rec_cmdu->message_id == a->loop_detection.rx_mid && depth > a->depth) {
		trace("|%s:%d| LOOP DETECTED\n", __func__, __LINE__);
		if (difftime(now, a->loop_detection.rx_time) < 3) {
			trace("|%s:%d| LOOP DETECTED WITHIN TIME FRAME LIMIT OF 3(s)\n", __func__, __LINE__);
			struct cmdu_cstruct *cmdu;

			cmdu = agent_gen_vendor_specific_cmdu(a, rec_cmdu->origin, a->depth);
			if (cmdu) {
				trace("|%s:%d| TRIGGERED LOOP DETECTION RESPONSE\n", __func__, __LINE__);
				cmdu->message_id = rec_cmdu->message_id;
				agent_send_cmdu(a, cmdu);
				map_free_cmdu(cmdu);
			}

		}
	} else if (rec_cmdu->message_id == a->loop_detection.tx_mid) {
		struct netif_bk *bk;
		bool reload = false;

		trace("|%s:%d| Received response, loop has been detected! Disable bSTAs\n", __func__, __LINE__);

		list_for_each_entry(bk, &a->bklist, list) {
			if (!config_disable_bsta(bk->cfg))
				reload = true;

			wifi_mod_bridge(a, bk->name, "remove");
		}

		if (reload)
			uci_reload_services("wireless");
	}

	a->loop_detection.rx_time = now;
	a->loop_detection.rx_mid = rec_cmdu->message_id;
#endif
	return 0;
}

#define CTRL_MAC_ERROR		-1
#define CTRL_MAC_OLD		0
#define CTRL_MAC_NEW		1

static int agent_update_controller_data(struct agent *a, struct cmdu_buff *cmdu)
{
	int ret = CTRL_MAC_OLD;
	char mac_str[18] = {0};

	dbg("cntlr_almac " MACFMT " origin " MACFMT " self " MACFMT "\n",
			MAC2STR(a->cntlr_almac),
			MAC2STR(cmdu->origin),
			MAC2STR(a->almac));

	a->active_cntlr = true;
	a->multiple_cntlr = false;

	if (is_local_cntlr_available()
			&& is_local_cntlr_running()
			&& memcmp(cmdu->origin, a->almac, 6)) {

		/* Local controller running and cmdu is not from self */

		if (a->cntlr_select.local) {
			/* Only notify multiple detected Controller to user.
			 * Do not update the Controller-ID and the timestamp.
			 */
			a->multiple_cntlr = true;
			wifiagent_log_cntlrinfo(a);
			return CTRL_MAC_OLD;
		} else {
			/* If a MAP controller is running in its own device, and local = false,
			 * then stop the local Controller once other is detected.
			 */
			agent_disable_local_cntlr(a);
		}
	}

	/* Expect ACS from self if a primary cntlr runs on own device */
	if (a->cntlr_select.local == false
			|| !memcmp(cmdu->origin, a->almac, 6)) {

		/* Update the Controller-ID and the last-seen timestamp. */
		time(&a->observed_time);

		/* if it is a new controller, update cntlr_almac and uci */
		if (memcmp(a->cntlr_almac, cmdu->origin, 6)) {
			memcpy(a->cntlr_almac, cmdu->origin, 6);
			if (!hwaddr_ntoa(a->cntlr_almac, mac_str))
				return CTRL_MAC_ERROR;

			/* set self as root node, used for loop detection */
			if (!memcmp(a->cntlr_almac, a->almac, 6))
				a->depth = 0;

			set_value_by_string("mapagent",
					"agent",
					"controller_mac",
					mac_str, UCI_TYPE_STRING);

			ret = CTRL_MAC_NEW;
		}
	}

	return ret;
}

#define MAX_IMMEDIATE_ACS_DELAY 3
static void agent_trigger_immediate_acs(struct agent *a)
{
	uint16_t remaining = uloop_timeout_remaining(&a->autocfg_dispatcher);

	if (remaining > MAX_IMMEDIATE_ACS_DELAY * 1000) { /* miliseconds */
		/* slight delay to allow local controller to have time to teardown */
		uloop_timeout_set(&a->autocfg_dispatcher, 1 * 1000);
	}
}

int handle_ap_autoconfig_search(void *agent, struct cmdu_buff *rx_cmdu)
{
	trace("agent: %s: --->\n", __func__);
	struct agent *a = (struct agent *) agent;
	bool cntlr = false;
	int i;
	struct tlv_policy a_policy[] = {
		[0] = { .type = TLV_TYPE_AL_MAC_ADDRESS_TYPE, .present = TLV_PRESENT_ONE },
		[1] = { .type = TLV_TYPE_SEARCHED_ROLE, .present = TLV_PRESENT_ONE },
		[2] = { .type = TLV_TYPE_AUTOCONFIG_FREQ_BAND, .present = TLV_PRESENT_ONE },
		[3] = { .type = MAP_TLV_SUPPORTED_SERVICE, .present = TLV_PRESENT_ONE },
		[4] = { .type = MAP_TLV_SEARCHED_SERVICE, .present = TLV_PRESENT_ONE },
		[5] = { .type = MAP_TLV_MULTIAP_PROFILE, .present = TLV_PRESENT_ONE }
	};
	uint8_t aladdr_origin[6] = {0};
	struct tlv *tv[6][16] = {0};


	cmdu_parse_tlvs(rx_cmdu, tv, a_policy, 6);

	if (!tv[0][0] || !tv[1][0] || !tv[2][0] || !tv[3][0] || !tv[4][0]
			|| !tv[5][0])
		return -1;

	memcpy(aladdr_origin, tv[0][0]->data, 6);
	if (hwaddr_is_zero(aladdr_origin)) {
		trace("%s: Discard ap-autoconfig search from aladdr = 0!\n",
			__func__);

		return -1;
	}

	/* Discard ACS in case it's been sent by ourself */
	for (i = 0; i < a->num_radios; i++) {
		if (a->radios[i].mid == cmdu_get_mid(rx_cmdu)) {
			trace("%s %d skip handling ACS sent by self\n",
					__func__, __LINE__);
			return -1;
		}
	}

	for (i = 1; i <= tv[3][0]->data[0]; i++) {
		if (tv[3][0]->data[i] == SUPPORTED_SERVICE_MULTIAP_CONTROLLER) {
			cntlr = true;
			break;
		}
	}

	if (cntlr) {
		if (agent_update_controller_data(a, rx_cmdu) == CTRL_MAC_NEW) {
			dbg("|%s:%d| new controller found!"\
					" Activate ACS configuration"\
					" for all radios\n",
					__func__, __LINE__);

			for (i = 0; i < a->num_radios; i++)
				a->radios[i].state = ACS_ACTIVE;

			/* Report status of the new map controller to user */
			wifiagent_log_cntlrinfo(a);

			if (!a->cntlr_select.local) {
				/* New, non-local controller found: trigger
				 * ACS immediatelly for fast reconfiguration
				 */
				dbg("|%s:%d| Triggering immediate ACS\n",
						__func__, __LINE__);
				agent_trigger_immediate_acs(a);
			}
		}
	}

	return 0;
}

#define HEARTBEAT_ACS_INTERVAL 70
static void agent_reschedule_heartbeat_acs(struct agent *a, uint16_t interval)
{
	uint16_t remaining, elapsed = 0;
	int i;

	/* don't modify interval if there is an active radio */
	if (a->acs_interval < interval) {
		for (i = 0; i < a->num_radios; i++) {
			if (a->radios[i].state == ACS_ACTIVE)
				return;
		}
	}

	if (a->acs_interval == interval)
		return;

	remaining = uloop_timeout_remaining(&a->autocfg_dispatcher);
	remaining /= 1000; /* seconds */

	if (a->acs_interval > remaining)
		elapsed = a->acs_interval - remaining;

	a->acs_interval = interval;

	dbg("|%s:%d| Rescheduling ACS in %u seconds\n",
			__func__, __LINE__, a->acs_interval - elapsed);

	uloop_timeout_set(&a->autocfg_dispatcher,
			(a->acs_interval - elapsed) * 1000);
}

int handle_ap_autoconfig_response(void *agent, struct cmdu_buff *rx_cmdu)
{
	trace("agent: %s: --->\n", __func__);
	struct agent *a = (struct agent *) agent;
	struct tlv_policy a_policy[] = {
		[0] = { .type = TLV_TYPE_SUPPORTED_ROLE, .present = TLV_PRESENT_ONE },
		[1] = { .type = MAP_TLV_SUPPORTED_SERVICE, .present = TLV_PRESENT_ONE },
		[2] = { .type = MAP_TLV_MULTIAP_PROFILE, .present = TLV_PRESENT_ONE },
		[3] = { .type = TLV_TYPE_SUPPORTED_FREQ_BAND, .present = TLV_PRESENT_ONE }
	};
	struct wifi_radio_element *radio = NULL;
	struct tlv *tv[4][16] = {0};
	bool cntlr = false;
	uint8_t band;
	int i;


	if (hwaddr_is_zero(rx_cmdu->origin)) {
		dbg("|%s:%d| origin is zeroed out, drop response\n", __func__,
				__LINE__);
		return -1;
	}

	cmdu_parse_tlvs(rx_cmdu, tv, a_policy, 4);

	if (!tv[0][0] || !tv[1][0] || !tv[2][0] || !tv[3][0])
		return -1;

	/* If MID is not the one we sent, discard response */
	for (i = 0; i < a->num_radios; i++) {
		trace("radio %s has mid %d\n", a->radios[i].name, a->radios[i].mid);
		if (a->radios[i].mid != cmdu_get_mid(rx_cmdu))
			continue;

		radio = &a->radios[i];
		break;
	}
	if (!radio) {
		dbg("autoconfig response mid did not match!\n");
		return -1;
	}

	if (tv[1][0]->data[0] > 0) {
		for (i = 0; i < tv[1][0]->data[0]; i++) {
			if (tv[1][0]->data[(i+1)] == SUPPORTED_SERVICE_MULTIAP_CONTROLLER) {
				cntlr = true;
				break;
			}
		}
	}
	if (!cntlr) {
		dbg("autoconfig response does not support controller!\n");
		return -1;
	}

	dbg("cntlr_almac " MACFMT " origin " MACFMT "\n",
			MAC2STR(a->cntlr_almac), MAC2STR(rx_cmdu->origin));

	if (agent_update_controller_data(a, rx_cmdu) == CTRL_MAC_NEW) {
		dbg("|%s:%d| new controller found! Activate ACS configuration"\
				" for all radios\n", __func__, __LINE__);

		for (i = 0; i < a->num_radios; i++)
			a->radios[i].state = ACS_ACTIVE;

		/* report status of the new map controller to user */
		wifiagent_log_cntlrinfo(a);
	}

	if (radio->state == ACS_ACTIVE) {
		struct cmdu_buff *resp;
		struct tlv_supported_band *data;
		uint16_t mid;

		if (a->cntlr_select.local == true &&
				memcmp(rx_cmdu->origin, a->almac, 6)) {
			dbg("|%s:%d| local set in controller_select - don't"\
					"trigger WSC with "\
					"non-local controller\n",
					__func__, __LINE__);
			/* local cntlr enforced: don't WSC with non-local one */
			return -1;
		}

		if (radio->dedicated_backhaul) {
			dbg("|%s:%d| don't trigger WSC for dedicated backhaul,"\
					"setting radio to heartbeat\n",
					__func__, __LINE__);
			return -1;
		}

		data = (struct tlv_supported_band *) tv[3][0]->data;

		band = wifi_band_to_ieee1905band(radio->band);
		if (band != data->band)
			return -1;

		dbg("|%s:%d| generate wsc for radio %s\n", __func__, __LINE__,
				radio->name);

		resp = agent_gen_ap_autoconfig_wsc(a, rx_cmdu, radio, cmdu_get_mid(rx_cmdu));
		if (!resp)
			return -1;

		mid = agent_send_cmdu(a, resp);
		if (mid) {
			radio->wsc_mid = mid;
			trace("assigned radio mid %d %d\n", radio->wsc_mid, mid);
		}
		cmdu_free(resp);
		agent_reschedule_heartbeat_acs(a, a->cntlr_select.probe_int);
	} else if (radio->state == ACS_HEARTBEAT) {
		/* heartbeat from controller - no activity */
		dbg("|%s:%d| Received ACS response from controller during"\
				" heartbeat\n", __func__, __LINE__);
		/* ACS answered - increase ACS interval if needed */
		agent_reschedule_heartbeat_acs(a, HEARTBEAT_ACS_INTERVAL);
	}

	return 0;
}

static struct wifi_radio_element *wifi_get_radio_by_mac(struct agent *a,
		uint8_t *hwaddr)
{
	struct wifi_radio_element *radio;
	int i;

	for (i = 0; i < a->num_radios; i++) {
		radio = a->radios + i;

		if (memcmp(radio->macaddr, hwaddr, 6))
			continue;

		return radio;
	}

	return NULL;
}

/* get netif_fh based on bssid */
struct netif_fh *wifi_get_netif_by_bssid(struct agent *a, uint8_t *bssid)
{
	struct netif_fh *fh;

	list_for_each_entry(fh, &a->fhlist, list) {
		if (hwaddr_equal(fh->bssid, bssid))
			return fh;
	}

	return NULL;
}

int wifi_get_radio_index_by_mac(struct agent *a,
		uint8_t *hwaddr)
{
	struct wifi_radio_element *radio;
	int i;

	for (i = 0; i < a->num_radios; i++) {
		radio = a->radios + i;

		if (memcmp(radio->macaddr, hwaddr, 6))
			continue;

		return i;
	}

	return -1;
}

int wifi_teardown_iface(const char *ifname)
{
	config_del_iface("wireless", "wifi-iface", ifname);
	//config_del_iface("ieee1905", "wifi-iface", ifname);
	config_del_iface("mapagent", "fh-iface", ifname);
	config_del_iface("mapagent", "bk-iface", ifname);

	return 0;
}

int wifi_teardown_map_ifaces_by_radio(struct agent *a, char *device)
{
	struct netif_fhcfg *fh, *fh_tmp;

	list_for_each_entry_safe(fh, fh_tmp, &a->cfg.fhlist, list) {
		if (strncmp(fh->device, device, sizeof(fh->device) - 1))
			continue;

		wifi_teardown_iface(fh->name);
		clean_fh(fh);
	}

	agent_config_reload(&a->cfg);
	agent_link_ap_to_cfg(a);
	return 0;
}

int wifi_teardown_map_ifaces_by_band(struct agent *a, enum wifi_band band)
{
	struct netif_fhcfg *fh, *fh_tmp;

	list_for_each_entry_safe(fh, fh_tmp, &a->cfg.fhlist, list) {
		if (fh->band != band)
			continue;

		wifi_teardown_iface(fh->name);
		clean_fh(fh);
	}

	agent_config_reload(&a->cfg);
	agent_link_ap_to_cfg(a);

	return 0;
}

/* return true if valid ifname is available */
int check_wireless_ifname(struct agent *a, const char *device,
		const char *ifname)
{
	enum {
		W_IFNAME,
		W_DEV,
		NUM_POLICIES
	};
	const struct uci_parse_option opts[] = {
		{ .name = "ifname", .type = UCI_TYPE_STRING },
		{ .name = "device", .type = UCI_TYPE_STRING }
	};
	struct uci_option *tb[NUM_POLICIES];
	struct uci_context *ctx;
	struct uci_package *pkg;
	struct uci_element *e;
	bool rv = false;
	int num_ifs = 0;

	ctx = uci_alloc_context();
	if (!ctx)
		return -1;

	if (uci_load(ctx, "wireless", &pkg)) {
		uci_free_context(ctx);
		return -1;
	}

	uci_foreach_element(&pkg->sections, e) {
		struct uci_section *s = uci_to_section(e);

		if (strncmp(s->type, "wifi-iface", strlen("wifi-iface")))
			continue;

		uci_parse_section(s, opts, NUM_POLICIES, tb);

		if (tb[W_DEV]) {
			const char *cfg_dev;

			cfg_dev = tb[W_DEV]->v.string;
			if (!strncmp(cfg_dev, device, IFNAMSIZ))
				num_ifs++;
		}

		/* TODO: should work with 16 instead of 8 */
		if (num_ifs >= AGENT_WIFI_IFACE_MAX_NUM) {
			rv = true;
			break;
		}

		if (tb[W_IFNAME]) {
			char *cfg_ifname;

			cfg_ifname = tb[W_IFNAME]->v.string;
			if (!strncmp(cfg_ifname, ifname, IFNAMSIZ)) {
				rv = true;
				break;
			}
		}
	}

	uci_free_context(ctx);
	return rv;
}

/* return ifname buffer */
char *wifi_gen_first_ifname(struct agent *a, char *device, char *ifname)
{
	int i;
	uint8_t devnum = get_device_num_from_name(device);


	snprintf(ifname, IFNAMSIZ, "%s", a->cfg.netdev);
	snprintf(ifname + strlen(ifname), IFNAMSIZ, "%hhu", devnum);

	/* TODO: should work with 16 instead of 8 */
	for (i = 1; i <= AGENT_WIFI_IFACE_MAX_NUM; i++) {

		if (!check_wireless_ifname(a, device, ifname))
			return ifname;

		snprintf(ifname, IFNAMSIZ, "%s", a->cfg.netdev);
		snprintf(ifname + strlen(ifname), IFNAMSIZ, "%hhu", devnum);
		snprintf(ifname + strlen(ifname), IFNAMSIZ, "%s", a->cfg.brcm_setup ? "." : "_");
		snprintf(ifname + strlen(ifname), IFNAMSIZ, "%d", i);
	}

	return NULL;
}

int wsc_get_iop_ext(uint8_t *msg, uint16_t msglen, struct iop_ext *exts)
{
	uint8_t *p;
	uint8_t *msg_end;

	if (!msg || msglen == 0 || !exts)
		return -1;

	p = msg;
	msg_end = msg + msglen;

	while (abs(p - msg) < msglen - 4) {
		uint16_t attr_type;
		uint16_t attr_len;

		attr_type = buf_get_be16(p);
		p += 2;
		attr_len = buf_get_be16(p);
		p += 2;

		if (p + attr_len > msg_end)
			return -1;

		if (attr_type == ATTR_VENDOR_EXTENSION) {
			uint8_t id[3] = {0};
			uint8_t *end_of_ext;
			uint8_t subelem;
			uint8_t len;

			/* May be one or more subelements (Section 12 of WSC spec) */
			end_of_ext = p + attr_len;
			memcpy(id, p, sizeof(id));
			p += 3;
			attr_len -= 3;

			if (id[0] == IOP_VENDOR_ID_1 &&
					id[1] == IOP_VENDOR_ID_2 &&
					id[2] == IOP_VENDOR_ID_3) {

				while (p < end_of_ext) {
					memcpy(&subelem, p, 1);
					p += 1;
					attr_len -= 1;

					memcpy(&len, p, 1);
					p += 1;
					attr_len -= 1;

					if (subelem == ATTR_BRIDGE)
						memcpy(exts->bridge, p, len);
					else if (subelem == ATTR_PROTO)
						memcpy(exts->proto, p, len);
					else if (subelem == ATTR_VID)
						memcpy(&exts->vid, p, len);
					else if (subelem == ATTR_BR_IP)
						memcpy(&exts->br_ip, p, len);

					p += len;
					attr_len -= len;
				}
			}
		}

		p += attr_len;
	}

	return 0;
}

void agent_autoconfig_event(struct agent *a, char *radio, char *status,
		char *reason)
{
	char data[128] = { 0 };

	snprintf(data, sizeof(data), "{"\
			"\"ifname\":\"%s\","\
			"\"event\":\"ap-autoconfiguration\","\
			"\"data\": {"\
				"\"status\":\"%s\","\
				"\"reason\":\"%s\""\
			"}"\
		"}", radio, status, reason);

	agent_notify_event(a, "wifi.radio", data);

}

#define RELOAD_TIMEOUT 5
int handle_ap_autoconfig_wsc(void *agent, struct cmdu_buff *rx_cmdu)
{
	struct agent *a = (struct agent *) agent;
	struct tlv_policy a_policy[] = {
		[0] = { .type = MAP_TLV_DEFAULT_8021Q_SETTINGS, .present = TLV_PRESENT_ONE },
		[1] = { .type = MAP_TLV_TRAFFIC_SEPARATION_POLICY, .present = TLV_PRESENT_ONE },
		[2] = { .type = MAP_TLV_AP_RADIO_IDENTIFIER, .present = TLV_PRESENT_ONE },
		[3] = { .type = TLV_TYPE_WSC, .present = TLV_PRESENT_NUM }
	};
	uint8_t bssid[6];
	//struct tlv *tlv = NULL;
	struct wifi_radio_element *radio;
	//struct tlv_traffic_sep_policy *traffic_sep;
	struct tlv *tv[4][16] = {0};
	int ret = 0, num = 0;


	trace("%s: --->\n", __func__);

	if (memcmp(rx_cmdu->origin, a->cntlr_almac, 6)) {
		dbg("|%s:%d| response was not from active controller!\n",
				__func__, __LINE__);
		return -1;
	}


	ret = cmdu_parse_tlvs(rx_cmdu, tv, a_policy, 4);

	if (!tv[0][0] || !tv[1][0] || !tv[2][0] || !tv[3][0])
		return -1;

	memcpy(bssid, tv[2][0]->data, 6);

	radio = wifi_get_radio_by_mac(a, bssid);
	if (!radio)
		return -1;

	trace("radio %s has wsc_mid %d\n", radio->name, radio->wsc_mid);
	if (cmdu_get_mid(rx_cmdu) != radio->wsc_mid)
		return -1;

	dbg("|%s:%d| found radio = %s\n", __func__, __LINE__, radio->name);

	if (radio->dedicated_backhaul) {
		dbg("|%s:%d| SHOULD NEVER BE REACHED - dedicated backhaul"\
				" radio found - discard WSC and set to"\
				" HEARTBEAT\n", __func__, __LINE__);
		radio->state = ACS_HEARTBEAT;
		goto teardown;
	}

	wifi_teardown_map_ifaces_by_radio(a, radio->name);

	while (tv[3][num]) {
		struct wps_credential out = {0};
		char ifname[IFNAMSIZ] = {0};
		uint8_t *ext = NULL;
		uint16_t extlen = 0;
		struct iop_ext exts = {0};

		if (!wifi_gen_first_ifname(a, radio->name, ifname)) {
			err("Failed to find valid interface name, probably "\
					"maximum number of interfaces have "\
					"been reached\n", MACFMT "!\n",
					MAC2STR(bssid));
			/* TODO: what should be the correct course of action? */
			break;
		}

		ret = wsc_process_m2(radio->autconfig.m1_frame,
				radio->autconfig.m1_size,
				radio->autconfig.key, tv[3][num]->data,
				tlv_length(tv[3][num]),
				&out, &ext, &extlen);
		if (ret) {
			err("Failed to process M2 target for interface "\
					MACFMT "!\n", MAC2STR(bssid));

			wifi_teardown_map_ifaces_by_radio(a, radio->name);
			/* Return rather than freeing because it may belong to
			 * an updated frame
			 */
			agent_autoconfig_event(a, radio->name, "teardown",
					"M2 process failure");
			return -1;
		}

		ret = wsc_get_iop_ext(ext, extlen, &exts);
		if (ret) {
			err("Failed to process IOPSYS vendor ext for interface "\
					MACFMT "!\n", MAC2STR(bssid));

			wifi_teardown_map_ifaces_by_radio(a, radio->name);
			/* Return rather than freeing because it may belong to
			 * an updated frame
			 */
			agent_autoconfig_event(a, radio->name, "teardown",
					"IOPSYS extension process error");
			return -1;
		}

		if (BIT(4, out.mapie)) {
			err("MAP Extension had teardown bit set, tearing down "\
					"all MAP interfaces for bssid "	MACFMT \
					"\n", MAC2STR(bssid));
			wifi_teardown_map_ifaces_by_radio(a, radio->name);
			agent_autoconfig_event(a, radio->name, "teardown",
					"teardown bit set");
			goto teardown;
		}

		ret = uci_apply_m2(&a->cfg, ifname, radio->name, &out,
				radio->onboarded, &exts);
		if (ret) {
			err("Failure to apply M2, tearing down all MAP "\
					" interfaces for bssid " MACFMT "\n",
					MAC2STR(bssid));
			wifi_teardown_map_ifaces_by_radio(a, radio->name);
			agent_autoconfig_event(a, radio->name, "teardown",
					"M2 apply failure");
			goto teardown;
		}

		free(ext);
		num++;
	}

	uci_apply_traffic_sep((struct tlv_traffic_sep_policy *)tv[1][0]->data);
	dbg("|%s:%d| radio (%s) was configured! Apply heartbeat for this radio\n",
				__func__, __LINE__, radio->name);
	wifi_reorder_interfaces(&a->cfg);
	agent_exec_platform_scripts("write_credentials");
	agent_config_reload(&a->cfg);
	agent_link_ap_to_cfg(a);
	radio->state = ACS_HEARTBEAT;
	agent_autoconfig_event(a, radio->name, "success", "completed");
teardown:
	// TODO: freeing from here risks freeing an updated frame
	agent_free_wsc_data(&radio->autconfig);
	radio->autconfig.key = NULL;
	radio->autconfig.m1_frame = NULL;
	uloop_timeout_set(&a->reload_scheduler, RELOAD_TIMEOUT * 1000);
	return 0;
}

int handle_ap_autoconfig_renew(void *agent, struct cmdu_buff *rx_cmdu)
{
	trace("agent: %s: --->\n", __func__);
	struct agent *a = (struct agent *) agent;
	int i;
	struct tlv_policy a_policy[] = {
		[0] = { .type = TLV_TYPE_AL_MAC_ADDRESS_TYPE, .present = TLV_PRESENT_ONE },
		[1] = { .type = TLV_TYPE_SUPPORTED_FREQ_BAND, .present = TLV_PRESENT_ONE },
		[2] = { .type = TLV_TYPE_SUPPORTED_ROLE, .present = TLV_PRESENT_ONE },
	};
	struct tlv *tv[3][16] = {0};
	struct tlv_aladdr *aladdr;
	struct tlv_supported_role *supp_role;

	cmdu_parse_tlvs(rx_cmdu, tv, a_policy, 3);

	if (!tv[0][0] || !tv[1][0] || !tv[2][0])
		return -1;

	aladdr = (struct tlv_aladdr *) tv[0][0]->data;
	supp_role = (struct tlv_supported_role *) tv[2][0]->data;

	/* local cntlr enforced: accept renew from self only */
	if (a->cntlr_select.local == true &&
			memcmp(aladdr->macaddr, a->almac, 6)) {
		dbg("|%s:%d| local set in controller_select - don't"\
				"trigger WSC with "\
				"non-local controller\n",
				__func__, __LINE__);
		/* local cntlr enforced: don't WSC with non-local one */
		return -1;
	}
	/* TODO: at the moment we discard all renews not from current cntlr */
	if (memcmp(aladdr->macaddr, a->cntlr_almac, 6))
		return -1;

	if (supp_role->role != IEEE80211_ROLE_REGISTRAR)
		return -1;

	for (i = 0; i < a->num_radios; i++) {
		struct cmdu_buff *resp;
		struct wifi_radio_element *radio;
		uint16_t mid = 0;

		radio = a->radios + i;
		if (radio->dedicated_backhaul) {
			dbg("|%s:%d| don't trigger WSC for dedicated backhaul,"\
					"setting radio to heartbeat\n",
					__func__, __LINE__);
			continue;
		}

		resp = agent_gen_ap_autoconfig_wsc(a, rx_cmdu, radio, cmdu_get_mid(rx_cmdu));
		if (!resp)
			continue;

		mid = agent_send_cmdu(a, resp);
		if (mid) {
			radio->wsc_mid = mid;
			trace("assigned radio mid %d %d\n", radio->wsc_mid, mid);
		}

		cmdu_free(resp);
	}

	return 0;
}

int get_radio_index(struct agent *a, uint8_t *mac)
{
	int i;

	for (i = 0; i < a->num_radios; i++) {
		if (hwaddr_equal(a->radios[i].macaddr, mac))
			return i;
	}

	return -1;
}

int get_bss_index(struct wifi_radio_element *radio, uint8_t *bssid)
{
	int i;

	for (i = 0; i < radio->num_bss; i++) {
		if (hwaddr_equal(radio->bsslist[i].bssid, bssid))
			return i;
	}

	return -1;
}

int get_radio_and_bss_index(struct agent *a, uint8_t *bssid,
		int *radio_index)
{
	int i;
	int bss_index;

	for (i = 0; i < a->num_radios; i++) {
		bss_index = get_bss_index(&a->radios[i], bssid);
		if (bss_index != -1) {
			*radio_index = i;
			return bss_index;
		}
	}

	return -1;
}

/* ifname: interface name, prepare the query for that specific interface;
 * ifname: NULL, include all the interface.
 */
static struct cmdu_buff *prepare_ap_metrics_query(
		void *agent, char *ifname)
{
	int i, j;
	int ret;
	struct agent *a = (struct agent *)agent;
	struct wifi_radio_element *radio;
	struct wifi_bss_element *bss;
	struct cmdu_buff *cmdu;
	uint16_t mid = 0;
	int total_bss = 0;
	int c_index = 0;
	uint8_t *bsslist = NULL;

	cmdu = cmdu_alloc_simple(CMDU_AP_METRICS_QUERY, &mid);
	if (!cmdu) {
		dbg("%s: -ENOMEM\n", __func__);
		return NULL;
	}

	memcpy(cmdu->origin, a->cntlr_almac, 6);

	if (ifname == NULL) {
		for (i = 0; i < a->num_radios; i++) {
			radio = a->radios + i;

//#ifdef PROFILE2
			/* Radio Identifier TLV */
			ret = agent_gen_ap_radio_identifier(a,
					cmdu, radio->macaddr);
			if (!ret)
				goto error;
//#endif

			total_bss += radio->num_bss;
			bsslist = (uint8_t *)realloc(bsslist,
					total_bss * sizeof(uint8_t));
			if (!bsslist)
				goto error;

			for (j = 0; j < radio->num_bss; j++) {
				bss = radio->bsslist + j;
				memcpy(&bsslist[c_index * 6], bss->bssid, 6);
				c_index++;
			}
		}
	} else if (ifname && (ifname[0] != '\0')) {
		radio = wifi_ifname_to_radio_element(a, ifname);
		if (!radio)
			goto error;

//#ifdef PROFILE2
		/* Radio Identifier TLV */
		ret = agent_gen_ap_radio_identifier(a,
				cmdu, radio->macaddr);
		if (!ret)
			goto error;
//#endif

		total_bss += radio->num_bss;
		bsslist = (uint8_t *)realloc(bsslist,
				total_bss * sizeof(uint8_t));
		if (!bsslist)
			goto error;

		for (j = 0; j < radio->num_bss; j++) {
			bss = radio->bsslist + j;
			memcpy(&bsslist[c_index * 6], bss->bssid, 6);
			c_index++;
		}
	}

	/* AP Metrics TLV */
	ret = agent_gen_ap_metric_query(a, cmdu, total_bss, bsslist);
	if (ret)
		goto error;

	return cmdu;
error:
	cmdu_free(cmdu);

	return NULL;
}

static int prepare_ap_metrics_response(void *agent,
		struct cmdu_buff *rx_cmdu)
{
	trace("%s: --->\n", __func__);
	struct cmdu_buff *cmdu;
	struct agent *a = (struct agent *)agent;

	cmdu = agent_gen_ap_metrics_response(a, rx_cmdu);
	if (!cmdu)
		return -1;

	agent_send_cmdu(a, cmdu);
	cmdu_free(cmdu);

	return 0;
}

static int prepare_assoc_sta_metric_response(void *agent, char *ifname)
{
	trace("%s: --->\n", __func__);

	struct cmdu_buff *cmdu;
	struct agent *a = (struct agent *)agent;

	cmdu = agent_gen_assoc_sta_metric_response_per_intf(a, ifname);
	if (!cmdu)
		return -1;

	agent_send_cmdu(a, cmdu);
	cmdu_free(cmdu);

	return 0;
}

int handle_1905_ack(void *agent, struct cmdu_buff *cmdu)
{
	trace("agent: %s: --->\n", __func__);
	return 0;
}

int handle_ap_caps_query(void *agent, struct cmdu_buff *rx_cmdu)
{
	return 0;
//	trace("agent: %s: --->\n", __func__);
//	struct agent *a = (struct agent *) agent;
//	uint16_t tlv_index = 0;
//	uint32_t i;
//	struct cmdu_cstruct *cmdu;
//	struct tlv_ap_cap *p2;
//	struct tlv_ch_scan_cap *p5;
//	struct tlv_cac_cap *p6;
//	struct tlv_profile2_ap_cap *p7;
//	struct tlv_metric_collection_interval *p8;
//	int ret;
//
//	cmdu = (struct cmdu_cstruct *)calloc(1,
//			sizeof(struct cmdu_cstruct));
//	if (!cmdu) {
//		fprintf(stderr, "Out of memory!\n");
//		return -1;
//	}
//
//	cmdu->message_type = CMDU_AP_CAPABILITY_REPORT;
//	memcpy(cmdu->origin, rx_cmdu->origin, 6);
//	cmdu->message_id = rx_cmdu->message_id;
//	strcpy(cmdu->intf_name, rx_cmdu->intf_name);
//
//	cmdu->num_tlvs = 3 * a->num_radios + 1; /* (Radio basic, HT, VHT capability per radio) */
//
////#ifdef PROFILE2
//	cmdu->num_tlvs += 1 + 1 + 1 + 1; /* Channel scan, CAC, profile-2 AP capabilities and metric collection interval TLV  */
////#endif PROFILE2
//
//	cmdu->tlvs = (uint8_t **)calloc(cmdu->num_tlvs, sizeof(uint8_t *));
//	if (!cmdu->tlvs) {
//		map_free_cmdu(cmdu);
//		return -1;
//	}
//
//	/* AP basic Radio Capability TLV*/
//	for (i = 0; i < a->num_radios; i++) {
//		struct tlv_ap_radio_basic_cap *p;
//
//		p = agent_gen_ap_radio_basic_cap(a, cmdu, &a->radios[i]);
//		if (!p)
//			continue;
//		//cmdu->num_tlvs++;
//
//		cmdu->tlvs[tlv_index++] = (uint8_t *)p;
//	}
//
//	/* AP capability TLV */
//	p2 = agent_gen_ap_caps(a, cmdu);
//	if (!p2)
//		goto fail;
//
//	cmdu->tlvs[tlv_index++] = (uint8_t *)p2;
//
//	/* HT Capability */
//	for (i = 0; i < a->num_radios; i++) {
//		struct tlv_ap_ht_cap *p3;
//
//		p3 = agent_gen_ap_ht_caps(a, cmdu, i);
//		if (!p3)
//			continue;
//		//cmdu->num_tlvs++;
//
//
//		cmdu->tlvs[tlv_index++] = (uint8_t *)p3;
//	}
//
//	/* VHT Capability */
//	for (i = 0; i < a->num_radios; i++) {
//		struct tlv_ap_vht_cap *p4;
//
//		p4 = agent_gen_ap_vht_caps(a, cmdu, i);
//		if (!p4)
//			continue;
//
//		cmdu->tlvs[tlv_index++] = (uint8_t *)p4;
//	}
//
////#ifdef PROFILE2
//	/* Channel Scan Capability */
//	p5 = agent_gen_ch_scan_cap(a);
//	if (!p5)
//		goto fail;
//
//	cmdu->tlvs[tlv_index++] = (uint8_t *)p5;
//
//	/* CAC Capability */
//	p6 = agent_gen_cac_cap(a);
//	if (!p6)
//		goto fail;
//
//	cmdu->tlvs[tlv_index++] = (uint8_t *)p6;
//
//	/* Profile Capability */
//	p7 = agent_gen_profile2_ap_cap(a);
//	if (!p7)
//		goto fail;
//
//	cmdu->tlvs[tlv_index++] = (uint8_t *)p7;
//
//	/* Metric Collection Interval */
//	p8 = agent_gen_metric_collection_interval(a);
//	if (!p8)
//		goto fail;
//
//	cmdu->tlvs[tlv_index++] = (uint8_t *)p8;
////#endif PROFILE2
//
//	ret = agent_send_cmdu(a, cmdu);
//	map_free_cmdu(cmdu);
//
//	return ret;
//fail:
//	map_free_cmdu(cmdu);
//	return -1;
}

uint8_t rssi_to_rcpi(int rssi)
{
	if (!rssi)
		return 255;
	else if (rssi < -110)
		return 0;
	else if (rssi > 0)
		return 220;
	else
		return (rssi + 110) * 2;
}

static uint8_t calculate_radio_util(struct agent *a, char *ifname)
{
	struct wifi_radio_element *radio;

	radio = wifi_ifname_to_radio_element(a, ifname);
	if (!radio)
		return 0;

	return radio->total_utilization;
}

static uint8_t calculate_radio_rcpi(struct agent *a, char *ifname)
{
	int j, k;
	struct wifi_radio_element *radio;
	struct wifi_bss_element *bss;
	struct wifi_sta_element *sta;
	int8_t rssi = 0;
	uint8_t rcpi = 0;

	radio = wifi_ifname_to_radio_element(a, ifname);
	if (!radio)
		return 0;

	for (j = 0; j < radio->num_bss; j++) {
		bss = radio->bsslist + j;
		for (k = 0; k < bss->num_stations; k++) {
			sta = bss->stalist + k;
			rssi += sta->rssi;
		}
	}

	rcpi = rssi_to_rcpi(rssi);

	return rcpi;
}

static void agent_metric_report_timer_cb(struct uloop_timeout *t)
{
	struct agent_config *cfg =
		container_of(t, struct agent_config, metric_report_timer);
	struct agent *a = container_of(cfg, struct agent, cfg);
	struct cmdu_buff *cmdu;
	char *ifname = NULL;

	cmdu = prepare_ap_metrics_query((void *)a, ifname);
	if (!cmdu)
		goto refresh_interval;

	prepare_ap_metrics_response(a, cmdu);
	cmdu_free(cmdu);

refresh_interval:
	uloop_timeout_set(&cfg->metric_report_timer,
			cfg->pcfg->report_interval * 1000);
}

static void agent_util_threshold_timer_cb(struct uloop_timeout *t)
{
	struct netif_fh *p = container_of(t, struct netif_fh,
			util_threshold_timer);
	struct agent *a = p->agent;
	struct cmdu_buff *cmdu;
	uint8_t curr_util = 0;
	uint8_t prev_util;

	curr_util = calculate_radio_util(a, p->name);
	prev_util = p->prev_util;
	if (((prev_util > p->cfg->util_threshold) &&
				(curr_util > p->cfg->util_threshold)) ||
			((prev_util < p->cfg->util_threshold) &&
			 (curr_util < p->cfg->util_threshold)))
		goto refresh_interval;

	cmdu = prepare_ap_metrics_query((void *)a, p->name);
	if (!cmdu)
		goto refresh_interval;

	prepare_ap_metrics_response(a, cmdu);
	cmdu_free(cmdu);

refresh_interval:
	p->prev_util = curr_util;
	uloop_timeout_set(&p->util_threshold_timer, UTIL_THRESHOLD_TIMER);
}

static void agent_rcpi_thresold_timer_cb(struct uloop_timeout *t)
{
	struct netif_fh *p = container_of(t, struct netif_fh,
			rcpi_threshold_timer);
	struct agent *a = p->agent;
	uint8_t curr_rcpi = 0;
	uint8_t prev_rcpi;

	curr_rcpi = calculate_radio_rcpi(a, p->name);
	prev_rcpi = p->prev_rcpi;
	if (((prev_rcpi > p->cfg->rcpi_threshold) &&
				(curr_rcpi > p->cfg->rcpi_threshold)) ||
			((prev_rcpi < p->cfg->rcpi_threshold) &&
			 (curr_rcpi < p->cfg->rcpi_threshold)))
		goto refresh_interval;

	prepare_assoc_sta_metric_response(a, p->name);

refresh_interval:
	p->prev_rcpi = curr_rcpi;
	uloop_timeout_set(&p->rcpi_threshold_timer, RCPI_THRESHOLD_TIMER);
}

static int agent_process_policy_config(struct agent *a)
{
	trace("%s: --->\n", __func__);

	int i;
	struct agent_config *cfg = &a->cfg;
	struct policy_cfg *c = cfg->pcfg;

	/* timer cleanup */
	if (cfg->metric_report_timer.cb) {
		uloop_timeout_cancel(&cfg->metric_report_timer);
		cfg->metric_report_timer.cb = NULL;
	}


	if (c && (c->report_interval > 0)) {
		cfg->metric_report_timer.cb = agent_metric_report_timer_cb;
		uloop_timeout_set(&cfg->metric_report_timer,
				c->report_interval * 1000);
	}

	for (i = 0; i < a->num_radios; i++) {
		struct netif_fh *p;

		p = wifi_radio_to_ap(a, a->radios[i].name);
		if (!p)
			continue;

		/* timers cleanup fh specific */
		if (p->util_threshold_timer.cb) {
			uloop_timeout_cancel(&p->util_threshold_timer);
			p->util_threshold_timer.cb = NULL;
		}

		if (p->rcpi_threshold_timer.cb) {
			uloop_timeout_cancel(&p->rcpi_threshold_timer);
			p->rcpi_threshold_timer.cb = NULL;
		}

		if (p->cfg->util_threshold > 0) {
			p->util_threshold_timer.cb =
				agent_util_threshold_timer_cb;
			uloop_timeout_set(&p->util_threshold_timer,
					UTIL_THRESHOLD_TIMER);
		}

		if (p->cfg->rcpi_threshold > 0) {
			p->rcpi_threshold_timer.cb =
				agent_rcpi_thresold_timer_cb;
			uloop_timeout_set(&p->rcpi_threshold_timer,
					RCPI_THRESHOLD_TIMER);
		}
	}

	/* TODO:
	 * 17.2.37: report independent channel scan,
	 * will be useful while extending channel scan response
	 *
	 * 17.2.66: Backhaul configuration
	 * 17.2.49, 17.2.50: Will be used in traffic seperation
	 *
	 * 17.2.58: report unsuccesful association,
	 * Sta events should be checked & reported accordingly
	 */

	return 0;
}

int handle_map_policy_config(void *agent, struct cmdu_buff *cmdu)
{
	trace("%s: --->\n", __func__);

	int idx = 0;
	struct agent *a = (struct agent *)agent;
	struct uci_context *ctx;
	struct uci_package *pkg;
	struct tlv *tv[7][16] = {0};
	struct tlv_policy a_policy[] = {
		[0] = { .type = MAP_TLV_STEERING_POLICY, .present = TLV_PRESENT_ONE },
		[1] = { .type = MAP_TLV_METRIC_REPORTING_POLICY, .present = TLV_PRESENT_ONE },
		[2] = { .type = MAP_TLV_DEFAULT_8021Q_SETTINGS, .present = TLV_PRESENT_ONE },
		[3] = { .type = MAP_TLV_TRAFFIC_SEPARATION_POLICY, .present = TLV_PRESENT_ONE },
		[4] = { .type = MAP_TLV_CHANNEL_SCAN_REPORTING_POLICY, .present = TLV_PRESENT_ONE },
		[5] = { .type = MAP_TLV_UNSUCCESS_ASSOCIATION_POLICY, .present = TLV_PRESENT_ONE },
		[6] = { .type = MAP_TLV_BACKHAUL_BSS_CONFIG, .present = TLV_PRESENT_MORE },
	};

	cmdu_parse_tlvs(cmdu, tv, a_policy, 7);

	/* send the 1905 ack message to controller */
	// handle_1905_ack(a, cmdu);

	ctx = uci_alloc_context();
	if (!ctx)
		return -1;

	if (uci_load(ctx, "mapagent", &pkg)) {
		uci_free_context(ctx);
		return -1;
	}

	if (tv[0][0]) {
		struct tlv_steering_policy *p =
			(struct tlv_steering_policy *)tv[0][0]->data;

		agent_fill_steering_policy(a, p, ctx, pkg);
	}

	if (tv[1][0]) {
		struct tlv_metric_report_policy *p =
			(struct tlv_metric_report_policy *)tv[1][0]->data;

		agent_fill_metric_report_policy(a, p, ctx, pkg);
	}

	if (tv[2][0]) {
		struct tlv_default_8021q_settings *p =
			(struct tlv_default_8021q_settings *)tv[2][0]->data;

		agent_fill_8021q_setting(a, p, ctx, pkg);
	}

	if (tv[3][0]) {
		struct tlv_traffic_sep_policy *p =
			(struct tlv_traffic_sep_policy *)tv[3][0]->data;

		agent_fill_traffic_sep_policy(a, p, ctx, pkg);
	}

	if (tv[4][0]) {
		struct tlv_channel_scan_report_policy *p =
			(struct tlv_channel_scan_report_policy *)tv[4][0]->data;

		agent_fill_ch_scan_rep_policy(a, p, ctx, pkg);
	}

	if (tv[5][0]) {
		struct tlv_unsuccess_assoc_policy *p =
			(struct tlv_unsuccess_assoc_policy *)tv[5][0]->data;

		agent_fill_unsuccess_assoc_policy(a, p, ctx, pkg);
	}

	idx = 0;
	while (tv[6][idx]) {
		uint8_t generic_id[6] = {0xff, 0x0ff, 0xff, 0xff, 0xff, 0xff};
		struct tlv_bbss_config *p =
			(struct tlv_bbss_config *)tv[6][idx++]->data;

		if (!memcmp(p->bssid, generic_id, 6)) {
			agent_fill_backhaul_bss_config_all(a, p, ctx, pkg);
		} else
			agent_fill_backhaul_bss_config(a, p, ctx, pkg);
	}

	/* update agent config file */
	uci_commit(ctx, &pkg, false);
	uci_unload(ctx, pkg);
	uci_free_context(ctx);

	/* Reload agent config */
	agent_config_reload(&a->cfg);

	agent_process_policy_config(a);

	return 0;
}

int handle_channel_pref_query(void *agent, struct cmdu_buff *rx_cmdu)
{
	trace("%s: --->\n", __func__);
	return 0;
//	struct agent *a = (struct agent *) agent;
//	uint16_t tlv_index = 0;
//	uint32_t j;
//	struct cmdu_cstruct *cmdu_data;
//	int ret = 0;
//
//	cmdu_data = (struct cmdu_cstruct *)calloc(1,
//			sizeof(struct cmdu_cstruct));
//	if (!cmdu_data) {
//		fprintf(stderr, "Out of memory!\n");
//		return -1;
//	}
//
//	cmdu_data->message_type = CMDU_CHANNEL_PREFERENCE_REPORT;
//	memcpy(cmdu_data->origin, rx_cmdu->origin, 6);
//	cmdu_data->message_id = rx_cmdu->message_id;
//	strcpy(cmdu_data->intf_name, rx_cmdu->intf_name);
//
//	cmdu_data->num_tlvs = 2 * a->num_radios + 1 + 1; /* (Preference TLV + Restriction TLV)+(CAC status + CAC_report) */
//	cmdu_data->tlvs = (uint8_t **)calloc(cmdu_data->num_tlvs,
//			sizeof(uint8_t *));
//	if (!cmdu_data->tlvs) {
//		map_free_cmdu(cmdu_data);
//		return -1;
//	}
//
//	/* Channel Preference TLV 17.2.13 */
//	for (j = 0; j < a->num_radios; j++) {
//		struct tlv_channel_pref *p =
//			(struct tlv_channel_pref *)calloc(1,
//				sizeof(struct tlv_channel_pref));
//		if (p) {
//			p->tlv_type = MAP_TLV_CHANNEL_PREFERENCE;
//			agent_gen_radio_channel_preference(a, p, j);
//			cmdu_data->tlvs[tlv_index++] = (uint8_t *)p;
//		}
//	}
//
//	/* Radio Operation Restriction TLV 17.2.14*/
//	for (j = 0; j < a->num_radios; j++) {
//		struct tlv_radio_oper_restrict *p1 =
//			(struct tlv_radio_oper_restrict *)calloc(1,
//				sizeof(struct tlv_radio_oper_restrict));
//		if (p1) {
//			p1->tlv_type = MAP_TLV_RADIO_OPERATION_RESTRICTION;
//			agent_gen_radio_restrict_channel(a, p1, j);
//			cmdu_data->tlvs[tlv_index++] = (uint8_t *)p1;
//		}
//	}
//
//
////#ifdef profile2
//	/*TODO CAC Completion Report TLV (section 17.2.44). [Profile-2]*/
//	struct tlv_cac_comp_report *p2 =
//		(struct tlv_cac_comp_report *)calloc(1,
//			sizeof(struct tlv_cac_comp_report));
//	if (p2) {
//		p2->tlv_type = MAP_TLV_CAC_COMPLETION_REPORT;
//		agent_gen_cac_comp_report(a, p2);
//		cmdu_data->tlvs[tlv_index++] = (uint8_t *)p2;
//	}
//
//	/*TODO CAC Status Report TLV (section 17.2.45). [Profile-2]*/
//	struct tlv_cac_status_report *p3 =
//		(struct tlv_cac_status_report *)calloc(1,
//			sizeof(struct tlv_cac_status_report));
//	if (p3) {
//		p3->tlv_type = MAP_TLV_CAC_STATUS_REPORT;
//		p3->nbr_available_ch = 0;	//TODO dummy value
//		p3->ch_data = NULL;		//TODO dummy value
//		p3->nbr_pairs_duration = 0;	//TODO dummy value
//		p3->duration_pair_data = NULL;	//TODO dummy value
//		p3->nbr_pairs_coundown = 0;	//TODO dummy value
//		p3->count_pair_data = NULL;	//TODO dummy value
//		cmdu_data->tlvs[tlv_index++] = (uint8_t *)p3;
//	}
////#endif
//	ret = agent_send_cmdu(a, cmdu_data);
//	map_free_cmdu(cmdu_data);
//
//	return ret;
}

int send_channel_sel_response(void *agent, struct cmdu_buff *rx_cmdu,
		struct channel_response *channel_resp,
		uint32_t channel_response_nr)
{
	trace("agent: %s: --->\n", __func__);
	return 0;
//	struct agent *a = (struct agent *) agent;
//	uint16_t tlv_index = 0;
//	uint32_t j, ret = 0;
//	struct cmdu_cstruct *cmdu_data;
//
//	cmdu_data = (struct cmdu_cstruct *)calloc(1,
//		sizeof(struct cmdu_cstruct));
//
//	if (!cmdu_data) {
//		fprintf(stderr, "Out of memory!\n");
//		return -1;
//	}
//
//	cmdu_data->message_type = CMDU_CHANNEL_SELECTION_RESPONSE;
//	memcpy(cmdu_data->origin, rx_cmdu->origin, 6);
//	cmdu_data->message_id = rx_cmdu->message_id;
//	strcpy(cmdu_data->intf_name, rx_cmdu->intf_name);
//
//	cmdu_data->num_tlvs = 1 * channel_response_nr; /* (channel selection response) */
//	cmdu_data->tlvs = (uint8_t **)calloc(cmdu_data->num_tlvs,
//				sizeof(uint8_t *));
//
//	if (!cmdu_data->tlvs) {
//		map_free_cmdu(cmdu_data);
//		return -1;
//	}
//
//	/* Operating Channel Response TLV 17.2.16 */
//	for (j = 0; j < channel_response_nr; j++) {
//		struct tlv_ch_selection_resp *p = NULL;
//		/* Here we need to check that the radio
//		 *response is for the radio for which we get request
//		 */
//		p = agent_gen_operate_channel_response(a, rx_cmdu,
//			channel_resp[j].radio_id, channel_resp[j].response);
//		if (!p)
//			continue;
//		cmdu_data->tlvs[tlv_index++] = (uint8_t *)p;
//	}
//	ret = agent_send_cmdu(a, cmdu_data);
//	map_free_cmdu(cmdu_data);
//
//	/* TODO send a report message for each radio. This will be
//	 * sent not here but on receiving of the event when the
//	 * actually radio channel poreference have been changed
//	 */
//	send_oper_channel_report(agent, rx_cmdu);
//	return ret;
}

int agent_fill_radio_max_preference(void *agent,
		struct channel_response *channel_resp,
		uint32_t *channel_response_nr)
{
	trace("agent: %s: --->\n", __func__);
	struct agent *a = (struct agent *) agent;
	uint32_t j = 0, k = 0, l = 0;
	struct wifi_radio_element *radio = NULL;

	*channel_response_nr = a->num_radios;

	for (j = 0; j < a->num_radios; j++) {
		radio = a->radios + j;
		memcpy(channel_resp[j].radio_id, radio->macaddr, 6);

		for (k = 0; k < radio->num_supp_opclass; k++) {
			for (l = 0; l < radio->supp_opclass[k].
				num_supported_channels; l++)
				radio->supp_opclass[k].supp_chanlist[l].pref =
				0xff;
		}
		channel_resp[j].response = 0x00;
	}
	return 0;
}

int agent_process_channel_pref_tlv(void *agent, uint8_t *p,
		struct channel_response *channel_resp,
		uint32_t *channel_resp_nr)
{
	trace("agent: %s: --->\n", __func__);
	return 0;
//	struct agent *a = (struct agent *) agent;
//	int ret = 0;
//	uint32_t  match = 0, found = 0;
//	int j, l;
//	struct wifi_radio_element *radio;
//
//	trace("\tradio_id: " MACFMT "\n", MAC2STR(p->radio_id));
//	for (l = 0; l < a->num_radios; l++) {
//		radio = a->radios + l;
//		match = memcmp(radio->macaddr, p->radio_id, 6);
//		if (match == 0) {
//			found = 1;
//			memcpy(channel_resp[*channel_resp_nr].radio_id,
//					radio->macaddr, 6);
//			channel_resp[*channel_resp_nr].response = 0x00;
//			break;
//		}
//	}
//	if (found == 0) {
//		memcpy(channel_resp[*channel_resp_nr].radio_id,
//				p->radio_id, 6);
//		/* Here response code is a Reserved code
//		 * to decline the request
//		 */
//		channel_resp[*channel_resp_nr].response = 0x04;
//		*channel_resp_nr = *channel_resp_nr + 1;
//		return ret;
//	}
//	trace("ch_preference_op_class_nr: %d\n", p->ch_preference_op_class_nr);
//
//	for (j = 0; j < p->ch_preference_op_class_nr; j++) {
//		/* Here we need to search the operating class in the radio */
//		for (l = 0; l < radio->num_supp_opclass; l++) {
//			if (radio->supp_opclass[l].id ==  p->op_class[j].op_class) {
//				int k;
//
//				/* Here we reset all the channels preferences
//				 * in the operating class as 15 highest
//				 * preference
//				 */
//				trace("op_class : %d channel_nr %d\n",
//						p->op_class[j].op_class,
//						p->op_class[j].channel_nr);
//
//				for (k = 0; k <
//					radio->supp_opclass[l].num_supported_channels;
//						k++)
//					radio->supp_opclass[l].
//						supp_chanlist[k].pref = 0xff;
//
//				for (k = 0; k < p->op_class[j].channel_nr; k++) {
//					int m;
//
//					for (m = 0; m <
//						radio->supp_opclass[l].
//						num_supported_channels ; m++) {
//						trace("channel  %d\n",
//								p->op_class[j].channel_list[k]);
//						if (p->op_class[j].channel_list[k] ==
//							radio->supp_opclass[l].
//							supp_chanlist[m].channel) {
//							radio->supp_opclass[l].
//								supp_chanlist[m].pref =
//								p->op_class[j].preference;
//
//							trace("channel pref is %d\n",
//									p->op_class[j].preference);
//						}
//					}
//				}
//				break;
//			}
//		}
//	}
//	*channel_resp_nr = *channel_resp_nr + 1;
//	return ret;
}

int handle_channel_sel_request(void *agent, struct cmdu_buff *cmdu)
{
	trace("agent: %s: --->\n", __func__);
	return 0;
//	struct agent *a = (struct agent *) agent;
//	int ret = 0;
//	struct channel_response channel_resp[MAX_RADIO];
//	uint32_t channel_resp_nr = 0, match = 0;
//	int i;
//	uint8_t *tlv = NULL;
//	struct wifi_radio_element *radio;
//	uint32_t pref_tlv_present = 0;
//
//	/* Here we first need to update the channel preference values
//	 * from the channel selection request
//	 * then send the CMDU for channel selection response
//	 */
//	if (cmdu->num_tlvs != 0) {
//		for (i = 0; i < cmdu->num_tlvs; i++) {
//			tlv = (uint8_t *) cmdu->tlvs[i];
//			switch (*tlv) {
//			case MAP_TLV_CHANNEL_PREFERENCE:
//				{
//					struct tlv_channel_pref  *p =
//						(struct tlv_channel_pref *)tlv;
//					pref_tlv_present = 1;
//
//					ret = agent_process_channel_pref_tlv
//						(agent, p, channel_resp,
//						&channel_resp_nr);
//				}
//			case MAP_TLV_TRANSMIT_POWER_LIMIT:
//				{
//					struct tlv_tx_power_limit  *p =
//						(struct tlv_tx_power_limit *)tlv;
//					int l;
//
//					trace("tlv radio_id: " MACFMT "\n",
//						MAC2STR(p->radio_id));
//					for (l = 0; l < a->num_radios; l++) {
//						radio = a->radios + l;
//						match = memcmp(radio->macaddr, p->radio_id, 6);
//						if (match == 0) {
//							/* Here we set the
//							 * transmit_power_limit
//							 * of the radio
//							 */
//							radio->transmit_power_limit =
//								p->tx_power_limit;
//							trace("transmit power %d\n",
//								p->tx_power_limit);
//							break;
//						}
//					}
//				}
//			default:
//				break;
//			}
//		}
//	}
//
//	if (cmdu->num_tlvs == 0 || pref_tlv_present == 0) {
//		/* Here the condition is that the
//		 * channel selection request have no tlvs or only transmit power tlv
//		 * so we need to set all the prefernce in all radios to max 15
//		 */
//		agent_fill_radio_max_preference(agent,
//			channel_resp, &channel_resp_nr);
//	}
//
//	ret = send_channel_sel_response(agent, cmdu,
//		channel_resp, channel_resp_nr);
//
//	return ret;
}

int handle_sta_caps_query(void *agent, struct cmdu_buff *rx_cmdu)
{
	return 0;
//	struct agent *a = (struct agent *) agent;
//	struct cmdu_cstruct *cmdu;
//	struct tlv_client_info *p = NULL, *query;
//	struct tlv_client_cap_report *p1 = NULL;
//	struct tlv_error_code *p2 = NULL;
//	struct netif_fh *fh;
//	uint16_t tlv_index = 0, len;
//	// frame ctrl + duration/id + addr1 + addr2 + addr3 + sequence control
//	uint16_t offset = 2 + 2 + 6 + 6 + 6 + 2;
//	int rv = -1;
//	struct sta *s;
//	bool found = false;
//	uint8_t *body;
//
//	if (rx_cmdu->num_tlvs == 0)
//		return -1;
//
//	query = (struct tlv_client_info *) rx_cmdu->tlvs[0];
//	if (query->tlv_type != MAP_TLV_CLIENT_INFO)
//		return -1;
//
//	cmdu = (struct cmdu_cstruct *)calloc(1, sizeof(struct cmdu_cstruct));
//	if (!cmdu) {
//		dbg("Out of memory!\n");
//		return -1;
//	}
//
//	cmdu->message_type = CMDU_CLIENT_CAPABILITY_REPORT;
//	cmdu->message_id = rx_cmdu->message_id;
//	cmdu->num_tlvs = 3;
//
//	memcpy(cmdu->origin, rx_cmdu->origin, 6);
//	strcpy(cmdu->intf_name, rx_cmdu->intf_name);
//	p = (struct tlv_client_info *)calloc(1, sizeof(struct tlv_client_info));
//	if (!p)
//		goto fail_cmdu;
//
//	p->tlv_type = MAP_TLV_CLIENT_INFO;
//	memcpy(p->bssid, query->bssid, 6);
//	memcpy(p->client_addr, query->client_addr, 6);
//	p1 = (struct tlv_client_cap_report *) calloc(1,
//			sizeof(struct tlv_client_cap_report));
//	if (!p1)
//		goto fail_cmdu;
//
//	p1->result_code = 0x01;
//	p1->tlv_type = MAP_TLV_CLIENT_CAPABILITY_REPORT;
//
//	p2 = (struct tlv_error_code *) calloc(1, sizeof(struct tlv_error_code));
//	if (!p2)
//		goto fail_cmdu;
//
//	p2->reason_code = 0x03;
//	p2->tlv_type = MAP_TLV_ERROR_CODE;
//	memcpy(p2->addr, query->client_addr, 6);
//
//	fh = get_netif_by_bssid(a, query->bssid);
//	if (!fh) {
//		dbg("BSS not found!\n");
//		goto send_cmdu;
//	}
//
//	list_for_each_entry(s, &fh->stalist, list)
//		if (!memcmp(s->macaddr, query->client_addr, 6)) {
//			found = true;
//			break;
//		}
//	if (!found || !s) {
//		p2->reason_code = 0x02;
//		dbg("Missing client!\n");
//		goto send_cmdu;
//	}
//
//	if (!s->assoc_frame) {
//		dbg("Missing assoc frame!\n");
//		goto send_cmdu;
//	}
//
//	/* if bit is set, HT Control section is included and
//	 * should be skipped
//	 */
//	if (!(s->assoc_frame->frame[0] & 0x80))
//		offset += 4;
//
//	body = s->assoc_frame->frame + offset;
//	/* subtract 4 from remaining len to not include FCS section */
//	len = s->assoc_frame->len - offset - 4;
//
//	cmdu->num_tlvs--;
//	p1->result_code = 0x00;
//	p1->frame_body = calloc(len, sizeof(uint8_t));
//	if (!p1->frame_body)
//		goto fail_cmdu;
//
//	/* first byte annotates length of frame */
//	*(p1->frame_body) = (1 + len);
//
//	memcpy(p1->frame_body + 1, body, len);
//	p2->reason_code = 0x00;
//
//send_cmdu:
//	cmdu->tlvs = (uint8_t **)calloc(cmdu->num_tlvs, sizeof(uint8_t *));
//	if (!cmdu->tlvs)
//		goto fail_cmdu;
//
//	cmdu->tlvs[tlv_index++] = (uint8_t *)p;
//	cmdu->tlvs[tlv_index++] = (uint8_t *)p1;
//	if (p2->reason_code)
//		cmdu->tlvs[tlv_index++] = (uint8_t *)p2;
//
//	rv = agent_send_cmdu(a, cmdu);
//
//fail_cmdu:
//	map_free_cmdu(cmdu);
//	return rv;
}

int handle_ap_metrics_query(void *agent, struct cmdu_buff *rx_cmdu)
{
	trace("%s: --->\n", __func__);
	prepare_ap_metrics_response(agent, rx_cmdu);
	return 0;
}

int handle_sta_link_metrics_query(void *agent, struct cmdu_buff *rx_cmdu)
{
	trace("%s: --->\n", __func__);
	uint16_t ret;
	struct cmdu_buff *cmdu;
	struct agent *a = (struct agent *)agent;

	cmdu = agent_gen_assoc_sta_metric_response(a, rx_cmdu);
	if (!cmdu)
		return -1;

	ret = agent_send_cmdu(a, cmdu);
	cmdu_free(cmdu);

	return 0;
}

int handle_unassoc_sta_link_metrics_query(void *agent,
		struct cmdu_buff *cmdu)
{
	trace("%s: --->\n", __func__);
	return 0;
}

int handle_unassoc_sta_link_metrics_response(void *agent,
		struct cmdu_buff *cmdu)
{
	trace("%s: --->\n", __func__);
	return 0;
}

int handle_beacon_metrics_response(void *agent, struct cmdu_buff *cmdu)
{
	trace("%s: --->\n", __func__);
	return 0;
}

int handle_combined_infra_metrics(void *agent, struct cmdu_buff *cmdu)
{
	trace("%s: --->\n", __func__);
	return 0;
}

/* Add the rcpi based check according to section
 * 11.3
 */
bool agent_rcpi_steer(void)
{
	/**
	 * TODO: Implement proper logic to trigger steer
	 */
	trace("agent: %s: --->\n", __func__);
	return false;
}

int validate_sta_bssid_assoc(struct netif_fh *fh, uint8_t *p,
	struct sta_error_response  *sta_resp, uint32_t *cnt,
	struct agent *a)
{
	return 0;
//	int l = 0;
//	struct sta *s;
//	uint32_t count = 0;
//	uint32_t res = 0, found = 0;
//
//	for (l = 0; l < p->sta_list_cnt; l++) {
//		list_for_each_entry(s, &fh->stalist, list) {
//			trace("stalist :" MACFMT "\n",
//				MAC2STR(s->macaddr));
//			res = memcmp(s->macaddr, p->steering_req_macs[l].addr, 6);
//			if (res == 0) {
//				found = 1;
//				/**
//				 * Here as the sta is present check that in this case
//				 * for steering opportunity put that in the array
//				 */
//				if (p->request_mode == 0x00) {
//					memcpy(a->sta_steer_list[a->sta_steerlist_count].sta_mac,
//						p->steering_req_macs[l].addr, 6);
//					a->sta_steerlist_count = a->sta_steerlist_count + 1;
//				}
//				break;
//			}
//		}
//		if (found == 0 || !s) {
//			dbg("Missing STA client!\n");
//			memcpy(sta_resp[count].sta_mac, p->steering_req_macs[l].addr, 6);
//			sta_resp[count].response = 0x02;
//			count++;
//		}
//	}
//	*cnt += count;
//	return 0;
}

static int agent_sent_request_beacon_metrics(struct agent *a,
	struct netif_fh *fh, uint8_t *sta_addr, uint8_t opclass,
	uint8_t channel, uint8_t *bssid, uint8_t reporting_detail,
	uint8_t ssid_len, char *ssid, uint8_t num_report,
	uint8_t *report, uint8_t num_element, uint8_t *element)
{
	char client_macstr[18] = { 0 };
	char bssid_macstr[18] = { 0 };
	struct blob_buf bb = { 0 };
	char objname[32] = {0};
	char ssid_str[33] = {0};
	uint32_t id;
	uint8_t *pos;
	int i, j, ret = 0;

	trace("agent: %s: --->\n", __func__);

	if (!sta_addr)
		return -1;

	blob_buf_init(&bb, 0);

	snprintf(objname, 31, "wifi.ap.%s", fh->name);
	if (ubus_lookup_id(a->ubus_ctx, objname, &id)) {
		trace("[%s:%d] id not present\n", __func__, __LINE__);
		goto out;
	}

	if (!sta_addr)
		goto out;

	hwaddr_ntoa(sta_addr, client_macstr);
	blobmsg_add_string(&bb, "client", client_macstr);

	if (opclass)
		blobmsg_add_u32(&bb, "opclass", opclass);

	if (channel)
		blobmsg_add_u32(&bb, "channel", channel);

	if (bssid) {
		hwaddr_ntoa(bssid, bssid_macstr);
		blobmsg_add_string(&bb, "bssid", bssid_macstr);
	}

	if (reporting_detail)
		blobmsg_add_u32(&bb, "reporting_detail", reporting_detail);

	if (ssid_len && ssid) {
		if (ssid_len > 32) {
			trace("[%s:%d] ssid too long\n", __func__, __LINE__);
			goto out;
		}
		snprintf(ssid_str, 33, "%s", ssid);
		blobmsg_add_string(&bb, "ssid", ssid_str);
	}

	/* If the value of the Number of AP Channel Reports field (h)
	 * in the query is greater than zero and the value of the
	 * Channel Number field in the query is 255, then h AP Channel
	 * Report subelements shall be included in the 802.11 Beacon
	 * request, each containing the specified Operating Class and
	 * Channel List.
	 */
	if (num_report && channel == 255) {
		void *a, *t, *b;

		dbg("|%s:%d| adding AP Channel Reports\n",
				__func__, __LINE__);

		a = blobmsg_open_array(&bb, "channel_report");
		pos = report;
		for (i = 0; i < num_report; i++) {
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
		blobmsg_close_array(&bb, a);
	}

	if (num_element) {
		void *c;

		dbg("|%s:%d| adding Element IDs\n",
				__func__, __LINE__);

		c = blobmsg_open_array(&bb, "request_element");
		pos = element;
		for (i = 0; i < num_element; i++) {
			blobmsg_add_u32(&bb, NULL, *pos);
			pos += 1;
		}
		blobmsg_close_array(&bb, c);
	}

	dbg("|%s:%d| ubus call request_neighbor on %s\n",
		__func__, __LINE__, fh->name);

	ret = ubus_invoke(a->ubus_ctx, id, "request_neighbor", bb.head,
		NULL, NULL, UBUS_TIMEOUT);

	if (ret) {
		trace("[%s:%d] ubus call failed for %s send, ret = %d\n",
			__func__, __LINE__, objname, ret);
		goto out;
	}

out:
	blob_buf_free(&bb);
	return ret;
}

int agent_send_request_transition(void *agent, uint8_t *client_sta,
	struct netif_fh *fh, uint8_t *bssid, uint32_t timeout)
{
	struct agent *a = (struct agent *) agent;
	char client_macstr[18] = { 0 };
	char bssid_str[18] = { 0 };
	struct blob_buf bb = { 0 };
	int ret = 0;
	void *tbl;

	trace("agent: %s: --->\n", __func__);
	if (!client_sta || !bssid)
		return -1;

	blob_buf_init(&bb, 0);

	hwaddr_ntoa(client_sta, client_macstr);
	blobmsg_add_string(&bb, "client", client_macstr);

	hwaddr_ntoa(bssid, bssid_str);
	tbl = blobmsg_open_array(&bb, "bssid");
	blobmsg_add_string(&bb, NULL, bssid_str);
	blobmsg_close_table(&bb, tbl);

	if (timeout) {
		//fill the timeout
	}

	ret = ubus_invoke(a->ubus_ctx, fh->wifi, "request_transition", bb.head,
		NULL, NULL, UBUS_TIMEOUT);
	if (ret) {
		trace("[%s:%d] ubus call failed for |wifi.ap. send|",
			__func__, __LINE__);
		goto out;
	}

out:
	blob_buf_free(&bb);
	return ret;
}

//TODO search BSSID incase of wildcard or in case need to get the
//implementation specific policy section 11.4
int agent_search_bssid_for_sta(struct agent *a, uint8_t *sta, uint8_t *bssid,
		uint8_t *src_bssid)
{

	struct netif_fh *p;
	int ret = 0;

	trace("agent: %s: --->\n", __func__);
	list_for_each_entry(p, &a->fhlist, list) {
		trace("bssid = " MACFMT " pbssid = " MACFMT "\n",
			MAC2STR(bssid), MAC2STR(p->bssid));
		ret = memcmp(src_bssid, p->bssid, 6);
		if (ret != 0) {
			memcpy(bssid, p->bssid, 6);
			return 0;
		}
	}
	memcpy(bssid, src_bssid, 6);
	return 0;
}

int send_1905_acknowledge(void *agent,
	struct cmdu_buff *rx_cmdu,
	struct sta_error_response *sta_resp, uint32_t sta_count)
{
	struct cmdu_buff *response;
	struct agent *a = (struct agent *) agent;
	trace("agent: %s: --->\n", __func__);

	response = agent_gen_cmdu_1905_ack(a, rx_cmdu, sta_resp, sta_count);
	if (!response)
		return -1;

	agent_send_cmdu(agent, response);
	cmdu_free(response);

	return 0;
}

int agent_send_restrict_sta(void *agent, uint32_t count_sta,
			    uint8_t client_sta[][6], struct netif_fh *fh,
			    uint8_t enable)
{
	struct agent *a = (struct agent *) agent;
	char client_macstr[18] = { 0 };
	//char bssid_str[18] = { 0 };
	struct blob_buf bb = { 0 };
	int ret = 0, i = 0;
	void *tbl;


	trace("agent: %s: --->\n", __func__);
	if (!client_sta)
		return -1;

	blob_buf_init(&bb, 0);

	tbl = blobmsg_open_array(&bb, "client");
	for (i = 0; i < count_sta; i++) {
		hwaddr_ntoa(client_sta[i], client_macstr);
		trace("agent: stalist :" MACFMT "\n",
			MAC2STR(client_sta[i]));
		blobmsg_add_string(&bb, NULL, client_macstr);
	}
	blobmsg_close_table(&bb, tbl);
	blobmsg_add_u32(&bb, "enable", enable);
	trace("Enable value is %d\n", enable);
	ret = ubus_invoke(a->ubus_ctx, fh->wifi, "assoc_control", bb.head,
		NULL, NULL, UBUS_TIMEOUT);
	if (ret) {
		trace("[%s:%d] ubus call failed for assoc_control",
			__func__, __LINE__);
	}

	blob_buf_free(&bb);
	return ret;
}

static void wifi_restrict_sta_timeout(struct uloop_timeout *t)
{
	struct netif_fh *fh;
	struct restrict_sta_entry *s =
		container_of(t, struct restrict_sta_entry, restrict_timer);

	trace("agent: %s: --->\n", __func__);
	fh = s->vif;
	if (!fh) {
		trace("[%s:%d] Error BSSID not present", __func__, __LINE__);
		return;
	}

	agent_send_restrict_sta(fh->agent, 1, s->sta, fh, 1);
	list_del(&s->list);
	free(s);
}

int agent_check_start_validity_tmr(uint16_t validity_period,
		uint32_t sta_count, uint8_t stalist[][6],
		struct netif_fh *fh)
{
	uint32_t i = 0;
	struct restrict_sta_entry *s, *tmp;
	struct restrict_sta_entry *ss;

	trace("agent: %s: --->\n", __func__);
	if (stalist == NULL)
		return -1;

	for (i = 0; i < sta_count; i++) {
		// check if the sta is already running a timer
		// delete the timer
		list_for_each_entry_safe(s, tmp, &fh->restrict_stalist, list) {
			if (!memcmp(s->sta, stalist[i], 6)) {
				uloop_timeout_cancel(&s->restrict_timer);
				list_del(&s->list);
				free(s);
			}
		}

		// If the timer is not already running
		ss = calloc(1, sizeof(struct restrict_sta_entry));
		if (ss) {
			memcpy(ss->sta, stalist[i], 6);
			//memcpy(ss->bssid, fh->bssid, 6);
			ss->vif = fh;
			ss->restrict_timer.cb = wifi_restrict_sta_timeout;
			uloop_timeout_set(&ss->restrict_timer,
			validity_period * 1000);
			list_add_tail(&ss->list, &fh->restrict_stalist);
		}
	}
	return 0;
}

int agent_check_stop_validity_tmr(uint32_t sta_count, uint8_t stalist[][6],
		struct netif_fh *fh)
{
	uint32_t i = 0;
	struct restrict_sta_entry *s = NULL, *tmp = NULL;

	trace("agent: %s: --->\n", __func__);
	if (stalist == NULL)
		return -1;

	for (i = 0; i < sta_count; i++) {
		// check if the sta is already running a timer
		// delete the timer
		list_for_each_entry_safe(s, tmp, &fh->restrict_stalist, list) {
			if (s != NULL) {
				if (!memcmp(s->sta, stalist[i], 6)) {
					uloop_timeout_cancel(&s->restrict_timer);
					list_del(&s->list);
					free(s);
				}
			}
		}
	}
	return 0;
}

int agent_process_assoc_cntl_tlv(void *agent,
				 struct tlv_client_assoc_ctrl_request *p,
				 struct cmdu_buff *cmdu)
{
	return 0;
	trace("agent: %s: --->\n", __func__);
//	struct agent *a = (struct agent *) agent;
//	int ret = 0, result = 0;
//	uint32_t  match = 0, found = 0;
//	int i, j, k, l, m;
//	struct netif_fh *fh;
//	struct sta *s;
//	struct sta_error_response  sta_resp[MAX_STA];
//	uint32_t count = 0;
//	uint32_t res = 0, present = 0;
//	uint8_t sta_list[30][6];
//
//	for (m = 0; m < p->sta_list_cnt; m++)
//		memcpy(sta_list[m], p->client_assoc_ctrl_req_stas[m].addr, 6);
//
//	fh = get_netif_by_bssid(a, p->bssid);
//	if (!fh) {
//		trace("[%s:%d] Error BSSID not present", __func__, __LINE__);
//		return -1;
//	}
//
//	/*Here we first validate that the STA has been sent for
//	 * blocking */
//	if (p->assoc_control == 0x00) {
//
//		/*Check if the validity timer value is not zero*/
//		if (p->validity_period == 0) {
//			trace("[%s:%d] Error validity period is invalid\n", __func__, __LINE__);
//			return -1;
//		}
//
//		/* Here we validate if the sta is associated with the bssid
//		 * then we need to send an error TLV as the STA should not
//		 * be associated with the bssid for which the blocking mode is
//		 * set */
//
//		for (l = 0; l < p->sta_list_cnt; l++) {
//			list_for_each_entry(s, &fh->stalist, list) {
//				trace("stalist :" MACFMT "\n",
//					MAC2STR(s->macaddr));
//				res = memcmp(s->macaddr, p->client_assoc_ctrl_req_stas[l].addr, 6);
//				if (res == 0) {
//					found = 1;
//					break;
//				}
//			}
//			if (found == 1) {
//				dbg("STA client already associated with the bssid!\n");
//				memcpy(sta_resp[count].sta_mac, p->client_assoc_ctrl_req_stas[l].addr, 6);
//				sta_resp[count].response = 0x01;
//				count++;
//			}
//		}
//		/*Here we need the logic to block the STA*/
//		ret = agent_send_restrict_sta(agent, p->sta_list_cnt,
//			sta_list, fh, p->assoc_control);
//		if (ret != 0) {
//			trace("[%s:%d] Error in agent_send_restrict_sta\n", __func__, __LINE__);
//			return -1;
//		}
//		/* Here we need to start the timer for which the sta is blocked as
//		 * per the validity period  also need to check if the sta is all
//		 * in the blocking list */
//		ret = agent_check_start_validity_tmr(p->validity_period, p->sta_list_cnt, sta_list, fh);
//		if (ret != 0) {
//			trace("[%s:%d] Error in start validity tmr\n", __func__, __LINE__);
//			return -1;
//		}
//	} else if (p->assoc_control == 0x01) {
//
//		/*Here we will ignore the validity timer value in the request
//		 * as the validity timer value is ignored in the unblock case */
//		/*Here we need to check if the validity timer is already running
//		 * in that case we need to stop the validity timer */
//		ret = agent_check_stop_validity_tmr(p->sta_list_cnt, sta_list, fh);
//		if (ret != 0) {
//			trace("[%s:%d] Error in stop validity tmr\n", __func__, __LINE__);
//			return -1;
//		}
//		/*Here we need the logic to unblock the STA */
//		ret = agent_send_restrict_sta(agent, p->sta_list_cnt,
//			sta_list, fh, p->assoc_control);
//		if (ret != 0) {
//			trace("[%s:%d] Error in agent_send_restrict_sta\n", __func__, __LINE__);
//			return -1;
//		}
//	} else {
//		trace("[%s:%d] Reserved mode is called", __func__, __LINE__);
//	}
//
//send_ack:
//	send_1905_acknowledge(agent, cmdu, sta_resp, count);
//	return ret;
}

int agent_process_steer_request_tlv(void *agent, uint8_t *p,
		struct cmdu_buff *cmdu)
{
	trace("agent: %s: --->\n", __func__);
	return 0;
//	struct agent *a = (struct agent *) agent;
//	int ret = 0, result = 0;
//	int l, m;
//	struct netif_fh *fh;
//	struct sta *s;
//	struct sta_error_response  sta_resp[MAX_STA];
//	uint32_t count = 0;
//	char wildcard_str[18] = { 0x0 };
//	uint8_t wildcard[6];
//	uint8_t wildcard_bssid[6];
//	uint32_t res = 0, present = 0;
//
//	snprintf(wildcard_str, 18, "FF:FF:FF:FF:FF:FF");
//	hwaddr_aton(wildcard_str, wildcard);
//
//	trace("request_mode: %d\n",
//		p->request_mode);
//
//	if (p->request_mode == 0x00) {
//		/* Here we start the steer opportunity timer */
//		if (a->is_sta_steer_start == 1) {
//			trace("Error steering opportunity timer already running\n");
//			return 1;
//		}
//
//		/**
//		 * Here we need to check the three conditions that needs to be
//		 * satisfied according to section 11.2
//		 */
//		if (p->steer_opp_window == 0) {
//			trace("Error steering opportunity timer value is zero\n");
//			return 1;
//		}
//
//		/**
//		 * TODO check that the sta mac address is not included
//		 * in the Local Steering Disallowed STA List in the Steering
//		 * Policy TLV
//		 */
//		a->is_sta_steer_start = 1;
//		a->sta_steerlist_count = 0;
//		uloop_timeout_set(&a->sta_steer_req_timer, p->steer_opp_window * 1000);
//
//	} else if (p->request_mode != 0x01) {
//		trace("Invalid request mode");
//		return 1;
//	}
//
//	/* TODO check the rcpi based steering rule section 11.3*/
//	agent_rcpi_steer();
//
//	/**
//	 * The src bssid is with which the STA is associated so
//	 * Here we need to check that the STA is associated with the
//	 * src_bssid according to section 11.1 of the steer mandate
//	 * Here we trace the values
//	 */
//	trace("btm_disassoc_imminent: %d\n",
//		p->btm_disassoc_imminent);
//	trace("btm_abridged: %d\n",
//		p->btm_abridged);
//	trace("reserved: %d\n",
//		p->reserved);
//	trace("steer_opp_window: %d\n",
//		p->steer_opp_window);
//	trace("btm_disassoc_timer: %d\n",
//		p->btm_disassoc_timer);
//	trace("sta_list_cnt: %d\n",
//		p->sta_list_cnt);
//	trace("target_bssid_list_cnt: %d\n",
//		p->target_bssid_list_cnt);
//	trace("src_bssid: " MACFMT "\n",
//		MAC2STR(p->bssid));
//
//	/* Here we validate if the sta is associated with the src bssid */
//	fh = get_netif_by_bssid(a, p->bssid);
//	if (!fh) {
//		trace("[%s:%d] Error BSSID not present", __func__, __LINE__);
//		for (l = 0; l < p->sta_list_cnt; l++) {
//			memcpy(sta_resp[count].sta_mac, p->steering_req_macs[l].addr, 6);
//			sta_resp[count].response = 0x02;
//			count++;
//			goto send_ack;
//		}
//	}
//
//	ret = validate_sta_bssid_assoc(fh, p, sta_resp, &count, a);
//	if (ret == -1)
//		goto send_ack;
//
//	/* Number of STAs and BSSIDs are equal, map STA to BSSID */
//	if (p->sta_list_cnt > 0 && p->sta_list_cnt == p->target_bssid_list_cnt) {
//		for (l = 0; l < p->sta_list_cnt; l++) {
//			trace("sta_addr: " MACFMT "\n",
//				MAC2STR(p->steering_req_macs[l].addr));
//			trace("target bssid: " MACFMT "\n",
//				MAC2STR(p->steering_req_target_bssids[l].bssid));
//			trace("op_class: %d\n",
//				p->steering_req_target_bssids[l].op_class);
//			trace("channel: %d\n",
//				p->steering_req_target_bssids[l].channel);
//			/**
//			 * Here we need to check that the STA is associated with the
//			 * src bssid or not
//			 */
//			present = 0;
//			trace("count of error code sta %d\n", count);
//			for (m = 0; m < count; m++) {
//				trace("steer mac: " MACFMT "\n",
//					MAC2STR(p->steering_req_macs[l].addr));
//				trace("sta error mac: " MACFMT "\n",
//					MAC2STR(sta_resp[m].sta_mac));
//				res = memcmp(p->steering_req_macs[l].addr,
//						sta_resp[m].sta_mac, 6);
//				if (res == 0) {
//					present = 1;
//					break;
//				}
//			}
//			if (present != 1) {
//				/*Here we call for transition of sta*/
//				ret = agent_transition_sta(a, p, fh, l, l);
//			}
//		}
//	}
//	/* Multiple STAs and single BSSID, send all STAs to same BSSID */
//	else if (p->sta_list_cnt > 0 && p->target_bssid_list_cnt == 1) {
//		trace("target bssid: " MACFMT "\n",
//			MAC2STR(p->steering_req_target_bssids[0].bssid));
//		trace("op_class: %d\n",
//			p->steering_req_target_bssids[0].op_class);
//		trace("channel: %d\n",
//			p->steering_req_target_bssids[0].channel);
//
//		for (l = 0; l < p->sta_list_cnt; l++) {
//			/* Here we need to call the ubus method */
//			trace("sta_addr: " MACFMT "\n",
//			MAC2STR(p->steering_req_macs[l].addr));
//			/**
//			 * Here we need to check that the STA is associated with
//			 * the src bssid or not
//			 */
//			present = 0;
//			for (m = 0; m < count; m++) {
//				res =  memcmp(p->steering_req_macs[l].addr,
//						sta_resp[m].sta_mac, 6);
//				if (res == 0) {
//					present = 1;
//					break;
//				}
//			}
//			if (present != 1) {
//				/*Here we call for transition of sta*/
//				ret = agent_transition_sta(a, p, fh, l, 0);
//			}
//		}
//	}
//	/**
//	 * No STA provided, Steering request applies to all associated STAs
//	 * in the BSS, per policy setting.
//	 */
//	else if (p->sta_list_cnt  == 0 && p->target_bssid_list_cnt == 1) {
//		result = memcmp(p->steering_req_target_bssids[0].bssid, wildcard, 6);
//		if (result == 0) {
//			trace("[%s:%d] bssid id wildcard", __func__, __LINE__);
//			ret = agent_search_bssid_for_sta(a,
//					p->steering_req_macs[l].addr, wildcard_bssid, p->bssid);
//			if (ret != 0) {
//				list_for_each_entry(s, &fh->stalist, list) {
//					ret = agent_send_request_transition(
//						agent, s->macaddr,
//						fh, wildcard_bssid, 0);
//				}
//			}
//		} else {
//			list_for_each_entry(s, &fh->stalist, list) {
//				ret = agent_send_request_transition(
//					agent, s->macaddr,
//					fh, p->steering_req_target_bssids[0].bssid, 0);
//			}
//		}
//	}
//	/* No BSSID specified for the STAs */
//	else if (p->sta_list_cnt  > 0 && p->target_bssid_list_cnt == 0) {
//		if (p->request_mode != 0x00) {
//			trace("[%s:%d]Error steer mandate target BSSID not present\n",
//				__func__, __LINE__);
//			return 1;
//		}
//		trace("[%s:%d] target BSSID not present\n", __func__, __LINE__);
//		for (l = 0; l < p->sta_list_cnt; l++) {
//			trace("sta_addr: " MACFMT "\n",
//				MAC2STR(p->steering_req_macs[l].addr));
//			/**
//			 * Here we need to check that the STA is associated with the
//			 * src bssid or not
//			 */
//			present = 0;
//			for (m = 0; m < count; m++) {
//				res =  memcmp(p->steering_req_macs[l].addr, sta_resp[m].sta_mac, 6);
//				if (res == 0) {
//					present = 1;
//					break;
//				}
//			}
//			if (present != 1) {
//				/**
//				 * Here we need to get the bssids that are best
//				 * for the STAs in case of steering opportunity
//				 */
//				ret = agent_search_bssid_for_sta(a,
//						p->steering_req_macs[l].addr,
//						wildcard_bssid, p->bssid);
//				if (ret != 0)
//					ret = agent_send_request_transition(
//						agent, p->steering_req_macs[l].addr,
//						fh, wildcard_bssid, 0);
//			}
//		}
//	}
//	/* No BSSID or STAs */
//	else if (p->sta_list_cnt  == 0 && p->target_bssid_list_cnt == 0) {
//		trace("[%s:%d] Error No STA and target BSSID present\n", __func__, __LINE__);
//		return 1;
//	} else {
//		trace("[%s:%d] Error condition\n", __func__, __LINE__);
//		return 1;
//	}
//
//send_ack:
//	send_1905_acknowledge(agent, cmdu, sta_resp, count);
//	return ret;
}

int handle_sta_steer_request(void *agent, struct cmdu_buff *cmdu)
{
	trace("%s: --->\n", __func__);
	return 0;
//	struct agent *a = (struct agent *) agent;
//	int ret = 0;
//	int i;
//	uint8_t *tlv = NULL;
//
//	/* Here we first parse the steer request */
//	if (cmdu->num_tlvs != 0) {
//		for (i = 0; i < cmdu->num_tlvs; i++) {
//			tlv = (uint8_t *) cmdu->tlvs[i];
//			switch (*tlv) {
//			case MAP_TLV_STEERING_REQUEST:
//				{
//					struct tlv_steer_Req  *p =
//						(struct tlv_steer_Req *)tlv;
//
//					ret = agent_process_steer_request_tlv(agent,
//							p, cmdu);
//					break;
//				}
////#ifdef profile2
//			case MAP_TLV_PROFILE2_STEERING_REQ:
//				{
//					//TODO here we need to call the request transmission for the
//					//STAs are Agile Multiband capable
//					struct tlv_profile2_steer_req  *p =
//						(struct tlv_profile2_steer_req *)tlv;
//
//					break;
//				}
////#endif
//			default:
//				break;
//			}
//		}
//	}
//	return ret;
}

int agent_process_beacon_metrics_query_tlv(void *agent, void *data,
		struct cmdu_buff *cmdu)
{
	trace("agent: %s: --->\n", __func__);
	struct agent *a = (struct agent *) agent;
	struct sta_error_response sta_resp[MAX_STA];
	struct netif_fh *fh;
	struct sta *s;
	uint32_t found = 0;
	uint32_t count = 0;
	struct tlv_beacon_metrics_query *query;
	int ret = 0;

	/* This cast holds only up to the 'reporting_detail' field */
	query = (struct tlv_beacon_metrics_query *) data;


	/* TODO: get netif by sta (allow wildcards) */
	fh = get_netif_by_bssid(a, query->bssid);
	if (!fh) {
		trace("[%s:%d] Error BSSID " MACFMT " not present\n",
				__func__, __LINE__, MAC2STR(query->bssid));
		return -1;
	}

	list_for_each_entry(s, &fh->stalist, list) {
		trace("stalist: " MACFMT "\n", MAC2STR(s->macaddr));
		if (memcmp(s->macaddr, query->sta_macaddr, 6) == 0) {
			found = 1;
			break;
		}
	}

	if (!found || !s) {
		/*
		 * If the specified STA in the Beacon Metrics Query message
		 * is not associated with any of the BSS operated by the
		 * Multi-AP Agent (an error scenario), the Multi-AP Agent
		 * shall include an Error Code TLV with the reason code field
		 * set to 0x02 and the STA MAC address field included per
		 * section 17.2.36 in the 1905 Ack message.
		 */
		dbg("Specified STA not in BSS operated by Agent!\n");
		memcpy(sta_resp[count].sta_mac, query->sta_macaddr, 6);
		sta_resp[count].response = 0x02;
		ret = -1;
		goto send_ack;
	} else {
		struct ssid_query *ssidq;
		char ssid[33] = {0};
		uint8_t *data_p;
		uint8_t num_report = 0;
		uint8_t *reports;
		uint8_t num_element = 0;
		uint8_t *elements;
		int i;

		/* Since there's a flexible array member in the middle of
		 * the structure, we must now proceed manually in order to
		 * properly recover remaining 'query' fields from 'data'.
		 */

		/* Still possible to use struct ssid_query here */
		ssidq = (struct ssid_query *) &(query->ssid);
		if (ssidq->ssidlen)
			memcpy(ssid, ssidq->ssid, ssidq->ssidlen);

		/* Must use data pointer to get rest of the tlv */

		/* query->num_report */
		data_p = &(ssidq->ssidlen) + ssidq->ssidlen + 1;
		num_report = *data_p;
		data_p++;

		/* query->report */
		reports = data_p;
		for (i = 0; i < num_report; i++) {
			struct ap_channel_report *rep =
					(struct ap_channel_report *) data_p;
			data_p += 1 + rep->len;
		}

		/* query->num_element */
		num_element = *data_p;
		data_p++;

		/* query->element */
		elements = data_p;

		dbg("[%s:%d] num_report = %d, num_element = %d\n",
				__func__, __LINE__, num_report, num_element);

		/* Send an 802.11 Beacon request to STA */
		agent_sent_request_beacon_metrics(a, fh, query->sta_macaddr,
				query->opclass, query->channel, query->bssid,
				query->reporting_detail, ssidq->ssidlen, ssid,
				num_report, reports, num_element, elements);
	}

	/* If a Multi-AP Agent receives a Beacon Metrics Query message,
	 * then it shall respond within one second with a 1905 Ack message.
	 */
send_ack:
	send_1905_acknowledge(agent, cmdu, sta_resp, count);
	return ret;
}

int handle_beacon_metrics_query(void *agent, struct cmdu_buff *rx_cmdu)
{
	struct tlv_policy a_policy[] = {
		[0] = { .type = MAP_TLV_BEACON_METRICS_QUERY,
				.present = TLV_PRESENT_ONE },
	};
	struct tlv *tv[1][16] = {0};
	int ret = 0;

	trace("%s: --->\n", __func__);

	ret = cmdu_parse_tlvs(rx_cmdu, tv, a_policy, 1);

	if (!tv[0][0])
		return -1;

	ret = agent_process_beacon_metrics_query_tlv(agent,
				tv[0][0]->data, rx_cmdu);

	return ret;
}

int agent_transition_sta(struct agent *a, uint8_t *p, struct netif_fh *fh,
	int l, int m)
{
	return 0;
//	uint8_t wildcard[6];
//	uint8_t wildcard_bssid[6];
//	int result = 0;
//	char wildcard_str[18] = { 0x0 };
//	int ret = 0;
//
//	trace("agent: %s: --->\n", __func__);
//	snprintf(wildcard_str, 18, "FF:FF:FF:FF:FF:FF");
//	hwaddr_aton(wildcard_str, wildcard);
//
//	result = memcmp(p->steering_req_target_bssids[l].bssid, wildcard, 6);
//	if (result == 0) {
//		/**
//		 * code to search bssid as the bssid is a
//		 * wildcard
//		 */
//		trace("[%s:%d] bssid id wildcard\n",
//				__func__, __LINE__);
//		ret = agent_search_bssid_for_sta(a,
//			p->steering_req_macs[l].addr,
//			wildcard_bssid, p->bssid);
//		if (ret == 0)
//			ret = agent_send_request_transition(a,
//				p->steering_req_macs[l].addr,
//				fh, wildcard_bssid, 0);
//	} else {
//		ret = agent_send_request_transition(a,
//			p->steering_req_macs[l].addr,
//			fh, p->steering_req_target_bssids[m].bssid, 0);
//	}
//	return 0;
}

int handle_sta_assoc_control_request(void *agent, struct cmdu_buff *cmdu)
{
	trace("%s: --->\n", __func__);
	return 0;
//	struct agent *a = (struct agent *) agent;
//	int ret = 0;
//	int i;
//	uint8_t *tlv = NULL;
//
//	/* Here we first parse the steer request */
//	if (cmdu->num_tlvs != 0) {
//		for (i = 0; i < cmdu->num_tlvs; i++) {
//			tlv = (uint8_t *) cmdu->tlvs[i];
//			switch (*tlv) {
//			case MAP_TLV_CLIENT_ASSOCIATION_CONTROL_REQUEST:
//				{
//					struct tlv_client_assoc_control_req *p =
//						(struct tlv_client_assoc_control_req *)tlv;
//
//					ret = agent_process_assoc_cntl_tlv(agent,
//						p, cmdu);
//				}
//			default:
//				break;
//			}
//		}
//	}
//	return ret;
}

int handle_hld_message(void *agent, struct cmdu_buff *cmdu)
{
	trace("%s: --->\n", __func__);
	return 0;
}

int handle_backhaul_sta_steer_request(void *agent, struct cmdu_buff *rx_cmdu)
{
	trace("%s: --->\n", __func__);
	struct agent *a = (struct agent *) agent;
	struct tlv_policy a_policy[] = {
		[0] = { .type = MAP_TLV_BACKHAUL_STEERING_REQUEST, .present = TLV_PRESENT_ONE },
	};
	//uint8_t bssid[6];
	//struct tlv *tlv = NULL;
	struct tlv_backhaul_steer_request *req;
	struct tlv *tv[1][16] = {0};
	struct netif_bk *bk;
	struct cmdu_buff *cmdu;
	char fmt[128] = {0};


	cmdu_parse_tlvs(rx_cmdu, tv, a_policy, 1);

	if (!tv[0][0])
		return -1;

	req = (struct tlv_backhaul_steer_request *) tv[0][0]->data;
	if (!req)
		return -1;

	bk = find_bkhaul_by_bssid(a, req->macaddr);
	if (!bk)
		return -1;

	cmdu = agent_gen_cmdu_backhaul_steer_resp(a, req->target_bssid,
			req->macaddr, cmdu_get_mid(rx_cmdu));
	if (!cmdu)
		return -1;

	if (bk->bsta_steer.cmdu)
		cmdu_free(bk->bsta_steer.cmdu);
	bk->bsta_steer.cmdu = cmdu;

	wifi_get_iface_bssid(bk->name, bk->bsta_steer.prev_bssid);

	snprintf(fmt, sizeof(fmt), "bsta_steer %s " MACFMT " %u", bk->name,
			MAC2STR(req->target_bssid), req->target_channel);

	trace("fmt = %s\n", fmt);

	agent_exec_platform_scripts(fmt);

	//wifi_set_iface_bssid(bk, req->target_bssid);
	uloop_timeout_set(&bk->connect_timer, 10 * 1000); /* TODO: why the long timeout */

	memcpy(cmdu->origin, rx_cmdu->origin, 6);
	return 0;
}

void free_scanresults_neighbors(struct wifi_radio_element *re)
{
	struct wifi_scanres_element *scanres_el;
	int j;

	scanres_el = re->scanlist;
	if (!scanres_el)
		return;

	for (j = 0; j < scanres_el->num_opclass_scanned; j++) {
		int k;
		struct wifi_scanres_opclass_element *opclass = &scanres_el->opclass_scanlist[j];

		for (k = 0; k < opclass->num_channels_scanned; k++) {
			struct wifi_scanres_channel_element *ch_el = &opclass->channel_scanlist[k];

			if (ch_el->nbrlist)
				free(ch_el->nbrlist);
			ch_el->nbrlist = NULL;
			ch_el->num_neighbors = 0;
		}
	}
}

struct tlv *get_channel_scan_capabilities_tlv(struct agent *a, struct cmdu_buff *rx_cmdu)
{
	struct cmdu_buff *cmdu;
	cmdu = cmdu_alloc_frame(7000);
	if (!cmdu) {
		trace("%s: -ENOMEM\n", __func__);
		return NULL;
	}
	/* Define the cmdu */
	uint16_t mid = 1;

	cmdu = cmdu_alloc_simple(CMDU_AP_CAPABILITY_REPORT, &mid);
	if (!cmdu) {
		fprintf(stderr, "%s: -ENOMEM\n", __func__);
		return NULL;
	}

	memcpy(cmdu->origin, rx_cmdu->origin, 6);
	if (agent_gen_ch_scan_cap(a, cmdu)) {
		trace("Tlv error.\n");
		return NULL;
	}
	struct tlv *t = cmdu_extract_tlv(cmdu, MAP_TLV_CHANNEL_SCAN_CAPABILITY);
	if (!t) {
		trace("Tlv extraction failed\n");
		return NULL;
	}
	uint8_t *qu_data = (uint8_t *)t->data;
	struct tlv_channel_scan_capability *p =
		(struct tlv_channel_scan_capability *)qu_data;

	return t;
}

int get_min_scan_interval_of_radio(struct agent *a, struct cmdu_buff *rx_cmdu, int ri)
{
	trace("%s: --->\n", __func__);
	struct tlv *t;
	int num_opclass, num_radio, offset = 0, min_scan_interval;

	t = get_channel_scan_capabilities_tlv(a, rx_cmdu);
	num_radio = t->data[offset];
	offset = 1;
	for (int i = 0; i < num_radio; i++) {
	struct channel_scan_capability_radio *r = (struct channel_scan_capability_radio *)&t->data[offset];
		offset += 7; /* min_scan_interval */
		if (i == ri)
			return t->data[offset];
		offset++; /* num_opclass */
		num_opclass = t->data[offset];
		offset++; /* classid */
		for (int j = 0; j < num_opclass; j++) {
			struct channel_scan_capability_opclass *opclass_data = (struct channel_scan_capability_opclass *)&t->data[offset];
			offset += 2 + opclass_data->num_channel;
		}
	}
	return 0;
}

bool scan_supported(struct agent *a, struct cmdu_buff *rx_cmdu, struct tlv *tv)
{
	struct tlv *t = get_channel_scan_capabilities_tlv(a, rx_cmdu);
	/* m for numeration of radios in query */
	/* ri for numeration of radios in agent */
	int m, ri, ch, i, j, offset, cap_offset, cap_num_radio, cap_num_opclass, num_opclass, first_cap_offset, real_cap_offset;
	uint8_t query_channel;

	uint8_t *q_data = (uint8_t *)tv->data;
	struct tlv_channel_scan_request *query = (struct tlv_channel_scan_request *)q_data;

	uint8_t *cap = (uint8_t *)t->data;
	struct tlv_channel_scan_capability *capabilities = (struct tlv_channel_scan_capability *)cap;

	struct channel_scan_capability_opclass *cap_op;
	struct channel_scan_capability_radio *cap_r;

	offset = 2;
	cap_offset = 0;
	for (m = 0; m < query->num_radio; m++) {
		struct channel_scan_request_radio *r = &q_data[offset];
		ri = wifi_get_radio_index_by_mac(a, r->radio);
		offset += 6;
		num_opclass = q_data[offset++];
		struct channel_scan_request_opclass *op = &q_data[offset];
		if (op->num_channel == 0)
			return 1;

		/* Update offset */
		for (i = 0; i < num_opclass; i++) {
			offset += 2;
			offset += op->num_channel;
		}
		query_channel = op->channel[0];
		cap_offset = 0;
		cap_num_radio = cap[cap_offset++];
		for (int b = 0; b < cap_num_radio; b++) {
			cap_r = &cap[cap_offset];
			cap_offset += 8;
			cap_num_opclass = cap[cap_offset++];
			if (ri != wifi_get_radio_index_by_mac(a, cap_r->radio)) {
				/* Update cap_offset */
				for (int a = 0; a < cap_num_opclass; a++) {
					cap_op = &cap[cap_offset];
					cap_offset += 2;
					cap_offset += cap_op->num_channel;
				}
				/* Continue to next radio */
				continue;
			}
			for (ch = 0; ch < op->num_channel; ch++) {
				first_cap_offset = cap_offset;
				query_channel = op->channel[ch];
				for (i = 0; i < cap_num_opclass; i++) {
					cap_op = &cap[first_cap_offset];
					first_cap_offset += 2;
					first_cap_offset += cap_op->num_channel;
					for (j = 0; j < cap_op->num_channel; j++) {
						if (cap_op->channel[j] == query_channel) {
							goto next_ch;
						}
					}
				}
				return 0;
next_ch:
	continue;
			}
			/* Update cap_offset */
			for (int a = 0; a < cap_num_opclass; a++) {
				cap_op = &cap[cap_offset];
				cap_offset += 2;
				cap_offset += cap_op->num_channel;
			}
		}
	}
	return 1;
}

bool scan_too_soon(struct agent *a, struct cmdu_buff *rx_cmdu, struct tlv_channel_scan_request *query)
{
	/* TODO: I need the rx_cmdu only for the origin, I get it from somewhere else. */
	int i, j, ri, num_radios, num_opclass, offset;
	time_t now;
	uint8_t *q_data = (uint8_t *)query;
	time(&now);
	offset = 2;
	for (i = 0; i < query->num_radio; i++) {
		struct channel_scan_request_radio *r = &q_data[offset];
		offset += 6;
		ri = wifi_get_radio_index_by_mac(a, r->radio);
		if (difftime(now, a->last_scan_time) < get_min_scan_interval_of_radio(a, rx_cmdu, ri))
			return 1;
		/* Update offset */
		num_opclass = q_data[offset++];
		for (j = 0; j < num_opclass; j++) {
			struct channel_scan_request_opclass *op = &q_data[offset];
			offset += 2;
			offset += op->num_channel;
		}
	}
	return 0;
}

int handle_channel_scan_request(void *agent, struct cmdu_buff *rx_cmdu)
{
	trace("%s: --->\n", __func__);
	struct agent *a = (struct agent *) agent;
	int i, j, ri, ret, offset;
	/* The response cmdu */
	struct cmdu_buff *cmdu_data = NULL;
	/* For calling the ubus method scan */
	char r_objname[32] = {0};
	const char *r_fmt = "wifi.radio.%s";
	char *radio_name;
	wifi_object_t r_wobj = WIFI_OBJECT_INVALID;
	/* The received TLV */
	struct tlv *tv[1][16] = {0};
	struct tlv *tlv = NULL;
	struct tlv_channel_scan_request *query;
	struct tlv_policy a_policy[] = {
		[0] = {
			.type = MAP_TLV_CHANNEL_SCAN_REQ,
			.present = TLV_PRESENT_ONE
		}
	};

	ret = cmdu_parse_tlvs(rx_cmdu, tv, a_policy, 1);
	if (!tv[0][0]) {
		dbg("|%s:%d| No TLV received!!\n", __func__, __LINE__);
		time(&a->last_scan_time);
		return -1;
	}
	if (tv[0][0]->type != MAP_TLV_CHANNEL_SCAN_REQ) {
		dbg("Wrong received TLV type!\n");
		time(&a->last_scan_time);
		return -1;
	}
	uint8_t *q_data = (uint8_t *)tv[0][0]->data;
	query = (struct tlv_channel_scan_request *)q_data;

	a->status_code = CH_SCAN_STATUS_SUCCESS;

	if (a->req_channel_scan_cmdu != NULL) {
		/* Cancel the timer of available time (5min) */
		uloop_timeout_cancel(&a->available_scan_timer);
		dbg("[Status code] ONGOING SCAN ABORTED\n\n");
		a->status_code = CH_SCAN_STATUS_SCAN_ABORTED; // 0x05 //
		/* Generate the response cmdu */
		cmdu_data = agent_gen_ch_scan_response(a, a->req_channel_scan_cmdu);
		if (!cmdu_data)
			return -1;
		/* Send the response cmdu */
		agent_send_cmdu(a, cmdu_data);
		cmdu_free(cmdu_data);
		a->req_channel_scan_cmdu = NULL;
		cmdu_free(a->req_channel_scan_cmdu);
		a->ignore_scan_finished_event = query->num_radio;
	}

	if (!scan_supported(a, rx_cmdu, tv[0][0])) {
		dbg("[Status code] SCAN NOT SUPPORTED\n\n");
		a->status_code = CH_SCAN_STATUS_SCAN_NOT_SUPPORTED; // 0x01 //
		/* Generate the response cmdu */
		cmdu_data = agent_gen_ch_scan_response(a, rx_cmdu);
		if (!cmdu_data) {
			time(&a->last_scan_time);
			return -1;
		}
		/* Send the response cmdu */
		agent_send_cmdu(a, cmdu_data);
		cmdu_free(cmdu_data);
		a->status_code = CH_SCAN_STATUS_SUCCESS;
		time(&a->last_scan_time);
		return 0;
	}

	if (scan_too_soon(a, rx_cmdu, query)) {
		dbg("[Status code] SCAN TOO SOON\n\n");
		a->status_code = CH_SCAN_STATUS_TOO_SOON; // 0x02 //
		/* Generate the response cmdu */
		cmdu_data = agent_gen_ch_scan_response(a, rx_cmdu);
		if (!cmdu_data) {
			time(&a->last_scan_time);
			return -1;
		}
		/* Send the response cmdu */
		agent_send_cmdu(a, cmdu_data);
		cmdu_free(cmdu_data);
		a->status_code = CH_SCAN_STATUS_SUCCESS;
		time(&a->last_scan_time);
		return 0;
	}
	time(&a->last_scan_time);

	offset = 2;
	/* Requested channel scan */
	for (i = 0; i < query->num_radio; i++) {
		struct channel_scan_request_radio *r =
				(struct channel_scan_request_radio *)&q_data[offset];
		struct wifi_radio_element *radio;

		offset += sizeof(*r);
		trace("\t\tmac of query - actual: " MACFMT "\n", MAC2STR(r->radio));
		radio = wifi_get_radio_by_mac(a, r->radio);
		if (!radio) {
			trace("no radio \n");
			continue;
		} else {
			trace("there is a radio %s\n", radio->name);
		}
		snprintf(r_objname, 31, r_fmt, radio->name);
		r_wobj = ubus_get_object(a->ubus_ctx, r_objname);
		if (r_wobj == WIFI_OBJECT_INVALID) {
			trace("invalid object\n");
			continue;
		} else
			trace("valid object\n");

		ri = wifi_get_radio_index_by_mac(a, r->radio);
		free_scanresults_neighbors(&a->radios[ri]);
		trace("Scaning radio %s neighbors...on the request of mid: %d\n",
					wifi_get_radio_by_mac(a, r->radio), cmdu_get_mid(rx_cmdu));
		if (!ubus_call_object(a, r_wobj, "scan", NULL, &a->radios[ri])) {
			uloop_timeout_set(&a->available_scan_timer, 300000); // (5 min) // 0x04 //
			trace("Scaning started successfully.\n");
			a->req_channel_scan_cmdu = cmdu_clone(rx_cmdu);
		} else {
			/* If the reason is an ongoing scan */
			if (a->status_code == CH_SCAN_STATUS_SCAN_ABORTED) {
				/* Reset the timer of available time (5min) */
				uloop_timeout_set(&a->available_scan_timer, 300000);
				dbg("[Status code] ONGOING SCAN ABORTED\n\n");
				a->ignore_scan_finished_event = 0;
				// deep_copy_cmdu_for_agent(a, cmdu);
				a->req_channel_scan_cmdu = cmdu_clone(rx_cmdu);
				a->status_code = CH_SCAN_STATUS_SUCCESS;
				trace("Scaning unsuccessfully.\n");
				break;
			} else {
				dbg("[Status code] RADIO BUSY\n\n");
				a->status_code = CH_SCAN_STATUS_TOO_BUSY; // 0x03 //
				/* Generate the response cmdu */
				cmdu_data = agent_gen_ch_scan_response(a, rx_cmdu);
				if (!cmdu_data) {
					return -1;
				}
				/* Send the response cmdu */
				agent_send_cmdu(a, cmdu_data);
				cmdu_free(cmdu_data);
				a->status_code = CH_SCAN_STATUS_SUCCESS;
				break;
			}
		}
		/* Update offset */
		for (j = 0; j < r->num_opclass; j++) {
			struct channel_scan_request_opclass *op =
				(struct channel_scan_request_opclass *)&q_data[offset];
			offset += sizeof(*op) + op->num_channel;
		}
	}
	return 0;
}

bool all_channel_scanned(struct agent *a, struct tlv_channel_scan_request *query)
{
	int ri, i, j;
	int offset = sizeof(*query);
	uint8_t *q_data = (uint8_t *)query;
	for (i = 0; i < query->num_radio; i++) {
		struct channel_scan_request_radio *r =
				(struct channel_scan_request_radio *)&q_data[offset];
		/* Update offset */
		offset += sizeof(*r);
		for (j = 0; j < r->num_opclass; j++) {
			struct channel_scan_request_opclass *op =
				(struct channel_scan_request_opclass *)&q_data[offset];
			offset += sizeof(*op) + op->num_channel;
		}
		ri = wifi_get_radio_index_by_mac(a, r->radio);
		if (!a->radios[ri].scanned)
			return 0;
	}
	return 1;
}

int handle_wifi_radio_scan_finished(void *agent)
{
	// If the scan was not complited in available time (0x04)
	struct agent *a = (struct agent *) agent;
	int ret, ri, i;
	if (a->ignore_scan_finished_event) {
		for (i = 0; i < WIFI_DEVICE_MAX_NUM; i++)
			a->radios[i].scanned = 0;
		a->ignore_scan_finished_event--;
		return -1;
	}

	if (!a->req_channel_scan_cmdu)
		return -1;

	trace("%s ---> scan_finished\n", __func__);
	uloop_timeout_cancel(&a->available_scan_timer);
	int offset, j;
	/* The received (request) cmdu */
	struct cmdu_buff *cmdu = a->req_channel_scan_cmdu;
	/* The received TLV */
	struct tlv_channel_scan_request *query;
	struct tlv *tv[1][16];
	struct tlv_policy a_policy[] = {
		[0] = {
			.type = MAP_TLV_CHANNEL_SCAN_REQ,
			.present = TLV_PRESENT_ONE
		}
	};
	/* The response cmdu */
	struct cmdu_buff *cmdu_data = NULL;
	/* For parsing the ubus method scanresults */
	char r_objname[32] = {0};
	const char *r_fmt = "wifi.radio.%s";
	wifi_object_t r_wobj = WIFI_OBJECT_INVALID;

	ret = cmdu_parse_tlvs(cmdu, tv, a_policy, 1);
	if (!tv[0][0]) {
		dbg("|%s:%d| No TLV received!!\n", __func__, __LINE__);
		return -1;
	}
	if (tv[0][0]->type != MAP_TLV_CHANNEL_SCAN_REQ) {
		dbg("Wrong received TLV type!\n");
		return -1;
	}
	uint8_t *q_data = (uint8_t *)tv[0][0]->data;
	query = (struct tlv_channel_scan_request *)q_data;

	/* Response only when all channels are scanned */
	if (!all_channel_scanned(a, query)) {
		dbg("Not all radios have been scanned.\n");
		return -1;
	}
	dbg("All radios have been scanned! mid: %d\n", cmdu_get_mid(a->req_channel_scan_cmdu));
	offset = sizeof(*query);
	/* Parse channel scanresults */
	for (i = 0; i < query->num_radio; i++) {
		struct channel_scan_request_radio *r =
				(struct channel_scan_request_radio *)&q_data[offset];

		snprintf(r_objname, 31, r_fmt, wifi_get_radio_by_mac(a, r->radio));
		r_wobj = ubus_get_object(a->ubus_ctx, r_objname);
		if (r_wobj == WIFI_OBJECT_INVALID)
			continue;

		ri = wifi_get_radio_index_by_mac(a, r->radio);

		trace("...done scanning radio %s neighbors.\n",
				wifi_get_radio_by_mac(a, r->radio));
		ubus_call_object(a, r_wobj, "scanresults", parse_scanresults, &a->radios[ri]);
		a->radios[ri].scanned = 0;

		/* Update offset */
		offset += sizeof(*r);
		for (j = 0; j < r->num_opclass; j++) {
			struct channel_scan_request_opclass *op =
				(struct channel_scan_request_opclass *)&q_data[offset];
			offset += sizeof(*op) + op->num_channel;
		}
	}

	/* Generate cmdu */
	cmdu_data = agent_gen_ch_scan_response(a, cmdu);
	if (!cmdu_data)
		return -1;

	/* Send cmdu */
	ret = agent_send_cmdu(a, cmdu_data);
	cmdu_free(cmdu_data);
	cmdu_free(a->req_channel_scan_cmdu);
	a->req_channel_scan_cmdu = NULL;
	return ret;
}


int handle_cac_request(void *agent, struct cmdu_buff *cmdu)
{
	trace("%s: --->\n", __func__);
	return 0;
}

int handle_cac_stop(void *agent, struct cmdu_buff *cmdu)
{
	trace("%s: --->\n", __func__);
	return 0;
}

int handle_error_response(void *agent, struct cmdu_buff *cmdu)
{
	trace("%s: --->\n", __func__);
	return 0;
}

int prepare_tunneled_message(void *agent, const char *ifname,
		uint8_t protocol, const char *framestr)
{
	trace("%s: --->\n", __func__);
	struct agent *a = (struct agent *)agent;
	struct cmdu_buff *cmdu;
	struct netif_fh *fh;
	bool is_fh_found = false;
	uint8_t *frame;
	uint8_t sta_mac[6] = { 0 };
	uint8_t bss_mac[6] = { 0 };
	int len;
	int index;

	if (!framestr)
		return -1;

	/* check protocol type;
	 * 0x00: association req
	 * 0x01: re-association req
	 * 0x02: BTM query
	 * 0x03: WNM req
	 * 0x04: ANQP req
	 */
	if ((protocol < 0x00) && (protocol > 0x04))
		return -1;

	len = strlen(framestr);
	len = (len - 1) / 2;
	frame = calloc(len, sizeof(uint8_t));
	if (!frame)
		return -1;

	if (len < (2 + 2 + 6 + 6 + 6))
		goto error;

	if (!strtob((char *)framestr, len, frame))
		goto error;

	index = 2 + 2 + 6;	/* sta mac index */
	memcpy(sta_mac, frame + index, 6);

	index  = 2 + 2 + 6 + 6; /* bssid index */
	memcpy(bss_mac, frame + index, 6);

	cmdu = agent_gen_tunneled_msg(a, protocol, sta_mac,
			len, frame);
	if (!cmdu)
		goto error;

	agent_send_cmdu(a, cmdu);
	cmdu_free(cmdu);
	free(frame);

	/* in case of BTM message type,
	 * generate BTM request to the STA
	 */
	if (protocol == 0x02) {
		list_for_each_entry(fh, &a->fhlist, list) {
			if (!strcmp(fh->name, ifname)) {
				is_fh_found = true;
				break;
			}
		}

		if (is_fh_found)
			agent_send_request_transition(a, sta_mac,
					fh, bss_mac, 0);
	}

	return 0;

error:
	free(frame);

	return -1;
}

int handle_backhaul_sta_caps_query(void *agent, struct cmdu_buff *cmdu)
{
	trace("%s: --->\n", __func__);
	return 0;
//	trace("%s: --->\n", __func__);
//	struct agent *a = (struct agent *) agent;
//	struct cmdu_cstruct *cmdu_data;
//	int ret;
//
//	cmdu_data = agent_gen_bk_caps_response(a,cmdu);
//	if (!cmdu_data)
//		return -1;
//
//	// Send cmdu
//	ret = agent_send_cmdu(a, cmdu_data);
//	map_free_cmdu(cmdu_data);
//	return ret;
}

int handle_backhaul_sta_caps_report(void *agent, struct cmdu_buff *cmdu)
{
	trace("%s: --->\n", __func__);
	return 0;
}


/* Cmdu handlers commented out in the following two tables should be
 * handled in the controller.
 * Agent must implement the send cmdu functions corresponding to the
 * same.
 */

static const map_cmdu_handler_t i1905ftable[] = {
	[0x00] = handle_topology_discovery,
	[0x01] = handle_topology_notification,
	[0x02] = handle_topology_query,
	[0x03] = handle_topology_response,
	[0x04] = handle_vendor_specific,
	/* hole */
	[0x07] = handle_ap_autoconfig_search,
	[0x08] = handle_ap_autoconfig_response,
	[0x09] = handle_ap_autoconfig_wsc,
	[0x0a] = handle_ap_autoconfig_renew,
};


#define CMDU_TYPE_MAP_START	0x8000
#define CMDU_TYPE_MAP_END	0x8027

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
	/* [0x12] = handle_beacon_metrics_response, */
	[0x13] = handle_combined_infra_metrics,
	[0x14] = handle_sta_steer_request,
	/*[0x15] = handle_sta_steer_btm_report,*/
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
	[0x28] = handle_backhaul_sta_caps_report,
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


bool is_cmdu_for_us(struct agent *a, uint16_t type)
{
	// TODO: handle only cmdu types relevant for module's role/profile.
	/* Since map-plugin now sends cmdu events, agent must filter out cmdus
	 * that it is not supposed to handle.
	 * When map-plugin directly call's map-module's 'cmd', then the
	 * additonal cmdu type validation/filtering it does becomes useful. In
	 * the latter case, agent doesn't need to do additonal checks for valid
	 * cmdu types.
	 */

	/* until then, the following should be okay.. */

	if (type >= CMDU_TYPE_1905_START && type <= CMDU_TYPE_1905_END) {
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

static void send_cmdu_cb(struct ubus_request *req,
				int type, struct blob_attr *msg)
{
	struct json_object *jobj = NULL;
	struct json_object *tmp;
	uint16_t *mid;
	char *str;

	if (!msg || !req->priv) {
		fprintf(stderr, "%s:Message recieved is NULL\n", __func__);
		return;
	}

	mid = (uint16_t *)req->priv;

	str = (char *)blobmsg_format_json_indent(msg, true, -1);

	if (str) {
		jobj = json_tokener_parse(str);
		free(str);
	}

	if (jobj == NULL)
		return;

	if (json_object_object_get_ex(jobj, "mid", &tmp)) {
		*mid = json_object_get_int(tmp);
		fprintf(stdout, "%s:%d agent map-mid:%d\n", __func__, __LINE__, *mid);
	}

	json_object_put(jobj);
}


int agent_handle_map_event(struct agent *a, uint16_t cmdutype, uint16_t mid,
	char *rxif, uint8_t *src, uint8_t *origin, uint8_t *tlvs, int len)
{
	const map_cmdu_handler_t *f;
	struct cmdu_buff *cmdu = NULL;
	int ret = -1;
	int idx;

	trace("%s: ---> cmdu = %d\n", __func__, cmdutype);

	if (cmdutype >= CMDU_TYPE_MAP_START) {
		idx = cmdutype - CMDU_TYPE_MAP_START;
		f = agent_mapftable;
	} else {
		idx = cmdutype;
		f = i1905ftable;
	}

	if (f[idx]) {
		dbg("mid pointer prev = %u src = "MACFMT"\n", mid, MAC2STR(src));
		cmdu = cmdu_alloc_custom(cmdutype, &mid, rxif, src, tlvs, len);
		memcpy(cmdu->origin, origin, 6);
		if (cmdu) {
			dbg("mid pointer post = %u src = "MACFMT"\n", mid, MAC2STR(cmdu->origin));
			dbg("%s: cmdu_alloc_custom() succeeded! cmdu->cdata->hdr.mid %u\n", __func__, cmdu_get_mid(cmdu));
			//test_cmdu(cmdu);
			ret = f[idx](a, cmdu);
			cmdu_free(cmdu);
		} else {
			dbg("agent: %s: cmdu_alloc_custom() failed!\n", __func__);
		}
	}

	//TODO: check ret

	return ret;
}

uint16_t agent_send_cmdu(struct agent *a, struct cmdu_buff *cmdu)
{
	struct blob_buf b = { 0 };
	char dst_addr[18] = { 0 };
	uint16_t msgid = 0;
	int ret = 0;
	uint32_t id;


	trace("|%s:%d| Entry\n", __func__, __LINE__);

	memset(&b, 0, sizeof(struct blob_buf));
	blob_buf_init(&b, 0);

	blobmsg_add_u32(&b, "type", cmdu_get_type(cmdu));

	hwaddr_ntoa(cmdu->origin, dst_addr);

	blobmsg_add_string(&b, "dst", dst_addr);
	blobmsg_add_u32(&b, "mid", (uint32_t)cmdu_get_mid(cmdu));

	trace("|%s:%d|cmdu:%d|egress:%s|dst:%s|mid:%u|\n", __func__, __LINE__,
			cmdu_get_type(cmdu),
			"TODO", dst_addr, cmdu_get_mid(cmdu));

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

		blobmsg_add_string(&b, "data", tlv_str);
		trace("|%s:%d|data:%s|\n", __func__, __LINE__, tlv_str);
		free(tlv_str);
	}


	if (ubus_lookup_id(a->ubus_ctx, "ieee1905", &id)) {
		trace("[%s:%d] not present ieee1905", __func__, __LINE__);
		goto out;
	}

	ret = ubus_invoke(a->ubus_ctx, id, "cmdu", b.head, send_cmdu_cb,
			&msgid, UBUS_TIMEOUT);
	if (ret) {
		trace("[%s:%d] ubus call failed for |ieee1905 send| rc: %d\n",
					__func__, __LINE__, ret);
		goto out;
	}

	trace("|%s:%d| msgid = %d\n", __func__, __LINE__, msgid);
	ret = msgid;

out:
	blob_buf_free(&b);
	return ret;
}
