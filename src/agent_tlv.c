/*
 * agent_tlv.c - tlv building functions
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
#include <map2.h>
#include <bufutil.h>

#include <uci.h>
#include <map_module.h>

//#include "map_module.h"
#include "utils.h"
#include "debug.h"
#include "liblist.h"
#include "steer_rules.h"
#include "config.h"
#include "agent.h"
//#include "platform_interfaces.h"
#include "agent_tlv.h"

#define AP_COLLECTION_INTERVAL (10 * 1000)

int agent_gen_ap_ht_caps(struct agent *a,
		struct cmdu_buff *cmdu, uint32_t radio_index)
{
	int ret;
	struct tlv *t;
	struct tlv_ap_ht_cap *data;
	struct wifi_radio_element *radio;
	struct netif_fh *fh;

	t = cmdu_reserve_tlv(cmdu, 20);
	if (!t)
		return -1;

	t->type = MAP_TLV_AP_HT_CAPABILITIES;
	t->len = sizeof(*data);
	data = (struct tlv_ap_ht_cap *)t->data;
	radio = a->radios + radio_index;
	fh = wifi_radio_to_ap(a, radio->name);
	if (!fh)
		return -1;

	memcpy(data->radio, radio->macaddr, 6);
	memcpy(&data->cap, &fh->caps.ht, 1);

	ret = cmdu_put_tlv(cmdu, t);
	if (ret) {
		fprintf(stderr, "%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int agent_gen_ap_he_caps(struct agent *a,
		struct cmdu_buff *cmdu, uint32_t radio_index)
{
	int ret;
	int offset = 0;
	int index, mcs_len;
	struct tlv *t;
	struct wifi_radio_element *radio;
	struct netif_fh *fh;

	t = cmdu_reserve_tlv(cmdu, 40);
	if (!t)
		return -1;

	t->type = MAP_TLV_AP_HE_CAPABILITIES;

	radio = a->radios + radio_index;
	fh = wifi_radio_to_ap(a, radio->name);
	if (!fh)
		return -1;

	memcpy(&t->data[offset], radio->macaddr, 6);
	offset += 6;
	t->data[offset++] = fh->caps.he[0];
	mcs_len = fh->caps.he[0];

	if (mcs_len > 0)
		memcpy(&t->data[offset], &fh->caps.he[1], mcs_len);

	offset += mcs_len;
	index = 1 + mcs_len;
	memcpy(&t->data[offset], &fh->caps.he[index], 2);

	t->len = offset + 2;

	ret = cmdu_put_tlv(cmdu, t);
	if (ret) {
		fprintf(stderr, "%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int agent_gen_ap_caps(struct agent *a,
		struct cmdu_buff *cmdu)
{
	int ret;
	struct tlv *t;
	struct tlv_ap_cap *data;

	t = cmdu_reserve_tlv(cmdu, 20);
	if (!t)
		return -1;

	t->type = MAP_TLV_AP_CAPABILITY;
	t->len = sizeof(*data);
	data = (struct tlv_ap_cap *)t->data;
	/* Support Agent-initiated RCPI-based Steering */
	data->cap |= AGENT_SUPPORTS_RCPI_STEER;
	/* Support Unassociated STA Link Metrics reporting on
	 * the channels its BSSs are currently operating on.
	 */
	/* TODO: use UCI config */
	data->cap |= UNASSOC_STA_REPORTING_ONCHAN;

	ret = cmdu_put_tlv(cmdu, t);
	if (ret) {
		fprintf(stderr, "%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;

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
	uint8_t *data;
	int i, offset = 0;

	t = cmdu_reserve_tlv(frm, 256);
	if (!t)
		return -1;

	t->type = MAP_TLV_AP_RADIO_BASIC_CAPABILITIES;

	data = (uint8_t *) t->data;
	memcpy(&data[offset], radio->macaddr, 6);
	offset += 6;
	data[offset] = 16; /* TODO: dummy: max BSS per radio */
	offset += 1;
	data[offset] = radio->num_supp_opclass;
	offset += 1;

	for (i = 0; i < radio->num_supp_opclass; i++) {
		uint8_t num_nonop = radio->supp_opclass[i].num_exclude_channels;

		data[offset] = radio->supp_opclass[i].id;
		offset += 1;
		data[offset] = radio->supp_opclass[i].max_txpower;
		offset += 1;
		data[offset] = num_nonop;
		offset += 1;

		if (num_nonop > 0) {
			memcpy(&data[offset],
					radio->supp_opclass[i].exclude_chanlist,
					num_nonop);
			offset += num_nonop;
		}
	}

	t->len = offset;

	if (cmdu_put_tlv(frm, t)) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int agent_gen_ap_vht_caps(struct agent *a,
		struct cmdu_buff *cmdu, uint32_t radio_index)
{
	int ret;
	struct tlv *t;
	struct tlv_ap_vht_cap *data;
	struct wifi_radio_element *radio;
	struct netif_fh *fh;

	t = cmdu_reserve_tlv(cmdu, 30);
	if (!t)
		return -1;

	t->type = MAP_TLV_AP_VHT_CAPABILITIES;
	t->len = sizeof(*data);
	data = (struct tlv_ap_vht_cap *)t->data;
	radio = a->radios + radio_index;
	fh = wifi_radio_to_ap(a, radio->name);
	if (!fh)
		return -1;

	memcpy(data->radio, radio->macaddr, 6);
	data->tx_mcs_supported = BUF_GET_BE16(fh->caps.vht[0]);
	data->rx_mcs_supported = BUF_GET_BE16(fh->caps.vht[2]);
	memcpy(data->cap, &fh->caps.vht[4], 2);

	ret = cmdu_put_tlv(cmdu, t);
	if (ret) {
		fprintf(stderr, "%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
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
}

int agent_gen_wsc(struct agent *a, struct cmdu_buff *frm,
		struct wifi_radio_element *radio)
{
	struct tlv *t;
	uint8_t *m1;
	uint16_t m1_size = 0;
	struct wsc_key *key;
	struct wps_credential wps = {0};
	int ret;

	wps.band = radio->band;
	memcpy(wps.macaddr, a->almac, 6);

	ret = wsc_build_m1(&wps, &m1, &m1_size, (void *)&key);
	if (ret)
		return -1;

	t = cmdu_reserve_tlv(frm, 1024);
	if (!t)
		goto error;

	t->type = TLV_TYPE_WSC;
	t->len = m1_size;
	memcpy(t->data, m1, m1_size);

	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		goto error;
	}

	agent_free_wsc_data(&radio->autconfig);

	radio->autconfig.m1_frame = m1;
	radio->autconfig.m1_size = m1_size;
	radio->autconfig.key = key;

	dbg("size = %d\n", m1_size);
	return 0;
error:
	if (m1)
		free(m1);
	if (key) {
		if (key->key)
			free(key->key);

		free(key);
	}
	return -1;
}

int agent_gen_ch_scan_cap(struct agent *a, struct cmdu_buff *cmdu)
{
	trace("%s ---->\n", __func__);
	struct tlv *t;
	int ret, i, offset = 0;

	if (a->num_radios <= 0)
		return -1;

	t = cmdu_reserve_tlv(cmdu, 256);
	if (!t)
		return -1;

	t->type = MAP_TLV_CHANNEL_SCAN_CAPABILITY;
	t->data[offset++] = a->num_radios;

	for (i = 0; i < a->num_radios; i++) {
		struct wifi_radio_element *radio;
		struct wifi_opclass_supported_element *opclass;
		int j;

		radio = a->radios + i;

		memcpy(&t->data[offset], radio->macaddr, 6);	/* radio */
		offset += 6;
		t->data[offset++] = SCAN_CAP_IMPACT;	/* cap */
		t->data[offset++] = 1;	/* minimum scan interval */
		t->data[offset++] = radio->num_supp_opclass;	/* number of op classes*/

		if (radio->num_supp_opclass <= 0)
			continue;

		for (j = 0; j < radio->num_supp_opclass; j++) {
			int k;

			opclass = radio->supp_opclass + j;
			t->data[offset++] = opclass->id;	/* classid */
			t->data[offset++] = opclass->num_supported_channels; // Scan on all channels

			if (opclass->num_supported_channels <= 0)
				continue;

			for (k = 0; k < opclass->num_supported_channels; k++)
				t->data[offset++] = opclass->supp_chanlist[k].channel;
		}
	}

	/* update the tlv length */
	t->len = offset;

	ret = cmdu_put_tlv(cmdu, t);
	if (ret) {
		fprintf(stderr, "%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

static inline void put_duration_data(uint8_t *buf, uint32_t val)
{
	/* ignore val MSB data */
	buf[0] = (val >> 16) & 0x0ff;
	buf[1] = (val >> 8) & 0xff;
	buf[2] = val & 0xff;
}

int agent_gen_cac_cap(struct agent *a, struct cmdu_buff *cmdu)
{
	int i, j, k, l;
	int ret;
	int offset = 0;
	uint8_t ch;
	struct tlv *t;
	struct tlv_cac_cap *data;
	struct wifi_radio_element *radio;
	struct wifi_opclass_supported_element *sop;

	t = cmdu_reserve_tlv(cmdu, 512);
	if (!t)
		return -1;

	t->type = MAP_TLV_CAC_CAPABILITY;
	data = (struct tlv_cac_cap *)t->data;

	memcpy(data->country, a->radios[0].country_code, 2);
	data->num_radio = a->num_radios;
	offset = sizeof(*data);
	for (i = 0; i < data->num_radio; i++) {
		struct cac_cap_radio *r =
			(struct cac_cap_radio *)&t->data[offset];

		radio = a->radios + i;
		memcpy(r->radio, radio->macaddr, 6);
		r->num_cac = 1;
		offset += sizeof(*r);
		for (j = 0; j < r->num_cac; j++) {
			struct cac_cap_cac *c =
				(struct cac_cap_cac *)&t->data[offset];

			c->supp_method |= CAC_METHOD_CONTINUOUS_CAC;
			/* Default duration is 60,,, 600 for channels (120, 124 & 128).
			 * TODO: Assumption, All the supporting op_class supported continuous CAC method,
			 * Currently no parmaeter/method to classify the same
			 */
			/* TODO/revisit for putting data in duration buffer, 3 byte */
			put_duration_data(c->duration, 60);
			c->num_opclass = radio->num_supp_opclass;
			offset += sizeof(*c);
			for (k = 0; k < radio->num_supp_opclass; k++) {
				struct cac_cap_opclass *op =
					(struct cac_cap_opclass *)&t->data[offset];

				sop = radio->supp_opclass + k;

				op->classid = sop->id;
				op->num_channel = sop->num_supported_channels;
				offset += sizeof(*op) + op->num_channel;

				for (l = 0; l < sop->num_supported_channels; l++) {
					op->channel[l] = sop->supp_chanlist[l].channel;
					ch = op->channel[l];
					if (ch == 120 || ch == 124 || ch == 128)
						put_duration_data(c->duration, 600);
				}
			}
		}
	}

	/* update the tlv length */
	t->len = offset;

	ret = cmdu_put_tlv(cmdu, t);
	if (ret) {
		fprintf(stderr, "%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

#define AP_COLLECTION_INTERVAL	(10 * 1000)
int agent_gen_metric_collection_interval(struct agent *a, struct cmdu_buff *cmdu)
{
	int ret;
	struct tlv *t;
	struct tlv_metric_collection_int *data;

	t = cmdu_reserve_tlv(cmdu, 20);
	if (!t)
		return -1;

	t->type = MAP_TLV_METRIC_COLLECTION_INTERVAL;
	t->len = sizeof(*data);
	data = (struct tlv_metric_collection_int *)t->data;
	BUF_PUT_BE32(data->interval, AP_COLLECTION_INTERVAL);

	ret = cmdu_put_tlv(cmdu, t);
	if (ret) {
		fprintf(stderr, "%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

/*Function to get the operating class from the channel*/
int get_op_class_frm_channel(uint32_t channel, uint32_t bandwidth)
{
	if (bandwidth == 20) {
		if (channel >= 1 && channel <= 13)
			return 81;
		else if (channel == 14)
			return 82;
		else if (channel == 36 || channel == 40 || channel == 44 || channel == 48)
			return 115;
		else if (channel == 52 || channel == 53 || channel == 60 || channel == 64)
			return 118;
		else if (channel == 100 || channel == 104 || channel == 108 || channel == 112 ||
			channel == 116 || channel == 120 || channel == 124 || channel == 128 ||
			channel == 132 || channel == 136 || channel == 140 || channel == 144)
			return 121;
		else if (channel == 149 || channel == 153 || channel == 157 || channel == 161)
			return 124;
		else if (channel == 149 || channel == 153 || channel == 157 || channel == 161 ||
			channel == 165 || channel == 169)
			return 125;

	} else if (bandwidth == 40) {
		if (channel >= 1 && channel <= 9)
			return 83;
		else if (channel >= 5 && channel <= 13)
			return 84;
		else if (channel == 36 || channel == 44)
			return 116;
		else if (channel == 40 || channel == 48)
			return 117;
		else if (channel == 52 || channel == 60)
			return 119;
		else if (channel == 56 || channel == 64)
			return 120;
		else if (channel == 100 || channel == 108 || channel == 116 || channel == 124 ||
			channel == 128 || channel == 136 || channel == 144)
			return 122;
		else if (channel == 104 || channel == 112 || channel == 120 || channel == 128 ||
			channel == 136 || channel == 144)
			return 123;
		else if (channel == 149 || channel == 157)
			return 126;
		else if (channel == 153 || channel == 161)
			return 127;
	} else if (bandwidth == 80) {
		if (channel == 36 || channel == 52 || channel == 100 || channel == 116 ||
			channel == 132 || channel == 149)
			return 128;
		else if (channel == 36 || channel == 52 || channel == 100 || channel == 116 ||
			channel == 132 || channel == 149)
			return 130;
	} else if (bandwidth == 160) {
		if (channel == 36 && channel == 100)
			return 129;
	}
	return 0;
}

int agent_gen_oper_channel_report(struct agent *a,
	struct cmdu_buff *frm, struct wifi_radio_element *radio,
	uint32_t channel, uint32_t bw, uint32_t opclass)
{
	int j;
	int ret, offset = 0;
	int num_opclass = 1;
	uint8_t txpower = 0;
	struct tlv *t;

	t = cmdu_reserve_tlv(frm, 100);
	if (!t)
		return -1;

	t->type = MAP_TLV_OPERATING_CHANNEL_REPORT;
	memcpy(&t->data[offset], radio->macaddr, 6);
	offset += 6;
	t->data[offset++] = num_opclass;	/* num opclass */
	for (j = 0; j < num_opclass; j++) {
		if (opclass == 0) {
			uint32_t  op_class = get_op_class_frm_channel(channel, bw);
			if (op_class == 0)
				return -1;
			t->data[offset++] = op_class;
		} else {
			t->data[offset++] = opclass;
		}
		t->data[offset++] = (uint8_t) channel;
	}

	/* current transmit power is the (operating class tx power) *
	 *	(current_tx_power_percent)/100
	 */
	for (j = 0; j < radio->num_supp_opclass; j++) {
		if (radio->supp_opclass[j].id == radio->current_opclass) {
			txpower = radio->supp_opclass[j].max_txpower *
					((radio->current_txpower_percent)/100);
			break;
		}
	}

	t->data[offset++] = txpower;

	t->len = offset;
	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int agent_gen_channel_selection_resp(struct agent *a, struct cmdu_buff *frm,
		uint8_t *radio_recvd, uint8_t reason_code)
{
	int ret;
	struct tlv *t;
	struct tlv_channel_selection_resp *data;

	t = cmdu_reserve_tlv(frm, 30);
	if (!t)
		return -1;

	t->type = MAP_TLV_CHANNEL_SELECTION_RESPONSE;
	t->len = sizeof(*data);
	data = (struct tlv_channel_selection_resp *)t->data;

	memcpy(data->radio, radio_recvd, 6);
	data->response = reason_code;

	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int agent_gen_channel_pref (struct agent *a,
		struct cmdu_buff *frm, int radio_index)
{
	int ret, offset = 0;
	int i, j;
	struct tlv *t;
	struct wifi_radio_element *radio = a->radios + radio_index;

	t = cmdu_reserve_tlv(frm, 256);
	if (!t)
		return -1;

	t->type = MAP_TLV_CHANNEL_PREFERENCE;

	memcpy(&t->data[offset], radio->macaddr, 6);	/* radio id */
	offset += 6;
	t->data[offset++] = radio->num_supp_opclass;	/* num opclass */

	for (i = 0; i < radio->num_supp_opclass; i++) {
		uint8_t *num_channels;
		uint8_t pref_reason = 0x00;
		uint8_t preference = 0x00;
		uint8_t channel_pref = 0x0f;
		struct wifi_opclass_supported_element *supp =
			radio->supp_opclass + i;

		t->data[offset++] = supp->id;	/* class id */
		num_channels = &t->data[offset];
		*num_channels = 0;
		offset += 1;
		/* Here we fill all the channels that are not
		 * having max preference 15
		 */
		for (j = 0; j < supp->num_supported_channels; j++) {
			struct supp_channel *sch = supp->supp_chanlist + j;

			if (sch->pref != 0x0f) {
				t->data[offset++] = sch->channel;	/* channel */
				channel_pref = sch->pref;
				(*num_channels)++;
			}
		}

		preference |= (channel_pref << 4) & CHANNEL_PREF_MASK;
		preference |= pref_reason & CHANNEL_PREF_REASON;
		t->data[offset++] = preference;
	}

	t->len = offset;
	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int agent_gen_radio_oper_restrict(struct agent *a,
		struct cmdu_buff *frm, int radio_index)
{
	int ret, offset = 0;
	int i, j;
	int num_restrict_opclass = 0;
	struct tlv *t;
	struct wifi_radio_element *radio = a->radios + radio_index;

	t = cmdu_reserve_tlv(frm, 256);
	if (!t)
		return -1;

	t->type = MAP_TLV_RADIO_OPERATION_RESTRICTION;

	memcpy(&t->data[offset], radio->macaddr, 6);	/* radio id */
	offset += 6;
	t->data[offset++] = num_restrict_opclass;

	/*TODO API to get the restricted channels*/
	for (i = 0; i < radio->num_supp_opclass; i++) {
#if 0
		uint8_t *num_channels;
		struct wifi_opclass_supported_element *supp =
			radio->supp_opclass + i;

		if (supp->id != radio->current_opclass)
			continue;

		t->data[offset++] = radio->current_opclass;	/* class id */
		num_channels = &t->data[offset++];
		*num_channels = 0;

		for (j = 0; j < supp->num_supported_channels; j++) {
			struct supp_channel *sch = supp->supp_chanlist + j;

			if (sch->channel == radio->current_channel)
				continue;

			t->data[offset++] = sch->channel;	/* channel */
			t->data[offset++] = 0;	/* TODO dummy values; min_freq_sep */
			(*num_channels)++;
		}
#endif
	}

	t->len = offset;
	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int agent_gen_cac_complete_report(struct agent *a, struct cmdu_buff *frm)
{
	int ret, offset = 0;
	int i;
	struct tlv *t;

	t = cmdu_reserve_tlv(frm, 256);
	if (!t)
		return -1;

	t->type = MAP_TLV_CAC_COMPLETION_REPORT;

	t->data[offset++] = a->num_radios;	/* num radio */
	for (i = 0; i < a->num_radios; i++) {
		struct wifi_radio_element *radio = a->radios + i;

		memcpy(&t->data[offset], radio->macaddr, 6);	/* radio id */
		offset += 6;
		t->data[offset++] = 0x01;	/* TODO dummy value; op class */
		t->data[offset++] = 0x01;	/* TODO dummy value; channel */

		/* TODO harcoded value; cac completion status */
		t->data[offset++] = CAC_COMP_REPORT_STATUS_OTHER;
		t->data[offset++] = 0;	/* TODO harcoded value; num_pairs */
	}

	t->len = offset;
	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

/* TODO/FIXME;
 * all the dummy values has been used in this TLV
 * As per the multi-AP spec;
 * [Countdown Seconds remaining to complete the CAC.]
 * this is 3-byte, while in i1905 this is defined 2-byte
 */
int agent_gen_cac_status_report(struct agent *a, struct cmdu_buff *frm)
{
	int i;
	int ret, offset = 0;
	struct tlv *t;
	uint8_t num_ch = 0;
	uint8_t num_pairs = 0;
	uint16_t duration = 0x0000;

	t = cmdu_reserve_tlv(frm, 256);
	if (!t)
		return -1;

	t->type = MAP_TLV_CAC_STATUS_REPORT;

	t->data[offset++] = num_ch;	/* num channels */
	for (i = 0; i < num_ch; i++) {
		t->data[offset++] = 0x00;	/* opclass */
		t->data[offset++] = 0x00;	/* channel */
		/* duration (in minutes) since CAC completed */
		BUF_PUT_BE16(t->data[offset], duration);
		offset += 2;
	}

	t->data[offset++] = num_pairs;
	for (i = 0; i < num_pairs; i++) {
		t->data[offset++] = 0x00;	/* opclass */
		t->data[offset++] = 0x00;	/* channel */
		/* duration (in seconds) remaining in the
		 * non-occupancy duration for the channel
		 */
		BUF_PUT_BE16(t->data[offset], duration);
		offset += 2;
	}

	t->data[offset++] = num_pairs;
	for (i = 0; i < num_pairs; i++) {
		t->data[offset++] = 0x00;	/* opclass */
		t->data[offset++] = 0x00;	/* channel */
		/* duration (in seconds) remaining to complete the CAC */
		BUF_PUT_BE16(t->data[offset], duration);
		offset += 2;
	}

	t->len = offset;
	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int agent_gen_tlv_error_code(struct agent *a, struct cmdu_buff *frm,
			     uint8_t *macaddr, uint8_t reason_code)
{
	struct tlv *t;
	struct tlv_error_code *data;

	t = cmdu_reserve_tlv(frm, 256);
	if (!t)
		return -1;

	t->type = MAP_TLV_ERROR_CODE;
	t->len = 7;

	data = (struct tlv_error_code *)t->data;
	data->reason = reason_code;

	if (macaddr)
		memcpy(data->macaddr, macaddr, 6);

	if (cmdu_put_tlv(frm, t)) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int agent_gen_mac(struct agent *a, struct cmdu_buff *frm, uint8_t *macaddr)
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


int agent_gen_supported_service(struct agent *a, struct cmdu_buff *frm, uint8_t service)
{
	struct tlv *t;
	int ret;

	t = cmdu_reserve_tlv(frm, 128);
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

int agent_gen_tlv_beacon_metrics_query(struct agent *a,
		struct cmdu_buff *frm, uint8_t *sta_addr,
		uint8_t opclass, uint8_t channel,
		uint8_t *bssid, uint8_t reporting_detail, char *ssid,
		uint8_t num_report, struct sta_channel_report *report,
		uint8_t num_element, uint8_t *element)
{
	struct tlv *t;
	struct tlv_beacon_metrics_query *data;
	uint8_t *data_p;
	struct ssid_query *ssidq;
	size_t ssid_len = strlen(ssid);
	int i, ret;

	/* TODO: check size */
	t = cmdu_reserve_tlv(frm, 512);
	if (!t)
		return -1;

	t->type = MAP_TLV_BEACON_METRICS_QUERY;
	/* It will be increased later for variable params */
	t->len = sizeof(struct tlv_beacon_metrics_query);

	/* Note: this cast holds only till 'reporting_detail' field */
	data = (struct tlv_beacon_metrics_query *) t->data;

	memcpy(data->sta_macaddr, sta_addr, 6);
	data->opclass = opclass;
	data->channel = channel;
	memcpy(data->bssid, bssid, 6);
	data->reporting_detail = reporting_detail;

	/* Flexible array in the middle of the struct - cast to ssid_query */
	ssidq = (struct ssid_query *) &data->ssid;
	ssidq->ssidlen = ssid_len;
	memcpy(ssidq->ssid, ssid, ssid_len);

	t->len += ssid_len;

	/* No more direct use of tlv_beacon_metrics_query structure layout
	 * from here on: data->num_report doesn't point to num_report anymore!
	 * From now on just use the data pointer to pack the data manually.
	 */
	data_p = &(ssidq->ssidlen) + 1 + ssid_len;

	/* Channel reports */
	if (num_report && report) {
		/* data->num_report */
		*data_p = num_report;
		data_p++;

		/* data->report */
		/* -1: one report always counted for in sizeof query struct */
		t->len += (num_report - 1) * sizeof(struct ap_channel_report);

		for (i = 0; i < num_report; i++) {
			struct ap_channel_report *ch_rep =
					(struct ap_channel_report *) data_p;
			int num_channel = report[i].num_channel;

			ch_rep->opclass = report[i].opclass;
			/* opclass + channel[] */
			ch_rep->len = 1 + num_channel;
			memcpy(ch_rep->channel, report[i].channel, num_channel);

			/* Increase t->len by number of channels */
			t->len += num_channel;
			/* (len + opclass) + channel[] */
			data_p += 2 + num_channel;
		}
	}

	/* Request elements */
	if (reporting_detail == 1 && num_element) {
		/* data->num_element */
		*data_p = num_element;
		/* num_element already counted for in len */
		data_p++;

		if (element) {
			/* data->element */
			t->len += num_element;
			for (i = 0; i < num_element; i++) {
				*data_p = element[i];
				data_p++;
			}
		}
	}

	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int agent_gen_tlv_unassoc_sta_lm_query(struct agent *a,
		struct cmdu_buff *frm, uint8_t opclass,
		uint8_t num_metrics, struct unassoc_sta_metric *metrics)
{
	int ret, i, j, num_sta;
	struct tlv *t;
	struct tlv_unassoc_sta_link_metrics_query *data;

	t = cmdu_reserve_tlv(frm, 512);
	if (!t)
		return -1;

	t->type = MAP_TLV_UNASSOCIATED_STA_LINK_METRICS_QUERY;
	t->len = sizeof(struct tlv_unassoc_sta_link_metrics_query);

	data = (struct tlv_unassoc_sta_link_metrics_query *) t->data;
	data->opclass = opclass;
	data->num_channel = num_metrics;

	for (i = 0; i < num_metrics; i++) {
		t->len += 2; /* two bytes: channel & num_sta */

		data->ch[i].channel = metrics[i].channel;
		num_sta = metrics[i].num_sta;

		if (num_sta > MAX_UNASSOC_STAMACS) {
			dbg("%s: error: num_sta (%d) greater than %d\n",
				__func__, num_sta, MAX_UNASSOC_STAMACS);
			num_sta = MAX_UNASSOC_STAMACS;
		}

		t->len += (num_sta * 6); /* six bytes: macaddr */

		data->ch[i].num_sta = num_sta;
		for (j = 0; j < num_sta; j++)
			memcpy(data->ch[i].sta[j].macaddr,
			       metrics[i].sta[j].macaddr, 6);
	}

	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int agent_gen_tlv_unassoc_sta_lm_report(struct agent *a,
	struct cmdu_buff *frm, uint8_t opclass,
	struct wifi_radio_element *radio)
{
	int ret;
	int offset = 0;
	struct tlv *t;
	struct tlv_unassoc_sta_link_metrics_resp *data;
	int i;
	struct timespec now;

	t = cmdu_reserve_tlv(frm, 256);
	if (!t)
		return -1;

	t->type = MAP_TLV_UNASSOCIATED_STA_LINK_METRICS_RESPONSE;
	data = (struct tlv_unassoc_sta_link_metrics_resp *)t->data;
	data->opclass = opclass;
	data->num_sta = 0; //radio->num_unassoc_sta;

	offset = sizeof(*data);

	timestamp_update(&now);

	for (i = 0; i < radio->num_unassoc_sta; i++) {
		struct wifi_unassoc_sta_element *sta_elem =
				&radio->unassoc_stalist[i];
		struct unassoc_sta_link_metrics_sta *s =
				(struct unassoc_sta_link_metrics_sta *)&t->data[offset];

		if (sta_elem->meas.opclass == opclass &&
				sta_elem->meas.rssi &&
				sta_elem->meas.rcpi != 255) {

			memcpy(s->macaddr, sta_elem->macaddr, 6);
			s->channel = sta_elem->meas.channel;
			BUF_PUT_BE32(s->time_delta, timestamp_diff_ms(now,
					sta_elem->meas.timestamp));
			s->ul_rcpi = sta_elem->meas.rcpi;

			offset += sizeof(*s);
			data->num_sta++;

			/* Get rid of the measurement data after sending resp */
			memset(&sta_elem->meas, 0, sizeof(struct wifi_sta_measurement));
		}
	}

	t->len = offset;

	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int agent_gen_tlv_beacon_metrics_resp(struct agent *a,
		uint8_t *tlv, uint8_t *sta_addr,
		uint8_t report_elems_nr, uint8_t *report_elem,
		uint16_t elem_len)
{
	struct tlv_beacon_metrics_resp *data;
	struct tlv *t = (struct tlv *) tlv;
	uint16_t len = sizeof(struct tlv_beacon_metrics_resp) + elem_len;

	if (!t)
		return -1;

	t->type = MAP_TLV_BEACON_METRICS_RESPONSE;
	buf_put_be16((uint8_t *)&t->len, len); /* swap */
	data = (struct tlv_beacon_metrics_resp *) t->data;

	memcpy(data->sta_macaddr, sta_addr, 6);
	//data->reserved = 0;
	data->num_element = report_elems_nr;

	if (report_elems_nr) {
		memcpy(data->element, report_elem, elem_len);
	}

	return 0;
}

int agent_gen_steer_btm_report(struct agent *a, struct cmdu_buff *frm,
		uint8_t *target_bssid, uint8_t *src_bssid,
		uint8_t *sta, uint8_t status_code)
{
	int ret;
	struct tlv *t;
	struct tlv_steer_btm_report *data;

	t = cmdu_reserve_tlv(frm, 40);
	if (!t)
		return -1;

	t->type = MAP_TLV_STEERING_BTM_REPORT;
	t->len = sizeof(*data);
	data = (struct tlv_steer_btm_report *)t->data;

	memcpy(data->bssid, src_bssid, 6);
	memcpy(data->sta_macaddr, sta, 6);
	data->status = status_code;
	if (status_code == 0x00)
		memcpy(data->target_bssid, target_bssid, 6);

	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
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

int agent_gen_radio_metrics(struct agent *a, struct cmdu_buff *frm,
		int radio_index)
{
	int ret;
	struct tlv *t;
	struct tlv_radio_metrics *data;
	struct wifi_radio_element *radio = a->radios + radio_index;

	t = cmdu_reserve_tlv(frm, 30);
	if (!t)
		return -1;

	t->type = MAP_TLV_RADIO_METRICS;
	t->len = sizeof(*data);
	data = (struct tlv_radio_metrics *) t->data;

	memcpy(data->radio, radio->macaddr, 6);
	data->noise = radio->anpi;
	data->transmit = radio->tx_utilization;
	data->receive_self = radio->rx_utilization;
	data->receive_other = radio->other_utilization;

	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int agent_gen_ap_metrics(struct agent *a, struct cmdu_buff *frm,
		int radio_index, int bss_index)
{
	int ret;
	int copy_index = 0;
	struct tlv *t;
	struct tlv_ap_metrics *data;
	struct wifi_radio_element *radio = a->radios + radio_index;
	struct wifi_bss_element *bss = radio->bsslist + bss_index;
	struct netif_fh *fh;

	t = cmdu_reserve_tlv(frm, 64);
	if (!t)
		return -1;

	t->type = MAP_TLV_AP_METRICS;
	t->len = sizeof(*data);
	data = (struct tlv_ap_metrics *) t->data;

	memcpy(data->bssid, bss->bssid, 6);
	// TODO:FIXME, channel_utilization
	data->channel_utilization = 0;
	fh = wifi_get_netif_by_bssid(a, bss->bssid);
	if (!fh)
		return -1;

	BUF_PUT_BE16(data->num_station, fh->nbr_sta);
	data->esp_ac = ESP_AC_BE;
	memcpy(data->esp_be, bss->est_wmm_be, 3);

	if (bss->is_ac_bk) {
		data->esp_ac |= ESP_AC_BK;
		memcpy(data->esp + copy_index, bss->est_wmm_bk, 3);
		copy_index += 3;
	}

	if (bss->is_ac_vo) {
		data->esp_ac |= ESP_AC_VO;
		memcpy(data->esp + copy_index, bss->est_wmm_vo, 3);
		copy_index += 3;
	}

	if (bss->is_ac_vi) {
		data->esp_ac |= ESP_AC_VI;
		memcpy(data->esp + copy_index, bss->est_wmm_vi, 3);
		copy_index += 3;
	}

	t->len += copy_index;
	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int agent_gen_ap_ext_metrics(struct agent *a, struct cmdu_buff *frm,
		int radio_index, int bss_index)
{
	int ret;
	struct tlv *t;
	struct tlv_ap_ext_metrics *data;
	struct wifi_radio_element *radio = a->radios + radio_index;
	struct wifi_bss_element *bss = radio->bsslist + bss_index;

	t = cmdu_reserve_tlv(frm, 64);
	if (!t)
		return -1;

	t->type = MAP_TLV_AP_EXTENDED_METRICS;
	t->len = sizeof(*data);
	data = (struct tlv_ap_ext_metrics *) t->data;

	memcpy(data->bssid, bss->bssid, 6);
	BUF_PUT_BE32(data->tx_bytes_ucast, bss->tx_ucast_bytes);
	BUF_PUT_BE32(data->rx_bytes_ucast, bss->rx_ucast_bytes);
	BUF_PUT_BE32(data->tx_bytes_mcast, bss->tx_mcast_bytes);
	BUF_PUT_BE32(data->rx_bytes_mcast, bss->rx_mcast_bytes);
	BUF_PUT_BE32(data->tx_bytes_bcast, bss->tx_bcast_bytes);
	BUF_PUT_BE32(data->rx_bytes_bcast, bss->rx_bcast_bytes);

	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int agent_gen_assoc_sta_traffic_stats(struct agent *a,
		struct cmdu_buff *frm, struct sta *s)
{
	int ret;
	struct tlv *t;
	struct tlv_assoc_sta_traffic_stats *data;

	t = cmdu_reserve_tlv(frm, 64);
	if (!t)
		return -1;

	t->type = MAP_TLV_ASSOCIATED_STA_TRAFFIC_STATS;
	t->len = sizeof(*data);
	data = (struct tlv_assoc_sta_traffic_stats *) t->data;

	memcpy(data->macaddr, s->macaddr, 6);
	BUF_PUT_BE32(data->tx_bytes, s->tx_bytes);
	BUF_PUT_BE32(data->rx_bytes, s->rx_bytes);
	BUF_PUT_BE32(data->tx_packets, s->tx_pkts);
	BUF_PUT_BE32(data->rx_packets, s->rx_pkts);
	BUF_PUT_BE32(data->tx_err_packets, s->tx_fail_pkts);
	BUF_PUT_BE32(data->rx_err_packets, s->rx_fail_pkts);
	//TODO:FIXME. align this field
	BUF_PUT_BE32(data->rtx_packets, 0);

	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int agent_gen_assoc_sta_link_metrics(struct agent *a,
		struct cmdu_buff *frm, struct sta *s, uint8_t *bssid)
{
	int ret, i;
	int offset = 0;
	struct tlv *t;
	struct tlv_assoc_sta_link_metrics *data;

	t = cmdu_reserve_tlv(frm, 256);
	if (!t)
		return -1;

	t->type = MAP_TLV_ASSOCIATED_STA_LINK_METRICS;
	data = (struct tlv_assoc_sta_link_metrics *) t->data;
	memcpy(data->macaddr, s->macaddr, 6);
	data->num_bss = 1;
	offset = sizeof(*data);

	for (i = 0; i < data->num_bss; i++) {
		struct assoc_sta_link_metrics_bss *b =
			(struct assoc_sta_link_metrics_bss *)&t->data[offset];

		memcpy(b->bssid, bssid, 6);
		BUF_PUT_BE32(b->time_delta, s->connected_ms);
		BUF_PUT_BE32(b->dl_thput, s->rx_thput);
		BUF_PUT_BE32(b->ul_thput, s->tx_thput);
		b->ul_rcpi = rssi_to_rcpi(s->rssi[0]);
		offset += sizeof(*b);
	}

	t->len = offset;

	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int agent_gen_assoc_sta_ext_link_metric(struct agent *a,
		struct cmdu_buff *frm, struct sta *s, uint8_t *bssid)
{
	int ret, i;
	int offset = 0;
	struct tlv *t;
	struct tlv_sta_ext_link_metric *data;

	t = cmdu_reserve_tlv(frm, 256);
	if (!t)
		return -1;

	t->type = MAP_TLV_ASSOCIATED_STA_EXT_LINK_METRICS;
	data = (struct tlv_sta_ext_link_metric *) t->data;
	memcpy(data->macaddr, s->macaddr, 6);
	data->num_bss = 1;
	offset = sizeof(*data);

	for (i = 0; i < data->num_bss; i++) {
		struct sta_ext_link_metric_bss *b =
			(struct sta_ext_link_metric_bss *)&t->data[offset];

		memcpy(b->bssid, bssid, 6);
		BUF_PUT_BE32(b->dl_rate, s->rx_rate);
		BUF_PUT_BE32(b->ul_rate, s->tx_rate);
		BUF_PUT_BE32(b->rx_util, s->rx_airtime);
		BUF_PUT_BE32(b->tx_util, s->tx_airtime);
		offset += sizeof(*b);
	}

	t->len = offset;

	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int agent_gen_ap_radio_identifier(struct agent *a,
		struct cmdu_buff *frm, uint8_t *radio_id)
{
	int ret;
	struct tlv *t;
	struct tlv_ap_radio_identifier *data;

	t = cmdu_reserve_tlv(frm, 20);
	if (!t)
		return -1;

	t->type = MAP_TLV_AP_RADIO_IDENTIFIER;
	t->len = sizeof(*data);
	data = (struct tlv_ap_radio_identifier *) t->data;
	memcpy(data->radio, radio_id, 6);

	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int agent_gen_ap_metric_query(struct agent *a, struct cmdu_buff *frm,
		int num_bss, uint8_t *bsslist)
{
	int i, ret;
	struct tlv *t;
	struct tlv_ap_metric_query *data;

	t = cmdu_reserve_tlv(frm, 512);
	if (!t)
		return -1;

	t->type = MAP_TLV_AP_METRIC_QUERY;
	t->len = sizeof(*data) + (6 * num_bss);
	data = (struct tlv_ap_metric_query *) t->data;

	data->num_bss = num_bss;
	for (i = 0; i < data->num_bss; i++)
		memcpy(data->bss[i].bssid, &bsslist[i * 6], 6);

	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int agent_gen_source_info(struct agent *a,
		struct cmdu_buff *frm, uint8_t *mac)
{
	int ret;
	struct tlv *t;
	struct tlv_source_info *data;

	if (!mac)
		return -1;

	t = cmdu_reserve_tlv(frm, 20);
	if (!t)
		return -1;

	t->type = MAP_TLV_SOURCE_INFO;
	t->len = sizeof(*data);
	data = (struct tlv_source_info *) t->data;

	memcpy(data->macaddr, mac, 6);

	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int agent_gen_tunnel_msg_type(struct agent *a,
		struct cmdu_buff *frm, uint8_t protocol)
{
	int ret;
	struct tlv *t;
	struct tlv_tunnel_msg_type *data;

	t = cmdu_reserve_tlv(frm, 20);
	if (!t)
		return -1;

	t->type = MAP_TLV_TUNNELED_MSG_TYPE;
	t->len = sizeof(*data);
	data = (struct tlv_tunnel_msg_type *) t->data;

	data->type = protocol;

	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int agent_gen_tunneled(struct agent *a, struct cmdu_buff *frm,
		int frame_len, uint8_t *frame_body)
{
	int ret;
	struct tlv *t;
	struct tlv_tunneled *data;

	if ((!frame_body) || (frame_len <= 0))
		return -1;

	t = cmdu_reserve_tlv(frm, 1024);
	if (!t)
		return -1;

	t->type = MAP_TLV_TUNNELED;
	t->len = frame_len;
	data = (struct tlv_tunneled *) t->data;

	memcpy(data->frame, frame_body, frame_len);

	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int fill_steering_policy_from_tlv(struct agent *a,
		struct tlv_steering_policy *p,
		struct uci_context *ctx, struct uci_package *pkg,
		int skip_offset)
{
	int ret, i, offset = 0;
	int num_radio;
	struct uci_element *e;
	struct uci_ptr ptr;
	char buf[64] = {0};
	uint8_t *data = (uint8_t *)p;

	offset = skip_offset;
	num_radio = data[offset++];
	for (i = 0; i < num_radio; i++) {
		int j, k;
		int radio_index;
		uint8_t steer_policy;
		uint8_t util_threshold;
		uint8_t rcpi_threshold;
		struct wifi_radio_element *radio;
		int ifs_index = -1;
		uint8_t radio_id[6] = {0};

		memcpy(radio_id, data + offset, 6);
		offset += 6;
		steer_policy = data[offset++];
		util_threshold = data[offset++];
		rcpi_threshold = data[offset++];

		radio_index = get_radio_index(a, radio_id);
		if (radio_index == -1)
			continue;

		radio = a->radios + radio_index;
		for (j = 0; j < WIFI_DEVICE_MAX_NUM; j++) {
			if (!strcmp(a->ifs[j].radio, radio->name)) {
				ifs_index = j;
				break;
			}
		}

		if (ifs_index == -1)
			continue;

		/* add the configuration in each iface section for specific radio */
		for (k = 0; k < WIFI_DEVICE_MAX_NUM; k++) {
			uci_foreach_element(&pkg->sections, e) {
				char iface_name[16] = {0};
				struct uci_section *s = uci_to_section(e);
				struct uci_element *e1;

				if (strcmp(s->type, "fh-iface"))
					continue;

				memset(buf, 0, sizeof(buf));
				snprintf(buf, sizeof(buf) - 1, "%s.%s.ifname",
						pkg->e.name, s->e.name);
				ret = uci_lookup_ptr(ctx, &ptr, buf, true);
				if (ptr.value && (ret != UCI_OK)) {
					fprintf(stderr, "value not found\n");
					continue;
				}

				e1 = ptr.last;
				if (e1->type == UCI_TYPE_OPTION)
					strncpy(iface_name, ptr.o->v.string, 15);

				if (strcmp(iface_name, a->ifs[ifs_index].iface[k].name))
					continue;

				/* Add the policy config params */
				memset(buf, 0, sizeof(buf));
				snprintf(buf, sizeof(buf) - 1,
						"%s.%s.policy=%d",
						pkg->e.name, s->e.name,
						steer_policy);
				ret = uci_lookup_ptr(ctx, &ptr, buf, true);
				if (ret != UCI_OK)
					return -1;

				uci_set(ctx, &ptr);
				uci_save(ctx, ptr.p);

				memset(buf, 0, sizeof(buf));
				snprintf(buf, sizeof(buf) - 1,
						"%s.%s.util_threshold=%d",
						pkg->e.name, s->e.name,
						util_threshold);
				ret = uci_lookup_ptr(ctx, &ptr, buf, true);
				if (ret != UCI_OK)
					return -1;

				uci_set(ctx, &ptr);
				uci_save(ctx, ptr.p);

				memset(buf, 0, sizeof(buf));
				snprintf(buf, sizeof(buf) - 1,
						"%s.%s.rcpi_threshold=%d",
						pkg->e.name, s->e.name,
						rcpi_threshold);
				ret = uci_lookup_ptr(ctx, &ptr, buf, true);
				if (ret != UCI_OK)
					return -1;

				uci_set(ctx, &ptr);
				uci_save(ctx, ptr.p);

				break;
			}
		}
	}

	return 0;
}

/* for tlv_steering_policy:
 * num_radios = 1 && radio_id == 'ff:ff:ff:ff:ff:ff'
 * Means the config need to apply for all fh-iface section;
 */
int fill_steering_policy_all(struct agent *a,
		struct tlv_steering_policy *p,
		struct uci_context *ctx, struct uci_package *pkg,
		int skip_offset)
{
	int ret, offset = 0;
	struct uci_element *e;
	struct uci_ptr ptr;
	char buf[64] = {0};
	uint8_t *data = (uint8_t *)p;
	uint8_t steer_policy;
	uint8_t util_threshold;
	uint8_t rcpi_threshold;

	/* add the configuration in each iface section */
	offset = skip_offset + 1 + 6;
	steer_policy = data[offset++];
	util_threshold = data[offset++];
	rcpi_threshold = data[offset++];

	uci_foreach_element(&pkg->sections, e) {
		struct uci_section *s = uci_to_section(e);

		if (strcmp(s->type, "fh-iface"))
			continue;

		/* Add the policy config params */
		memset(buf, 0, sizeof(buf));
		snprintf(buf, sizeof(buf) - 1,
				"%s.%s.policy=%d",
				pkg->e.name, s->e.name,
				steer_policy);
		ret = uci_lookup_ptr(ctx, &ptr, buf, true);
		if (ret != UCI_OK)
			return -1;

		uci_set(ctx, &ptr);
		uci_save(ctx, ptr.p);

		memset(buf, 0, sizeof(buf));
		snprintf(buf, sizeof(buf) - 1,
				"%s.%s.util_threshold=%d",
				pkg->e.name, s->e.name,
				util_threshold);
		ret = uci_lookup_ptr(ctx, &ptr, buf, true);
		if (ret != UCI_OK)
			return -1;

		uci_set(ctx, &ptr);
		uci_save(ctx, ptr.p);

		memset(buf, 0, sizeof(buf));
		snprintf(buf, sizeof(buf) - 1,
				"%s.%s.rcpi_threshold=%d",
				pkg->e.name, s->e.name,
				rcpi_threshold);
		ret = uci_lookup_ptr(ctx, &ptr, buf, true);
		if (ret != UCI_OK)
			return -1;

		uci_set(ctx, &ptr);
		uci_save(ctx, ptr.p);
	}

	return 0;
}

int agent_fill_steering_policy(struct agent *a,
		struct tlv_steering_policy *p,
		struct uci_context *ctx, struct uci_package *pkg)
{
	int ret, i, num_radio;
	int offset = 0, skip_offset;
	int local_disallowed_sta_nr;
	int btm_disallowed_sta_nr;
	struct uci_element *e;
	struct uci_ptr ptr;
	char buf[64] = {0};
	char addr[18] = {0};
	uint8_t mac[6] = {0};
	uint8_t radio_id[6] = {0};
	uint8_t *data = (uint8_t *)p;
	uint8_t generic_id[6] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff};

	/* Add exclude list & btm exclude list in 'agent' section */
	uci_foreach_element(&pkg->sections, e) {
		struct uci_section *s = uci_to_section(e);

		if (strcmp(s->type, "agent"))
			continue;

		local_disallowed_sta_nr = data[offset++];
		for (i = 0; i < local_disallowed_sta_nr; i++) {
			bool is_entry = false;
			struct uci_element *e1;
			struct uci_option *o;

			memset(addr, 0, sizeof(addr));
			memset(mac, 0, sizeof(mac));
			memcpy(mac, data + offset, 6);
			offset += 6;
			hwaddr_ntoa(mac, addr);

			memset(buf, 0, sizeof(buf));
			snprintf(buf, sizeof(buf) - 1,
					"%s.%s.%s", pkg->e.name,
					s->e.name, "steer_exclude");
			ret = uci_lookup_ptr(ctx, &ptr, buf, true);
			if (ret != UCI_OK)
				return -1;

			o = ptr.o;
			if ((ptr.flags & UCI_LOOKUP_COMPLETE) &&
					(o->type == UCI_TYPE_LIST)) {
				uci_foreach_element(&o->v.list, e1) {
					if (!strncmp(e1->name, addr, sizeof(addr) - 1)) {
						is_entry = true;
						break;
					}
				}
			}

			/* skip, entry already available */
			if (is_entry)
				continue;

			memset(buf, 0, sizeof(buf));
			snprintf(buf, sizeof(buf) - 1,
					"%s.%s.steer_exclude=%s",
					pkg->e.name, s->e.name, addr);
			ret = uci_lookup_ptr(ctx, &ptr, buf, true);
			if (ret != UCI_OK)
				return -1;

			uci_add_list(ctx, &ptr);
			uci_save(ctx, ptr.p);
		}

		btm_disallowed_sta_nr = data[offset++];
		for (i = 0; i < btm_disallowed_sta_nr; i++) {
			bool is_entry = false;
			struct uci_element *e1;
			struct uci_option *o;

			memset(addr, 0, sizeof(addr));
			memset(mac, 0, sizeof(mac));
			memcpy(mac, data + offset, 6);
			offset += 6;
			hwaddr_ntoa(mac, addr);

			memset(buf, 0, sizeof(buf));
			snprintf(buf, sizeof(buf) - 1,
					"%s.%s.%s", pkg->e.name,
					s->e.name, "steer_exclude_btm");
			ret = uci_lookup_ptr(ctx, &ptr, buf, true);
			if (ret != UCI_OK)
				return -1;

			o = ptr.o;
			if ((ptr.flags & UCI_LOOKUP_COMPLETE) &&
					(o->type == UCI_TYPE_LIST)) {
				uci_foreach_element(&o->v.list, e1) {
					if (!strncmp(e1->name, addr, sizeof(addr) - 1)) {
						is_entry = true;
						break;
					}
				}
			}

			/* skip, entry already available */
			if (is_entry)
				continue;

			memset(buf, 0, sizeof(buf));
			snprintf(buf, sizeof(buf) - 1,
					"%s.%s.steer_exclude_btm=%s",
					pkg->e.name, s->e.name, addr);
			ret = uci_lookup_ptr(ctx, &ptr, buf, true);
			if (ret != UCI_OK)
				return -1;

			uci_add_list(ctx, &ptr);
			uci_save(ctx, ptr.p);
		}

		break;
	}

	skip_offset = offset;
	num_radio = data[offset++];
	memcpy(radio_id, data + offset, 6);
	if ((num_radio == 1) &&
			!memcmp(radio_id, generic_id, 6)) {
		fill_steering_policy_all(a, p, ctx, pkg, skip_offset);
	} else
		fill_steering_policy_from_tlv(a, p, ctx, pkg, skip_offset);

	return 0;
}

int fill_metric_report_policy_from_tlv(struct agent *a,
		struct tlv_metric_report_policy *p, struct uci_context *ctx,
		struct uci_package *pkg)
{
	int ret, i;
	int offset = 0;
	int num_radio;
	struct uci_element *e;
	struct uci_ptr ptr;
	char buf[64] = {0};
	uint8_t *data = (uint8_t *)p;

	offset = 1;
	num_radio = data[offset++];
	/* Add radio specific params in fh-iface section */
	for (i = 0; i < num_radio; i++) {
		int j, k;
		int ifs_index = -1;
		int radio_index;
		uint8_t rcpi_threshold;
		uint8_t rcpi_hysteresis;
		uint8_t util_threshold;
		uint8_t include;
		uint8_t radio_id[6] = {0};
		struct wifi_radio_element *radio;

		memcpy(radio_id, data + offset, 6);
		offset += 6;
		rcpi_threshold = data[offset++];
		rcpi_hysteresis = data[offset++];
		util_threshold = data[offset++];
		include = data[offset++];

		radio_index = get_radio_index(a, radio_id);
		if (radio_index == -1)
			continue;

		radio = a->radios + radio_index;
		for (j = 0; j < WIFI_DEVICE_MAX_NUM; j++) {
			if (!strcmp(a->ifs[j].radio, radio->name)) {
				ifs_index = j;
				break;
			}
		}

		if (ifs_index == -1)
			continue;

		/* add configuration in each iface section for specific radio */
		for (k = 0; k < WIFI_DEVICE_MAX_NUM; k++) {
			uci_foreach_element(&pkg->sections, e) {
				char iface_name[16] = {0};
				struct uci_section *s = uci_to_section(e);
				struct uci_element *e1;

				if (strcmp(s->type, "fh-iface"))
					continue;

				memset(buf, 0, sizeof(buf));
				snprintf(buf, sizeof(buf) - 1, "%s.%s.ifname",
						pkg->e.name, s->e.name);
				ret = uci_lookup_ptr(ctx, &ptr, buf, true);
				if (ptr.value && (ret != UCI_OK)) {
					fprintf(stderr, "value not found\n");
					continue;
				}

				e1 = ptr.last;
				if (e1->type == UCI_TYPE_OPTION)
					strncpy(iface_name, ptr.o->v.string, 15);

				if (strcmp(iface_name, a->ifs[ifs_index].iface[k].name))
					continue;

				/* Add the policy config params */
				memset(buf, 0, sizeof(buf));
				snprintf(buf, sizeof(buf) - 1,
						"%s.%s.report_rcpi_threshold=%d",
						pkg->e.name, s->e.name,
						rcpi_threshold);
				ret = uci_lookup_ptr(ctx, &ptr, buf, true);
				if (ret != UCI_OK)
					return -1;

				uci_set(ctx, &ptr);
				uci_save(ctx, ptr.p);

				memset(buf, 0, sizeof(buf));
				snprintf(buf, sizeof(buf) - 1,
						"%s.%s.rcpi_hysteresis_margin=%d",
						pkg->e.name, s->e.name,
						rcpi_hysteresis);
				ret = uci_lookup_ptr(ctx, &ptr, buf, true);
				if (ret != UCI_OK)
					return -1;

				uci_set(ctx, &ptr);
				uci_save(ctx, ptr.p);

				memset(buf, 0, sizeof(buf));
				snprintf(buf, sizeof(buf) - 1,
						"%s.%s.report_util_threshold=%d",
						pkg->e.name, s->e.name,
						util_threshold);
				ret = uci_lookup_ptr(ctx, &ptr, buf, true);
				if (ret != UCI_OK)
					return -1;

				uci_set(ctx, &ptr);
				uci_save(ctx, ptr.p);

				memset(buf, 0, sizeof(buf));
				snprintf(buf, sizeof(buf) - 1,
						"%s.%s.include_sta_stats=%d",
						pkg->e.name, s->e.name,
						(include & INCLUDE_STA_STATS ? 1 : 0));
				ret = uci_lookup_ptr(ctx, &ptr, buf, true);
				if (ret != UCI_OK)
					return -1;

				uci_set(ctx, &ptr);
				uci_save(ctx, ptr.p);

				memset(buf, 0, sizeof(buf));
				snprintf(buf, sizeof(buf) - 1,
						"%s.%s.include_sta_metric=%d",
						pkg->e.name, s->e.name,
						(include & INCLUDE_STA_LINK_METRICS ? 1 : 0));
				ret = uci_lookup_ptr(ctx, &ptr, buf, true);
				if (ret != UCI_OK)
					return -1;

				uci_set(ctx, &ptr);
				uci_save(ctx, ptr.p);

				break;
			}
		}

	}

	return 0;
}

/* for metric_reporting_policy_tlv:
 * num_radio = 1 && radio_id == ff:ff:ff:ff:ff:ff;
 * config need to apply on all fh-iface section.
 */
int fill_metric_report_policy_all(struct agent *a,
		struct tlv_metric_report_policy *p, struct uci_context *ctx,
		struct uci_package *pkg)
{
	int ret;
	int offset = 0;
	struct uci_element *e;
	struct uci_ptr ptr;
	char buf[64] = {0};
	uint8_t *data = (uint8_t *)p;
	uint8_t rcpi_threshold;
	uint8_t rcpi_hysteresis;
	uint8_t util_threshold;
	uint8_t include;

	offset = 1 + 1 + 6;
	rcpi_threshold = data[offset++];
	rcpi_hysteresis = data[offset++];
	util_threshold = data[offset++];
	include = data[offset++];

	/* add configuration in each iface section */
	uci_foreach_element(&pkg->sections, e) {
		struct uci_section *s = uci_to_section(e);

		if (strcmp(s->type, "fh-iface"))
			continue;

		/* Add the policy config params */
		memset(buf, 0, sizeof(buf));
		snprintf(buf, sizeof(buf) - 1,
				"%s.%s.report_rcpi_threshold=%d",
				pkg->e.name, s->e.name,
				rcpi_threshold);
		ret = uci_lookup_ptr(ctx, &ptr, buf, true);
		if (ret != UCI_OK)
			return -1;

		uci_set(ctx, &ptr);
		uci_save(ctx, ptr.p);

		memset(buf, 0, sizeof(buf));
		snprintf(buf, sizeof(buf) - 1,
				"%s.%s.rcpi_hysteresis_margin=%d",
				pkg->e.name, s->e.name,
				rcpi_hysteresis);
		ret = uci_lookup_ptr(ctx, &ptr, buf, true);
		if (ret != UCI_OK)
			return -1;

		uci_set(ctx, &ptr);
		uci_save(ctx, ptr.p);

		memset(buf, 0, sizeof(buf));
		snprintf(buf, sizeof(buf) - 1,
				"%s.%s.report_util_threshold=%d",
				pkg->e.name, s->e.name,
				util_threshold);
		ret = uci_lookup_ptr(ctx, &ptr, buf, true);
		if (ret != UCI_OK)
			return -1;

		uci_set(ctx, &ptr);
		uci_save(ctx, ptr.p);

		memset(buf, 0, sizeof(buf));
		snprintf(buf, sizeof(buf) - 1,
				"%s.%s.include_sta_stats=%d",
				pkg->e.name, s->e.name,
				(include & INCLUDE_STA_STATS ? 1: 0));
		ret = uci_lookup_ptr(ctx, &ptr, buf, true);
		if (ret != UCI_OK)
			return -1;

		uci_set(ctx, &ptr);
		uci_save(ctx, ptr.p);

		memset(buf, 0, sizeof(buf));
		snprintf(buf, sizeof(buf) - 1,
				"%s.%s.include_sta_metric=%d",
				pkg->e.name, s->e.name,
				(include & INCLUDE_STA_LINK_METRICS ? 1 : 0));
		ret = uci_lookup_ptr(ctx, &ptr, buf, true);
		if (ret != UCI_OK)
			return -1;

		uci_set(ctx, &ptr);
		uci_save(ctx, ptr.p);
	}

	return 0;
}


int agent_fill_metric_report_policy(struct agent *a,
		struct tlv_metric_report_policy *p, struct uci_context *ctx,
		struct uci_package *pkg)
{
	int ret, offset = 0;
	int num_radio;
	uint8_t radio_id[6] = {0};
	struct uci_element *e;
	struct uci_ptr ptr;
	char buf[64] = {0};
	bool is_section_found = false;
	uint8_t *data = (uint8_t *)p;
	struct uci_section *s;
	uint8_t generic_id[6] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff};

	uci_foreach_element(&pkg->sections, e) {
		s = uci_to_section(e);

		if (!strcmp(s->type, "policy")) {
			is_section_found = true;
			break;
		}
	}

	if (!is_section_found) {
		/* add a new section 'policy' */
		ret = uci_add_section(ctx, pkg, "policy", &s);
		if (ret != UCI_OK)
			return -1;

		uci_save(ctx, pkg);
	}

	memset(buf, 0, sizeof(buf));
	snprintf(buf, sizeof(buf) - 1,
			"%s.%s.report_interval=%d",
			pkg->e.name, s->e.name, data[offset++]);
	ret = uci_lookup_ptr(ctx, &ptr, buf, true);
	if (ret != UCI_OK)
		return -1;

	uci_set(ctx, &ptr);
	uci_save(ctx, ptr.p);

	num_radio = data[offset++];
	memcpy(radio_id, data + offset, 6);
	if ((num_radio == 1) &&
			!memcmp(radio_id, generic_id, 6)) {
		fill_metric_report_policy_all(a, p, ctx, pkg);
	} else
		fill_metric_report_policy_from_tlv(a, p, ctx, pkg);

	return 0;
}

int agent_fill_8021q_setting(struct agent *a,
		struct tlv_default_8021q_settings *p)
{
	int ret;
	struct uci_element *e;
	struct uci_ptr ptr;
	char buf[64] = {0};
	struct uci_section *s;
	bool is_section_found = false;
	struct uci_context *ctx;
	struct uci_package *pkg;

	ctx = uci_alloc_context();
	if (!ctx)
		return -1;

	if (uci_load(ctx, "mapagent", &pkg)) {
		uci_free_context(ctx);
		return -1;
	}

	uci_foreach_element(&pkg->sections, e) {
		s = uci_to_section(e);

		if (!strcmp(s->type, "policy")) {
			is_section_found = true;
			break;
		}
	}

	if (!is_section_found) {
		/* add a new section 'policy' */
		ret = uci_add_section(ctx, pkg, "policy", &s);
		if (ret != UCI_OK)
			return -1;

		uci_save(ctx, pkg);
	}

	memset(buf, 0, sizeof(buf));
	snprintf(buf, sizeof(buf) - 1, "%s.%s.pvid=%d",
			pkg->e.name, s->e.name,
			BUF_GET_BE16(p->pvid));
	ret = uci_lookup_ptr(ctx, &ptr, buf, true);
	if (ret != UCI_OK)
		return -1;

	uci_set(ctx, &ptr);
	uci_save(ctx, ptr.p);

	memset(buf, 0, sizeof(buf));
	snprintf(buf, sizeof(buf) - 1, "%s.%s.pcp_default=%d",
			pkg->e.name, s->e.name,
			(p->pcp & PCP_MASK) >> 5);
	ret = uci_lookup_ptr(ctx, &ptr, buf, true);
	if (ret != UCI_OK)
		return -1;

	uci_set(ctx, &ptr);
	uci_save(ctx, ptr.p);

	uci_unload(ctx, pkg);
	uci_free_context(ctx);
	return 0;
}

int agent_fill_traffic_sep_policy(struct agent *a,
		struct tlv_traffic_sep_policy *p)
{
	int ret, i;
	int offset = 0;
	int num_ssid;
	uint8_t *data = (uint8_t *)p;
	struct uci_element *e;
	struct uci_ptr ptr;
	char buf[64];
	struct uci_context *ctx;
	struct uci_package *pkg;

	ctx = uci_alloc_context();
	if (!ctx)
		return -1;

	if (uci_load(ctx, "mapagent", &pkg)) {
		uci_free_context(ctx);
		return -1;
	}

	num_ssid = data[offset++];
	for (i = 0; i < num_ssid; i++) {
		int ssid_len;
		uint16_t vid;
		char ssid[32] = {0};

		ssid_len = data[offset++];
		memcpy(ssid, data + offset, ssid_len);
		offset += ssid_len;
		vid = BUF_GET_BE16(data[offset]);
		offset += 2;

		uci_foreach_element(&pkg->sections, e) {
			struct uci_element *e1;
			struct uci_section *s = uci_to_section(e);
			char section_ssid[32] = {0};

			if (strcmp(s->type, "fh-iface") &&
					strcmp(s->type, "bk-iface"))
				continue;

			memset(buf, 0, sizeof(buf));
			snprintf(buf, sizeof(buf) - 1, "%s.%s.ssid",
					pkg->e.name, s->e.name);
			ret = uci_lookup_ptr(ctx, &ptr, buf, true);
			if (ret != UCI_OK)
				return -1;


			e1 = ptr.last;
			if (e1->type == UCI_TYPE_OPTION)
				strncpy(section_ssid, ptr.o->v.string, 31);

			if (strncmp(section_ssid, ssid, ssid_len))
				continue;

			memset(buf, 0, sizeof(buf));
			snprintf(buf, sizeof(buf) - 1, "%s.%s.vid=%d",
					pkg->e.name, s->e.name,
					vid);
			ret = uci_lookup_ptr(ctx, &ptr, buf, true);
			if (ret != UCI_OK)
				return -1;

			uci_set(ctx, &ptr);
			uci_save(ctx, ptr.p);
			break;
		}
	}

	uci_unload(ctx, pkg);
	uci_free_context(ctx);
	return 0;
}

int agent_fill_ch_scan_rep_policy(struct agent *a,
		struct tlv_channel_scan_report_policy *p, struct uci_context *ctx,
		struct uci_package *pkg)
{
	int ret;
	struct uci_element *e;
	struct uci_ptr ptr;
	char buf[64] = {0};
	bool is_section_found = false;
	struct uci_section *s;

	uci_foreach_element(&pkg->sections, e) {
		s = uci_to_section(e);

		if (!strcmp(s->type, "policy")) {
			is_section_found = true;
			break;
		}
	}

	if (!is_section_found) {
		/* add a new section 'policy' */
		ret = uci_add_section(ctx, pkg, "policy", &s);
		if (ret != UCI_OK)
			return -1;

		uci_save(ctx, pkg);
	}

	memset(buf, 0, sizeof(buf));
	snprintf(buf, sizeof(buf) - 1, "%s.%s.report_scan=%d",
			pkg->e.name, s->e.name,
			p->report & REPORT_CHANNEL_SCANS ? 1 : 0);
	ret = uci_lookup_ptr(ctx, &ptr, buf, true);
	if (ret != UCI_OK)
		return -1;

	uci_set(ctx, &ptr);
	uci_save(ctx, ptr.p);

	return 0;
}

int agent_fill_unsuccess_assoc_policy(struct agent *a,
		struct tlv_unsuccess_assoc_policy *p, struct uci_context *ctx,
		struct uci_package *pkg)
{
	int ret;
	struct uci_element *e;
	struct uci_ptr ptr;
	char buf[64] = {0};
	bool is_section_found = false;
	struct uci_section *s;

	uci_foreach_element(&pkg->sections, e) {
		s = uci_to_section(e);

		if (!strcmp(s->type, "policy")) {
			is_section_found = true;
			break;
		}
	}

	if (!is_section_found) {
		/* add a new section 'policy' */
		ret = uci_add_section(ctx, pkg, "policy", &s);
		if (ret != UCI_OK)
			return -1;

		uci_save(ctx, pkg);
	}

	memset(buf, 0, sizeof(buf));
	snprintf(buf, sizeof(buf) - 1,
			"%s.%s.report_sta_assocfails=%d",
			pkg->e.name, s->e.name,
			p->report & UNSUCCESSFUL_ASSOC_REPORT ? 1 : 0);
	ret = uci_lookup_ptr(ctx, &ptr, buf, true);
	if (ret != UCI_OK)
		return -1;

	uci_set(ctx, &ptr);
	uci_save(ctx, ptr.p);

	memset(buf, 0, sizeof(buf));
	snprintf(buf, sizeof(buf) - 1,
			"%s.%s.report_sta_assocfails_rate=%d",
			pkg->e.name, s->e.name,
			BUF_GET_BE32(p->max_report_rate));
	ret = uci_lookup_ptr(ctx, &ptr, buf, true);
	if (ret != UCI_OK)
		return -1;

	uci_set(ctx, &ptr);
	uci_save(ctx, ptr.p);

	return 0;
}

int agent_fill_backhaul_bss_config(struct agent *a,
		struct tlv_bbss_config *p, struct uci_context *ctx,
		struct uci_package *pkg)
{
	struct netif_fh *fh;
	struct uci_element *e;
	struct uci_ptr ptr;
	int ret;
	bool is_bksec_found = false;
	struct uci_section *s;
	char buf[64] = {0};

	fh = wifi_get_netif_by_bssid(a, p->bssid);
	if (fh == NULL)
		return -1;

	uci_foreach_element(&pkg->sections, e) {
		struct uci_element *e1;
		char section_ifname[16] = {0};

		s = uci_to_section(e);
		if (strcmp(s->type, "bk-iface"))
			continue;

		memset(buf, 0, sizeof(buf));
		snprintf(buf, sizeof(buf) - 1, "%s.%s.ifname",
				pkg->e.name, s->e.name);
		ret = uci_lookup_ptr(ctx, &ptr, buf, true);
		if (ptr.value && (ret != UCI_OK))
			return -1;

		e1 = ptr.last;
		if (e1->type == UCI_TYPE_OPTION)
			strncpy(section_ifname, ptr.o->v.string, 15);

		if (!strcmp(section_ifname, fh->name)) {
			is_bksec_found = true;
			break;
		}
	}

	if (!is_bksec_found) {
		/* Add a new 'bk-iface section' */
		ret = uci_add_section(ctx, pkg, "bk-iface", &s);
		if (ret != UCI_OK)
			return -1;

		uci_save(ctx, pkg);
	}

	memset(buf, 0, sizeof(buf));
	snprintf(buf, sizeof(buf) - 1, "%s.%s.ifname=%s",
			pkg->e.name, s->e.name, fh->name);
	ret = uci_lookup_ptr(ctx, &ptr, buf, true);
	if (ret != UCI_OK)
		return -1;

	uci_set(ctx, &ptr);
	uci_save(ctx, ptr.p);

	memset(buf, 0, sizeof(buf));
	snprintf(buf, sizeof(buf) - 1,
			"%s.%s.disallow_bsta_p1=%d",
			pkg->e.name, s->e.name,
			p->config & BBSS_CONFIG_P1_BSTA_DISALLOWED ? 1 : 0);
	ret = uci_lookup_ptr(ctx, &ptr, buf, true);
	if (ret != UCI_OK)
		return -1;

	uci_set(ctx, &ptr);
	uci_save(ctx, ptr.p);

	memset(buf, 0, sizeof(buf));
	snprintf(buf, sizeof(buf) - 1,
			"%s.%s.disallow_bsta_p2=%d",
			pkg->e.name, s->e.name,
			p->config & BBSS_CONFIG_P2_BSTA_DISALLOWED ? 1 : 0);
	ret = uci_lookup_ptr(ctx, &ptr, buf, true);
	if (ret != UCI_OK)
		return -1;

	uci_set(ctx, &ptr);
	uci_save(ctx, ptr.p);

	return 0;
}

/* for backhaul_bss_config_tlv:
 * if p->bssid == ff:ff:ff:ff:ff:ff;
 * config need to apply on all bk-iface section.
 */
int agent_fill_backhaul_bss_config_all(struct agent *a,
		struct tlv_bbss_config *p, struct uci_context *ctx,
		struct uci_package *pkg)
{
	struct netif_fh *fh;
	struct uci_element *e;
	struct uci_ptr ptr;
	int ret;
	char buf[64] = {0};

	fh = wifi_get_netif_by_bssid(a, p->bssid);
	if (fh == NULL)
		return -1;

	uci_foreach_element(&pkg->sections, e) {
		struct uci_section *s;

		s = uci_to_section(e);
		if (strcmp(s->type, "bk-iface"))
			continue;

		memset(buf, 0, sizeof(buf));
		snprintf(buf, sizeof(buf) - 1,
				"%s.%s.disallow_bsta_p1=%d",
				pkg->e.name, s->e.name,
				p->config & BBSS_CONFIG_P1_BSTA_DISALLOWED ? 1 : 0);
		ret = uci_lookup_ptr(ctx, &ptr, buf, true);
		if (ret != UCI_OK)
			return -1;

		uci_set(ctx, &ptr);
		uci_save(ctx, ptr.p);

		memset(buf, 0, sizeof(buf));
		snprintf(buf, sizeof(buf) - 1,
				"%s.%s.disallow_bsta_p2=%d",
				pkg->e.name, s->e.name,
				p->config & BBSS_CONFIG_P2_BSTA_DISALLOWED ? 1 : 0);
		ret = uci_lookup_ptr(ctx, &ptr, buf, true);
		if (ret != UCI_OK)
			return -1;

		uci_set(ctx, &ptr);
		uci_save(ctx, ptr.p);
	}

	return 0;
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

struct tlv_vendor_metric_specific *agent_gen_vendor_specific_sta_linkmetric_tlv(struct agent *a, struct cmdu_buff *frm)
{
	struct tlv *t;
	struct tlv_vendor_metric_specific *data;
	int i, ret;
	int offset = 0;
	int num_sta = 0;

	t = cmdu_reserve_tlv(frm, 128);
	if (!t)
		return -1;

	t->type = TLV_TYPE_VENDOR_SPECIFIC;

	data = (struct tlv_vendor_metric_specific *) t->data;
	data->oui[0] = 0x00;
	data->oui[1] = 0x22;
	data->oui[2] = 0x07;
	offset += 3;
	offset += 2;
	for (i = 0; i < a->num_radios; i++) {
		int j;

		for (j = 0; j < a->radios[i].num_bss; j++) {

			struct netif_fh *fh;
			struct sta *s;

			fh = wifi_get_netif_by_bssid(a, a->radios[i].bsslist[j].bssid);
			if (!fh)
				continue;

			list_for_each_entry(s, &fh->stalist, list) {
				num_sta++;

				/* macaddr */
				memcpy(&t->data[offset], s->macaddr, 6);
				offset += 6;

				/*sta metric information*/
				BUF_PUT_BE64(t->data[offset], s->tx_bytes);
				offset += 8;
				BUF_PUT_BE64(t->data[offset], s->rx_bytes);
				offset += 8;
				BUF_PUT_BE64(t->data[offset], s->tx_pkts);
				offset += 8;
				BUF_PUT_BE64(t->data[offset], s->rx_pkts);
				offset += 8;
				dbg("|%s:%d|Vendor txbyte [%lld] rxbyte [%lld] txpackets [%lld] rxpackets [%lld] is \n"
					, __func__, __LINE__, s->tx_bytes, s->rx_bytes, s->tx_pkts, s->rx_pkts);
			}
		}
	}

	BUF_PUT_BE16(data->num_sta, num_sta);
	t->len = offset;
	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		err("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int agent_gen_vendor_specific_bbbs_tlv(struct agent *a, struct cmdu_buff *frm)
{
	struct tlv *t;
	struct tlv_vendor_bbss *data;
	int i, ret;
	int offset = 0;
	int num_sta = 0;

	t = cmdu_reserve_tlv(frm, 256);
	if (!t)
		return -1;

	t->type = TLV_TYPE_VENDOR_SPECIFIC;

	data = (struct tlv_vendor_bbss *) t->data;
	/* TODO: use IOP vendor extension and add a tlv type instead */
	data->oui[0] = 0x00;
	data->oui[1] = 0x22;
	data->oui[2] = 0x08;
	offset += 3;
	data->num_radios = a->num_radios;
	offset += 1;

	for (i = 0; i < a->num_radios; i++) {
		int j;
		bool found = false;
		struct wifi_radio_element *r = &a->radios[i];

		memcpy(&t->data[offset], r->macaddr, 6);
		offset += 6;
		for (j = 0; j < a->radios[i].num_bss; j++) {
			struct netif_fh *fh;

			fh = wifi_get_netif_by_bssid(a, r->bsslist[j].bssid);
			if (!fh)
				continue;

			if (!(fh->cfg->multi_ap & 0x01))
				continue;

			/* TODO: currently assume at most one bbss per radio */
			t->data[offset] = 1;
			offset += 1;

			memcpy(&t->data[offset], fh->bssid, 6);
			offset += 6;
			found = true;
			continue; /* TODO: currently assume at most one bbss per radio */
		}
		if (!found) {
			t->data[offset] = 0;
			offset += 1;
		}
	}

	t->len = offset;
	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		err("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

char *get_timestamp_old(time_t *t, char **tbuf)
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

char *get_timestamp(time_t *t, char *tbuf)
{
	char tmpbuf[64] = {0};
	struct tm res;
	char sign;
	long int toff, toff_hour, toff_min;
	const time_t now = time(t);

	if (!tbuf)
			return NULL;

	/* E.g. "2019-02-11T06:42:31.23039-08:00" */

	localtime_r(&now, &res);
	tzset();
	toff = timezone;
	sign = toff > 0 ? '-' : '+';
	toff *= -1L;

	toff_hour = toff / 3600;
	toff_min = (toff % 3600) / 60;

	snprintf(tmpbuf, 63, "%04d-%02d-%02dT%02d:%02d:%02d%c%02ld:%02ld",
									res.tm_year + 1900,
									res.tm_mon,
									res.tm_mday,
									res.tm_hour,
									res.tm_min,
									res.tm_sec,
									sign,
									toff_hour,
									toff_min);

	sprintf(tbuf, "%s", tmpbuf);

	return tbuf;
}

int agent_gen_timestamp_tlv(struct agent *agent, struct cmdu_buff *frm)
{
	int ret;
	struct tlv *t;
	char tsp[32] = {0};
	struct tlv_timestamp *data;
	/* Allocate the TLV of the cmdu_data */
	t = cmdu_reserve_tlv(frm, 256);
	if (!t)
		return -1;

	/* Define the TLV */
	t->type = MAP_TLV_TIMESTAMP;
	data = (struct tlv_timestamp *) t->data;
	get_timestamp(NULL, tsp);
	data->len = strlen(tsp);
	memcpy(data->timestamp, (uint8_t *)tsp, data->len);
	t->len = sizeof(*data) + data->len;

	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}
	return 0;
}

int agent_gen_ch_scan_respons_tlv(struct agent *a, struct cmdu_buff *cmdu, uint32_t radio_index, uint32_t opclass_index, uint32_t channel_index)
{
	struct tlv *t;
	struct wifi_radio_element *radio = a->radios + radio_index;
	struct wifi_scanres_opclass_element *op = radio->scanlist[0].opclass_scanlist + opclass_index;
	struct wifi_scanres_channel_element *ch = op->channel_scanlist + channel_index;
	uint8_t bssload_elem_pres = CH_SCAN_RESULT_BSSLOAD_PRESENT;
	int i, ret, offset = 0;
	char tsp[32] = {0};

	t = cmdu_reserve_tlv(cmdu, 256);
	if (!t) {
		trace("\t INFO: radio index %d, channel %d\n", radio_index, ch->channel);
		return -1;
	}

	t->type = MAP_TLV_CHANNEL_SCAN_RES;
	memcpy(&t->data[offset], radio->macaddr, 6);
	offset += 6;
	t->data[offset++] = op->opclass;	/* opclass */
	t->data[offset++] = ch->channel;	/* channel */
	t->data[offset++] = a->status_code;	/* status code */
	if (a->status_code != CH_SCAN_STATUS_SUCCESS)
		goto out;
	get_timestamp(NULL, tsp);
	memcpy(ch->tsp, tsp, strlen(tsp));
	t->data[offset++] = strlen(ch->tsp) + 1;		/* timestamp len */
	memcpy(&t->data[offset], ch->tsp, strlen(ch->tsp));	/* timestamp */
	t->data[offset++] = '\0';
	offset += strlen(ch->tsp);
	t->data[offset++] = ch->utilization;	/* utilization */
	t->data[offset++] = ch->anpi;		/* noise */
	/* num neighbors */
	BUF_PUT_BE16(t->data[offset], ch->num_neighbors);
	offset += 2;
	for (i = 0; i < ch->num_neighbors; i++) {
		char bw_str[16] = {0};

		struct wifi_scanres_neighbor_element *nbr = ch->nbrlist + i;
		memcpy(&t->data[offset], nbr->bssid, 6);	/* bssid */
		offset += 6;
		t->data[offset++] = strlen(nbr->ssid);		/* ssid len */
		/* ssid */
		memcpy(&t->data[offset], nbr->ssid, strlen(nbr->ssid));
		offset += strlen(nbr->ssid);
		t->data[offset++] = nbr->rssi;			/* rcpi */
		snprintf(bw_str, 15, "%d", nbr->bw);
		t->data[offset++] = strlen(bw_str); //+ 1;		/* BW length */
		memcpy(&t->data[offset], bw_str, strlen(bw_str));
		/* NOTE: It is not a real string terminated with EOS null */
		offset += strlen(bw_str);
		//t->data[offset++] = '\0';
		t->data[offset++] = bssload_elem_pres;		/* BSS load element */

		if (bssload_elem_pres & CH_SCAN_RESULT_BSSLOAD_PRESENT) {
			t->data[offset++] = nbr->utilization;			/* channel utilization */
			BUF_PUT_BE16(t->data[offset], nbr->num_stations);	/* station count */
			offset += 2;
		}
	}

	/* TODO/FIXME
	 * add the total scan duration for active acan
	 */
	BUF_PUT_BE32(t->data[offset], 0);		/* scan duration */
	offset += 4;
	t->data[offset++] = SCAN_RESULT_SCAN_TYPE;	/* scan type */
out:
	/* update the tlv length */
	t->len = offset;

	ret = cmdu_put_tlv(cmdu, t);
	if (ret) {
		fprintf(stderr, "%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int agent_gen_non_success_ch_scan_respons_tlv(struct agent *a, struct cmdu_buff *cmdu, uint32_t radio_index, uint32_t opclass, uint32_t channel)
{
	struct tlv *t;
	// struct tlv_ch_scan_res *data;
	struct wifi_radio_element *radio = a->radios + radio_index;
	int ret, offset = 0;

	t = cmdu_reserve_tlv(cmdu, 256);
	if (!t)
		return -1;

	t->type = MAP_TLV_CHANNEL_SCAN_RES;
	memcpy(&t->data[offset], radio->macaddr, 6);
	offset += 6;
	t->data[offset++] = opclass; // op->opclass;	/* opclass */
	t->data[offset++] = channel; //ch->channel;	/* channel */
	/* Status Code */
	t->data[offset++] = a->status_code;
	/* update the tlv length */
	t->len = offset;

	ret = cmdu_put_tlv(cmdu, t);
	if (ret) {
		fprintf(stderr, "%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int agent_gen_bk_sta_radio_cap_tlv(struct agent *a, uint32_t radio_index, struct cmdu_buff *cmdu)
{
	struct wifi_radio_element *radio = a->radios + radio_index;
	struct tlv *t;
	struct tlv_bsta_radio_cap *p;
	struct netif_bk *bk;
	struct wifi_radio_element *bk_radio;
	int ret;

	/* Allocate the TLV of the cmdu_data */
	t = cmdu_reserve_tlv(cmdu, 256);
	if (!t)
		return -1;

	/* Define the TLV */
	t->type = MAP_TLV_BACKHAUL_STA_RADIO_CAPABILITY;
	t->len = 7;
	p = (struct tlv_bsta_radio_cap *) t->data;
	memcpy(p->radio, radio->macaddr, 6);
	p->macaddr_included = 0;
	list_for_each_entry(bk, &a->bklist, list) {
		bk_radio = wifi_ifname_to_radio_element(a,
				bk->cfg->name);
		if (!bk_radio)
			return -1;

		if (!strcmp(radio->name, bk_radio->name)) {
			memcpy(p->macaddr, bk->bssid, 6);
			p->macaddr_included = BSTA_MACADDRESS_INCLUDED;
			t->len += 6;
			break;
		}
	}

	ret = cmdu_put_tlv(cmdu, t);
	if (ret) {
		trace("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int agent_gen_client_assoc_event_tlv(struct agent *agent, struct cmdu_buff *frm,
		uint8_t *mac, uint8_t *bssid, uint8_t assoc_event)
{
	struct tlv *t;
	struct tlv_client_assoc_event *data;
	int ret;

	t = cmdu_reserve_tlv(frm, 128);
	if (!t)
		return -1;

	t->type = MAP_TLV_CLIENT_ASSOCIATION_EVENT;
	t->len = 13;
	data = (struct tlv_client_assoc_event *) t->data;

	memcpy(data->macaddr, mac, 6);
	memcpy(data->bssid, bssid, 6);
	if (assoc_event == 0x01)
		data->event = 1 << 7;
	else
		data->event = 0;

	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int agent_gen_sta_mac(struct agent *agent,
		struct cmdu_buff *frm, uint8_t *mac)
{
	int ret;
	struct tlv *t;
	struct tlv_sta_mac *data;

	t = cmdu_reserve_tlv(frm, 20);
	if (!t)
		return -1;

	t->type = MAP_TLV_STA_MAC_ADDRESS;
	t->len = sizeof(*data);
	data = (struct tlv_sta_mac *) t->data;

	memcpy(data->macaddr, mac, 6);
	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int agent_gen_reason_code(struct agent *agent,
		struct cmdu_buff *frm, uint16_t reason_code)
{
	int ret;
	struct tlv *t;
	struct tlv_reason_code *data;

	t = cmdu_reserve_tlv(frm, 20);
	if (!t)
		return -1;

	t->type = MAP_TLV_REASON_CODE;
	t->len = sizeof(*data);
	data = (struct tlv_reason_code *) t->data;

	BUF_PUT_BE16(data->code, reason_code);
	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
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

int agent_gen_ap_oper_bss_tlv(struct agent *a,
		struct cmdu_buff *frm)
{
	struct tlv *t;
	struct tlv_ap_oper_bss *data;
	int ret, i = 0;
	uint8_t *ptr;

	t = cmdu_reserve_tlv(frm, 256);
	if (!t)
		return -1;

	t->type = MAP_TLV_AP_OPERATIONAL_BSS;
	t->len = 1;

	ptr = t->data;
	data = (struct tlv_ap_oper_bss *)t->data;

	data->num_radio = (uint8_t) a->num_radios;
	ptr += 1;

	for (i = 0; i < a->num_radios; i++) {
		int j;

		/* radio mac */
		memcpy(ptr, a->radios[i].macaddr, 6);
		ptr += 6;
		t->len += 6;

		/* num_bss */
		*ptr = a->radios[i].num_bss;
		ptr += 1;
		t->len += 1;

		for (j = 0; j < a->radios[i].num_bss; j++) {
			/* only report BSS in PWR_ON or PWR_SAVE mode */
			if (a->radios[i].bsslist[j].enabled) {
				int len;

				len = strlen(a->radios[i].bsslist[j].ssid);

				/* iface bssid */
				memcpy(ptr, a->radios[i].bsslist[j].bssid, 6);
				ptr += 6;
				t->len += 6;

				/* ssid len */
				memcpy(ptr, &len, 1);
				ptr += 1;
				t->len += 1;

				/* ssid */
				memcpy(ptr, a->radios[i].bsslist[j].ssid, len);
				ptr += 32;
				t->len += 32;
			}
		}
	}

	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		err("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int agent_gen_assoc_client_tlv(struct agent *a, struct cmdu_buff *frm)
{
	struct tlv *t;
	struct tlv_assoc_client *data;
	int i, ret;
	int offset = 0;

	t = cmdu_reserve_tlv(frm, 256);
	if (!t)
		return -1;

	t->type = MAP_TLV_ASSOCIATED_CLIENTS;
	t->len = 1;

	data = (struct tlv_assoc_client *) t->data;
	offset += 1;
	data->num_bss = 0;

	for (i = 0; i < a->num_radios; i++) {
		int j;

		data->num_bss += (uint8_t) a->radios[i].num_bss;
		for (j = 0; j < a->radios[i].num_bss; j++) {

			/* bssid */
			memcpy(&data[offset], a->radios[i].bsslist[j].bssid, 6);
			offset += 6;

#if 1 /* TODO: replace with stalist when ready for use */
			{
				struct netif_fh *fh;
				struct sta *s;
				uint16_t num_sta = 0;

				fh = wifi_get_netif_by_bssid(a, a->radios[i].bsslist[j].bssid);
				if (!fh)
					continue;

				list_for_each_entry(s, &fh->stalist, list)
					num_sta++;

				/* num_client */
				BUF_PUT_BE16(data[offset], num_sta);
				offset += 2;


				list_for_each_entry(s, &fh->stalist, list) {
					uint16_t conntime = 0;

					/* macaddr */
					memcpy(&data[offset], s->macaddr, 6);
					offset += 6;

					conntime = ((s->connected_ms / 1000) > 0xFFFF)
						? 0xFFFF
						: (s->connected_ms / 1000) & 0xFFFF;

					/* conntime */
					BUF_PUT_BE16(data[offset], conntime);

					offset += 2;
				}
			}
#endif
#if 0
			p->bss[idx + j].clients =
				calloc(a->radios[i].bsslist[j].num_stations,
				       sizeof(*p->bss[idx + j].clients));
			if (!p->bss[idx + j].clients)
				return NULL;

			p->bss[idx + j].assoc_clients_nr =
				a->radios[i].bsslist[j].num_stations;

			for (k = 0; k < p->bss[idx + j].assoc_clients_nr; k++) {
				memcpy(p->bss[idx + j].clients[k].client_addr,
				       a->radios[i].bsslist[j].stalist[k].macaddr,
				       sizeof(p->bss[idx + j].clients[k].client_addr));

				/* Note: cap at 0xFFFF, see above */
				p->bss[idx + j].clients[k].uptime =
					a->radios[i].bsslist[j].stalist[k].conn_time;
			}
#endif
		}
	}
	t->len = offset;
	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		err("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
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

int agent_gen_assoc_status_notif(struct agent *a, struct cmdu_buff *frm,
		int num_data, void *data)
{
	int i, ret;
	int offset = 0;
	struct tlv *t;
	struct bss_data {
		uint8_t bssid[6];
		uint8_t status;
	} *bss_data = NULL;

	if (!data)
		return -1;

	bss_data = (struct bss_data *)data;
	t = cmdu_reserve_tlv(frm, 512);
	if (!t)
		return -1;

	t->type = MAP_TLV_ASSOCIATION_STATUS_NOTIF;

	t->data[offset++] = (uint8_t) num_data;		/* num bss */
	for (i = 0; i < num_data; i++) {
		memcpy(&t->data[offset], bss_data[i].bssid, 6);	/* bssid */
		offset += 6;
		t->data[offset++] = bss_data[i].status;		/* status */
	}

	t->len = offset;
	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		dbg("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int agent_gen_client_info(struct agent *a, struct cmdu_buff *frm,
		uint8_t *sta, uint8_t *bssid)
{
	int ret;
	struct tlv *t;
	struct tlv_client_info *data;

	t = cmdu_reserve_tlv(frm, 30);
	if (!t)
		return -1;

	t->type = MAP_TLV_CLIENT_INFO;
	t->len = sizeof(*data);
	data = (struct tlv_client_info *)t->data;
	memcpy(data->bssid, bssid, 6);
	memcpy(data->macaddr, sta, 6);

	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		fprintf(stderr, "%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int agent_gen_client_cap_report(struct agent *a, struct cmdu_buff *frm,
		uint8_t result, struct sta *s)
{
	int ret;
	struct tlv *t;
	struct tlv_client_cap_report *data;

	if (result != 0x00) {
		t = cmdu_reserve_tlv(frm, 10);
		if (!t)
			return -1;

		t->type = MAP_TLV_CLIENT_CAPABILITY_REPORT;
		t->len = sizeof(*data);
		data = (struct tlv_client_cap_report *)t->data;

		data->result = result;
	} else {
		/* [re]assoc frame received without the header
		 * so no need to skip bytes
		 */
		uint8_t *body;
		int len;

		len = s->assoc_frame->len;
		body = s->assoc_frame->frame;

		/* reserve addition few bytes (say 10 more bytes)
		 * actual required: len + 3; (1: tlv_type, 2: tlv_len)
		 */
		t = cmdu_reserve_tlv(frm, len + 10);
		if (!t)
			return -1;

		t->type = MAP_TLV_CLIENT_CAPABILITY_REPORT;
		t->len = sizeof(*data);
		data = (struct tlv_client_cap_report *)t->data;
		data->result = result;

		/* copy the raw frame */
		memcpy(data->frame, body, len);

		t->len += len;
	}

	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		fprintf(stderr, "%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

int agent_gen_tlv_higher_layer_data(struct agent *a, struct cmdu_buff *frm,
		uint8_t proto, uint8_t *data, int len)
{
	struct tlv *t;

	t = cmdu_reserve_tlv(frm, len + 1);
	if (!t)
		return -1;

	t->type = MAP_TLV_HIGHER_LAYER_DATA;
	t->len = len + 1;
	t->data[0] = proto;
	memcpy(t->data + 1, data, len);

	if (cmdu_put_tlv(frm, t))
		return -1;

	return 0;
}
