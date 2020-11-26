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

#include <map1905/map2.h>
#include <map1905/maputils.h>
#include <wsc.h>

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
//#include "platform_interfaces.h"
#include "agent_tlv_generator.h"

struct tlv_ap_ht_cap *agent_gen_ap_ht_caps(struct agent *a,
		struct cmdu_cstruct *cmdu, uint32_t radio_index)
{
	struct tlv_ap_ht_cap *p;
	struct wifi_radio_element *radio;
	struct netif_fh *fh;

	radio = a->radios + radio_index;

	p = (struct tlv_ap_ht_cap *)calloc(1,
			sizeof(struct tlv_ap_ht_cap));
	if (!p)
		return NULL;

	p->tlv_type = MAP_TLV_AP_HT_CAPABILITIES;

	fh = wifi_radio_to_ap(a, radio->name);
	if (!fh) {
		free(p);
		return NULL;
	}

	memcpy(p->radio_id, radio->macaddr, 6);
	p->max_tx_streams_supported = (radio->tx_streams - 1) & 0xff;
	p->max_rx_streams_supported = (radio->rx_streams - 1) & 0xff;
	p->gi_20_support = fh->caps.ht & (1 << 3) ? 1 : 0;
	p->gi_40_support = fh->caps.ht & (1 << 2) ? 1 : 0;
	p->ht_40_support = fh->caps.ht & (1 << 1) ? 1 : 0;

	return p;
}

struct tlv_ap_cap *agent_gen_ap_caps(struct agent *a,
		struct cmdu_cstruct *cmdu)
{
	struct tlv_ap_cap *p;

	p = (struct tlv_ap_cap *)calloc(1,
			sizeof(struct tlv_ap_cap));
	if (!p)
		return NULL;

	p->tlv_type = MAP_TLV_AP_CAPABILITY;
	p->op_ch_metric_reporting = 0;
	p->non_op_ch_metric_reporting = 0;
	p->agent_init_rcpi_steering = 0;

	return p;
}

struct tlv_ap_radio_basic_cap *agent_gen_ap_radio_basic_cap(struct agent *a,
		struct cmdu_cstruct *cmdu, uint32_t radio_index)
{
	uint32_t j;
	struct wifi_radio_element *radio;
	struct tlv_ap_radio_basic_cap *p;

	radio = a->radios + radio_index;

	p = (struct tlv_ap_radio_basic_cap *)calloc(1,
			sizeof(struct tlv_ap_radio_basic_cap));

	p->tlv_type = MAP_TLV_AP_RADIO_BASIC_CAPABILITIES;
	memcpy(p->radio_id, radio->macaddr, 6);
	p->max_bss_nr = 4; // Max BSS per Radio
	p->operating_classes_nr = radio->num_supp_opclass;

	if (p->operating_classes_nr > 0)
		p->operating_class = calloc(p->operating_classes_nr,
				sizeof(*p->operating_class));
	if (!p->operating_class) {
		fprintf(stderr, "|%s:%d| out of memory!\n", __func__, __LINE__);
		p->operating_classes_nr = 0;
		return p;
	}

	for (j = 0; j < p->operating_classes_nr; j++) {
		p->operating_class[j].op_class = radio->supp_opclass[j].id;
		p->operating_class[j].max_tx_power = radio->supp_opclass[j].max_txpower;
		p->operating_class[j].non_op_ch_nr = radio->supp_opclass[j].num_exclude_channels;
		if (p->operating_class[j].non_op_ch_nr > 0) {
			p->operating_class[j].channel =
					(uint8_t *)calloc(p->operating_class[j].non_op_ch_nr,
					sizeof(uint8_t));
			if (p->operating_class[j].channel) {
				memcpy(p->operating_class[j].channel, radio->supp_opclass[j].exclude_chanlist,
						p->operating_class[j].non_op_ch_nr);
			}
		}
	}

	return p;
}

struct tlv_ap_vht_cap *agent_gen_ap_vht_caps(struct agent *a,
		struct cmdu_cstruct *cmdu, uint32_t radio_index)
{
	struct tlv_ap_vht_cap *p;
	struct wifi_radio_element *radio;
	struct netif_fh *fh;

	radio = a->radios + radio_index;

	fh = wifi_radio_to_ap(a, radio->name);
	if (!fh)
		return NULL;

	p = (struct tlv_ap_vht_cap *)calloc(1,
			sizeof(struct tlv_ap_vht_cap));
	if (!p)
		return NULL;

	p->tlv_type = MAP_TLV_AP_VHT_CAPABILITIES;
	memcpy(p->radio_id, radio->macaddr, 6);
	memcpy(&p->vht_tx_mcs_supported, &fh->caps.mcs.vht_mcs_txmap, 2);
	memcpy(&p->vht_rx_mcs_supported, &fh->caps.mcs.vht_mcs_rxmap, 2);
	p->max_tx_streams_supported = (fh->tx_spatial_streams - 1);
	p->max_rx_streams_supported = (fh->rx_spatial_streams - 1);
	p->gi_80_support = fh->caps.vht[4] & (1 << 1) ? 1 : 0;
	p->gi_160_support = fh->caps.vht[4] & (1 << 0) ? 1 : 0;
	p->vht_8080_support = fh->caps.vht[5] & (1 << 7) ? 1 : 0;
	p->vht_160_support = fh->caps.vht[5] & (1 << 6) ? 1 : 0;
	p->su_beamformer_capable = fh->caps.vht[5] & (1 << 5) ? 1 : 0;
	p->mu_beamformer_capable = fh->caps.vht[5] & (1 << 4) ? 1 : 0;

	return p;
}

struct tlv_profile2_ap_cap *agent_gen_profile2_ap_cap(struct agent *a,
		struct cmdu_cstruct *cmdu)
{
	struct tlv_profile2_ap_cap *p;

	p = (struct tlv_profile2_ap_cap *)calloc(1, sizeof(*p));
	if (!p)
		return NULL;

	p->tlv_type = MAP_TLV_PROFILE2_AP_CAPABILITY;
	p->byte_counter = 0;
	p->max_vids = (uint8_t)255;

	return p;
}

struct tlv_ap_radio_adv_cap *agent_gen_ap_radio_adv_cap(struct agent *a,
		struct cmdu_cstruct *cmdu, struct wifi_radio_element *radio)
{
	struct tlv_ap_radio_adv_cap *p;

	p = (struct tlv_ap_radio_adv_cap *) calloc(1, sizeof(*p));
	if (!p)
		return NULL;

	p->tlv_type = MAP_TLV_AP_RADIO_ADV_CAPABILITY;
	memcpy(p->radio_id, radio->macaddr, 6);
	p->combined_front_back = 0;
	p->combined_p1_p2 = (a->cfg.profile == 0x02);

	return p;
}

struct tlv_wsc *agent_gen_wsc(struct agent *a, struct cmdu_cstruct *cmdu,
		struct wifi_radio_element *radio)
{
	struct tlv_wsc *p;
	struct wsc_key *key;
	int rv;
	uint16_t len = 0;

	p = (struct tlv_wsc *) calloc(1, sizeof(*p));
	if (!p)
		return NULL;

	p->tlv_type = TLV_TYPE_WSC;

	// TODO: auth_type uses dummy value (WPA2PSK)
	// TODO: remove iface name from wscbuildm1 lib func
	rv = wscBuildM1(radio->name, &p->wsc_frame, &len, &key, a->al_mac,
			radio->band, 0x0020, 0);
	if (!rv)
		goto fail_p;

	p->wsc_frame_size = len;
	radio->autconfig.m1_size = len;

	// discard previous frame if it has not been used
	if (radio->autconfig.m1_frame)
		free(radio->autconfig.m1_frame);
	radio->autconfig.m1_frame = calloc(1, len);
	if (!radio->autconfig.m1_frame)
		goto fail_key;

	memcpy(radio->autconfig.m1_frame, p->wsc_frame, len);
	// discard previous key if it has not been used
	if (radio->autconfig.key) {
		free(radio->autconfig.key->key);
		free(radio->autconfig.key);
	}
	radio->autconfig.key = key;

	return p;
fail_key:
	free(key);
fail_p:
	map_free_tlv_cstruct((uint8_t *) p);
	return NULL;
}