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

struct cmdu_cstruct *agent_gen_ap_autoconfig_search(struct agent *a,
		struct wifi_radio_element *radio, char *intf_name,
		uint8_t profile);
struct cmdu_cstruct *agent_gen_ap_metrics_response(struct agent *a,
		struct cmdu_cstruct *rec_cmdu);
struct cmdu_cstruct *agent_gen_assoc_sta_metric_response_per_intf(
		struct agent *a, char *ifname);
struct cmdu_cstruct *agent_gen_assoc_sta_metric_response(
		struct agent *a, struct cmdu_cstruct *rec_cmdu);

#endif
