/*
 * agent_tlv.h - tlv building function declarations
 *
 * Copyright (C) 2020 IOPSYS Software Solutions AB. All rights reserved.
 *
 * Author: jakob.olsson@iopsys.eu
 *
 */

#ifndef MAPAGENT_TLV_H
#define MAPAGENT_TLV_H

#include <stdint.h>
#include <1905_tlvs.h>
#include <stdbool.h>

struct agent;
struct cmdu_buff;
struct sta;
struct sta_channel_report;
struct sta_mld;
struct tlv;
struct tlv_bbss_config;
struct tlv_channel_scan_report_policy;
struct tlv_default_8021q_settings;
struct tlv_metric_report_policy;
struct tlv_steering_policy;
struct tlv_traffic_sep_policy;
struct tlv_unsuccess_assoc_policy;
struct uci_context;
struct uci_package;
struct unassoc_sta_metric;
struct wifi_unassoc_sta_element;
struct wifi_bss_element;
struct wifi_radio_element;
struct wifi_scanres_channel_element;


#define TIMESTAMP_TLV_MAX_LEN 128
#define CH_SCAN_RESP_TLV_MAX_LEN (1400 - (TIMESTAMP_TLV_MAX_LEN) - 128)

bool agent_tlv_supported_service_is_controller(struct tlv *tlv);
int agent_gen_ap_ht_caps(struct agent *a, struct cmdu_buff *cmdu,
			 struct wifi_radio_element *re);
int agent_gen_ap_he_caps(struct agent *a, struct cmdu_buff *cmdu,
			 struct wifi_radio_element *re);
#if (EASYMESH_VERSION > 2)
int agent_gen_ap_wifi6_caps(struct agent *a,
		struct cmdu_buff *cmdu, struct wifi_radio_element *radio);
#endif
int agent_gen_ap_caps(struct agent *a,
		struct cmdu_buff *cmdu);
int agent_gen_ap_radio_basic_cap(struct agent *a,
		struct cmdu_buff *frm, struct wifi_radio_element *radio);
int agent_gen_ap_vht_caps(struct agent *a, struct cmdu_buff *cmdu,
			  struct wifi_radio_element *re);
int agent_gen_profile2_ap_cap(struct agent *a, struct cmdu_buff *frm);
int agent_gen_ap_radio_adv_cap(struct agent *a,
		struct cmdu_buff *cmdu, struct wifi_radio_element *radio);
int agent_gen_wsc(struct agent *a, struct cmdu_buff *cmdu,
		struct wifi_radio_element *radio);
int agent_gen_ch_scan_cap(struct agent *a, struct cmdu_buff *cmdu);
int agent_gen_oper_channel_report(struct agent *a,
		struct cmdu_buff *frm, struct wifi_radio_element *radio,
		uint32_t channel, uint32_t bw, uint32_t opclass);
int agent_gen_channel_selection_resp(struct agent *a,
		struct cmdu_buff *cmdu, uint8_t *radio_recvd, uint8_t reason_code);
int agent_gen_cac_cap(struct agent *a, struct cmdu_buff *cmdu);
int agent_gen_metric_collection_interval(struct agent *a, struct cmdu_buff *cmdu);
int agent_gen_channel_pref(struct agent *a, struct cmdu_buff *frm,
		struct wifi_radio_element *re);
int agent_gen_radio_oper_restrict(struct agent *a, struct cmdu_buff *frm,
		struct wifi_radio_element *re);
int agent_gen_cac_complete_report(struct agent *a, struct cmdu_buff *frm);
void agent_cac_complete_report_clear(struct agent *a);
int agent_gen_cac_status_report(struct agent *a, struct cmdu_buff *frm);
int agent_gen_tlv_error_code(struct agent *a,
	struct cmdu_buff *cmdu, uint8_t *macaddr, uint8_t reason_code);
int agent_gen_steer_btm_report(struct agent *a, struct cmdu_buff *frm,
		uint8_t *target_bssid, uint8_t *src_bssid,
		uint8_t *sta, uint8_t status_code);
int agent_gen_al_mac(struct agent *a, struct cmdu_buff *frm, uint8_t *macaddr);
int agent_gen_mac(struct agent *a, struct cmdu_buff *frm, uint8_t *macaddr);
int agent_gen_tlv_unassoc_sta_lm_query(struct agent *a,
		struct cmdu_buff *frm, uint8_t opclass,
		uint8_t num_metrics, struct unassoc_sta_metric *metrics);
int agent_gen_tlv_unassoc_sta_lm_report(struct agent *a,
		struct cmdu_buff *frm, int num_metrics,
		struct wifi_unassoc_sta_element *metrics, uint8_t opclass);
int agent_gen_tlv_beacon_metrics_query(struct agent *a,
		struct cmdu_buff *frm, uint8_t *sta_addr,
		uint8_t opclass, uint8_t channel,
		uint8_t *bssid, uint8_t reporting_detail, char *ssid,
		uint8_t num_report, struct sta_channel_report *report,
		uint8_t num_element, const uint8_t *element);
int agent_gen_tlv_beacon_metrics_resp(struct agent *a, uint8_t *tlv,
		uint8_t *sta_addr, uint8_t report_elems_nr,
		uint8_t *report_elem, uint16_t elem_len);
int agent_gen_supported_service(struct agent *a, struct cmdu_buff *frm);
int agent_gen_searched_service(struct agent *a, struct cmdu_buff *frm, uint8_t service);
int agent_gen_map_profile(struct agent *a, struct cmdu_buff *frm, uint8_t profile);
int agent_gen_autoconf_freq_band(struct agent *a, struct cmdu_buff *frm,
		uint8_t band);
int agent_gen_searched_role(struct agent *a, struct cmdu_buff *frm,
		uint8_t role);
int agent_gen_radio_metrics(struct agent *a, struct cmdu_buff *frm,
			    struct wifi_radio_element *re);
int agent_gen_ap_metrics(struct agent *a, struct cmdu_buff *frm,
			 struct wifi_radio_element *radio,
			 struct wifi_bss_element *bss);
int agent_gen_ap_ext_metrics(struct agent *a, struct cmdu_buff *frm,
			     struct wifi_bss_element *bss);
int agent_gen_assoc_sta_traffic_stats(struct agent *a,
		struct cmdu_buff *frm, uint8_t *mac, struct sta *s);
int agent_gen_assoc_sta_link_metrics(struct agent *a,
		struct cmdu_buff *frm, struct sta *s, uint8_t *bssid);
int agent_gen_assoc_sta_ext_link_metric(struct agent *a,
		struct cmdu_buff *frm, struct sta *s, uint8_t *bssid);
int agent_gen_ap_radio_identifier(struct agent *a,
		struct cmdu_buff *frm, uint8_t *radio_id);
int agent_gen_ap_metric_query(struct agent *a, struct cmdu_buff *frm,
		int num_bss, uint8_t *bsslist);
int agent_gen_source_info(struct agent *a,
		struct cmdu_buff *frm, uint8_t *mac);
int agent_gen_tunnel_msg_type(struct agent *a,
		struct cmdu_buff *frm, uint8_t protocol);
int agent_gen_tunneled(struct agent *a, struct cmdu_buff *frm,
		uint8_t *frame_body, int frame_body_len);
struct tlv_vendor_specific *agent_gen_vendor_specific_tlv(struct agent *a, uint8_t depth);

int agent_gen_timestamp_tlv(struct agent *agent, struct cmdu_buff *frm);
int agent_gen_ch_scan_response_tlv(struct agent *a, struct cmdu_buff *cmdu,
		uint8_t *radio_mac, uint8_t opclass_id,
		struct wifi_scanres_channel_element *ch, uint8_t status);
int agent_gen_bk_sta_radio_cap_tlv(struct agent *a, struct cmdu_buff *cmdu,
				   struct wifi_radio_element *re);
int agent_gen_client_assoc_event_tlv(struct agent *agent, struct cmdu_buff *frm,
		uint8_t *mac, uint8_t *bssid, uint8_t assoc_event);
int agent_gen_sta_mac(struct agent *agent,
		struct cmdu_buff *frm, uint8_t *mac);
int agent_gen_reason_code(struct agent *agent,
		struct cmdu_buff *frm, uint16_t reason_code);
int agent_gen_tlv_backhaul_steer_resp(struct agent *a, struct cmdu_buff *frm,
		uint8_t *target_bssid, uint8_t *macaddr, uint8_t res);
int agent_gen_ap_oper_bss_tlv(struct agent *a, struct cmdu_buff *frm);
int agent_gen_assoc_client_tlv(struct agent *a, struct cmdu_buff *frm);
int agent_gen_assoc_status_notif(struct agent *a, struct cmdu_buff *frm,
		int num_data, void *data);
int agent_gen_tlv_higher_layer_data(struct agent *a, struct cmdu_buff *frm,
		uint8_t proto, uint8_t *data, int len);
int agent_gen_client_info(struct agent *a, struct cmdu_buff *frm,
		uint8_t *sta, uint8_t *bssid);
int agent_gen_client_cap_report(struct agent *a, struct cmdu_buff *frm,
		uint8_t result, struct sta *s);
int agent_gen_vendor_specific_sta_linkmetric_tlv(struct agent *a, struct cmdu_buff *frm);
int agent_gen_status_code(struct agent *a, struct cmdu_buff *frm, int status_code);
#if (EASYMESH_VERSION > 2)
int agent_gen_bssid_tlv(struct agent *agent, struct cmdu_buff *frm, uint8_t *bssid);
int agent_gen_bss_config_report_tlv(struct agent *a, struct cmdu_buff *frm);
int agent_gen_akm_suite_cap(struct agent *a, struct cmdu_buff *frm);
int agent_gen_conf_req_object_atrributes(struct agent *a, struct cmdu_buff *frm);
#endif
#if (EASYMESH_VERSION >= 6)
int agent_gen_supported_cipher_suites(struct agent *a, struct cmdu_buff *frm);
#endif


/* Policy config related functions */
int agent_fill_steering_policy(struct agent *a,
		struct tlv_steering_policy *p,
		struct uci_context *ctx, struct uci_package *pkg);
int agent_fill_metric_report_policy(struct agent *a,
		struct tlv_metric_report_policy *p,
		struct uci_context *ctx, struct uci_package *pkg);
int agent_fill_8021q_setting(struct agent *a, uint16_t pvid, uint8_t pcp);
int agent_fill_8021q_setting_from_tlv(struct agent *a,
		struct tlv_default_8021q_settings *p);
int agent_clear_traffic_sep(struct agent *a);
int agent_fill_traffic_sep_policy(struct agent *a,
		struct tlv_traffic_sep_policy *p);
int agent_fill_ch_scan_rep_policy(struct agent *a,
		struct tlv_channel_scan_report_policy *p,
		struct uci_context *ctx, struct uci_package *pkg);
int agent_fill_unsuccess_assoc_policy(struct agent *a,
		struct tlv_unsuccess_assoc_policy *p,
		struct uci_context *ctx, struct uci_package *pkg);
int agent_fill_backhaul_bss_config(struct agent *a,
		struct tlv_bbss_config *p,
		struct uci_context *ctx, struct uci_package *pkg);
int agent_fill_backhaul_bss_config_all(struct agent *a,
		struct tlv_bbss_config *p,
		struct uci_context *ctx, struct uci_package *pkg);

#if (EASYMESH_VERSION > 2)
int agent_gen_device_1905_layer_security_cap(struct agent *a,
		struct cmdu_buff *frm);
int agent_gen_device_inventory(struct agent *a, struct cmdu_buff *frm);
int agent_gen_dpp_chirp_value(struct agent *a, struct cmdu_buff *frm,
			uint8_t *enrollee, uint8_t validity,
			uint16_t hashlen, uint8_t *hash);
int agent_gen_assoc_wifi6_sta_status_report(struct agent *a,
		struct cmdu_buff *frm, struct sta *s);
int agent_gen_dpp_bootstrapping_uri_notif(struct agent *a,
		struct cmdu_buff *frm, uint8_t *radio_id, uint8_t *bssid,
		uint8_t *bksta, char *dpp_uri, int uri_len);
int agent_gen_1905_encap_dpp_tlv(struct agent *a, struct cmdu_buff *frm,
				 uint8_t *enrollee, uint8_t frametype,
				 uint16_t framelen, uint8_t *frame);
int agent_gen_profile2_error_code_tlv(struct agent *a,
                                      struct cmdu_buff *frm,
                                      uint8_t reason,
                                      uint8_t bssid[6],
                                      uint32_t spr_id,
                                      uint16_t qmid);
int agent_gen_dpp_message_tlv(struct agent *a, struct cmdu_buff *frm,
			      uint16_t framelen, uint8_t *frame);
#endif
#if (EASYMESH_VERSION > 5)
int agent_gen_wifi7_agent_caps(struct agent *a, struct cmdu_buff *frm);
int agent_gen_ap_mld_config(struct agent *a, struct cmdu_buff *frm);
int agent_gen_bsta_mld_config(struct agent *c, struct cmdu_buff *frm);
int agent_gen_eht_operations(struct agent *a, struct cmdu_buff *frm);
int agent_gen_affiliated_ap_metrics(struct agent *a, struct cmdu_buff *frm,
				    struct wifi_bss_element *bss);
int agent_gen_affiliated_sta_metrics(struct agent *a, struct cmdu_buff *frm,
				     struct sta *s);
int agent_gen_associated_sta_mld_config(struct agent *a, struct cmdu_buff *frm,
					struct sta_mld *s);
int agent_gen_bss_advanced_config(struct agent *a, struct cmdu_buff *frm);
int agent_gen_rsn_parameters_config(struct agent *a, struct cmdu_buff *frm);
#endif

#endif /* MAPAGENT_TLV_H */
