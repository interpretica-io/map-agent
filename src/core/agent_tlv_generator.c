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
#include <i1905_wsc.h>
#include <map22.h>


#include <uci.h>
#include <map_module22.h>

//#include "map_module.h"
#include "utils.h"
#include "debug.h"
#include "liblist.h"
#include "steer_rules.h"
#include "config.h"
#include "comm.h"
#include "msgqueue.h"
#include "worker.h"
#include "agent.h"
//#include "platform_interfaces.h"
#include "agent_tlv_generator.h"

#define AP_COLLECTION_INTERVAL (10 * 1000)

struct tlv_ap_ht_cap *agent_gen_ap_ht_caps(struct agent *a,
		struct cmdu_buff *cmdu, uint32_t radio_index)
{
	return NULL;
//	struct tlv_ap_ht_cap *p;
//	struct wifi_radio_element *radio;
//	struct netif_fh *fh;
//
//	radio = a->radios + radio_index;
//
//	p = (struct tlv_ap_ht_cap *)calloc(1,
//			sizeof(struct tlv_ap_ht_cap));
//	if (!p)
//		return NULL;
//
//	p->tlv_type = MAP_TLV_AP_HT_CAPABILITIES;
//
//	fh = wifi_radio_to_ap(a, radio->name);
//	if (!fh) {
//		free(p);
//		return NULL;
//	}
//
//	memcpy(p->radio_id, radio->macaddr, 6);
//	p->max_tx_streams_supported = (radio->tx_streams - 1) & 0xff;
//	p->max_rx_streams_supported = (radio->rx_streams - 1) & 0xff;
//	p->gi_20_support = fh->caps.ht & (1 << 3) ? 1 : 0;
//	p->gi_40_support = fh->caps.ht & (1 << 2) ? 1 : 0;
//	p->ht_40_support = fh->caps.ht & (1 << 1) ? 1 : 0;
//
//	return p;
}

struct tlv_ap_cap *agent_gen_ap_caps(struct agent *a,
		struct cmdu_buff *cmdu)
{
	return NULL;
//	struct tlv_ap_cap *p;
//
//	p = (struct tlv_ap_cap *)calloc(1,
//			sizeof(struct tlv_ap_cap));
//	if (!p)
//		return NULL;
//
//	p->tlv_type = MAP_TLV_AP_CAPABILITY;
//	p->op_ch_metric_reporting = 0;
//	p->non_op_ch_metric_reporting = 0;
//	p->agent_init_rcpi_steering = 1;
//
//	return p;
}

int agent_gen_ap_radio_basic_cap(struct agent *a,
		struct cmdu_buff *frm, struct wifi_radio_element *radio)
{
	struct tlv *t;
	struct tlv_ap_radio_basic_cap *data;
	int i;

	t = cmdu_reserve_tlv(frm, 256);
	if (!t)
		return -1;

	t->type = MAP_TLV_AP_RADIO_BASIC_CAPABILITIES;
	t->len = 6 + 1 + 1;

	data = (struct tlv_ap_radio_basic_cap *) t->data;

	data->max_bssnum = 16; /* TODO: dummy: max BSS per radio */
	data->num_opclass = radio->num_supp_opclass;

	for (i = 0; i < data->num_opclass; i++) {
		t->len += 3;
		data->opclass[i].classid = radio->supp_opclass[i].id;
		data->opclass[i].max_txpower = radio->supp_opclass[i].max_txpower;
		data->opclass[i].num_nonop_channel = radio->supp_opclass[i].num_exclude_channels;
		if (data->opclass[i].num_nonop_channel > 0) {
			t->len += data->opclass[i].num_nonop_channel;
			memcpy(data->opclass[i].nonop_channel, radio->supp_opclass[i].exclude_chanlist,
					data->opclass[i].num_nonop_channel);
		}
	}
	if (cmdu_put_tlv(frm, t)) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
//	uint32_t j;
//	struct tlv_ap_radio_basic_cap *p;
//
//	p = (struct tlv_ap_radio_basic_cap *)calloc(1,
//			sizeof(struct tlv_ap_radio_basic_cap));
//
//	p->tlv_type = MAP_TLV_AP_RADIO_BASIC_CAPABILITIES;
//	memcpy(p->radio_id, radio->macaddr, 6);
//	p->max_bss_nr = 4; /* Max BSS per Radio */
//	p->operating_classes_nr = radio->num_supp_opclass;
//
//	if (p->operating_classes_nr > 0)
//		p->operating_class = calloc(p->operating_classes_nr,
//				sizeof(*p->operating_class));
//	if (!p->operating_class) {
//		fprintf(stderr, "|%s:%d| out of memory!\n", __func__, __LINE__);
//		p->operating_classes_nr = 0;
//		return p;
//	}
//
//	for (j = 0; j < p->operating_classes_nr; j++) {
//		p->operating_class[j].op_class = radio->supp_opclass[j].id;
//		p->operating_class[j].max_tx_power = radio->supp_opclass[j].max_txpower;
//		p->operating_class[j].non_op_ch_nr = radio->supp_opclass[j].num_exclude_channels;
//		if (p->operating_class[j].non_op_ch_nr > 0) {
//			p->operating_class[j].channel =
//					(uint8_t *)calloc(p->operating_class[j].non_op_ch_nr,
//					sizeof(uint8_t));
//			if (p->operating_class[j].channel) {
//				memcpy(p->operating_class[j].channel, radio->supp_opclass[j].exclude_chanlist,
//						p->operating_class[j].non_op_ch_nr);
//			}
//		}
//	}
//
//	return p;
}

struct tlv_ap_vht_cap *agent_gen_ap_vht_caps(struct agent *a,
		struct cmdu_buff *cmdu, uint32_t radio_index)
{
	return NULL;
//	struct tlv_ap_vht_cap *p;
//	struct wifi_radio_element *radio;
//	struct netif_fh *fh;
//
//	radio = a->radios + radio_index;
//
//	fh = wifi_radio_to_ap(a, radio->name);
//	if (!fh)
//		return NULL;
//
//	p = (struct tlv_ap_vht_cap *)calloc(1,
//			sizeof(struct tlv_ap_vht_cap));
//	if (!p)
//		return NULL;
//
//	p->tlv_type = MAP_TLV_AP_VHT_CAPABILITIES;
//	memcpy(p->radio_id, radio->macaddr, 6);
//	memcpy(&p->vht_tx_mcs_supported, &fh->caps.mcs.vht_mcs_txmap, 2);
//	memcpy(&p->vht_rx_mcs_supported, &fh->caps.mcs.vht_mcs_rxmap, 2);
//	p->max_tx_streams_supported = (fh->tx_spatial_streams - 1);
//	p->max_rx_streams_supported = (fh->rx_spatial_streams - 1);
//	p->gi_80_support = fh->caps.vht[4] & (1 << 1) ? 1 : 0;
//	p->gi_160_support = fh->caps.vht[4] & (1 << 0) ? 1 : 0;
//	p->vht_8080_support = fh->caps.vht[5] & (1 << 7) ? 1 : 0;
//	p->vht_160_support = fh->caps.vht[5] & (1 << 6) ? 1 : 0;
//	p->su_beamformer_capable = fh->caps.vht[5] & (1 << 5) ? 1 : 0;
//	p->mu_beamformer_capable = fh->caps.vht[5] & (1 << 4) ? 1 : 0;
//
//	return p;
}

int agent_gen_profile2_ap_cap(struct agent *a, struct cmdu_buff *frm)
{
	struct tlv *t;
	struct tlv_profile2_ap_cap *data;

	t = cmdu_reserve_tlv(frm, 256);
	if (!t)
		return -1;

	t->type = MAP_TLV_PROFILE2_AP_CAPABILITY;
	t->len = 4;

	data = (struct tlv_profile2_ap_cap *) t->data;
	data->unit = STATS_UNIT_BYTE;
	data->max_vids = (uint8_t) 255;

	if (cmdu_put_tlv(frm, t)) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
//	struct tlv_profile2_ap_cap *p;
//
//	p = (struct tlv_profile2_ap_cap *)calloc(1, sizeof(*p));
//	if (!p)
//		return NULL;
//
//	p->tlv_type = MAP_TLV_PROFILE2_AP_CAPABILITY;
//	p->byte_counter = 0;
//	p->max_vids = (uint8_t)255;
//
//	return p;
}

int agent_gen_ap_radio_adv_cap(struct agent *a,
		struct cmdu_buff *frm, struct wifi_radio_element *radio)
{
	struct tlv *t;
	struct tlv_ap_radio_adv_cap *data;

	t = cmdu_reserve_tlv(frm, 256);
	if (!t)
		return -1;

	t->type = MAP_TLV_AP_RADIO_ADV_CAPABILITY;
	t->len = 7;

	data = (struct tlv_ap_radio_adv_cap *) t->data;
	memcpy(data->radio, radio->macaddr, 6);
	if (a->cfg.profile == 0x02)
		data->cap |= RADIO_CAP_COMBINED_P1P2; /* TODO: dummy: assume p2 implies p1 support */

	if (!hwaddr_is_zero(radio->bksta.macaddr) && radio->num_bss > 0)
		data->cap |= RADIO_CAP_COMBINED_FHBK;

	if (cmdu_put_tlv(frm, t)) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
//	struct tlv_ap_radio_adv_cap *p;
//
//	p = (struct tlv_ap_radio_adv_cap *) calloc(1, sizeof(*p));
//	if (!p)
//		return NULL;
//
//	p->tlv_type = MAP_TLV_AP_RADIO_ADV_CAPABILITY;
//	memcpy(p->radio_id, radio->macaddr, 6);
//	p->combined_front_back = 0;
//	p->combined_p1_p2 = (a->cfg.profile == 0x02);
//
//	return p;
}

int agent_gen_wsc(struct agent *a, struct cmdu_buff *frm,
		struct wifi_radio_element *radio)
{
	struct tlv *t;
	uint8_t *m1;
	uint16_t m1_size = 0;
	void *key;
	struct wps_credential wps = {0};
	int ret;

	wps.band = radio->band;
	memcpy(wps.macaddr, radio->macaddr, 6);

	ret = wsc_build_m1(&wps, &m1, &m1_size, &key);
	if (ret)
		return -1;

	t = cmdu_reserve_tlv(frm, 1024);
	if (!t) {
		cmdu_free(frm);
		return -1;
	}

	t->type = TLV_TYPE_WSC;
	t->len = m1_size;
	memcpy(t->data, m1, m1_size);

	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		fprintf(stderr, "%s: error: cmdu_put_tlv()\n", __func__);
		cmdu_free(frm);
		return -1;
	}

	radio->autconfig.m1_frame = m1;
	radio->autconfig.m1_size = m1_size;
	radio->autconfig.key = key;

	dbg("size = %d\n", m1_size);

	return 0;
//	struct tlv_wsc *p;
//	struct wsc_key *key;
//	int rv;
//	uint16_t len = 0;
//
//	p = (struct tlv_wsc *) calloc(1, sizeof(*p));
//	if (!p)
//		return NULL;
//
//	p->tlv_type = TLV_TYPE_WSC;
//
//	// TODO: auth_type uses dummy value (WPA2PSK)
//	rv = wscBuildM1(radio->name, &p->wsc_frame, &len, (void **)&key,
//			a->almac, radio->band, 0x0020, 0);
//	if (!rv)
//		goto fail_p;
//
//	p->wsc_frame_size = len;
//	radio->autconfig.m1_size = len;
//
//	/* discard previous frame if it has not been used */
//	if (radio->autconfig.m1_frame)
//		free(radio->autconfig.m1_frame);
//	radio->autconfig.m1_frame = calloc(1, len);
//	if (!radio->autconfig.m1_frame)
//		goto fail_key;
//
//	memcpy(radio->autconfig.m1_frame, p->wsc_frame, len);
//
//	/* discard previous key if it has not been used */
//	if (radio->autconfig.key) {
//		free(radio->autconfig.key->key);
//		free(radio->autconfig.key);
//	}
//	radio->autconfig.key = key;
//
//	return p;
//fail_key:
//	free(key);
//fail_p:
//	map_free_tlv_cstruct((uint8_t *) p);
//	return NULL;
}

struct tlv_ch_scan_cap *agent_gen_ch_scan_cap(struct agent *a)
{
	return NULL;

/* TODO: README: @Lejla merge conflict when rebasing for prj-unish ---- please have a look */
//	struct tlv_ch_scan_cap *p;
//	int i;
//
//	if (a->num_radios <= 0)
//		return NULL;
//
//	p = (struct tlv_ch_scan_cap *) calloc(1, sizeof(*p));
//	if (!p)
//		return NULL;
//
//	p->tlv_type = MAP_TLV_CHANNEL_SCAN_CAPABILITY;
//	p->nbr_radios = a->num_radios;
//
//	p->radio = calloc(p->nbr_radios, sizeof(*p->radio));
//	if (!p->radio)
//		goto fail_p;
//
//	for (i = 0; i < p->nbr_radios; i++) {
//		struct wifi_radio_element *radio;
//		struct wifi_opclass_supported_element *opclass;
//		int j;
//
//		radio = a->radios + i;
//
//		memcpy(p->radio[i].radio_id, radio->macaddr, 6);
//		p->radio[i].on_boot = 0; // TODO: Dummy values
//		p->radio[i].scan_impact = 0x03; // TODO: Dummy values
//		p->radio[i].min_scan_interval = 30; // TODO: Dummy values
//		p->radio[i].nbr_op_classes = radio->num_supp_opclass;
//		if (p->radio[i].nbr_op_classes <= 0)
//			continue;
//
//		p->radio[i].op_class = calloc(p->radio[i].nbr_op_classes,
//				sizeof(*p->radio[i].op_class));
//		if (!p->radio[i].op_class)
//			continue;
//
//		for (j = 0; j < p->radio[i].nbr_op_classes; j++) {
//			int k;

/* README: TODO: @Lejla prior to rebase below */
//	struct tlv_ch_scan_cap *p;
//	int i;
//
//	if (a->num_radios <= 0)
//		return NULL;
//
//	p = (struct tlv_ch_scan_cap *) calloc(1, sizeof(*p));
//	if (!p)
//		return NULL;
//
//	p->tlv_type = MAP_TLV_CHANNEL_SCAN_CAPABILITY;
//	p->nbr_radios = a->num_radios;
//
//	p->radio = calloc(p->nbr_radios, sizeof(*p->radio));
//	if (!p->radio)
//		goto fail_p;
//
//	for (i = 0; i < p->nbr_radios; i++) {
//		struct wifi_radio_element *radio;
//		struct wifi_opclass_supported_element *opclass;
//		int j;
//
//		radio = a->radios + i;
//
//		memcpy(p->radio[i].radio_id, radio->macaddr, 6);
//		p->radio[i].on_boot = 0; // TODO: Dummy values
//		p->radio[i].scan_impact = 0x03; // TODO: Dummy values
//		p->radio[i].min_scan_interval = 30; // TODO: Dummy values
//		p->radio[i].nbr_op_classes = radio->num_supp_opclass;
//
//		if (p->radio[i].nbr_op_classes <= 0)
//			continue;
//
//		p->radio[i].op_class = calloc(p->radio[i].nbr_op_classes,
//				sizeof(*p->radio[i].op_class));
//		if (!p->radio[i].op_class)
//			continue;
//
//		for (j = 0; j < p->radio[i].nbr_op_classes; j++) {
//			int k;
//
//			opclass = radio->supp_opclass + j;
//			p->radio[i].op_class[j].op_class = opclass->id;
//			p->radio[i].op_class[j].nbr_ch = opclass->num_supported_channels; // Scan on all channels
//
//			if (p->radio[i].op_class[j].nbr_ch <= 0)
//				continue;
//
//			p->radio[i].op_class[j].ch = calloc(p->radio[i].op_class[j].nbr_ch,
//					sizeof(*p->radio[i].op_class[j].ch));
//			if (!p->radio[i].op_class[j].ch)
//				continue;
//
//			for (k = 0; k < p->radio[i].op_class[j].nbr_ch; k++)
//				p->radio[i].op_class[j].ch[k] = opclass->supp_chanlist[k].channel;
//		}
//	}
//
//	return p;
//fail_p:
//	map_free_tlv_cstruct((uint8_t *) p);
//	return NULL;
}

struct tlv_cac_cap *agent_gen_cac_cap(struct agent *a)
{
	return NULL;
//	struct tlv_cac_cap *p;
//	int i;
//
//	p = (struct tlv_cac_cap *) calloc(1, sizeof(*p));
//	if (!p)
//		return NULL;
//
//	p->tlv_type = MAP_TLV_CAC_CAPABILITY;
//	memcpy(p->country_code, a->radios[0].country_code, 2);
//	p->nbr_radios = a->num_radios;
//
//	p->radio_data = calloc(p->nbr_radios, sizeof(*p->radio_data));
//	if (!p->radio_data)
//		goto fail_p;
//
//	for (i = 0; i < p->nbr_radios; i++) {
//		struct wifi_radio_element *radio;
//		struct wifi_opclass_supported_element *opclass;
//		int j;
//
//		radio = a->radios + i;
//
//		memcpy(p->radio_data[i].radio_id, radio->macaddr, 6);
//		p->radio_data[i].nbr_cac_types = 1;
//
//		if (p->radio_data[i].nbr_cac_types <= 0)
//			continue;
//
//		p->radio_data[i].cac_data = calloc(p->radio_data[i].nbr_cac_types,
//				sizeof(*p->radio_data[i].cac_data));
//		if (!p->radio_data[i].cac_data)
//			continue;
//
//		for (j = 0; j < p->radio_data[i].nbr_cac_types; j++) {
//			int k;
//
//			p->radio_data[i].cac_data[j].cac_method_supported = CAC_CAP_METHOD_CONTI_CAC;
//			p->radio_data[i].cac_data[j].duration = 60; /* Default duration is 60, 600 for channels (120, 124 & 128) */
//			// TODO: Assumption, All the supporting op_class supported continuous CAC method,
//			// Currently no parmaeter/method to classify the same.
//			p->radio_data[i].cac_data[j].nbr_op_classes = radio->num_supp_opclass;
//
//			if (p->radio_data[i].cac_data[j].nbr_op_classes <= 0)
//				continue;
//
//			p->radio_data[i].cac_data[j].op_class_data =
//					calloc(radio->num_supp_opclass,
//					sizeof(*p->radio_data[i].cac_data[j].op_class_data));
//
//			if (!p->radio_data[i].cac_data[j].op_class_data)
//				continue;
//
//			for (k = 0; k < radio->num_supp_opclass; k++) {
//				int l;
//
//				opclass = radio->supp_opclass + k;
//				p->radio_data[i].cac_data[j].op_class_data[k].op_class = opclass->id;
//				p->radio_data[i].cac_data[j].op_class_data[k].nbr_ch = opclass->num_supported_channels;
//
//				if (opclass->num_supported_channels <= 0)
//					continue;
//
//				p->radio_data[i].cac_data[j].op_class_data[k].ch =
//						calloc(opclass->num_supported_channels, sizeof(struct supp_channel));
//
//				if (!p->radio_data[i].cac_data[j].op_class_data[k].ch)
//					continue;
//
//				for (l = 0; l < opclass->num_supported_channels; l++) {
//					uint8_t ch;
//
//					p->radio_data[i].cac_data[j].op_class_data[k].ch[l] = opclass->supp_chanlist[l].channel;
//
//					ch = p->radio_data[i].cac_data[j].op_class_data[k].ch[l];
//					if (ch == 120 || ch == 124 || ch == 128)
//						p->radio_data[i].cac_data[j].duration = 600;
//				}
//			}
//		}
//	}
//	return p;
//fail_p:
//	map_free_tlv_cstruct((uint8_t *) p);
//	return NULL;
}

struct tlv_metric_collection_interval *agent_gen_metric_collection_interval(struct agent *a)
{
	return NULL;
//	struct tlv_metric_collection_interval *p;
//
//	p = (struct tlv_metric_collection_interval *) calloc(1, sizeof(*p));
//	if (!p)
//		return NULL;
//
//	p->tlv_type = MAP_TLV_METRIC_COLLECTION_INTERVAL;
//	p->collection_interval = AP_COLLECTION_INTERVAL;
//
//	return p;
}

struct tlv_oper_ch_report *agent_gen_operate_channel_report(struct agent *a,
		struct cmdu_buff *cmdu, uint32_t radio_index)
{
	return NULL;
//	struct tlv_oper_ch_report *p;
//	struct wifi_radio_element *radio;
//	uint32_t j = 0;
//
//	radio = a->radios + radio_index;
//
//	p = (struct tlv_oper_ch_report *)calloc(1,
//		sizeof(struct tlv_oper_ch_report));
//	if (!p)
//		return NULL;
//
//	p->tlv_type = MAP_TLV_OPERATING_CHANNEL_REPORT;
//	memcpy(p->radio_id, radio->macaddr, 6);
//	p->op_ch_op_class_nr = 1;
//
//	if (p->op_ch_op_class_nr > 0)
//		p->op_ch_op_class = calloc(p->op_ch_op_class_nr,
//			sizeof(*p->op_ch_op_class));
//
//	if (!p->op_ch_op_class) {
//		fprintf(stderr, "|%s:%d| out of memory!\n", __func__, __LINE__);
//		p->op_ch_op_class_nr = 0;
//		return NULL;
//	}
//
//	for (j = 0; j < p->op_ch_op_class_nr; j++) {
//		p->op_ch_op_class[j].op_class = radio->current_opclass;
//		p->op_ch_op_class[j].channel = radio->current_channel;
//	}
//
//	/* current transmit power is the (operating class tx power) *
//	 *	(current_tx_power_percent)/100
//	 */
//	for (j = 0; j < radio->num_supp_opclass; j++) {
//		if (radio->supp_opclass[j].id == radio->current_opclass)
//			p->curr_tx_power =
//				radio->supp_opclass[j].max_txpower *
//					((radio->current_txpower_percent)/100);
//	}
//	return p;
}

struct tlv_ch_selection_resp *agent_gen_operate_channel_response(struct agent *a,
		struct cmdu_buff *cmdu, uint8_t *radio_recvd, uint8_t reason_code)
{
	return NULL;
//	struct tlv_ch_selection_resp *p;
//
//	p = (struct tlv_ch_selection_resp *)calloc(1,
//		sizeof(struct tlv_ch_selection_resp));
//
//	if (!p)
//		return NULL;
//
//	p->tlv_type = MAP_TLV_CHANNEL_SELECTION_RESPONSE;
//	memcpy(p->radio_id, radio_recvd, 6);
//	p->response_code = reason_code;
//
//	return p;
}

void agent_gen_radio_channel_preference(struct agent *a,
		struct tlv_channel_pref *p,
		uint32_t radio_index)
{
	return;
//	uint32_t j = 0, k = 0, count = 0, l = 0;
//	struct wifi_radio_element *radio = a->radios + radio_index;
//
//	trace("%s -----> parsing radio %s\n", __func__, radio->name);
//
//	memcpy(p->radio_id, radio->macaddr, 6);
//	p->ch_preference_op_class_nr = radio->num_supp_opclass;
//
//	if (p->ch_preference_op_class_nr > 0)
//		p->op_class = calloc(p->ch_preference_op_class_nr,
//				sizeof(*p->op_class));
//	if (!p->op_class) {
//		fprintf(stderr, "|%s:%d| out of memory!\n", __func__, __LINE__);
//		p->ch_preference_op_class_nr = 0;
//		return;
//	}
//
//	for (j = 0; j < p->ch_preference_op_class_nr; j++) {
//
//		p->op_class[j].op_class = radio->supp_opclass[j].id;
//		count = 0;
//
//		/* Here we fill all the channels that are not having max preference 15 */
//		for (k = 0; k < radio->supp_opclass[j].num_supported_channels; k++) {
//			if (radio->supp_opclass[j].supp_chanlist[k].pref != 0xff)
//				count++;
//		}
//		p->op_class[j].channel_nr = count;
//
//		if (p->op_class[j].channel_nr > 0) {
//			p->op_class[j].channel_list = calloc(p->op_class[j].channel_nr,
//					sizeof(*p->op_class[j].channel_list));
//
//			if (!p->op_class[j].channel_list) {
//				fprintf(stderr, "|%s:%d| out of memory!\n",
//							__func__, __LINE__);
//				p->op_class[j].channel_nr = 0;
//				return;
//			}
//			l = 0;
//
//			for (k = 0; k < radio->supp_opclass[j].num_supported_channels; k++) {
//				if (radio->supp_opclass[j].supp_chanlist[k].pref != 0xff) {
//					p->op_class[j].channel_list[l] =
//						radio->supp_opclass[j].supp_chanlist[k].channel;
//					p->op_class[j].preference =
//						radio->supp_opclass[j].supp_chanlist[k].pref;
//					l++;
//				}
//			}
//
//			p->op_class[j].preference_reason = 0x00;
//		} else {
//			p->op_class[j].channel_list = NULL;
//			p->op_class[j].preference = 0xff;
//			p->op_class[j].preference_reason = 0x00;
//		}
//	}
}

void agent_gen_radio_restrict_channel(struct agent *a,
		struct tlv_radio_oper_restrict *p,
		uint32_t radio_index)
{
	return NULL;
//	uint32_t j, k, l, m;
//	struct wifi_radio_element *radio = a->radios + radio_index;
//
//	trace("%s -----> parsing radio %s\n", __func__, radio->name);
//
//	memcpy(p->radio_id, radio->macaddr, 6);
//	p->op_restricted_op_class_nr = 1;
//
//	if (p->op_restricted_op_class_nr > 0)
//		p->restricted_op_class = calloc(p->op_restricted_op_class_nr,
//			sizeof(*p->restricted_op_class));
//	if (!p->restricted_op_class) {
//		fprintf(stderr, "|%s:%d| out of memory!\n", __func__, __LINE__);
//		p->op_restricted_op_class_nr = 0;
//		return;
//	}
//
//	for (j = 0, m = 0; j < radio->num_supp_opclass; j++) {
//		if (radio->supp_opclass[j].id != radio->current_opclass)
//			continue;
//		p->restricted_op_class[m].op_class = radio->current_opclass;
//		p->restricted_op_class[m].channel_nr = (radio->supp_opclass[j].num_supported_channels) - 1;
//
//		if (p->restricted_op_class[m].channel_nr > 0)
//			p->restricted_op_class[m].restricted_channels =
//					calloc(p->restricted_op_class[j].channel_nr,
//						sizeof(*p->restricted_op_class[m].restricted_channels));
//
//		if (!p->restricted_op_class[m].restricted_channels) {
//			fprintf(stderr, "|%s:%d| out of memory!\n", __func__, __LINE__);
//			p->restricted_op_class[m].channel_nr = 0;
//			return;
//		}
//
//		for (k = 0, l = 0; k <  radio->supp_opclass[j].num_supported_channels; k++) {
//			if (radio->supp_opclass[j].supp_chanlist[k].channel == radio->current_channel)
//				continue;
//			p->restricted_op_class[m].restricted_channels[l].channel =
//				radio->supp_opclass[j].supp_chanlist[k].channel;
//			p->restricted_op_class[m].restricted_channels[l].min_freq_sep = 0; //TODO dummy value
//			l++;
//		}
//		m++;
//	}
}

void agent_gen_cac_comp_report(struct agent *a,
		struct tlv_cac_complete_report *p)
{
	return;
//	uint32_t j;
//	struct wifi_radio_element *radio = NULL;
//
//	trace("%s -----> Inside\n", __func__);
//	p->nbr_radios = a->num_radios;
//
//	if (p->nbr_radios > 0)
//		p->radio_data = calloc(p->nbr_radios,
//					sizeof(*p->radio_data));
//
//	if (!p->radio_data) {
//		fprintf(stderr, "|%s:%d| out of memory!\n", __func__, __LINE__);
//		p->nbr_radios = 0;
//		return;
//	}
//
//	for (j = 0; j < a->num_radios; j++) {
//		radio = a->radios + j;
//		memcpy(p->radio_data[j].radio_id, radio->macaddr, 6);
//
//		p->radio_data[j].op_class = 0x01;       //dummy value TODO
//		p->radio_data[j].ch = 0x01;     // dummy value TODO
//
//		p->radio_data[j].completion_status = 0x05;// dummy value TODO
//		p->radio_data[j].nbr_pairs = 0; //dummy value TODO
//	}
}

int agent_gen_tlv_error_code(struct agent *a,
	struct cmdu_buff *frm, uint8_t *macaddr, uint8_t reason_code)
{
	struct tlv *t;
	struct tlv_error_code *data;

	t = cmdu_reserve_tlv(frm, 256);
	if (!t)
		return -1;

	t->type = MAP_TLV_ERROR_CODE;
	t->len = 7;

	data->reason = reason_code;
	data = (struct tlv_error_code *) t->data;
	if (macaddr)
		memcpy(data->macaddr, macaddr, 6);

	if (cmdu_put_tlv(frm, t)) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int agent_gen_al_mac(struct agent *a, struct cmdu_buff *frm, uint8_t *macaddr)
{
	struct tlv *t;
	struct tlv_aladdr *data;

	t = cmdu_reserve_tlv(frm, 256);
	if (!t)
		return -1;

	t->type = TLV_TYPE_AL_MAC_ADDRESS_TYPE;
	t->len = 6;

	data = (struct tlv_aladdr *) t->data;
	memcpy(data->macaddr, macaddr, 6);

	if (cmdu_put_tlv(frm, t)) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int agent_gen_macaddr(struct agent *a, struct cmdu_buff *frm, uint8_t *macaddr)
{
	struct tlv *t;
	struct tlv_macaddr *data;

	t = cmdu_reserve_tlv(frm, 256);
	if (!t)
		return -1;

	t->type = TLV_TYPE_MAC_ADDRESS_TYPE;
	t->len = 6;

	data = (struct tlv_macaddr *) t->data;
	memcpy(data->macaddr, macaddr, 6);

	if (cmdu_put_tlv(frm, t)) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int agent_gen_supported_service(struct agent *a, struct cmdu_buff *frm, uint8_t service)
{
	struct tlv *t;
	int ret;

	t = cmdu_reserve_tlv(frm, 256);
	if (!t)
		return -1;

	t->type = MAP_TLV_SUPPORTED_SERVICE;
	t->len = 2;
	t->data[0] = 0x1;
	t->data[1] = service;

	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int agent_gen_searched_service(struct agent *a, struct cmdu_buff *frm, uint8_t service)
{
	struct tlv *t;
	int ret;

	t = cmdu_reserve_tlv(frm, 256);
	if (!t)
		return -1;

	t->type = MAP_TLV_SEARCHED_SERVICE;
	t->len = 2;
	t->data[0] = 0x1;
	t->data[1] = service;

	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int agent_gen_map_profile(struct agent *a, struct cmdu_buff *frm, uint8_t profile)
{
	struct tlv *t;
	struct tlv_map_profile *data;
	int ret;

	t = cmdu_reserve_tlv(frm, 256);
	if (!t)
		return -1;

	t->type = MAP_TLV_MULTIAP_PROFILE;
	t->len = 1;
	data = (struct tlv_map_profile *) t->data;
	data->profile = profile;

	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

struct tlv_steer_btm_report *agent_gen_steer_btm_report(struct agent *a,
		uint8_t *target_bssid, uint8_t *src_bssid,
		uint8_t *sta, uint8_t status_code)
{
	return NULL;
//	struct tlv_steer_btm_report *p;
//
//	p = (struct tlv_steer_btm_report *)calloc(1,
//		sizeof(struct tlv_steer_btm_report));
//
//	if (!p)
//		return NULL;
//
//	p->tlv_type = MAP_TLV_STEERING_BTM_REPORT;
//	memcpy(p->bssid, src_bssid, 6);
//	p->status_code = status_code;
//
//	if (p->status_code == 0x00)
//		memcpy(p->target_bssid, target_bssid, 6);
//
//	memcpy(p->sta_mac_addr, sta, 6);
//
//	return p;
}

/**
 * band -
 *	0x00 2.4GHz
 *	0x01 5GHz
 *	0x02 60GHz
 */
int agent_gen_autoconf_freq_band(struct agent *a, struct cmdu_buff *frm,
		uint8_t band)
{
	struct tlv *t;
	struct tlv_autoconfig_band *data;
	int ret;

	t = cmdu_reserve_tlv(frm, 256);
	if (!t)
		return -1;

	t->type = TLV_TYPE_AUTOCONFIG_FREQ_BAND;
	t->len = 1;
	data = (struct tlv_autoconfig_band *) t->data;
	data->band = band;

	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int agent_gen_searched_role(struct agent *a, struct cmdu_buff *frm,
		uint8_t role)
{
	struct tlv *t;
	struct tlv_searched_role *data;
	int ret;

	t = cmdu_reserve_tlv(frm, 256);
	if (!t)
		return -1;

	t->type = TLV_TYPE_SEARCHED_ROLE;
	t->len = 1;
	data = (struct tlv_searched_role *) t->data;
	data->role = role;

	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

struct tlv_radio_metrics *agent_gen_radio_metrics(struct agent *a,
		int radio_index)
{
	return NULL;
//	struct tlv_radio_metrics *p;
//	struct wifi_radio_element *radio = a->radios + radio_index;
//
//	p = (struct tlv_radio_metrics *)calloc(1, sizeof(*p));
//	if (!p)
//		return NULL;
//
//	p->tlv_type = MAP_TLV_RADIO_METRICS;
//	memcpy(p->radio_id, radio->macaddr, 6);
//	p->noise = rssi_to_rcpi(radio->anpi);
//	p->transmit = radio->tx_utilization;
//	p->receive_self = radio->rx_utilization;
//	p->receive_other = radio->other_utilization;
//
//	return p;
}

struct tlv_ap_metrics *agent_gen_ap_metrics(struct agent *a,
		int radio_index, int bss_index)
{
	return NULL;
//	struct tlv_ap_metrics *p;
//	struct wifi_radio_element *radio = a->radios + radio_index;
//	struct wifi_bss_element *bss = radio->bsslist + bss_index;
//
//	p = (struct tlv_ap_metrics *)calloc(1, sizeof(*p));
//	if (!p)
//		return NULL;
//
//	p->tlv_type = MAP_TLV_AP_METRICS;
//	memcpy(p->bssid, bss->bssid, 6);
//	if (bss->is_ac_be) {
//		p->is_ac_be = bss->is_ac_be;
//		memcpy(p->service_param_info_be, bss->est_wmm_be, 3);
//	}
//	if (bss->is_ac_bk) {
//		p->is_ac_bk = bss->is_ac_bk;
//		memcpy(p->service_param_info_bk, bss->est_wmm_bk, 3);
//	}
//	if (bss->is_ac_vo) {
//		p->is_ac_vo = bss->is_ac_vo;
//		memcpy(p->service_param_info_vo, bss->est_wmm_vo, 3);
//	}
//	if (bss->is_ac_vi) {
//		p->is_ac_vi = bss->is_ac_vi;
//		memcpy(p->service_param_info_vi, bss->est_wmm_vi, 3);
//	}
//
//	return p;
}

struct tlv_ap_ext_metrics *agent_gen_ap_ext_metrics(struct agent *a,
		int radio_index, int bss_index)
{
	return NULL;
//	struct tlv_ap_ext_metrics *p;
//	struct wifi_radio_element *radio = a->radios + radio_index;
//	struct wifi_bss_element *bss = radio->bsslist + bss_index;
//
//	p = (struct tlv_ap_ext_metrics *)calloc(1, sizeof(*p));
//	if (!p)
//		return NULL;
//
//	p->tlv_type = MAP_TLV_AP_EXTENDED_METRICS;
//	memcpy(p->bssid, bss->bssid, 6);
//	p->uni_bytes_sent = bss->tx_ucast_bytes;
//	p->uni_bytes_recv = bss->rx_ucast_bytes;
//	p->multi_bytes_sent = bss->tx_mcast_bytes;
//	p->multi_bytes_recv = bss->rx_mcast_bytes;
//	p->bro_bytes_sent = bss->tx_bcast_bytes;
//	p->bro_bytes_recv = bss->rx_bcast_bytes;
//
//	return p;
}

struct tlv_assoc_sta_traffic_stats *agent_gen_assoc_sta_traffic_stats(
		struct agent *a, struct sta *s)
{
	return NULL;
//	struct tlv_assoc_sta_traffic_stats *p;
//
//	p = (struct tlv_assoc_sta_traffic_stats *)calloc(1, sizeof(*p));
//	if (!p)
//		return NULL;
//
//	p->tlv_type = MAP_TLV_ASSOCIATED_STA_TRAFFIC_STATS;
//	memcpy(p->addr, s->macaddr, 6);
//	p->bytes_sent = s->tx_bytes;
//	p->bytes_received = s->rx_bytes;
//	p->packets_sent = s->tx_pkts;
//	p->packets_received = s->rx_pkts;
//	p->tx_packets_err = s->tx_fail_pkts;
//	p->rx_packets_err = s->rx_fail_pkts;
//
//	return p;
}

struct tlv_assoc_sta_link_metrics *agent_gen_assoc_sta_link_metrics(
		struct agent *a, struct sta *s, uint8_t *bssid)
{
	return NULL;
//	int i;
//	struct tlv_assoc_sta_link_metrics *p;
//
//	p = (struct tlv_assoc_sta_link_metrics *)calloc(1, sizeof(*p));
//	if (!p)
//		return NULL;
//
//	p->tlv_type = MAP_TLV_ASSOCIATED_STA_LINK_METRICS;
//	memcpy(p->addr, s->macaddr, 6);
//	/* Reported BSS for specific STA */
//	p->bssid_nr = 1;
//	p->sta_link_metrics_bssid = calloc(p->bssid_nr, sizeof(*p->sta_link_metrics_bssid));
//	if (p->sta_link_metrics_bssid) {
//		for (i = 0; i < p->bssid_nr; i++) {
//			memcpy(p->sta_link_metrics_bssid[i].bssid, bssid, 6);
//			p->sta_link_metrics_bssid[i].time_delta = s->connected_ms;
//			p->sta_link_metrics_bssid[i].dl_mac_data_rate = s->rx_thput;
//			p->sta_link_metrics_bssid[i].ul_mac_data_rate = s->tx_thput;
//			p->sta_link_metrics_bssid[i].ul_rcpi = s->rssi[0];
//		}
//	}
//
//	return p;
}

struct tlv_assoc_sta_ext_link_metric *agent_gen_assoc_sta_ext_link_metric(
		struct agent *a, struct sta *s, uint8_t *bssid)
{
	return NULL;
//	int i;
//	struct tlv_assoc_sta_ext_link_metric *p;
//
//	p = (struct tlv_assoc_sta_ext_link_metric *)calloc(1, sizeof(*p));
//	if (!p)
//		return NULL;
//
//	p->tlv_type = MAP_TLV_ASSOCIATED_STA_EXT_LINK_METRICS;
//	memcpy(p->mac, s->macaddr, 6);
//	/* Reported BSS for specific STA */
//	p->nbr_bssid = 1;
//	p->data = calloc(p->nbr_bssid, sizeof(*p->data));
//	if (p->data) {
//		for (i = 0; i < p->nbr_bssid; i++) {
//			memcpy(p->data[i].bssid, bssid, 6);
//			p->data[i].last_data_dwn_rate = s->rx_rate;
//			p->data[i].last_data_up_rate = s->tx_rate;
//			p->data[i].uti_recv = s->rx_airtime;
//			p->data[i].uti_transmit = s->tx_airtime;
//		}
//	}
//
//	return p;
}

struct tlv_ap_radio_identifier *agent_gen_ap_radio_identifier(
		struct agent *a, uint8_t *radio_id)
{
	return NULL;
//	struct tlv_ap_radio_identifier *p;
//
//	p = calloc(1, sizeof(*p));
//	if (!p)
//		return NULL;
//
//	p->tlv_type = MAP_TLV_AP_RADIO_IDENTIFIER;
//	memcpy(p->radio_id, radio_id, 6);
//
//	return p;
}

struct tlv_source_info *agent_gen_source_info(
		struct agent *a, uint8_t *mac)
{
	return NULL;
//	struct tlv_source_info *p;
//
//	if (!mac)
//		return NULL;
//
//	p = calloc(1, sizeof(*p));
//	if (!p)
//		return NULL;
//
//	p->tlv_type = MAP_TLV_SOURCE_INFO;
//	memcpy(p->mac, mac, 6);
//	return p;
}

struct tlv_tunnel_msg_type *agent_gen_tunnel_msg_type(
		struct agent *a, uint8_t protocol)
{
	return NULL;
//	struct tlv_tunnel_msg_type *p;
//
//	p = calloc(1, sizeof(*p));
//	if (!p)
//		return NULL;
//
//	p->tlv_type = MAP_TLV_TUNNELED_MSG_TYPE;
//	p->tunnel_protocol_type = protocol;
//	return p;
}

struct tlv_tunneled *agent_gen_tunneled(struct agent *a,
		int frame_len, uint8_t *frame_body)
{
	return NULL;
//	struct tlv_tunneled *p;
//
//	if ((!frame_body) || (frame_len <= 0))
//		return NULL;
//
//	p = calloc(1, sizeof(*p));
//	if (!p)
//		return NULL;
//
//	p->tlv_type = MAP_TLV_TUNNELED;
//	p->tlv_len = frame_len;
//	p->frame_body = calloc(frame_len, sizeof(uint8_t));
//	if (!p->frame_body) {
//		free(p);
//		return NULL;
//	}
//
//	memcpy(p->frame_body, frame_body, frame_len);
//	return p;
}

int fill_steering_policy_from_tlv(struct agent *a,
		struct tlv_steering_policy *p,
		struct uci_context *ctx, struct uci_package *pkg)
{
	return 0;
//	int ret, i;
//	struct uci_element *e;
//	struct uci_ptr ptr;
//	char buf[64] = {0};
//
//	for (i = 0; i < p->control_policy_radio_nr; i++) {
//		int j, k;
//		int radio_index;
//		struct wifi_radio_element *radio;
//		int ifs_index = -1;
//
//		radio_index = get_radio_index(a, p->control_policy[i].radio_id);
//		if (radio_index == -1)
//			continue;
//
//		radio = a->radios + radio_index;
//		for (j = 0; j < WIFI_DEVICE_MAX_NUM; j++) {
//			if (!strcmp(a->ifs[j].radio, radio->name)) {
//				ifs_index = j;
//				break;
//			}
//		}
//
//		if (ifs_index == -1)
//			continue;
//
//		/* add the configuration in each iface section for specific radio */
//		for (k = 0; k < WIFI_DEVICE_MAX_NUM; k++) {
//			uci_foreach_element(&pkg->sections, e) {
//				char iface_name[16] = {0};
//				struct uci_section *s = uci_to_section(e);
//				struct uci_element *e1;
//
//				if (strcmp(s->type, "fh-iface"))
//					continue;
//
//				memset(buf, 0, sizeof(buf));
//				snprintf(buf, sizeof(buf) - 1, "%s.%s.ifname",
//						pkg->e.name, s->e.name);
//				ret = uci_lookup_ptr(ctx, &ptr, buf, true);
//				if (ptr.value && (ret != UCI_OK)) {
//					fprintf(stderr, "value not found\n");
//					continue;
//				}
//
//				e1 = ptr.last;
//				if (e1->type == UCI_TYPE_OPTION)
//					strncpy(iface_name, ptr.o->v.string, 15);
//
//				if (strcmp(iface_name, a->ifs[ifs_index].iface[k].name))
//					continue;
//
//				/* Add the policy config params */
//				memset(buf, 0, sizeof(buf));
//				snprintf(buf, sizeof(buf) - 1,
//						"%s.%s.policy=%d",
//						pkg->e.name, s->e.name,
//						p->control_policy[i].steering_policy);
//				ret = uci_lookup_ptr(ctx, &ptr, buf, true);
//				if (ret != UCI_OK)
//					return -1;
//
//				uci_set(ctx, &ptr);
//				uci_save(ctx, ptr.p);
//
//				memset(buf, 0, sizeof(buf));
//				snprintf(buf, sizeof(buf) - 1,
//						"%s.%s.util_threshold=%d",
//						pkg->e.name, s->e.name,
//						p->control_policy[i].channel_utilization_thres);
//				ret = uci_lookup_ptr(ctx, &ptr, buf, true);
//				if (ret != UCI_OK)
//					return -1;
//
//				uci_set(ctx, &ptr);
//				uci_save(ctx, ptr.p);
//
//				memset(buf, 0, sizeof(buf));
//				snprintf(buf, sizeof(buf) - 1,
//						"%s.%s.rcpi_threshold=%d",
//						pkg->e.name, s->e.name,
//						p->control_policy[i].rcpi_steering_thres);
//				ret = uci_lookup_ptr(ctx, &ptr, buf, true);
//				if (ret != UCI_OK)
//					return -1;
//
//				uci_set(ctx, &ptr);
//				uci_save(ctx, ptr.p);
//
//				break;
//			}
//		}
//	}
//
//	return 0;
}

/* for tlv_steering_policy:
 * num_radios = 1 && radio_id == 'ff:ff:ff:ff:ff:ff'
 * Means the config need to apply for all fh-iface section;
 */
int fill_steering_policy_all(struct agent *a,
		struct tlv_steering_policy *p,
		struct uci_context *ctx, struct uci_package *pkg)
{
	return 0;
//	int ret, i;
//	struct uci_element *e;
//	struct uci_ptr ptr;
//	char buf[64] = {0};
//
//	/* add the configuration in each iface section */
//	i = 0;
//	uci_foreach_element(&pkg->sections, e) {
//		struct uci_section *s = uci_to_section(e);
//
//		if (strcmp(s->type, "fh-iface"))
//			continue;
//
//		/* Add the policy config params */
//		memset(buf, 0, sizeof(buf));
//		snprintf(buf, sizeof(buf) - 1,
//				"%s.%s.policy=%d",
//				pkg->e.name, s->e.name,
//				p->control_policy[i].steering_policy);
//		ret = uci_lookup_ptr(ctx, &ptr, buf, true);
//		if (ret != UCI_OK)
//			return -1;
//
//		uci_set(ctx, &ptr);
//		uci_save(ctx, ptr.p);
//
//		memset(buf, 0, sizeof(buf));
//		snprintf(buf, sizeof(buf) - 1,
//				"%s.%s.util_threshold=%d",
//				pkg->e.name, s->e.name,
//				p->control_policy[i].channel_utilization_thres);
//		ret = uci_lookup_ptr(ctx, &ptr, buf, true);
//		if (ret != UCI_OK)
//			return -1;
//
//		uci_set(ctx, &ptr);
//		uci_save(ctx, ptr.p);
//
//		memset(buf, 0, sizeof(buf));
//		snprintf(buf, sizeof(buf) - 1,
//				"%s.%s.rcpi_threshold=%d",
//				pkg->e.name, s->e.name,
//				p->control_policy[i].rcpi_steering_thres);
//		ret = uci_lookup_ptr(ctx, &ptr, buf, true);
//		if (ret != UCI_OK)
//			return -1;
//
//		uci_set(ctx, &ptr);
//		uci_save(ctx, ptr.p);
//	}
//
//	return 0;
}

int agent_fill_steering_policy(struct agent *a,
		struct tlv_steering_policy *p,
		struct uci_context *ctx, struct uci_package *pkg)
{
	return 0;
//	int ret, i;
//	struct uci_element *e;
//	struct uci_ptr ptr;
//	char buf[64] = {0};
//	char addr[18] = {0};
//	uint8_t generic_id[6] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
//
//	/* Add exclude list & btm exclude list in 'agent' section */
//	uci_foreach_element(&pkg->sections, e) {
//		struct uci_section *s = uci_to_section(e);
//
//		if (strcmp(s->type, "agent"))
//			continue;
//
//		for (i = 0; i < p->local_disallowed_sta_nr; i++) {
//			bool is_entry = false;
//			struct uci_element *e1;
//			struct uci_option *o;
//
//			memset(addr, 0, sizeof(addr));
//			hwaddr_ntoa(p->local_disallowed_sta_macs[i].addr, addr);
//
//			memset(buf, 0, sizeof(buf));
//			snprintf(buf, sizeof(buf) - 1,
//					"%s.%s.%s", pkg->e.name,
//					s->e.name, "steer_exclude");
//			ret = uci_lookup_ptr(ctx, &ptr, buf, true);
//			if (ret != UCI_OK)
//				return -1;
//
//			o = ptr.o;
//			if ((ptr.flags & UCI_LOOKUP_COMPLETE) &&
//					(o->type == UCI_TYPE_LIST)) {
//				uci_foreach_element(&o->v.list, e1) {
//					if (!strncmp(e1->name, addr, sizeof(addr) - 1)) {
//						is_entry = true;
//						break;
//					}
//				}
//			}
//
//			/* skip, entry already available */
//			if (is_entry)
//				continue;
//
//			memset(buf, 0, sizeof(buf));
//			snprintf(buf, sizeof(buf) - 1,
//					"%s.%s.steer_exclude=%s",
//					pkg->e.name, s->e.name, addr);
//			ret = uci_lookup_ptr(ctx, &ptr, buf, true);
//			if (ret != UCI_OK)
//				return -1;
//
//			uci_add_list(ctx, &ptr);
//			uci_save(ctx, ptr.p);
//		}
//
//		for (i = 0; i < p->btm_disallowed_sta_nr; i++) {
//			bool is_entry = false;
//			struct uci_element *e1;
//			struct uci_option *o;
//
//			memset(addr, 0, sizeof(addr));
//			hwaddr_ntoa(p->btm_disallowed_sta_macs[i].addr, addr);
//
//			memset(buf, 0, sizeof(buf));
//			snprintf(buf, sizeof(buf) - 1,
//					"%s.%s.%s", pkg->e.name,
//					s->e.name, "steer_exclude_btm");
//			ret = uci_lookup_ptr(ctx, &ptr, buf, true);
//			if (ret != UCI_OK)
//				return -1;
//
//			o = ptr.o;
//			if ((ptr.flags & UCI_LOOKUP_COMPLETE) &&
//					(o->type == UCI_TYPE_LIST)) {
//				uci_foreach_element(&o->v.list, e1) {
//					if (!strncmp(e1->name, addr, sizeof(addr) - 1)) {
//						is_entry = true;
//						break;
//					}
//				}
//			}
//
//			/* skip, entry already available */
//			if (is_entry)
//				continue;
//
//			memset(buf, 0, sizeof(buf));
//			snprintf(buf, sizeof(buf) - 1,
//					"%s.%s.steer_exclude_btm=%s",
//					pkg->e.name, s->e.name, addr);
//			ret = uci_lookup_ptr(ctx, &ptr, buf, true);
//			if (ret != UCI_OK)
//				return -1;
//
//			uci_add_list(ctx, &ptr);
//			uci_save(ctx, ptr.p);
//		}
//
//		break;
//	}
//
//	if ((p->control_policy_radio_nr == 1) &&
//			!memcmp(p->control_policy[0].radio_id, generic_id, 6)) {
//		fill_steering_policy_all(a, p, ctx, pkg);
//	} else
//		fill_steering_policy_from_tlv(a, p, ctx, pkg);
//
//	return 0;
}

int fill_metric_report_policy_from_tlv(struct agent *a,
		struct tlv_metric_report_policy *p, struct uci_context *ctx,
		struct uci_package *pkg)
{
	return 0;
//	int ret, i;
//	struct uci_element *e;
//	struct uci_ptr ptr;
//	char buf[64] = {0};
//
//	/* Add radio specific params in fh-iface section */
//	for (i = 0; i < p->metric_reporting_policy_radio_nr; i++) {
//		int j, k;
//		int ifs_index = -1;
//		int radio_index;
//		struct wifi_radio_element *radio;
//
//		radio_index = get_radio_index(a,
//				p->metric_reporting_policy[i].radio_id);
//		if (radio_index == -1)
//			continue;
//
//		radio = a->radios + radio_index;
//		for (j = 0; j < WIFI_DEVICE_MAX_NUM; j++) {
//			if (!strcmp(a->ifs[j].radio, radio->name)) {
//				ifs_index = j;
//				break;
//			}
//		}
//
//		if (ifs_index == -1)
//			continue;
//
//		/* add configuration in each iface section for specific radio */
//		for (k = 0; k < WIFI_DEVICE_MAX_NUM; k++) {
//			uci_foreach_element(&pkg->sections, e) {
//				char iface_name[16] = {0};
//				struct uci_section *s = uci_to_section(e);
//				struct uci_element *e1;
//
//				if (strcmp(s->type, "fh-iface"))
//					continue;
//
//				memset(buf, 0, sizeof(buf));
//				snprintf(buf, sizeof(buf) - 1, "%s.%s.ifname",
//						pkg->e.name, s->e.name);
//				ret = uci_lookup_ptr(ctx, &ptr, buf, true);
//				if (ptr.value && (ret != UCI_OK)) {
//					fprintf(stderr, "value not found\n");
//					continue;
//				}
//
//				e1 = ptr.last;
//				if (e1->type == UCI_TYPE_OPTION)
//					strncpy(iface_name, ptr.o->v.string, 15);
//
//				if (strcmp(iface_name, a->ifs[ifs_index].iface[k].name))
//					continue;
//
//				/* Add the policy config params */
//				memset(buf, 0, sizeof(buf));
//				snprintf(buf, sizeof(buf) - 1,
//						"%s.%s.report_rcpi_threshold=%d",
//						pkg->e.name, s->e.name,
//						p->metric_reporting_policy[i].rcpi_thres);
//				ret = uci_lookup_ptr(ctx, &ptr, buf, true);
//				if (ret != UCI_OK)
//					return -1;
//
//				uci_set(ctx, &ptr);
//				uci_save(ctx, ptr.p);
//
//				memset(buf, 0, sizeof(buf));
//				snprintf(buf, sizeof(buf) - 1,
//						"%s.%s.rcpi_hysteresis_margin=%d",
//						pkg->e.name, s->e.name,
//						p->metric_reporting_policy[i].rcpi_hysteresis_margin);
//				ret = uci_lookup_ptr(ctx, &ptr, buf, true);
//				if (ret != UCI_OK)
//					return -1;
//
//				uci_set(ctx, &ptr);
//				uci_save(ctx, ptr.p);
//
//				memset(buf, 0, sizeof(buf));
//				snprintf(buf, sizeof(buf) - 1,
//						"%s.%s.report_util_threshold=%d",
//						pkg->e.name, s->e.name,
//						p->metric_reporting_policy[i].channel_utilization_thres);
//				ret = uci_lookup_ptr(ctx, &ptr, buf, true);
//				if (ret != UCI_OK)
//					return -1;
//
//				uci_set(ctx, &ptr);
//				uci_save(ctx, ptr.p);
//
//				memset(buf, 0, sizeof(buf));
//				snprintf(buf, sizeof(buf) - 1,
//						"%s.%s.include_sta_stats=%d",
//						pkg->e.name, s->e.name,
//						p->metric_reporting_policy[i].is_assoc_sta_traffic_stats);
//				ret = uci_lookup_ptr(ctx, &ptr, buf, true);
//				if (ret != UCI_OK)
//					return -1;
//
//				uci_set(ctx, &ptr);
//				uci_save(ctx, ptr.p);
//
//				memset(buf, 0, sizeof(buf));
//				snprintf(buf, sizeof(buf) - 1,
//						"%s.%s.include_sta_metric=%d",
//						pkg->e.name, s->e.name,
//						p->metric_reporting_policy[i].is_assoc_sta_link_metrics);
//				ret = uci_lookup_ptr(ctx, &ptr, buf, true);
//				if (ret != UCI_OK)
//					return -1;
//
//				uci_set(ctx, &ptr);
//				uci_save(ctx, ptr.p);
//
//				break;
//			}
//		}
//
//	}
//
//	return 0;
}

/* for metric_reporting_policy_tlv:
 * num_radio = 1 && radio_id == ff:ff:ff:ff:ff:ff;
 * config need to apply on all fh-iface section.
 */
int fill_metric_report_policy_all(struct agent *a,
		struct tlv_metric_report_policy *p, struct uci_context *ctx,
		struct uci_package *pkg)
{
	return 0;
//	int ret, i;
//	struct uci_element *e;
//	struct uci_ptr ptr;
//	char buf[64] = {0};
//
//	/* add configuration in each iface section */
//	i = 0;
//	uci_foreach_element(&pkg->sections, e) {
//		struct uci_section *s = uci_to_section(e);
//
//		if (strcmp(s->type, "fh-iface"))
//			continue;
//
//		/* Add the policy config params */
//		memset(buf, 0, sizeof(buf));
//		snprintf(buf, sizeof(buf) - 1,
//				"%s.%s.report_rcpi_threshold=%d",
//				pkg->e.name, s->e.name,
//				p->metric_reporting_policy[i].rcpi_thres);
//		ret = uci_lookup_ptr(ctx, &ptr, buf, true);
//		if (ret != UCI_OK)
//			return -1;
//
//		uci_set(ctx, &ptr);
//		uci_save(ctx, ptr.p);
//
//		memset(buf, 0, sizeof(buf));
//		snprintf(buf, sizeof(buf) - 1,
//				"%s.%s.rcpi_hysteresis_margin=%d",
//				pkg->e.name, s->e.name,
//				p->metric_reporting_policy[i].rcpi_hysteresis_margin);
//		ret = uci_lookup_ptr(ctx, &ptr, buf, true);
//		if (ret != UCI_OK)
//			return -1;
//
//		uci_set(ctx, &ptr);
//		uci_save(ctx, ptr.p);
//
//		memset(buf, 0, sizeof(buf));
//		snprintf(buf, sizeof(buf) - 1,
//				"%s.%s.report_util_threshold=%d",
//				pkg->e.name, s->e.name,
//				p->metric_reporting_policy[i].channel_utilization_thres);
//		ret = uci_lookup_ptr(ctx, &ptr, buf, true);
//		if (ret != UCI_OK)
//			return -1;
//
//		uci_set(ctx, &ptr);
//		uci_save(ctx, ptr.p);
//
//		memset(buf, 0, sizeof(buf));
//		snprintf(buf, sizeof(buf) - 1,
//				"%s.%s.include_sta_stats=%d",
//				pkg->e.name, s->e.name,
//				p->metric_reporting_policy[i].is_assoc_sta_traffic_stats);
//		ret = uci_lookup_ptr(ctx, &ptr, buf, true);
//		if (ret != UCI_OK)
//			return -1;
//
//		uci_set(ctx, &ptr);
//		uci_save(ctx, ptr.p);
//
//		memset(buf, 0, sizeof(buf));
//		snprintf(buf, sizeof(buf) - 1,
//				"%s.%s.include_sta_metric=%d",
//				pkg->e.name, s->e.name,
//				p->metric_reporting_policy[i].is_assoc_sta_link_metrics);
//		ret = uci_lookup_ptr(ctx, &ptr, buf, true);
//		if (ret != UCI_OK)
//			return -1;
//
//		uci_set(ctx, &ptr);
//		uci_save(ctx, ptr.p);
//
//	}
//
//	return 0;
}


int agent_fill_metric_report_policy(struct agent *a,
		struct tlv_metric_report_policy *p, struct uci_context *ctx,
		struct uci_package *pkg)
{
	return 0;
//	int ret;
//	struct uci_element *e;
//	struct uci_ptr ptr;
//	char buf[64] = {0};
//	bool is_section_found = false;
//	struct uci_section *s;
//	uint8_t generic_id[6] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
//
//	uci_foreach_element(&pkg->sections, e) {
//		s = uci_to_section(e);
//
//		if (!strcmp(s->type, "policy")) {
//			is_section_found = true;
//			break;
//		}
//	}
//
//	if (!is_section_found) {
//		/* add a new section 'policy' */
//		ret = uci_add_section(ctx, pkg, "policy", &s);
//		if (ret != UCI_OK)
//			return -1;
//
//		uci_save(ctx, pkg);
//	}
//
//	memset(buf, 0, sizeof(buf));
//	snprintf(buf, sizeof(buf) - 1,
//			"%s.%s.report_interval=%d",
//			pkg->e.name, s->e.name, p->interval);
//	ret = uci_lookup_ptr(ctx, &ptr, buf, true);
//	if (ret != UCI_OK)
//		return -1;
//
//	uci_set(ctx, &ptr);
//	uci_save(ctx, ptr.p);
//
//	if ((p->metric_reporting_policy_radio_nr == 1) &&
//			!memcmp(p->metric_reporting_policy[0].radio_id, generic_id, 6)) {
//		fill_metric_report_policy_all(a, p, ctx, pkg);
//	} else
//		fill_metric_report_policy_from_tlv(a, p, ctx, pkg);
//
//	return 0;
}

int agent_fill_8021q_setting(struct agent *a,
		struct tlv_default_8021q_settings *p, struct uci_context *ctx,
		struct uci_package *pkg)
{
	return 0;
//	int ret;
//	struct uci_element *e;
//	struct uci_ptr ptr;
//	char buf[64] = {0};
//	struct uci_section *s;
//	bool is_section_found = false;
//
//	uci_foreach_element(&pkg->sections, e) {
//		s = uci_to_section(e);
//
//		if (!strcmp(s->type, "policy")) {
//			is_section_found = true;
//			break;
//		}
//	}
//
//	if (!is_section_found) {
//		/* add a new section 'policy' */
//		ret = uci_add_section(ctx, pkg, "policy", &s);
//		if (ret != UCI_OK)
//			return -1;
//
//		uci_save(ctx, pkg);
//	}
//
//	memset(buf, 0, sizeof(buf));
//	snprintf(buf, sizeof(buf) - 1, "%s.%s.pvid=%d",
//			pkg->e.name, s->e.name,
//			p->primary_vid);
//	ret = uci_lookup_ptr(ctx, &ptr, buf, true);
//	if (ret != UCI_OK)
//		return -1;
//
//	uci_set(ctx, &ptr);
//	uci_save(ctx, ptr.p);
//
//	memset(buf, 0, sizeof(buf));
//	snprintf(buf, sizeof(buf) - 1, "%s.%s.pcp_default=%d",
//			pkg->e.name, s->e.name, p->pcp);
//	ret = uci_lookup_ptr(ctx, &ptr, buf, true);
//	if (ret != UCI_OK)
//		return -1;
//
//	uci_set(ctx, &ptr);
//	uci_save(ctx, ptr.p);
//
//	return 0;
}

int agent_fill_traffic_sep_policy(struct agent *a,
		struct tlv_traffic_sep_policy *p, struct uci_context *ctx,
		struct uci_package *pkg)
{
	return 0;
//	int ret, i;
//	struct uci_element *e;
//	struct uci_ptr ptr;
//	char buf[64];
//
//	for (i = 0; i < p->nbr_ssid; i++) {
//		uci_foreach_element(&pkg->sections, e) {
//			struct uci_element *e1;
//			struct uci_section *s = uci_to_section(e);
//			char section_ssid[32] = {0};
//
//			if (strcmp(s->type, "fh-iface") &&
//					strcmp(s->type, "bk-iface"))
//				continue;
//
//			memset(buf, 0, sizeof(buf));
//			snprintf(buf, sizeof(buf) - 1, "%s.%s.ssid",
//					pkg->e.name, s->e.name);
//			ret = uci_lookup_ptr(ctx, &ptr, buf, true);
//			if (ret != UCI_OK)
//				return -1;
//
//
//			e1 = ptr.last;
//			if (e1->type == UCI_TYPE_OPTION)
//				strncpy(section_ssid, ptr.o->v.string, 31);
//
//			if (strcmp(section_ssid, p->data[i].ssid))
//				continue;
//
//			memset(buf, 0, sizeof(buf));
//			snprintf(buf, sizeof(buf) - 1, "%s.%s.vid=%d",
//					pkg->e.name, s->e.name,
//					p->data[i].vid);
//			ret = uci_lookup_ptr(ctx, &ptr, buf, true);
//			if (ret != UCI_OK)
//				return -1;
//
//			uci_set(ctx, &ptr);
//			uci_save(ctx, ptr.p);
//			break;
//		}
//	}
//
//	return 0;
}

int agent_fill_ch_scan_rep_policy(struct agent *a,
		struct tlv_channel_scan_report_policy *p, struct uci_context *ctx,
		struct uci_package *pkg)
{
	return 0;
//	int ret;
//	struct uci_element *e;
//	struct uci_ptr ptr;
//	char buf[64] = {0};
//	bool is_section_found = false;
//	struct uci_section *s;
//
//	uci_foreach_element(&pkg->sections, e) {
//		s = uci_to_section(e);
//
//		if (!strcmp(s->type, "policy")) {
//			is_section_found = true;
//			break;
//		}
//	}
//
//	if (!is_section_found) {
//		/* add a new section 'policy' */
//		ret = uci_add_section(ctx, pkg, "policy", &s);
//		if (ret != UCI_OK)
//			return -1;
//
//		uci_save(ctx, pkg);
//	}
//
//	memset(buf, 0, sizeof(buf));
//	snprintf(buf, sizeof(buf) - 1, "%s.%s.report_scan=%d",
//			pkg->e.name, s->e.name,
//			p->ch_scans);
//	ret = uci_lookup_ptr(ctx, &ptr, buf, true);
//	if (ret != UCI_OK)
//		return -1;
//
//	uci_set(ctx, &ptr);
//	uci_save(ctx, ptr.p);
//
//	return 0;
}

int agent_fill_unsuccess_assoc_policy(struct agent *a,
		struct tlv_unsuccess_assoc_policy *p, struct uci_context *ctx,
		struct uci_package *pkg)
{
	return 0;
//	int ret;
//	struct uci_element *e;
//	struct uci_ptr ptr;
//	char buf[64] = {0};
//	bool is_section_found = false;
//	struct uci_section *s;
//
//	uci_foreach_element(&pkg->sections, e) {
//		s = uci_to_section(e);
//
//		if (!strcmp(s->type, "policy")) {
//			is_section_found = true;
//			break;
//		}
//	}
//
//	if (!is_section_found) {
//		/* add a new section 'policy' */
//		ret = uci_add_section(ctx, pkg, "policy", &s);
//		if (ret != UCI_OK)
//			return -1;
//
//		uci_save(ctx, pkg);
//	}
//
//	memset(buf, 0, sizeof(buf));
//	snprintf(buf, sizeof(buf) - 1,
//			"%s.%s.report_sta_assocfails=%d",
//			pkg->e.name, s->e.name, p->report);
//	ret = uci_lookup_ptr(ctx, &ptr, buf, true);
//	if (ret != UCI_OK)
//		return -1;
//
//	uci_set(ctx, &ptr);
//	uci_save(ctx, ptr.p);
//
//	memset(buf, 0, sizeof(buf));
//	snprintf(buf, sizeof(buf) - 1,
//			"%s.%s.report_sta_assocfails_rate=%d",
//			pkg->e.name, s->e.name,
//			p->max_reporting_rate);
//	ret = uci_lookup_ptr(ctx, &ptr, buf, true);
//	if (ret != UCI_OK)
//		return -1;
//
//	uci_set(ctx, &ptr);
//	uci_save(ctx, ptr.p);
//
//	return 0;
}

int agent_fill_backhaul_bss_config(struct agent *a,
		struct tlv_bbss_config *p, struct uci_context *ctx,
		struct uci_package *pkg)
{
	return 0;
//	struct netif_fh *fh;
//	struct uci_element *e;
//	struct uci_ptr ptr;
//	int ret;
//	bool is_bksec_found = false;
//	struct uci_section *s;
//	char buf[64] = {0};
//
//	fh = wifi_get_netif_by_bssid(a, p->bssid);
//	if (fh == NULL)
//		return -1;
//
//	uci_foreach_element(&pkg->sections, e) {
//		struct uci_element *e1;
//		char section_ifname[16] = {0};
//
//		s = uci_to_section(e);
//		if (strcmp(s->type, "bk-iface"))
//			continue;
//
//		memset(buf, 0, sizeof(buf));
//		snprintf(buf, sizeof(buf) - 1, "%s.%s.ifname",
//				pkg->e.name, s->e.name);
//		ret = uci_lookup_ptr(ctx, &ptr, buf, true);
//		if (ptr.value && (ret != UCI_OK))
//			return -1;
//
//		e1 = ptr.last;
//		if (e1->type == UCI_TYPE_OPTION)
//			strncpy(section_ifname, ptr.o->v.string, 15);
//
//		if (!strcmp(section_ifname, fh->name)) {
//			is_bksec_found = true;
//			break;
//		}
//	}
//
//	if (!is_bksec_found) {
//		/* Add a new 'bk-iface section' */
//		ret = uci_add_section(ctx, pkg, "bk-iface", &s);
//		if (ret != UCI_OK)
//			return -1;
//
//		uci_save(ctx, pkg);
//	}
//
//	memset(buf, 0, sizeof(buf));
//	snprintf(buf, sizeof(buf) - 1, "%s.%s.ifname=%s",
//			pkg->e.name, s->e.name, fh->name);
//	ret = uci_lookup_ptr(ctx, &ptr, buf, true);
//	if (ret != UCI_OK)
//		return -1;
//
//	uci_set(ctx, &ptr);
//	uci_save(ctx, ptr.p);
//
//	memset(buf, 0, sizeof(buf));
//	snprintf(buf, sizeof(buf) - 1,
//			"%s.%s.disallow_bsta_p1=%d",
//			pkg->e.name, s->e.name, p->p1);
//	ret = uci_lookup_ptr(ctx, &ptr, buf, true);
//	if (ret != UCI_OK)
//		return -1;
//
//	uci_set(ctx, &ptr);
//	uci_save(ctx, ptr.p);
//
//	memset(buf, 0, sizeof(buf));
//	snprintf(buf, sizeof(buf) - 1,
//			"%s.%s.disallow_bsta_p2=%d",
//			pkg->e.name, s->e.name, p->p2);
//	ret = uci_lookup_ptr(ctx, &ptr, buf, true);
//	if (ret != UCI_OK)
//		return -1;
//
//	uci_set(ctx, &ptr);
//	uci_save(ctx, ptr.p);
//
//	return 0;
}

/* for backhaul_bss_config_tlv:
 * if p->bssid == ff:ff:ff:ff:ff:ff;
 * config need to apply on all bk-iface section.
 */
int agent_fill_backhaul_bss_config_all(struct agent *a,
		struct tlv_bbss_config *p, struct uci_context *ctx,
		struct uci_package *pkg)
{
	return 0;
//	struct netif_fh *fh;
//	struct uci_element *e;
//	struct uci_ptr ptr;
//	int ret;
//	char buf[64] = {0};
//
//	fh = wifi_get_netif_by_bssid(a, p->bssid);
//	if (fh == NULL)
//		return -1;
//
//	uci_foreach_element(&pkg->sections, e) {
//		struct uci_section *s;
//
//		s = uci_to_section(e);
//		if (strcmp(s->type, "bk-iface"))
//			continue;
//
//		memset(buf, 0, sizeof(buf));
//		snprintf(buf, sizeof(buf) - 1,
//				"%s.%s.disallow_bsta_p1=%d",
//				pkg->e.name, s->e.name, p->p1);
//		ret = uci_lookup_ptr(ctx, &ptr, buf, true);
//		if (ret != UCI_OK)
//			return -1;
//
//		uci_set(ctx, &ptr);
//		uci_save(ctx, ptr.p);
//
//		memset(buf, 0, sizeof(buf));
//		snprintf(buf, sizeof(buf) - 1,
//				"%s.%s.disallow_bsta_p2=%d",
//				pkg->e.name, s->e.name, p->p2);
//		ret = uci_lookup_ptr(ctx, &ptr, buf, true);
//		if (ret != UCI_OK)
//			return -1;
//
//		uci_set(ctx, &ptr);
//		uci_save(ctx, ptr.p);
//	}
//
//	return 0;
}

struct tlv_vendor_specific *agent_gen_vendor_specific_tlv(struct agent *a, uint8_t depth)
{
	return NULL;
//	struct tlv_vendor_specific *p;
//
//	p = calloc(1, sizeof(*p));
//	if (!p)
//		return NULL;
//
//	p->tlv_type = TLV_TYPE_VENDOR_SPECIFIC;
//	/* IOPSYS vendor oui */
//	p->vendor_oui[0] = 0x00;
//	p->vendor_oui[1] = 0x22;
//	p->vendor_oui[2] = 0x07;
//
//	p->m_nr = 1 + 1 + 2 + 1; // number of tlvs, type, len, val
//	p->m = calloc(1, p->m_nr);
//	if (!p->m)
//		goto error;
//
//	p->m[0] = 0x01;
//	p->m[1] = VENDOR_SPECIFIC_TYPE_DEPTH;
//	p->m[3] = 1;
//	p->m[4] = depth;
//
//	return p;
//error:
//	free(p);
//	return NULL;
}

char *get_timestamp(time_t *t, char **tbuf)
{
	char tmpbuf[64] = {0};
	struct tm res;
	char sign;
	long toff, toff_hour, toff_min;
	const time_t now = time(t);

	//if (!tbuf)
	//        return NULL;

	/* E.g. "2019-02-11T06:42:31.23039-08:00" */

	localtime_r(&now, &res);
	tzset();
	toff = timezone;
	sign = toff > 0 ? '-' : '+';
	toff *= -1L;

	toff_hour = toff / 3600;
	toff_min = (toff % 3600) / 60;

	snprintf(tmpbuf, 63, "%04d-%02d-%02dT%02d:%02d:%02d%c%02ld:%02ld",
			res.tm_year + 1900, res.tm_mon, res.tm_mday, res.tm_hour, res.tm_min, res.tm_sec, sign, toff_hour, toff_min);
	if (!*tbuf) {
		*tbuf = calloc(1, strlen(tmpbuf) + 1);
		if (!*tbuf)
			return NULL;
	}

	sprintf(*tbuf, "%s", tmpbuf);
	return *tbuf;
}

int agent_gen_timestamp_tlv(struct agent *agent)
{
	return -1;
//	struct tlv_timestamp *p;
//	p = calloc(1, sizeof(*p));
//	if (!p)
//		return NULL;
//
//	p->tlv_type = MAP_TLV_TIMESTAMP;
//	get_timestamp(NULL, &p->time);
//	p->time_len = strlen(p->time);
//
//	return p;
}

struct tlv_ch_scan_res *agent_gen_ch_scan_respons_tlv(struct agent *a, uint32_t radio_index, uint32_t opclass_index, uint32_t channel_index)
{
	return NULL;
//	struct tlv_ch_scan_res *p;
//	struct wifi_radio_element *radio = a->radios + radio_index;
//	struct wifi_scanres_opclass_element *op = radio->scanlist[0].opclass_scanlist + opclass_index;
//	struct wifi_scanres_channel_element *ch = op->channel_scanlist + channel_index;
//	int i;
//	char bw_str[16] = {0};
//
//	p = calloc(1, sizeof(*p));
//	if (!p)
//		return NULL;
//
//	p->tlv_type = MAP_TLV_CHANNEL_SCAN_RES;
//	memcpy(p->radio_id, radio->macaddr, 6);
//	p->op_class = op->opclass;
//	p->ch = ch->channel;
//	/* Status Code */
//	p->scan_res = a->status_code;
//	if (p->scan_res == CH_SCAN_STATUS_SUCCESS) {
//		get_timestamp(NULL, &p->timestamp);
//		p->time_len = strlen(p->timestamp);
//		p->utilization = ch->utilization;
//		p->noise = ch->anpi;
//		p->nbr_neighbors = ch->num_neighbors;
//		p->neighbor_data = calloc(p->nbr_neighbors, sizeof(*(p->neighbor_data)));
//		if (p->neighbor_data) {
//			for (i = 0; i < p->nbr_neighbors; i++) {
//				struct wifi_scanres_neighbor_element *nbr = ch->nbrlist + i;
//
//				memcpy(p->neighbor_data[i].bssid, nbr->bssid, 6);
//				p->neighbor_data[i].ssid = strdup(nbr->ssid);
//				p->neighbor_data[i].ssid_len = strlen(p->neighbor_data[i].ssid);
//				p->neighbor_data[i].signal_strength = nbr->rssi;
//				p->neighbor_data[i].bss_load_elm_present = 1;
//
//				snprintf(bw_str, 15, "%d", nbr->bw);
//				p->neighbor_data[i].ch_bandwidth = strdup(bw_str);
//				p->neighbor_data[i].ch_band_len = strlen(p->neighbor_data[i].ch_bandwidth);
//
//				if (p->neighbor_data[i].bss_load_elm_present == 1) {
//					p->neighbor_data[i].ch_util = nbr->utilization;
//					p->neighbor_data[i].sta_count = nbr->num_stations;
//				}
//			}
//		}
//	}
//	return p;
}

struct tlv_ch_scan_res *agent_gen_non_success_ch_scan_respons_tlv(struct agent *a, uint32_t radio_index, uint32_t opclass, uint32_t channel)
{
	return NULL;
//	struct tlv_ch_scan_res *p;
//	struct wifi_radio_element *radio = a->radios + radio_index;
//
//	p = calloc(1, sizeof(*p));
//	if (!p)
//		return NULL;
//
//	p->tlv_type = MAP_TLV_CHANNEL_SCAN_RES;
//	memcpy(p->radio_id, radio->macaddr, 6);
//	p->op_class = opclass;
//	p->ch = channel;
//	/* Status Code */
//	p->scan_res = a->status_code;
//	return p;
}

struct tlv_backhaul_sta_radio_cap *agent_gen_bk_sta_radio_cap_tlv(struct agent *a, uint32_t radio_index)
{
	return NULL;
//	struct wifi_radio_element *radio = a->radios + radio_index;
//	struct tlv_backhaul_sta_radio_cap *p;
//
//	p = calloc(1, sizeof(*p));
//	if (!p)
//		return NULL;
//
//	p->tlv_type = MAP_TLV_BACKHAUL_STA_RADIO_CAPABILITY;
//	memcpy(p->radio_id, radio->macaddr, 6);
//	p->mac_include = 0;
//	struct netif_bk *bk;
//	struct wifi_radio_element *bk_radio;
//
//	list_for_each_entry(bk, &a->bklist, list) {
//		dbg("bk ifname: %s\n", bk->cfg->name);
//		bk_radio = wifi_ifname_to_radio_element(a,
//				bk->cfg->name);
//		if (!bk_radio)
//			return NULL;
//
//		dbg("bk radio name: %s\n", bk_radio->name);
//		dbg("bk radio mac: " MACFMT "\n",
//				MAC2STR(bk_radio->macaddr));
//		if (!strcmp(radio->name, bk_radio->name)) {
//			memcpy(p->mac, bk->bssid, 6);
//			p->mac_include = 1;
//		}
//		dbg("mac_included: %d", p->mac_include);
//	}
//	return p;
}

struct tlv_client_assoc_event *agent_gen_client_assoc_event_tlv(struct agent *agent,
		uint8_t *mac, uint8_t *bssid, uint8_t assoc_event)
{
	return NULL;
//	struct tlv_client_assoc_event *p;
//
//	p = calloc(1, sizeof(*p));
//	if (!p)
//		return NULL;
//
//	p->tlv_type = MAP_TLV_CLIENT_ASSOCIATION_EVENT;
//	memcpy(p->client_addr, mac, 6);
//	memcpy(p->bssid, bssid, 6);
//	p->assoc_event = assoc_event;
//
//	return p;
}

struct tlv_sta_mac *agent_gen_sta_mac_tlv(struct agent *agent, uint8_t *mac)
{
	return NULL;
//	struct tlv_sta_mac *p;
//
//	p = calloc(1, sizeof(*p));
//	if (!p)
//		return NULL;
//
//	p->tlv_type = MAP_TLV_STA_MAC_ADDRESS;
//	memcpy(p->addr, mac, 6);
//
//	return p;
}

struct tlv_reason_code *agent_gen_reason_code_tlv(struct agent *agent)
{
	return NULL;
//	struct tlv_reason_code *p;
//
//	p = calloc(1, sizeof(*p));
//	if (!p)
//		return NULL;
//
//	p->tlv_type = MAP_TLV_REASON_CODE;
//	p->reason_code = 1; // dummy ?
//
//	return p;
}

struct tlv_assoc_sta_traffic_stats *agent_gen_assoc_sta_traffic_stats_tlv(struct agent *a,
		uint8_t *mac)
{
	return NULL;
//	struct tlv_assoc_sta_traffic_stats *p;
//
//		p = calloc(1, sizeof(*p));
//	if (!p)
//		return NULL;
//
//	p->tlv_type = MAP_TLV_ASSOCIATED_STA_TRAFFIC_STATS;
//	memcpy(p->addr, mac, 6);
//	p->bytes_sent = 0; // dummy ?
//	p->bytes_received = 0;
//	p->packets_sent = 0;
//	p->packets_received = 0;
//	p->tx_packets_err = 0;
//	p->rx_packets_err = 0;
//	p->retransmission_cnt = 0;
//
//	return p;
}

/********************************************************
 * 1905 Topology Response TLVs (to be removed)
 ********************************************************/

static void parse_eth_devices(struct ubus_request *req, int type,
		struct blob_attr *msg)
{
	return;
//	struct tlv_device_info *p = (struct tlv_device_info *)req->priv;
//	struct blob_attr *cur;
//	void *tmp;
//	int rem;
//
//	blobmsg_for_each_attr(cur, msg, rem) {
//		struct blob_attr *tb[2];
//		static const struct blobmsg_policy attr[2] = {
//			[0] = { .name = "macaddr", .type = BLOBMSG_TYPE_STRING },
//			[1] = { .name = "link-supported", .type = BLOBMSG_TYPE_STRING },
//		};
//		int idx = p->local_interfaces_nr;
//
//		blobmsg_parse(attr, 2, tb, blob_data(cur), blob_len(cur));
//
//		if (!tb[0] || !tb[1])
//			continue;
//
//		tmp = realloc(p->local_interfaces,
//			      (idx + 1) * sizeof(*p->local_interfaces));
//		if (!tmp)
//			break;
//
//		p->local_interfaces = tmp;
//		p->local_interfaces_nr++;
//
//		memcpy(p->local_interfaces[idx].mac_address,
//		       blobmsg_data(tb[0]),
//		       sizeof(p->local_interfaces[idx].mac_address));
//
//		p->local_interfaces[idx].media_type =
//			strstr(blobmsg_data(tb[1]), "1000baseT") ? 0x0001 : 0x0000;
//	}
}

static uint16_t get_wifi_media_type(struct agent *a, int radio_idx, int bss_idx)
{
	return 0;
//	struct netif_fh *fh;
//	char *standard = NULL, *p1, *p2;
//	uint16_t ret = 0xFFFF;
//
//	// get standard from fhlist
//	list_for_each_entry(fh, &a->fhlist, list) {
//		if (hwaddr_equal(fh->bssid,
//				 a->radios[radio_idx].bsslist[bss_idx].bssid))
//			standard = strdup(fh->standard);
//	}
//
//	if (!standard || !strncmp(standard, "802.11", strlen("802.11")))
//		goto end;
//
//	// parse standard to 1905 media type
//	p1 = standard + strlen("802.11");
//again:
//	p2 = strrchr(p1, '/');
//	if (!p2)
//		p2 = p1;
//
//	// TODO: add sanity checks for band?
//	if (!strcasecmp(p2, "b"))
//		ret = 0x0100;
//	else if (!strcasecmp(p2, "g"))
//		ret = 0x0101;
//	else if (!strcasecmp(p2, "a"))
//		ret = 0x0102;
//	else if (!strcasecmp(p2, "n"))
//		if (a->radios[radio_idx].band == BAND_2)
//			ret = 0x0103;
//		else
//			ret = 0x0104;
//	else if (!strcasecmp(p2, "ac"))
//		ret = 0x0105;
//	else if (!strcasecmp(p2, "ad"))
//		ret = 0x0106;
//	else if (!strcasecmp(p2, "af"))
//		ret = 0x0107;
//	else
//		// if we don't know this one, check the next one if there is one
//		if (p2 != p1)
//			goto again;
//end:
//	free(standard);
//	return ret;
}

static void add_wifi_media_specific_data(struct tlv_device_info *p, int int_idx,
					 struct agent *a, int radio_idx,
					 int bss_idx)
{
	return;
//	struct netif_fh *fh;
//
//	p->local_interfaces[int_idx].media_specific_data_size = 10;
//
//	memcpy(p->local_interfaces[int_idx].media_specific_data.ieee80211.network_membership,
//	       a->radios[radio_idx].bsslist[bss_idx].bssid,
//	       sizeof(p->local_interfaces[int_idx].media_specific_data.ieee80211.network_membership));
//
//	// TODO: separate backhaul STA as well
//	p->local_interfaces[int_idx].media_specific_data.ieee80211.role =
//		IEEE80211_SPECIFIC_INFO_ROLE_AP;
//
//	// get media specific data from fhlist
//	list_for_each_entry(fh, &a->fhlist, list) {
//		if (hwaddr_equal(fh->bssid,
//				 a->radios[radio_idx].bsslist[bss_idx].bssid))
//			break;
//	}
//
//	p->local_interfaces[int_idx].media_specific_data.ieee80211.ap_channel_band =
//		fh->bandwidth;
//	p->local_interfaces[int_idx].media_specific_data.ieee80211.ap_ch_freq_1 =
//		fh->channel;
//	/* TODO: this is only needed for 80+80
//	   p->local_interfaces[int_idx].media_specific_data.ieee80211.ap_ch_freq_2 =
//	   */
}

struct tlv_device_info *agent_gen_device_info(struct agent *a)
{
	return NULL;
//	struct tlv_device_info *p;
//	uint32_t ubus_obj;
//	void *tmp;
//	int i, j;
//
//	p = calloc(1, sizeof(*p));
//	if (!p)
//		return NULL;
//
//	p->tlv_type = TLV_TYPE_DEVICE_INFORMATION_TYPE;
//
//	memcpy(p->al_mac_address, a->almac, sizeof(p->al_mac_address));
//
//#if 0
//	/* local interfaces */
//	// get eth devices from ubus network.device if available
//	ubus_obj = ubus_get_object(a->ubus_ctx, "network.device");
//	if (ubus_obj != WIFI_OBJECT_INVALID) {
//		ubus_call_object(a, ubus_obj, "status", parse_eth_devices, p);
//	}
//	// get bss info same as AP Operational BSS
//	for (i = 0; i < a->num_radios; i++) {
//		for (j = 0; j < a->radios[i].num_bss; j++) {
//			/* only report BSS in PWR_ON or PWR_SAVE mode */
//			if (a->radios[i].bsslist[j].enabled) {
//				int idx = p->local_interfaces_nr;
//				tmp = realloc(p->local_interfaces,
//					      (idx + 1) * sizeof(*p->local_interfaces));
//				if (!tmp)
//					return NULL;
//
//				p->local_interfaces = tmp;
//				p->local_interfaces_nr++;
//
//				memcpy(p->local_interfaces[idx].mac_address,
//				       a->radios[i].bsslist[j].bssid,
//				       sizeof(p->local_interfaces[idx].mac_address));
//
//				p->local_interfaces[idx].media_type =
//					get_wifi_media_type(a, i, j);
//
//				if (p->local_interfaces[idx].media_type == 0xFFFF)
//					continue;
//
//				add_wifi_media_specific_data(p, idx, a, i, j);
//			}
//		}
//	}
//#endif
//	return p;
}

struct tlv_device_bridge_cap *agent_gen_device_bridge_cap(struct agent *a)
{
	return NULL;
//	struct tlv_device_bridge_cap *p;
//
//	p = calloc(1, sizeof(*p));
//	if (!p)
//		return NULL;
//
//	p->tlv_type = TLV_TYPE_DEVICE_BRIDGING_CAPABILITIES;
//
//	return p;
}

struct tlv_non1905_neighbor *agent_gen_non1905_neighbor(struct agent *a)
{
	return NULL;
//	struct tlv_non1905_neighbor *p;
//
//	p = calloc(1, sizeof(*p));
//	if (!p)
//		return NULL;
//
//	p->tlv_type = TLV_TYPE_NON_1905_NEIGHBOR_DEVICE_LIST;
//
//	return p;
}

struct tlv_neighbor_device *agent_gen_neighbor_device(struct agent *a)
{
	return NULL;
//	struct tlv_neighbor_device *p;
//
//	p = calloc(1, sizeof(*p));
//	if (!p)
//		return NULL;
//
//	p->tlv_type = TLV_TYPE_NEIGHBOR_DEVICE_LIST;
//
//	return p;
}

/* Topology Response Extension TLVs */

struct tlv_supp_service *agent_gen_supp_service_tlv(struct agent *a)
{
	return NULL;
//	struct tlv_supp_service *p;
//
//	p = calloc(1, sizeof(*p));
//	if (!p)
//		return NULL;
//
//	p->tlv_type = MAP_TLV_SUPPORTED_SERVICE;
//
//	p->supported_services_list = 1;
//	p->supported_services = calloc(p->supported_services_list,
//			sizeof(*p->supported_services));
//	if (!p->supported_services)
//		return NULL;
//
//	p->supported_services[0].service = SUPPORTED_SERVICE_MULTIAP_AGENT;
//
//	return p;
}

struct tlv_ap_oper_bss *agent_gen_ap_oper_bss_tlv(struct agent *a)
{
	return NULL;
//	struct tlv_ap_oper_bss *p;
//	void *tmp;
//	int i, j;
//
//	p = calloc(1, sizeof(*p));
//	if (!p)
//		return NULL;
//
//	p->tlv_type = MAP_TLV_AP_OPERATIONAL_BSS;
//
//	p->radios_nr = a->num_radios;
//	p->radio = calloc(p->radios_nr, sizeof(*p->radio));
//	if (!p->radio)
//		return NULL;
//
//	for (i = 0; i < p->radios_nr; i++) {
//		memcpy(p->radio[i].radio_id, a->radios[i].macaddr, 6);
//
//		for (j = 0; j < a->radios[i].num_bss; j++) {
//			/* only report BSS in PWR_ON or PWR_SAVE mode */
//			if (a->radios[i].bsslist[j].enabled) {
//				int idx = p->radio[i].bss_nr;
//				tmp = realloc(p->radio[i].bss,
//					      (idx + 1) * sizeof(*p->radio[i].bss));
//				if (!tmp)
//					return NULL;
//
//				p->radio[i].bss = tmp;
//				p->radio[i].bss_nr++;
//
//				memcpy(p->radio[i].bss[idx].bssid,
//				       a->radios[i].bsslist[j].bssid,
//				       sizeof(p->radio[i].bss[idx].bssid));
//				p->radio[i].bss[idx].ssid_len =
//					strlen(a->radios[i].bsslist[j].ssid);
//				memcpy(p->radio[i].bss[idx].ssid,
//				       a->radios[i].bsslist[j].ssid,
//				       sizeof(p->radio[i].bss[idx].ssid));
//			}
//		}
//	}
//
//	return p;
}

struct tlv_assoc_client *agent_gen_assoc_client_tlv(struct agent *a)
{
	return NULL;
//	struct tlv_assoc_client *p;
//	void *tmp;
//	int i, j, k;
//
//	p = calloc(1, sizeof(*p));
//	if (!p)
//		return NULL;
//
//	p->tlv_type = MAP_TLV_ASSOCIATED_CLIENTS;
//
//	for (i = 0; i < a->num_radios; i++) {
//		int idx = p->bss_nr;
//		tmp = realloc(p->bss,
//			      (p->bss_nr + a->radios[i].num_bss) * sizeof(*p->bss));
//		if (!tmp)
//			return NULL;
//
//		p->bss = tmp;
//		p->bss_nr += a->radios[i].num_bss;
//
//		for (j = 0; j < a->radios[i].num_bss; j++) {
//			memcpy(p->bss[idx + j].bssid,
//			       a->radios[i].bsslist[j].bssid,
//			       sizeof(p->bss[idx + j].bssid));
//
//#if 1
//			/* TODO: replace with stalist when ready for use */
//			{
//				struct netif_fh *fh;
//				struct sta *s;
//				int num_sta = 0;
//
//				fh = wifi_get_netif_by_bssid(a, a->radios[i].bsslist[j].bssid);
//				if (!fh)
//					continue;
//
//				list_for_each_entry(s, &fh->stalist, list)
//					num_sta++;
//
//				p->bss[idx + j].clients =
//					calloc(num_sta, sizeof(*p->bss[idx + j].clients));
//				if (!p->bss[idx + j].clients)
//					return NULL;
//
//				p->bss[idx + j].assoc_clients_nr = num_sta;
//
//				k = 0;
//				list_for_each_entry(s, &fh->stalist, list) {
//					memcpy(p->bss[idx + j].clients[k].client_addr,
//					       s->macaddr,
//					       sizeof(p->bss[idx + j].clients[k].client_addr));
//
//					p->bss[idx + j].clients[k].uptime =
//						((s->connected_ms / 1000) > 0xFFFF)
//						? 0xFFFF
//						: (s->connected_ms / 1000) & 0xFFFF;
//					k++;
//				}
//			}
//#else
//			p->bss[idx + j].clients =
//				calloc(a->radios[i].bsslist[j].num_stations,
//				       sizeof(*p->bss[idx + j].clients));
//			if (!p->bss[idx + j].clients)
//				return NULL;
//
//			p->bss[idx + j].assoc_clients_nr =
//				a->radios[i].bsslist[j].num_stations;
//
//			for (k = 0; k < p->bss[idx + j].assoc_clients_nr; k++) {
//				memcpy(p->bss[idx + j].clients[k].client_addr,
//				       a->radios[i].bsslist[j].stalist[k].macaddr,
//				       sizeof(p->bss[idx + j].clients[k].client_addr));
//
//				/* Note: cap at 0xFFFF, see above */
//				p->bss[idx + j].clients[k].uptime =
//					a->radios[i].bsslist[j].stalist[k].conn_time;
//			}
//#endif
//		}
//	}
//
//	return p;
}

struct tlv_map_profile *agent_gen_map_profile_tlv(struct agent *a)
{
	return NULL;
//	struct tlv_map_profile *p = NULL;
//
//	if (a->cfg.profile == MAP_PROFILE_2) {
//		p = calloc(1, sizeof(*p));
//		if (!p)
//			return NULL;
//
//		p->tlv_type = MAP_TLV_MULTIAP_PROFILE;
//
//		p->profile = MAP_PROFILE_2;
//	}
//
//	return p;
}

int agent_gen_tlv_backhaul_steer_resp(struct agent *a, struct cmdu_buff *frm,
		uint8_t *target_bssid, uint8_t *macaddr)
{
	struct tlv *t;
	struct tlv_backhaul_steer_resp *data;
	int ret;

	t = cmdu_reserve_tlv(frm, 256);
	if (!t)
		return -1;

	t->type = MAP_TLV_BACKHAUL_STEERING_RESPONSE;
	t->len = 13;
	data = (struct tlv_backhaul_steer_resp *) t->data;

	memcpy(data->target_bssid, target_bssid, 6);
	memcpy(data->macaddr, macaddr, 6);
	data->result = 0x0; /* default success */

	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}
