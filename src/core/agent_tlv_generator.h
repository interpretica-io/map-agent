/*
 * agent_tlv_generator.h - tlv building function declarations
 *
 * Copyright (C) 2020 IOPSYS Software Solutions AB. All rights reserved.
 *
 * Author: jakob.olsson@iopsys.eu
 *
 */

#ifndef CNTLR_TLV_GEN_H
#define CNTLR_TLV_GEN_H

struct tlv_ap_ht_cap *agent_gen_ap_ht_caps(struct agent *a,
		struct cmdu_cstruct *cmdu, uint32_t radio_index);
struct tlv_ap_cap *agent_gen_ap_caps(struct agent *a,
		struct cmdu_cstruct *cmdu);
struct tlv_ap_radio_basic_cap *agent_gen_ap_radio_basic_cap(struct agent *a,
		struct cmdu_cstruct *cmdu, uint32_t radio_index);
struct tlv_ap_vht_cap *agent_gen_ap_vht_caps(struct agent *a,
		struct cmdu_cstruct *cmdu, uint32_t radio_index);
struct tlv_profile2_ap_cap *agent_gen_profile2_ap_cap(struct agent *a);
struct tlv_ap_radio_adv_cap *agent_gen_ap_radio_adv_cap(struct agent *a,
		struct cmdu_cstruct *cmdu, struct wifi_radio_element *radio);
struct tlv_wsc *agent_gen_wsc(struct agent *a, struct cmdu_cstruct *cmdu,
		struct wifi_radio_element *radio);
struct tlv_ch_scan_cap *agent_gen_ch_scan_cap(struct agent *a);
struct tlv_cac_cap *agent_gen_cac_cap(struct agent *a);
struct tlv_metric_collection_interval *agent_gen_metric_collection_interval(struct agent *a);
struct tlv_oper_ch_report *agent_gen_operate_channel_report(struct agent *a,
		struct cmdu_cstruct *cmdu, uint32_t radio_index);
struct tlv_ch_selection_resp *agent_gen_operate_channel_response(struct agent *a,
		struct cmdu_cstruct *cmdu, uint8_t *radio_recvd, uint8_t reason_code);
void agent_gen_radio_channel_preference(struct agent *a,
		struct tlv_channel_pref *p,
		uint32_t radio_index);
void agent_gen_radio_restrict_channel(struct agent *a,
		struct tlv_radio_oper_restrict *p,
		uint32_t radio_index);
void agent_gen_cac_comp_report(struct agent *a,
		struct tlv_cac_comp_report *p);
struct tlv_error_code *agent_gen_tlv_error_code(struct agent *a,
		struct cmdu_cstruct *cmdu, uint8_t *sta_mac, uint8_t reason_code);
struct tlv_steer_btm_report *agent_gen_steer_btm_report(struct agent *a,
		uint8_t *target_bssid, uint8_t *src_bssid,
		uint8_t *sta, uint8_t status_code);
struct tlv_al_mac *agent_gen_al_mac(struct agent *a, uint8_t *hwaddr);
struct tlv_autoconf_freq_band *agent_gen_autoconf_freq_band(struct agent *a,
		uint8_t band);
struct tlv_searched_role *agent_gen_searched_role(struct agent *a,
		uint8_t role);
struct tlv_radio_metrics *agent_gen_radio_metrics(struct agent *a,
		int radio_index);
struct tlv_ap_metrics *agent_gen_ap_metrics(struct agent *a,
		int radio_index, int bss_index);
struct tlv_ap_ext_metrics *agent_gen_ap_ext_metrics(struct agent *a,
		int radio_index, int bss_index);
struct tlv_assoc_sta_traffic_stats *agent_gen_assoc_sta_traffic_stats(
		struct agent *a, struct sta *s);
struct tlv_assoc_sta_link_metrics *agent_gen_assoc_sta_link_metrics(
		struct agent *a, struct sta *s, uint8_t *bssid);
struct tlv_assoc_sta_ext_link_metric *agent_gen_assoc_sta_ext_link_metric(
		struct agent *a, struct sta *s, uint8_t *bssid);
#endif
