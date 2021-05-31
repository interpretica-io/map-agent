/*
 * agent_tlv_generator.h - tlv building function declarations
 *
 * Copyright (C) 2020 IOPSYS Software Solutions AB. All rights reserved.
 *
 * Author: jakob.olsson@iopsys.eu
 *
 */

#ifndef AGENT_CMDU_GEN_H
#define AGENT_CMDU_GEN_H

struct cmdu_buff *agent_gen_ap_autoconfig_search(struct agent *a,
		struct wifi_radio_element *radio, char *intf_name,
		uint8_t profile);
struct cmdu_buff *agent_gen_ap_metrics_response(struct agent *a,
		struct cmdu_buff *rec_cmdu);
struct cmdu_buff *agent_gen_assoc_sta_metric_response_per_intf(
		struct agent *a, char *ifname);
struct cmdu_buff *agent_gen_assoc_sta_metric_response(
		struct agent *a, struct cmdu_buff *rec_cmdu);
struct cmdu_buff *agent_gen_tunneled_msg(struct agent *a, uint8_t protocol,
		uint8_t *sta, int frame_len, uint8_t *frame_body);
struct cmdu_buff *agent_gen_vendor_specific_cmdu(struct agent *a, uint8_t *origin, uint8_t depth);
struct cmdu_buff *agent_gen_ch_scan_response(struct agent *a,
		struct cmdu_buff *cmdu);
struct cmdu_buff *agent_gen_bk_caps_response(struct agent *a,
		struct cmdu_buff *cmdu);
struct cmdu_buff *agent_gen_topology_notification (struct agent *agent,
		uint8_t *mac, uint8_t *bssid, uint8_t assoc_event);
struct cmdu_buff *agent_gen_ap_autoconfig_wsc(struct agent *a, struct cmdu_buff *rec_cmdu,
		struct wifi_radio_element *radio, uint16_t mid);
int agent_gen_cmdu_backhaul_steer_resp(struct agent *a, uint8_t *target_bssid, uint8_t *macaddr, uint16_t mid);
struct cmdu_buff *agent_gen_topology_discovery(struct agent *a);
struct cmdu_buff *agent_gen_topology_response(struct agent *a, uint8_t *origin);

#endif
