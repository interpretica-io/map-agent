/*
 * agent_cmdu.h - cmdu building function declarations
 *
 * Copyright (C) 2020 IOPSYS Software Solutions AB. All rights reserved.
 *
 * Author: jakob.olsson@iopsys.eu
 *
 */

#ifndef MAPAGENT_CMDU_H
#define MAPAGENT_CMDU_H

#include <stdbool.h>
#include <stdint.h>

struct agent;
struct cmdu_buff;
struct netif_ap;
struct node;
struct sta;
struct sta_channel_report;
struct sta_error_response;
struct unassoc_sta_metric;
struct wifi_netdev;
struct wifi_radio_element;
struct wifi_scan_request_radio;

/* Arbitrarily chosen big number, frame will be split before sending */
#define CH_SCAN_RESP_MAX_BYTES 10000
#define CH_SCAN_RESP_CMDU_MAX_LEN 1400

struct cmdu_buff *agent_gen_ap_autoconfig_search(struct agent *a,
		uint8_t ieee1905band, uint8_t profile);
struct cmdu_buff *agent_gen_ap_metrics_response(struct agent *a,
		struct cmdu_buff *rec_cmdu, struct node *n);
struct cmdu_buff *agent_gen_higher_layer_response(struct agent *a,
		struct cmdu_buff *rx_cmdu);
struct cmdu_buff *agent_gen_assoc_sta_metric_response(
		struct agent *a, struct cmdu_buff *rec_cmdu, struct node *n);
struct cmdu_buff *agent_gen_beacon_metrics_query(struct agent *a,
		uint8_t *agent_mac, uint8_t *sta_addr, uint8_t opclass,
		uint8_t channel, uint8_t *bssid,
		uint8_t reporting_detail, char *ssid,
		uint8_t num_report, struct sta_channel_report *report,
		uint8_t num_element, uint8_t *element);
struct cmdu_buff *agent_gen_cmdu_beacon_metrics_resp(struct agent *a,
		uint8_t *sta_addr, uint8_t report_elems_nr,
		uint8_t *report_elem, uint16_t elem_len);
struct cmdu_buff *agent_gen_unassoc_sta_metric_query(struct agent *a,
		uint8_t *origin, uint8_t opclass,
		uint8_t num_metrics, struct unassoc_sta_metric *metrics);
struct cmdu_buff *agent_gen_tunneled_msg(struct agent *a, uint8_t protocol,
		uint8_t *sta, uint8_t *frame_body, int frame_body_len);
struct cmdu_buff *agent_gen_vendor_specific_cmdu(struct agent *a, uint8_t *origin, uint8_t depth);
struct cmdu_buff *agent_gen_independent_ch_scan_response(struct agent *a,
		struct wifi_radio_element *ndev);
struct cmdu_buff *agent_gen_ch_scan_response_radio(struct agent *a,
		struct wifi_radio_element *ndev,
		struct wifi_scan_request_radio *req, uint8_t status);
struct cmdu_buff *agent_gen_ap_caps_query(struct agent *a, uint8_t *origin);
struct cmdu_buff *agent_gen_ap_caps_response(struct agent *a,
		struct cmdu_buff *rec_cmdu);
struct cmdu_buff *agent_gen_bk_caps_response(struct agent *a,
		struct cmdu_buff *cmdu);
struct cmdu_buff *agent_gen_topology_notification(struct agent *agent,
		struct sta *s, struct netif_ap *ap, uint8_t assoc_event);
struct cmdu_buff *agent_gen_ap_autoconfig_wsc(struct agent *a, uint8_t *origin,
		struct wifi_radio_element *radio);
struct cmdu_buff *agent_gen_cmdu_1905_ack(
		struct agent *a, uint8_t *origin, uint16_t mid,
		struct sta_error_response *sta_resp, uint32_t sta_count);
struct cmdu_buff *agent_gen_cmdu_backhaul_steer_resp(struct agent *a,
						     uint8_t *target_bssid,
						     uint8_t *macaddr,
						     uint8_t result,
						     uint16_t mid);
struct cmdu_buff *agent_gen_topology_query(struct agent *a, uint8_t *origin);
struct cmdu_buff *agent_gen_topology_response(struct agent *a, uint8_t *origin,
		uint16_t mid, char *ifname);
struct cmdu_buff *agent_gen_link_metric_response(struct agent *a,
		uint8_t *origin, uint16_t mid,
		uint8_t *neighbor, uint8_t query_type);

struct cmdu_buff *agent_gen_client_disassoc(struct agent *a, struct sta *s,
					    uint16_t reason);
struct cmdu_buff *agent_gen_channel_preference_report(struct agent *a,
						      uint16_t mid,
						      uint8_t *origin);
struct cmdu_buff *agent_gen_association_status_notify(struct agent *a,
		int num_data, void *data);
struct cmdu_buff *agent_gen_sta_caps_response(struct agent *a,
		struct cmdu_buff *rx_cmdu, struct node *n);

struct cmdu_buff *agent_gen_higher_layer_data(struct agent *a, uint8_t *addr,
		uint8_t proto, uint8_t *data, int len);
struct cmdu_buff *agent_gen_assoc_sta_metric_responsex(struct agent *a,
		uint8_t *origin, struct sta *s, struct netif_ap *ap);
struct cmdu_buff *agent_gen_oper_channel_response(struct agent *a,
		struct wifi_radio_element *radio, uint32_t channel,
		uint32_t bandwidth, bool all);
struct cmdu_buff *agent_gen_topology_discovery(struct agent *a, uint8_t *almac,
					       uint8_t *macaddr);
struct cmdu_buff *agent_gen_failed_connection(struct agent *a,
		uint8_t *sta, uint8_t *bssid, int status_code, int reason_code);

#if (EASYMESH_VERSION > 2)
struct cmdu_buff *agent_gen_bss_configuration_request(struct agent *a);
struct cmdu_buff *agent_gen_bss_configuration_result(struct agent *a);
struct cmdu_buff *agent_gen_dpp_bootstrapping_uri_notification(
		struct agent *a, uint8_t *radio_id, uint8_t *bssid,
		uint8_t *bksta, char *dpp_uri, int uri_len);
struct cmdu_buff *agent_gen_proxied_encap_dpp(struct agent *a,
					      uint8_t *enrollee,
					      uint8_t frametype,
					      uint8_t *frame,
					      uint16_t framelen,
					      uint8_t *hash,
					      uint16_t hashlen);
struct cmdu_buff *agent_gen_profile2_error_code_cmdu(struct agent *a,
                                                     uint8_t *origin,
                                                     uint8_t reason,
                                                     uint8_t bssid[6],
                                                     uint32_t spr_id,
                                                     uint16_t qmid);
struct cmdu_buff *agent_gen_direct_encap_dpp(struct agent *a,
					      uint8_t *dst,
					      uint8_t *frame,
					      uint16_t framelen);
struct cmdu_buff *agent_gen_chirp_notification(struct agent *a,
					      uint8_t *enrollee,
					      uint8_t *hash,
					      uint16_t hashlen);
#endif
#if (EASYMESH_VERSION >= 6)
struct cmdu_buff *agent_gen_early_ap_cap_report(struct agent *a, uint8_t *origin,
						uint16_t mid);
struct cmdu_buff *agent_gen_ap_mld_configuration_response(struct agent *a,
						uint8_t *origin, uint16_t mid);
struct cmdu_buff *agent_gen_bsta_mld_configuration_response(struct agent *a,
						uint8_t *origin, uint16_t mid);
struct cmdu_buff *agent_gen_bss_config_extended_report(struct agent *a,
						uint8_t *origin, uint16_t mid,
						bool include_rsn,
						bool include_bss_adv);
struct cmdu_buff *agent_gen_operating_channel_query(struct agent *a, uint8_t *peer_almac);
int agent_send_operating_channel_query(struct agent *a, uint8_t *peer_almac);
#endif

#endif /* MAPAGENT_CMDU_H */
